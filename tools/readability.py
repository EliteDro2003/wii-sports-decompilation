#!/usr/bin/env python3
"""Find code that is hard to read, and prove that a clean-up changed only comments.

    python tools/readability.py report [path...]         one line per folder
    python tools/readability.py list <path...>           every finding, with file and line
    python tools/readability.py comments-only [--base REV] [path...]
                                                         fails when code changed since REV (default HEAD)

Findings:
    comment      a function that needs a comment and has none (see needs_comment)
    placeholder  a name made from an address or an offset (fn_80123456, lbl_..., unk1C, field_0x24, VF_0x2C)
    long-body    60 or more lines of code without one comment inside
    long-line    more than 80 columns
    todo         a TODO, FIXME or REVIEW mark
The rules are in docs/readability.md.
"""

import argparse
import os
import re
import subprocess
import sys
from collections import Counter, defaultdict
from difflib import SequenceMatcher
from typing import Dict, Iterator, List, NamedTuple, Tuple

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXTENSIONS = (".c", ".cpp", ".h", ".hpp")
KINDS = ("comment", "placeholder", "long-body", "long-line", "todo")
# Third-party code in its original layout, and generated headers
SKIP = ("revolution/BTE/", "Pack/sports_message.h", "Pack/common_message.h")
SHORT_BODY = 8   # lines: a clear name is enough up to here
MAX_CHANGES = 40  # printed per file by comments-only
LONG_BODY = 60   # lines: needs a comment inside from here on

TOKEN = re.compile(r'//(?:\\\r?\n|[^\n])*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
PLACEHOLDER = re.compile(r"\b(?:fn_[0-9A-Fa-f]{8}\w*|lbl_[0-9A-Fa-f_]{6,}\w*|m?p?[uU]nk_?[0-9A-F]+\w*|(?:field|VF)_0x[0-9A-F]+\w*)\b")
# Names that say when a function runs, but not what it does
VAGUE = re.compile(r"^(?:On|Do)?(?:Calc|Update|Init|Initialize|Exec|Execute|Proc|Process|Think|Run|Main|Start|Stop|"
                   r"Setup|SetUp|Configure|Reset|Load|LoadResource|Draw|UserDraw|DrawGX|State|Handle|Check|Set|Get|"
                   r"Move|Play|Create|Finish|Break|Change|Next|Begin|End|Enter|Exit|Open|Close)?\d*$|^State_|_\d+$")
FUNCTION = re.compile(r"^(?![#/*\s}])(?!(?:typedef|struct|class|enum|union|namespace|using|extern\s+\"C\")\b[^(]*\{)"
                      r"(?:[^;{}()=]*?[\s*&])?((?:\w+(?:<[^<>;{}]*>)?::)*(?:operator[^\s(]+|~?\w+))\s*"
                      r"\((?:[^(){};]|\([^()]*\))*\)\s*(?:const\b\s*)?(?::[^;{]*)?\{", re.M)
# What the pattern above also finds in macros and wrapped conditions
NOT_FUNCTION = {"if", "for", "while", "switch", "catch", "return"}
ACCESS = re.compile(r"\b(?:public|protected|private)\s*:")


class Finding(NamedTuple):
    path: str
    line: int
    kind: str
    text: str


def blank(text: str, strings: bool = True) -> str:
    """The text with comments (and strings) replaced by spaces, at the same offsets."""
    def cover(m: "re.Match[str]") -> str:
        if m[0][0] in "\"'" and not strings:
            return m[0]
        return re.sub(r"[^\n]", " ", m[0])
    return TOKEN.sub(cover, text)


def body_end(code: str, start: int) -> int:
    """The offset after the brace that closes the one before start."""
    depth = 1
    for m in re.compile(r"[{}]").finditer(code, start):
        depth += 1 if m[0] == "{" else -1
        if not depth:
            return m.end()
    return len(code)


def declaration(code: str, m: "re.Match[str]") -> int:
    """The offset where the declaration of a match begins: after an access label and a (blanked) comment."""
    start = max([m.start()] + [x.end() for x in ACCESS.finditer(code, m.start(), m.start(1))])
    return start + len(code[start:]) - len(code[start:].lstrip())


def has_comment(text: str, start: int) -> bool:
    above = text[:start].rstrip()
    return above.endswith("*/") or above.rsplit("\n", 1)[-1].lstrip().startswith("//")


def needs_comment(name: str, lines: int) -> bool:
    """A clear name is enough for a short function. A long function, a vague name or a placeholder is not."""
    parts = name.split("::")
    last = parts[-1]
    if last.startswith("~") or len(parts) > 1 and last == parts[-2].split("<")[0] or last.startswith("operator"):
        return lines > SHORT_BODY
    if PLACEHOLDER.search(last):
        return True
    if lines == 0:
        return False
    return lines > SHORT_BODY or bool(VAGUE.search(last)) and lines > 2


def findings(path: str, text: str) -> Iterator[Finding]:
    code = blank(text)
    line = lambda offset: text.count("\n", 0, offset) + 1
    for m in FUNCTION.finditer(code):
        if m[1] in NOT_FUNCTION:
            continue
        end = body_end(code, m.end())
        lines = sum(bool(x.strip()) for x in code[m.end():end - 1].split("\n"))
        name = re.sub(r"\s+", "", m[1])
        if needs_comment(name, lines) and not has_comment(text, declaration(code, m)):
            yield Finding(path, line(m.start(1)), "comment", f"{name} ({lines} lines)")
        if lines >= LONG_BODY and not re.search(r"//|/\*", text[m.end():end]):
            yield Finding(path, line(m.start(1)), "long-body", f"{name} ({lines} lines)")
    seen = set()
    for m in PLACEHOLDER.finditer(code):
        if m[0] not in seen:
            seen.add(m[0])
            yield Finding(path, line(m.start()), "placeholder", m[0])
    for i, x in enumerate(text.split("\n"), 1):
        if len(x.rstrip("\r")) > 80 and "http" not in x and not x.startswith("#include"):
            yield Finding(path, i, "long-line", f"{len(x)} columns")
        if m := re.search(r"\b(?:TODO|FIXME|REVIEW)\b.*", x):
            yield Finding(path, i, "todo", m[0].strip()[:100])


def sources(paths: List[str]) -> List[str]:
    out = []
    for p in paths or ["src", "include"]:
        if os.path.isfile(p):
            out.append(p.replace("\\", "/"))
        for folder, _, names in os.walk(p):
            out += [os.path.join(folder, n).replace("\\", "/") for n in names if n.endswith(EXTENSIONS)]
    return sorted(p for p in out if not any(s in p for s in SKIP))


def read(path: str) -> str:
    with open(path, encoding="utf-8", errors="replace", newline="") as f:
        return f.read().replace("\r\n", "\n")


def folder_of(path: str) -> str:
    parts = path.split("/")
    depth = 4 if parts[1:3] == ["Pack", "RPSports"] else 3 if parts[1] == "Pack" else 2
    return "/".join(parts[1:-1][:depth - 1]) or parts[1]


def report(paths: List[str]) -> None:
    table: Dict[str, Counter] = defaultdict(Counter)
    for p in sources(paths):
        table[folder_of(p)].update(f.kind for f in findings(p, read(p)))
    total: Counter = Counter()
    print(f"{'folder':32}" + "".join(f"{k:>13}" for k in KINDS))
    for folder, c in sorted(table.items(), key=lambda x: -x[1]["comment"]):
        print(f"{folder:32}" + "".join(f"{c[k]:13}" for k in KINDS))
        total.update(c)
    print(f"{'total':32}" + "".join(f"{total[k]:13}" for k in KINDS))


def code_only(text: str) -> List[str]:
    """The code as words: no comments, no layout. Preprocessor lines keep their ends."""
    code = TOKEN.sub(lambda m: m[0] if m[0][0] in "\"'" else " ", text.replace("\r\n", "\n"))
    code = re.sub(r"(?m)^[ \t]*(#(?:.*\\\n)*.*)$", lambda m: m[1] + " \x01", code)
    return re.findall(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|\w+|\x01|[^\w\s]', code)


def comments_only(paths: List[str], base: str) -> int:
    git = lambda *a: subprocess.run(["git", *a], capture_output=True, cwd=ROOT)
    names = git("diff", "--name-only", base, "--", *(paths or ["."])).stdout.decode().split("\n")
    bad: List[Tuple[str, str]] = []
    checked = 0
    for n in filter(None, names):
        if not n.endswith(EXTENSIONS):
            bad.append((n, "not a source file"))
            continue
        old = git("show", f"{base}:{n}")
        if old.returncode or not os.path.exists(os.path.join(ROOT, n)):
            bad.append((n, "added or removed"))
            continue
        a = code_only(old.stdout.decode("utf-8", "replace"))
        b = code_only(read(os.path.join(ROOT, n)))
        checked += 1
        if a != b:
            # Each kind of change once: a renamed local shows up as one line with a count
            changes = Counter((" ".join(a[i:j])[:60], " ".join(b[k:l])[:60])
                              for op, i, j, k, l in SequenceMatcher(None, a, b, False).get_opcodes() if op != "equal")
            bad.append((n, "code differs" + "".join(f"\n    {c:4} x  {x!r} -> {y!r}"
                                                    for (x, y), c in changes.most_common(MAX_CHANGES))))
    for n, why in bad:
        print(f"{n}: {why}")
    print(f"{checked} files compared, {len(bad)} with more than comments and layout changed")
    return bool(bad)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", choices=("report", "list", "comments-only"))
    parser.add_argument("paths", nargs="*")
    parser.add_argument("--base", default="HEAD", help="revision to compare with (comments-only)")
    parser.add_argument("--kind", choices=KINDS, help="only this kind (list)")
    args = parser.parse_args()
    if args.command == "comments-only":
        return comments_only(args.paths, args.base)
    if args.command == "report":
        report(args.paths)
        return 0
    for p in sources(args.paths):
        for f in findings(p, read(p)):
            if args.kind in (None, f.kind):
                print(f"{f.path}:{f.line}: {f.kind}: {f.text}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
