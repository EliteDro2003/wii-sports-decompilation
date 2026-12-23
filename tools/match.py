#!/usr/bin/env python3
"""Small helpers for matching single functions.

Commands:
  todo     List functions that do not match yet, from build/<ver>/report.json.
  asm      Print the original assembly of a function, one block per line.
  consts   Print the values of float constants (lbl_ names) in a unit.
  diff     Rebuild a unit and diff functions against the original.
  unit     Rebuild a unit and predict whether it is safe to mark Matching.
  try      Try several replacements for one piece of source and keep the best.
  flips    Try const on a function, its parameters and what it calls.
  permute  Search over random source changes of one function.
  twins    List unmatched functions with the same opcodes as a matched one.
  m2c      Print a first-draft C/C++ version of a function (needs m2c installed).
  triage   Sort the open functions by what differs: registers, order or more.

Units are paths under src/ without the extension, for example
Pack/RPSports/RPBowScene/RPBowSwing. A bare name such as RPBowSwing is also
accepted when it is unique.

The diff ignores addresses, branch label names and data label names. It is a
quick check for one function. Before marking a unit Matching, run the unit
command: it also checks strings, constants, vtables, weak functions and names.
"""

import argparse
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from difflib import unified_diff
from typing import Dict, List, Optional

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
VERSION = "RSPE01_01"
BUILD = os.path.join(ROOT, "build", VERSION)
EXE = ".exe" if os.name == "nt" else ""
LOW_PRIORITY = subprocess.BELOW_NORMAL_PRIORITY_CLASS if os.name == "nt" else 0


def find_ninja() -> str:
    for cand in (shutil.which("ninja"), "C:/Tools/ninja.exe"):
        if cand and os.path.exists(cand):
            return cand
    sys.exit("ninja not found")


def dtk() -> str:
    return os.path.join(ROOT, "build", "tools", "dtk" + EXE)


def resolve_unit(name: str) -> str:
    name = name.replace("\\", "/")
    for ext in (".cpp", ".c", ".o", ".s"):
        if name.endswith(ext):
            name = name[: -len(ext)]
    if name.startswith("src/"):
        name = name[4:]
    if os.path.exists(source_path(name)) or "/" in name:
        return name
    hits = []
    for dirpath, _, files in os.walk(os.path.join(ROOT, "src")):
        for f in files:
            if os.path.splitext(f)[0] == name:
                rel = os.path.relpath(os.path.join(dirpath, f), os.path.join(ROOT, "src"))
                hits.append(os.path.splitext(rel)[0].replace("\\", "/"))
    if len(hits) != 1:
        sys.exit(f"unit '{name}' matched {len(hits)} files: {hits}")
    return hits[0]


def build_unit(*units: str) -> bool:
    """Builds our objects. Prints the compiler output and returns False on error."""
    for i in range(0, len(units), 100):  # Windows limits the command line
        targets = [f"build/{VERSION}/src/{unit}.o" for unit in units[i:i + 100]]
        if not run_ninja(targets):
            return False
    return True


def run_ninja(targets: List[str]) -> bool:
    r = subprocess.run([find_ninja(), "-j3", *targets], cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        lines = [l for l in r.stdout.splitlines() if l.startswith("#")]
        print("BUILD FAILED\n" + "\n".join(lines[-25:] or r.stdout.splitlines()[-25:]))
        return False
    return True


def disasm(obj: str) -> str:
    # A private folder per call: other worktrees may disassemble the same unit.
    with tempfile.TemporaryDirectory(prefix="match_") as tmp:
        out = os.path.join(tmp, "out.s")
        subprocess.run([dtk(), "elf", "disasm", obj, out], cwd=ROOT, capture_output=True, check=True)
        with open(out, encoding="utf-8") as f:
            return f.read()


ADDR = re.compile(r"^\s*/\*[^*]*\*/\s*")
LABEL = re.compile(r"\.L_[0-9A-Fa-f]+")
DATA = re.compile(r'lbl_[0-9A-F]+|jumptable_[0-9A-F]+|"@[^"]*"|@stringBase\d*|"@stringBase\d*"')


def function_lines(asm: str, fn: str, normalize: bool = True) -> Optional[List[str]]:
    lines = asm.splitlines()
    # Best match wins: the exact name, then a mangled name whose base is fn
    # ("Collide" -> "Collide__13RPUtlCollider...", not "CollideKcl__..."),
    # then the first name that contains fn.
    start, rank = None, 0
    for i, l in enumerate(lines):
        m = re.match(r"^\.fn (\S+),", l)
        if not m:
            continue
        name = m.group(1)
        r = 3 if name == fn else 2 if name.startswith(fn + "__") else 1 if fn in name else 0
        if r > rank:
            start, rank = i, r
            if r == 3:
                break
    if start is None:
        return None
    body = []
    for l in lines[start:]:
        l = ADDR.sub("", l).rstrip()
        if not l or l.startswith("#"):
            continue
        if normalize:
            l = DATA.sub("LBL", LABEL.sub(".L", l))
        body.append(l)
        if l.startswith(".endfn"):
            break
    return body


def diff_count(unit: str, fn: str, show: int = 0, obj: Optional[str] = None,
               orig: Optional[str] = None) -> int:
    """Number of differing lines, or -1 if the function is missing.

    obj is our object when it is not the one in build/. orig is the original's
    disassembly when the caller already has it."""
    a = function_lines(orig or disasm(f"build/{VERSION}/obj/{unit}.o"), fn)
    b = function_lines(disasm(obj or f"build/{VERSION}/src/{unit}.o"), fn)
    if a is None:
        print(f"{fn}: not in the original object")
        return -1
    if b is None:
        print(f"{fn}: MISSING from our object (not defined, inlined, or renamed?)")
        return -1
    d = [l for l in unified_diff(a, b, "orig", "ours", n=0, lineterm="")
         if l[:1] in "+-" and not l.startswith(("+++", "---"))]
    if show and d:
        for l in list(unified_diff(a, b, "orig", "ours", n=1, lineterm=""))[2:show + 2]:
            print("   " + l)
    return len(d)


def only_names_differ(unit: str, fn: str) -> bool:
    """True when the code is equal and only the referenced symbols have other names,
    for example a static of ours that is still an unnamed label in the original."""
    a = function_lines(disasm(f"build/{VERSION}/obj/{unit}.o"), fn)
    b = function_lines(disasm(f"build/{VERSION}/src/{unit}.o"), fn)
    if not a or not b:
        return False

    def nameless(lines: List[str]) -> List[str]:
        # Skip the .fn and .endfn lines, which hold the scope and the name
        return [re.sub(r"[^\s,()]+@(ha|h|l|sda21)\b", r"SYM@\1", l) for l in lines[1:-1]]

    return nameless(a) == nameless(b)


def cmd_diff(args):
    unit = resolve_unit(args.unit)
    if not build_unit(unit):
        sys.exit(1)
    for fn in args.functions:
        n = diff_count(unit, fn, args.show)
        if n > 0 and only_names_differ(unit, fn):
            print(f"{fn}: MATCH, only names of data symbols differ ({n} lines). "
                  "Check the data with match.py unit")
        elif n >= 0:
            print(f"{fn}: {'MATCH' if n == 0 else f'{n} lines differ'}")


def refresh_linked(unit_check) -> bool:
    """Rebuilds the outdated objects of all linked units. True when any was outdated.

    A check also reads the objects of other units. After a merge or a header
    change those can be old, and then a good unit looks wrong."""
    targets = [f"build/{VERSION}/src/{u}.o"
               for u, ours in unit_check.Project.read_link_order(ROOT) if ours]
    # Windows limits the length of a command
    chunks = [targets[i:i + 200] for i in range(0, len(targets), 200)]

    def ninja(*options: str) -> List[str]:
        out: List[str] = []
        for chunk in chunks:
            out += subprocess.run([find_ninja(), *options, *chunk], cwd=ROOT,
                                  capture_output=True, text=True).stdout.splitlines()
        return out

    outdated = sum(" MWCC " in line for line in ninja("-n"))
    if not outdated:
        return False
    print(f"Not safe yet. Rebuilding {outdated} outdated objects of other units, "
          "then checking again.", flush=True)
    failed = [line for line in ninja("-j3", "-k0") if line.startswith("FAILED")]
    if failed:
        print("Some other units do not compile, so the result can be wrong:")
        print("\n".join(failed))
    return True


def cmd_unit(args):
    """Links the unit on paper and compares it with the original DOL (see unit_check.py)."""
    import unit_check

    def linked() -> List[str]:
        return [u for u, ours in unit_check.Project.read_link_order(ROOT)
                if ours and u.startswith(args.matching)]

    units = [resolve_unit(u) for u in args.units]
    if args.matching is not None:
        units += linked()
    if not units:
        sys.exit("give a unit, or --matching with the start of a path")
    if not args.no_build and not build_unit(*dict.fromkeys(units)):
        sys.exit(2)
    units = list(dict.fromkeys(units))

    def run_checks(names: List[str]) -> Dict[str, object]:
        """The check of each unit, or None for a unit that is not in the link."""
        try:
            project = unit_check.Project(ROOT, VERSION)
        except FileNotFoundError as e:
            sys.exit(f"{e.filename} is missing. Set the checkout up first: tools/setup_worktree.ps1")
        checks: Dict[str, object] = {}
        for unit in names:
            checks[unit] = None
            if unit in project.index and unit in project.splits:
                checks[unit] = unit_check.Check(project, unit)
                checks[unit].run()
        return checks

    checks = run_checks(units)
    suspects = [u for u, check in checks.items() if check and not check.ok]
    if suspects and not args.no_build and refresh_linked(unit_check):
        checks.update(run_checks(suspects))

    failed = []
    for unit, check in checks.items():
        if check is None:
            print(f"{unit}: not in the link (check configure.py and splits.txt)")
            failed.append(unit)
            continue
        if not check.ok:
            failed.append(unit)
        if len(units) == 1 or not check.ok:
            check.print()
    if len(units) > 1:
        print(f"{len(units) - len(failed)} of {len(units)} units are safe to mark Matching")
    sys.exit(1 if failed else 0)


def source_path(unit: str) -> str:
    """The source file of a unit: C++, or C when only that exists."""
    base = os.path.join(ROOT, "src", unit)
    return base + (".cpp" if os.path.exists(base + ".cpp") else ".c")


def compile_command(unit: str) -> List[str]:
    """The compiler call that ninja uses for a unit, without its -c and -o paths."""
    target = f"build/{VERSION}/src/{unit}.o"
    r = subprocess.run([find_ninja(), "-t", "commands", target], cwd=ROOT,
                       capture_output=True, text=True, check=True)
    line = [l for l in r.stdout.splitlines() if "mwcceppc" in l][-1]
    # The dependency step that follows "&&" is not needed here.
    line = re.sub(r"^\S*cmd(\.exe)? /c ", "", line).split("&&")[0].strip().strip('"')
    args = shlex.split(line.replace("\\", "/"))
    for flag in ("-c", "-o"):
        i = args.index(flag)
        del args[i:i + 2]
    # Windows finds a program by relative path only with backslashes.
    args[0] = os.path.normpath(os.path.join(ROOT, args[0]))
    return [a for a in args if a != "-MMD"]


def score_variant(unit: str, fn: str, command: List[str], text: str, orig: str):
    """Compiles one version of the source in a private folder.

    Returns the diff count, or the compiler's message if it does not compile."""
    with tempfile.TemporaryDirectory(prefix="try_") as tmp:
        # Same file name: the static initializer is named after it.
        name = os.path.basename(unit)
        cpp = os.path.join(tmp, name + os.path.splitext(source_path(unit))[1])
        with open(cpp, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        local = "src/" + os.path.dirname(unit)
        r = subprocess.run([*command, "-i", local, "-c", cpp, "-o", tmp], cwd=ROOT,
                           capture_output=True, text=True, errors="replace",
                           creationflags=LOW_PRIORITY)
        obj = os.path.join(tmp, name + ".o")
        if r.returncode != 0 or not os.path.exists(obj):
            lines = [l for l in (r.stdout + r.stderr).splitlines() if re.match(r"#\s+(\d+:|Error|\()", l)]
            return "build failed\n" + "\n".join("   " + l for l in lines[:4])
        return diff_count(unit, fn, obj=obj, orig=orig)


def cmd_try(args):
    """Variants file: a Python file defining OLD (text to replace) and VARIANTS (name -> text).

    Variants are compiled in parallel from temporary copies. The source file is
    only written at the end, and only when a variant is better."""
    unit = resolve_unit(args.unit)
    src = source_path(unit)
    ns: Dict[str, object] = {}
    with open(args.variants, encoding="utf-8") as f:
        exec(f.read(), ns)
    old, variants = ns["OLD"], ns["VARIANTS"]
    with open(src, encoding="utf-8") as f:
        base = f.read()
    if base.count(old) != 1:
        sys.exit(f"OLD occurs {base.count(old)} times in {src}; it must occur once")
    best_name, best_score, best_text = "(original)", None, base
    if build_unit(unit):
        best_score = diff_count(unit, args.function)
        print(f"(original): {best_score}")
    command = compile_command(unit)
    orig = disasm(f"build/{VERSION}/obj/{unit}.o")
    trials = {name: base.replace(old, text) for name, text in variants.items()}
    with ThreadPoolExecutor(args.jobs) as pool:
        scores = pool.map(lambda t: score_variant(unit, args.function, command, t, orig),
                          trials.values())
        for (name, trial), n in zip(trials.items(), scores):
            print(f"{name}: {n}", flush=True)
            if isinstance(n, int) and n >= 0 and (best_score is None or best_score < 0 or n < best_score):
                best_name, best_score, best_text = name, n, trial
    if best_text != base:
        with open(src, encoding="utf-8") as f:
            if f.read() != base:
                sys.exit(f"{src} changed during the run; not writing {best_name} ({best_score})")
        with open(src, "w", encoding="utf-8", newline="\n") as f:
            f.write(best_text)
        build_unit(unit)
        # Confirm with the real build.
        best_score = diff_count(unit, args.function)
    print(f"kept: {best_name} ({best_score})")


def cmd_flips(args):
    """Tries const changes in temporary copies (see flip_check.py)."""
    import flip_check

    unit = resolve_unit(args.unit)
    if not build_unit(unit):
        sys.exit(1)
    flip_check.run(unit, args.function, args.jobs, args.limit, args.show)


def cmd_permute(args):
    """Searches over source changes in temporary copies (see permute.py)."""
    import permute

    unit = resolve_unit(args.unit)
    if not build_unit(unit):
        sys.exit(1)
    permute.run(unit, args.function, args.helper, args.jobs, args.time, args.seed, not args.no_flips,
                args.start, args.save, args.result, tuple(args.also))


def cmd_asm(args):
    unit = resolve_unit(args.unit)
    path = os.path.join(BUILD, "asm", unit + ".s")
    with open(path, encoding="utf-8") as f:
        asm = f.read()
    for fn in args.functions:
        body = function_lines(asm, fn, normalize=False)
        if body is None:
            print(f"{fn}: not found in {path}")
            continue
        text = ";".join(body)
        print(re.sub(r";(\.L_[0-9A-F]+:)", r"\n\1", text))


def cmd_consts(args):
    unit = resolve_unit(args.unit)
    with open(os.path.join(BUILD, "asm", unit + ".s"), encoding="utf-8") as f:
        lines = f.read().splitlines()
    want = set(args.labels)
    for i, l in enumerate(lines):
        m = re.match(r"^\.obj (lbl_[0-9A-F]+),", l)
        if m and (not want or m.group(1) in want or m.group(1)[4:] in want):
            vals = []
            for v in lines[i + 1:]:
                if v.startswith(".endobj"):
                    break
                vals.append(v.strip())
            print(m.group(1), " ".join(vals)[:120])


def cmd_todo(args):
    with open(os.path.join(BUILD, "report.json"), encoding="utf-8") as f:
        report = json.load(f)
    rows = []
    for u in report["units"]:
        if args.unit and args.unit not in u["name"]:
            continue
        for fn in u.get("functions", []):
            size = int(fn.get("size", 0))
            pct = fn.get("fuzzy_match_percent", 0.0)
            if pct >= 100 or not (args.min <= size <= args.max):
                continue
            if not args.dtors and fn["name"].startswith("__"):
                continue
            rows.append((size, u["name"].split("/")[-1], fn["name"], pct))
    rows.sort(key=lambda r: (-r[3], r[0]) if args.by_percent else (r[0], r[1]))
    for size, unit, name, pct in rows[: args.limit]:
        print(f"{size:#6x} {pct:6.1f}%  {unit}  {name}")
    print(f"{len(rows)} functions")


def cmd_twins(args):
    """Groups functions by their opcode sequence and shows groups where one
    function already matches and another does not. A matched twin is a ready
    template for the other."""
    with open(os.path.join(BUILD, "report.json"), encoding="utf-8") as f:
        report = json.load(f)
    pct: Dict[str, float] = {}
    unit_of: Dict[str, str] = {}
    for u in report["units"]:
        for fn in u.get("functions", []):
            pct[fn["name"]] = fn.get("fuzzy_match_percent", 0.0)
            unit_of[fn["name"]] = u["name"].split("/", 1)[-1]
    groups: Dict[tuple, List[str]] = {}
    asm_root = os.path.join(BUILD, "asm")
    for dirpath, _, files in os.walk(asm_root):
        if args.dir and args.dir.replace("/", os.sep) not in dirpath:
            continue
        for name in files:
            if not name.endswith(".s"):
                continue
            with open(os.path.join(dirpath, name), encoding="utf-8") as f:
                cur, ops = None, []
                for line in f:
                    m = re.match(r"^\.fn (\S+),", line)
                    if m:
                        cur, ops = m.group(1), []
                        continue
                    if cur is None:
                        continue
                    if line.startswith(".endfn"):
                        if len(ops) >= args.min_len:
                            groups.setdefault(tuple(ops), []).append(cur)
                        cur = None
                        continue
                    body = ADDR.sub("", line).strip()
                    if body and not body.startswith((".", "#")):
                        ops.append(body.split()[0])
    shown = 0
    for ops, names in sorted(groups.items(), key=lambda kv: -len(kv[0])):
        done = [n for n in names if pct.get(n, 0) >= 100]
        todo = [n for n in names if n in pct and pct[n] < 100]
        if done and todo:
            print(f"{len(ops)} instructions: template {done[0]} ({unit_of.get(done[0])})")
            for n in todo:
                print(f"    {pct[n]:5.1f}%  {n} ({unit_of.get(n)})")
            shown += 1
            if shown >= args.limit:
                break
    print(f"{shown} groups")


def cmd_m2c(args):
    unit = resolve_unit(args.unit)
    asm = os.path.join(BUILD, "asm", unit + ".s")
    cmd = [sys.executable, "-m", "m2c.main", "--target", args.target, "--function", args.function]
    if args.context:
        cmd += ["--context", args.context]
    cmd += args.extra + [asm]
    r = subprocess.run(cmd, cwd=ROOT)
    if r.returncode != 0:
        print("m2c failed. Install it with: python -m pip install --user git+https://github.com/matt-kempster/m2c.git")
        sys.exit(r.returncode)


REGISTER = re.compile(r"\b([rf])\d+\b")
SYMBOL_REF = re.compile(r'("[^"]*"|[^\s,()"]+)@(ha|h|l|sda21)\b')
TRIAGE_CLASSES = ("registers only", "order only", "other instructions", "size differs")


def mask_line(line: str) -> str:
    """A line without the numbers of its registers and the names of its data symbols."""
    return REGISTER.sub(r"\1N", SYMBOL_REF.sub(r"SYM@\2", line))


def count_diff(a: List[str], b: List[str]) -> int:
    return sum(1 for l in unified_diff(a, b, "orig", "ours", n=0, lineterm="")
               if l[:1] in "+-" and not l.startswith(("+++", "---")))


def classify(orig: List[str], ours: Optional[List[str]]) -> Dict[str, object]:
    """The class of one open function, from both disassemblies (see TRIAGE_CLASSES)."""
    ours = ours or []
    # The .fn and .endfn lines hold the name and the scope, not code.
    a, b = [mask_line(l) for l in orig[1:-1]], [mask_line(l) for l in ours[1:-1]]
    if len(a) != len(b):
        kind = "size differs"
    elif a == b:
        kind = "registers only"
    elif sorted(a) == sorted(b):
        kind = "order only"
    else:
        kind = "other instructions"
    return {"class": kind, "masked": count_diff(a, b), "all": count_diff(orig[1:-1], ours[1:-1])}


def triage_rows() -> List[Dict[str, object]]:
    """One row per function below 100% in the units that are not complete.

    Reads report.json and the objects as they are: nothing is rebuilt. A linked
    unit counts as complete even when one of its functions is below 100%. Sorted by
    the code size of the unit divided by its open functions, largest first: the
    units where one match links the most code come first."""
    with open(os.path.join(BUILD, "report.json"), encoding="utf-8") as f:
        report = json.load(f)
    todo = []
    for u in report["units"]:
        if u.get("metadata", {}).get("complete"):
            continue
        unit = u["name"].split("/", 1)[-1]
        if not os.path.exists(f"build/{VERSION}/src/{unit}.o"):
            continue  # no source yet
        fns = [fn for fn in u.get("functions", []) if fn.get("fuzzy_match_percent", 0.0) < 100]
        if fns:
            todo.append((unit, int(u["measures"].get("total_code", 0)), fns))

    def rows_of(item) -> List[Dict[str, object]]:
        unit, code, fns = item
        orig = disasm(f"build/{VERSION}/obj/{unit}.o")
        ours = disasm(f"build/{VERSION}/src/{unit}.o")
        rows = []
        for fn in fns:
            a = function_lines(orig, fn["name"])
            if a is None:
                continue
            row = classify(a, function_lines(ours, fn["name"]))
            row.update(unit=unit, code=code, open=len(fns), function=fn["name"],
                       size=int(fn.get("size", 0)))
            rows.append(row)
        return rows

    with ThreadPoolExecutor(4) as pool:
        rows = [row for part in pool.map(rows_of, todo) for row in part]
    rows.sort(key=lambda r: (-r["code"] / r["open"], r["unit"], -r["size"]))
    return rows


def cmd_triage(args):
    rows = triage_rows()
    head = ("unit", "unit bytes", "function", "bytes", "class", "masked", "all")
    table = [(r["unit"], str(r["code"]), r["function"], str(r["size"]), r["class"],
              str(r["masked"]), str(r["all"])) for r in rows]
    if args.markdown:
        print("| " + " | ".join(head) + " |")
        print("|" + "|".join(" --- " for _ in head) + "|")
        for line in table:
            print("| " + " | ".join(f"`{c}`" if i in (0, 2) else c for i, c in enumerate(line)) + " |")
        print()
    else:
        width = [max(len(line[i]) for line in [head, *table]) for i in range(len(head))]
        for line in [head, *table]:
            print("  ".join(c.ljust(w) for c, w in zip(line, width)).rstrip())
    units = len({r["unit"] for r in rows})
    print(f"{len(rows)} functions in {units} units")
    for kind in TRIAGE_CLASSES:
        n = sum(r["class"] == kind for r in rows)
        print(f"- {kind}: {n}" if args.markdown else f"  {kind}: {n}")
    equal = sum(r["all"] == 0 for r in rows)
    if equal:
        print(f"{equal} of them have no line that differs. report.json is probably older than "
              f"the objects: rebuild build/{VERSION}/report.json.", file=sys.stderr)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd", required=True)

    s = sub.add_parser("diff", help="rebuild a unit and diff functions")
    s.add_argument("unit")
    s.add_argument("functions", nargs="+")
    s.add_argument("--show", type=int, default=20, help="diff lines to print (0 for none)")
    s.set_defaults(func=cmd_diff)

    s = sub.add_parser("unit", help="predict whether a unit is safe to mark Matching")
    s.add_argument("units", nargs="*")
    s.add_argument("--matching", metavar="PREFIX",
                   help="also check every unit already linked from our source under this path, e.g. Pack/")
    s.add_argument("--no-build", action="store_true", help="use the object as it is")
    s.set_defaults(func=cmd_unit)

    s = sub.add_parser("try", help="try source variants for one function")
    s.add_argument("unit")
    s.add_argument("function")
    s.add_argument("variants", help="Python file defining OLD and VARIANTS")
    s.add_argument("-j", "--jobs", type=int, default=4, help="variants to compile at once")
    s.set_defaults(func=cmd_try)

    s = sub.add_parser("flips", help="try const changes for unmatched functions")
    s.add_argument("unit")
    s.add_argument("function", nargs="?", help="only this function (default: all unmatched ones)")
    s.add_argument("-j", "--jobs", type=int, default=3, help="variants to compile at once")
    s.add_argument("--limit", type=int, default=60, help="compiles per function")
    s.add_argument("--show", type=int, default=8, help="results to print per function")
    s.set_defaults(func=cmd_flips)

    s = sub.add_parser("permute", help="search over random source changes of one function")
    s.add_argument("unit")
    s.add_argument("function")
    s.add_argument("--helper", action="append", default=[], metavar="[CLASS::]NAME",
                   help="also change this inline function that it calls (can be repeated)")
    s.add_argument("--also", action="append", default=[], metavar="FUNCTION",
                   help='score this function too, the sum counts (can be repeated). "callers": all open '
                        "functions of the unit that call a --helper")
    s.add_argument("-j", "--jobs", type=int, default=2, help="compilers to run at once")
    s.add_argument("--time", type=float, default=300, help="seconds to search")
    s.add_argument("--seed", type=int, default=1)
    s.add_argument("--no-flips", action="store_true", help="do not change const and parameter types")
    s.add_argument("--start", metavar="FILE", help="start from this body (preprocessed text, as written by --save)")
    s.add_argument("--save", metavar="FILE", help="write the best body to this file")
    s.add_argument("--result", metavar="FILE", help="write the scores to this file as JSON (for permute_batch.py)")
    s.set_defaults(func=cmd_permute)

    s = sub.add_parser("asm", help="print original assembly")
    s.add_argument("unit")
    s.add_argument("functions", nargs="+")
    s.set_defaults(func=cmd_asm)

    s = sub.add_parser("consts", help="print data labels and their values")
    s.add_argument("unit")
    s.add_argument("labels", nargs="*")
    s.set_defaults(func=cmd_consts)

    s = sub.add_parser("todo", help="list unmatched functions from report.json")
    s.add_argument("--unit", help="substring of the unit name")
    s.add_argument("--min", type=lambda x: int(x, 0), default=0)
    s.add_argument("--max", type=lambda x: int(x, 0), default=0x100)
    s.add_argument("--limit", type=int, default=60)
    s.add_argument("--dtors", action="store_true", help="include __ct/__dt and other __ names")
    s.add_argument("--by-percent", action="store_true", help="closest matches first")
    s.set_defaults(func=cmd_todo)

    s = sub.add_parser("twins", help="unmatched functions shaped like matched ones")
    s.add_argument("--dir", help="only asm under this folder, e.g. Pack/RPSports")
    s.add_argument("--min-len", type=int, default=12, help="ignore shorter functions")
    s.add_argument("--limit", type=int, default=40)
    s.set_defaults(func=cmd_twins)

    s = sub.add_parser("m2c", help="first-draft decompilation with m2c")
    s.add_argument("unit")
    s.add_argument("function")
    s.add_argument("--target", default="ppc-mwcc-c++", help="ppc-mwcc-c or ppc-mwcc-c++")
    s.add_argument("--context", help="C header with types (see tools/decompctx.py)")
    s.add_argument("extra", nargs=argparse.REMAINDER, help="more m2c options after --")
    s.set_defaults(func=cmd_m2c)

    s = sub.add_parser("triage", help="classify the open functions by what differs")
    s.add_argument("--markdown", action="store_true", help="print a markdown table")
    s.set_defaults(func=cmd_triage)

    args = p.parse_args()
    os.chdir(ROOT)
    args.func(args)


if __name__ == "__main__":
    main()
