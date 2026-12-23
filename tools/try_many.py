#!/usr/bin/env python3
"""Tries a long list of hand-made variants of one function, many in one compile.

  python tools/try_many.py <unit> <function> <variants.py> [-j 2] [--show 12] [--diff]

The variants file is the one of "match.py try": it defines OLD, a piece of the
source that occurs once, and VARIANTS, a dictionary of names and replacements.
Without OLD each variant is the whole function. The file is Python, so loops
can build the dictionary, and a name can be a tuple of the choices.

From another script (function is a name, or the full symbol when a name has overloads):
  sys.path.insert(0, "tools"); import try_many
  rows = try_many.run(unit, function, variants, old)   # best first

It works for C, C++ functions and member functions. A variant can change the
parameters and const too: the declaration follows. Inline functions of the
source file can be in OLD or in front of the function in a variant; every
variant then gets its own. Changes of headers need tools/workflow/var.py.

The source is never changed. The variants become renamed copies in one file
(see copies.py), so the best ones are compiled again alone, from the real source.
Put more than about 1000 variants through the search queue.
"""

import argparse
import os
import re
import sys
import tempfile
import time
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from typing import Dict, Hashable, List, Optional, Tuple

import copies
import flip_check
import match
import permute
import ppc_object

MARK = "try_many_mark_"
IDENT = re.compile(r"[A-Za-z_]\w*")


@dataclass
class Row:
    name: Hashable
    raw: int      # lines that differ
    masked: int   # the same with register names masked
    text: str     # the variant
    code: tuple   # equal for variants with the same code
    alone: object = None  # lines that differ in a compile alone, for the best ones


def block_of(source: str, function: str, old: Optional[str]) -> Tuple[int, int]:
    """The part of the source that gets copies: the function, and all of OLD."""
    code = flip_check.blank(source)
    found = [(copies.span_of(code, fn, site), flip_check.Function(cls, fn))
             for cls, fn, _, site in flip_check.scan("", code, 0, len(code), "") if site.body]
    name = function.split("__")[0] if "__" in function[1:] else function
    mine = [(s, f) for s, f in found if f.name == function or
            flip_check.Flips.is_function(f, flip_check.symbol_key(function))]
    mine = mine or [(s, f) for s, f in found if f.name == name]
    if len(mine) > 1 and old:
        at = source.index(old)
        mine = [(s, f) for s, f in mine if s.start < at + len(old) and at < s.end]
    if len(mine) != 1:
        raise SystemExit(f"{function} is defined {len(mine)} times in the source; give OLD, or the full symbol")
    start, end = mine[0][0].start, mine[0][0].end
    if old:
        at = source.index(old)
        start, end = min(start, at), max(end, at + len(old))
        for s, _ in found:  # whole functions only
            if s.start < end and start < s.end:
                start, end = min(start, s.start), max(end, s.end)
    return start, end


def prepare(block: str, function: flip_check.Function, head: str) -> Optional[copies.Variant]:
    """A preprocessed block as a variant, or None when it cannot be a copy."""
    code = flip_check.blank(block)
    target, others = None, set()
    for cls, name, _, site in flip_check.scan("", code, 0, len(code), ""):
        if name == function.name and (not cls or cls == function.cls) and site.body:
            target = copies.span_of(code, name, site), site
        elif cls:
            return None  # another member function: its class has no copy of it
        else:
            others.add(name)
    if target is None:
        return None
    span, site = target
    edits = [(span.name, span.name + len(function.name), function.name + copies.HERE)]
    edits += [(span.start + d.start(), span.start + d.end(), "")
              for d in re.finditer(r"\binline\b|\bstatic\b", code[span.start:span.name])]
    if others:
        edits += [(m.start(), m.end(), m.group() + copies.HERE)
                  for m in re.finditer(r"\b(?:" + "|".join(others) + r")\b", code)]
    whole = block
    for start, end, new in sorted(edits, reverse=True):
        whole = whole[:start] + new + whole[end:]
    declaration = None
    new_head = block[span.start:site.const_end]
    if " ".join(new_head.split()) != " ".join(head.split()):
        before = re.sub(r"(?:\w+\s*::\s*)+$", "", block[span.start:span.name])
        declaration = before + function.name + copies.HERE + block[span.name + len(function.name):site.const_end] + ";"
    return copies.Variant({}, whole=whole, declaration=declaration)


def run(unit: str, function: str, variants: Dict[Hashable, str], old: Optional[str] = None, jobs: int = 2,
        batch: int = 96, show: int = 12, confirm: int = 3, diff: bool = False) -> List[Row]:
    """Scores all variants and prints the best. Returns the rows, best first."""
    os.chdir(match.ROOT)
    unit = match.resolve_unit(unit)
    if not match.build_unit(unit):
        raise SystemExit(1)
    path = match.source_path(unit)
    with open(path, encoding="utf-8") as f:
        source = f.read()
    if old is not None and source.count(old) != 1:
        raise SystemExit(f"OLD occurs {source.count(old)} times in {path}; it must occur once")
    start, end = block_of(source, function, old)
    block = source[start:end]
    names = list(variants)
    blocks = [block.replace(old, variants[n]) if old is not None else variants[n] for n in names]
    texts = [source[:start] + b + source[end:] for b in blocks]
    began = time.time()
    command, orig = match.compile_command(unit), match.disasm(f"build/{match.VERSION}/obj/{unit}.o")
    rows: List[Row] = []
    failed: List[int] = []

    with tempfile.TemporaryDirectory(prefix="many_", ignore_cleanup_errors=True) as tmp:
        # All variants go through the preprocessor at once, so macros work in them.
        os.mkdir(os.path.join(tmp, "all"))
        marked = os.path.join(tmp, "all", os.path.basename(path))
        with open(marked, "w", encoding="utf-8", newline="\n") as f:
            f.write(source[:start] + "".join(f"\n{MARK}{i};\n{b}\n" for i, b in enumerate([block, *blocks])) +
                    f"\n{MARK}end;\n" + source[end:])
        u = permute.Unit(unit, tmp, marked)
        before, *parts = re.split(rf"{MARK}\w+\s*;", u.text)
        after = parts.pop()
        u.text = before + parts[0] + after
        keep = {n for p in parts for n in IDENT.findall(p)}
        search = permute.Search(unit, function, [], jobs, 1, tmp, False, u=u, keep=keep)
        mine, site = search.functions[0]
        together, alone = [], list(range(len(names)))
        if search.copies:
            head = search.text[search.copies.members[0].spans[-1].start:site.const_end]
            for s in search.copies.members[0].spans:
                if s.body:
                    head = search.text[s.start:site.const_end]
            ready = [prepare(p, mine, head) for p in parts[1:]]
            together = [i for i, v in enumerate(ready) if v]
            alone = [i for i, v in enumerate(ready) if not v]
        else:
            print(f"one variant per compile, which is slower: {search.why}", flush=True)

        def many(n: int) -> List[Tuple[int, Optional[ppc_object.Code]]]:
            part = together[n:n + batch]
            job = search.copies.compile([ready[i] for i in part], (), search.constants)
            found = u.finish(job, os.path.join(tmp, f"many{n}"))
            first = next((f for f in found if f), None)
            if first:
                code = search.joined([first.code(search.symbol(), True)])
                if code is None or code.tokens != search.base_code.tokens:
                    alone.extend(part)  # the unchanged function came out wrong
                    return []
            return [(i, search.copied(f)) for i, f in zip(part, found)]

        def add(i: int, raw: int, masked: int, code: tuple):
            rows.append(Row(names[i], raw, masked, variants[names[i]], code))

        with ThreadPoolExecutor(jobs) as pool:
            for part in pool.map(many, range(0, len(together), batch)):
                for i, code in part:
                    if code is None:
                        failed.append(i)
                    else:
                        add(i, ppc_object.distance(search.goal.tokens, code.tokens),
                            ppc_object.distance(search.goal.masked, code.masked), tuple(code.tokens))
            where = {n: i for i, n in enumerate(names)}

            def real(i: int):
                if search.copies and ready[i] and ready[i].declaration:
                    return "not checked, its declaration must change first"
                return match.score_variant(unit, function, command, texts[i], orig)
            for i, n in zip(alone, pool.map(real, alone)):
                if isinstance(n, int) and n >= 0:
                    add(i, n, n, ("alone", i))
                else:
                    failed.append(i)
            rows.sort(key=lambda r: (r.raw, r.masked))
            groups: Dict[tuple, List[Row]] = {}
            for r in rows:
                groups.setdefault(r.code, []).append(r)
            best = [g[0] for g in list(groups.values())[:confirm]]
            for r, n in zip(best, pool.map(lambda r: real(where[r.name]), best)):
                r.alone = n
            reason = real(failed[0]) if failed else None
        seconds = time.time() - began

    print(f"{len(rows)} of {len(names)} variants compile, {len(groups)} different codes, "
          f"{len(names) / seconds:.0f} per second")
    if failed:
        print(f"for example {names[failed[0]]} does not: {reason}")
    print("(lines, masked): count  " + "  ".join(f"({a}, {b}): {n}" for (a, b), n in
                                                 sorted(Counter((r.raw, r.masked) for r in rows).items())[:10]))
    for group in list(groups.values())[:show]:
        r = group[0]
        note = "" if r.alone is None else f"  alone: {r.alone}"
        print(f"{r.raw} lines, {r.masked} masked{note}, {len(group)} variants: " +
              ", ".join(str(x.name) for x in group[:3]))
    good = next((r for r in rows if r.alone == 0), None) or \
        next((r for r in rows if r.raw == 0 and isinstance(r.alone, str)), None)
    if good or diff and rows:
        print(f"{'MATCH' if good else 'Best'}: {(good or rows[0]).name}\n{(good or rows[0]).text}")
    return rows


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("unit")
    p.add_argument("function")
    p.add_argument("variants", help="Python file defining VARIANTS and maybe OLD")
    p.add_argument("-j", "--jobs", type=int, default=2, help="compilers to run at once")
    p.add_argument("--batch", type=int, default=96, help="variants per compile")
    p.add_argument("--show", type=int, default=12, help="different codes to print")
    p.add_argument("--diff", action="store_true", help="print the text of the best variant even without a match")
    args = p.parse_args()
    ns: Dict[str, object] = {}
    with open(args.variants, encoding="utf-8") as f:
        exec(compile(f.read(), args.variants, "exec"), ns)
    run(args.unit, args.function, ns["VARIANTS"], ns.get("OLD"), args.jobs, args.batch, args.show, diff=args.diff)


if __name__ == "__main__":
    main()
