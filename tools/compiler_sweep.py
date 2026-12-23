#!/usr/bin/env python3
"""Compile one unit with every MWCC version on disk and compare the functions.

    python tools/compiler_sweep.py <unit> [function] [--flags]

For each GameCube and Wii compiler under build/compilers it prints the lines that
differ for each open function of the unit, and how many functions that match now
would stop matching ("lost"). Names of data symbols are not compared. --flags also tries single flag changes with the
unit's own compiler. The rest of the command is the unit's own. The objects go to
build/sweep/, never over the real one. Changes nothing in configure.py.
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from typing import Dict, List, Optional, Tuple

import match

COMPILERS = "build/compilers"
FOLDERS = ("GC", "Wii")
# Each is added at the end of the command: the last setting wins.
FLAGS = ("-inline auto", "-inline deferred", "-inline noauto", "-O4,p", "-O4,s",
         "-ipa file", "-ipa off", "-fp_contract off", "-fp_contract on")

Functions = Dict[str, List[str]]


def functions_of(obj: str) -> Functions:
    """The lines of each function of an object, as match.py compares them."""
    found: Functions = {}
    for part in re.split(r"^(?=\.fn )", match.disasm(obj), flags=re.M)[1:]:
        name = re.match(r'\.fn ("[^"]*"|[^\s,]+)', part).group(1)
        # The .fn and .endfn lines hold the scope, which is not code. Names of data
        # symbols can differ in a function that matches, so they are masked.
        found[name] = [match.SYMBOL_REF.sub(r"SYM@\2", l)
                       for l in match.function_lines(part, name)[1:-1]]
    return found


def split_command(unit: str) -> Tuple[List[str], str]:
    """The unit's compile command without the compile cache, and its compiler version."""
    command = match.compile_command(unit)
    slashed = [a.replace("\\", "/") for a in command]
    compiler = next(i for i, a in enumerate(slashed) if a.endswith("mwcceppc.exe"))
    first = next((i for i, a in enumerate(slashed) if "sjiswrap" in a), compiler)
    version = "/".join(slashed[compiler].split("/")[-3:-1])
    command[compiler] = "{compiler}"
    command = command[first:]
    # Old compilers reject the names of newer warnings, and warnings do not change code.
    while "-w" in command:
        i = command.index("-w")
        del command[i:i + 2]
    if command[0] != "{compiler}":
        # Windows finds a program by relative path only with backslashes.
        command[0] = os.path.normpath(os.path.join(match.ROOT, command[0]))
    return command, version


def compile_with(unit: str, command: List[str], version: str, flag: str) -> Tuple[Optional[Functions], str]:
    """The functions of the unit built this way, or None and the compiler's message.

    Options that an old compiler does not know are left out, and named in the message."""
    label = re.sub(r"[^\w.]+", "_", f"{version} {flag}".strip())
    folder = os.path.join("build", "sweep", *unit.split("/"), label)
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    compiler = os.path.join(match.ROOT, COMPILERS, *version.split("/"), "mwcceppc.exe")
    source = os.path.relpath(match.source_path(unit), match.ROOT).replace("\\", "/")
    args = [compiler if a == "{compiler}" else a for a in command] + flag.split()
    dropped: List[str] = []
    while True:
        try:
            r = subprocess.run([*args, "-c", source, "-o", folder], capture_output=True, text=True,
                               errors="replace", timeout=120, creationflags=match.LOW_PRIORITY)
        except subprocess.TimeoutExpired:
            return None, "timeout"
        unknown = re.search(r"Unknown option '([^']+)'", r.stdout + r.stderr)
        if not unknown or "-" + unknown.group(1) not in args:
            break
        i = args.index("-" + unknown.group(1))
        end = i + 1 if args[i + 1:i + 2] and args[i + 1].startswith("-") else i + 2
        dropped.append(" ".join(args[i:end]))
        del args[i:end]
    obj = os.path.join(folder, os.path.basename(unit) + ".o")
    if r.returncode != 0 or not os.path.exists(obj):
        lines = [l.strip("# \t") for l in (r.stdout + r.stderr).splitlines()]
        # The text of an error is on the line below its "Error: ^^^" marker.
        errors = [b for a, b in zip(lines, lines[1:]) if a.startswith("Error:")]
        errors += [l for l in lines if "nknown" in l]
        message = " ".join((errors or [f"exit code {r.returncode}"])[0].split())
        return None, "does not compile: " + message[:90]
    try:
        return functions_of(obj), "without " + ", ".join(dropped) if dropped else ""
    except subprocess.CalledProcessError:
        return None, "dtk cannot read the object"


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("unit")
    p.add_argument("function", nargs="?", help="show only this open function")
    p.add_argument("--flags", action="store_true", help="also try single flag changes")
    p.add_argument("-j", type=int, default=3, help="compiles at the same time (default 3)")
    args = p.parse_args()
    os.chdir(match.ROOT)

    unit = match.resolve_unit(args.unit)
    command, own = split_command(unit)
    versions = [f"{folder}/{name}" for folder in FOLDERS
                for name in sorted(os.listdir(os.path.join(COMPILERS, folder)))
                if os.path.exists(os.path.join(COMPILERS, folder, name, "mwcceppc.exe"))]
    jobs = [(own, "")] + [(v, "") for v in versions if v != own]
    if args.flags:
        jobs += [(own, flag) for flag in FLAGS]
    with ThreadPoolExecutor(args.j) as pool:
        results = list(pool.map(lambda job: compile_with(unit, command, *job), jobs))

    ours, message = results[0]
    if ours is None:
        sys.exit(f"{unit} does not compile with its own compiler {own}: {message}")
    orig = functions_of(f"build/{match.VERSION}/obj/{unit}.o")
    matched = [f for f in orig if ours.get(f) == orig[f]]
    opened = [f for f in orig if f not in matched]
    if args.function:
        opened = [f for f in opened if f == args.function or f.startswith(args.function + "__")]
        if not opened:
            sys.exit(f"{args.function} is not an open function of {unit}")

    print(f"{unit}: {len(matched)} of {len(orig)} functions match with {own}")
    for i, name in enumerate(opened, 1):
        print(f"  F{i} = {name}")
    head = ["compiler", *(f"F{i}" for i in range(1, len(opened) + 1)), "lost", ""]
    table = [head]
    for i, ((version, flag), (found, message)) in enumerate(zip(jobs, results)):
        label = flag or version + (" (now)" if i == 0 else "")
        if found is None:
            table.append([label, *("-" for _ in opened), "-", message])
            continue
        cells = [str(match.count_diff(orig[f], found[f])) if f in found else "missing" for f in opened]
        lost = [f for f in matched if found.get(f) != orig[f]]
        note = ""
        if "0" in cells:
            note = "LEAD: nothing lost" if not lost else "match, but lost: " + ", ".join(lost[:4])
            note += ", ..." if len(lost) > 4 else ""
        note = "; ".join(x for x in (note, message) if x)
        table.append([label, *cells, str(len(lost)), note])
    # Compilers in a row with the same result share a line.
    rows = [head]
    for row in table[1:]:
        if len(rows) > 2 and row[1:] == rows[-1][1:] and "/" in row[0] and "/" in rows[-1][0]:
            rows[-1] = [rows[-1][0].split(" to ")[0] + " to " + row[0], *row[1:]]
        else:
            rows.append(row)
    table = rows
    width = [max(len(row[i]) for row in table) for i in range(len(head))]
    for row in table:
        print("  ".join(c.ljust(w) for c, w in zip(row, width)).rstrip())


if __name__ == "__main__":
    main()
