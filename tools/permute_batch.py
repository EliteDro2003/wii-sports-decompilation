#!/usr/bin/env python3
"""Runs match.py permute on many functions, one after another, without anybody watching.

    python tools/permute_batch.py                    all open functions of units that are not Matching
    python tools/permute_batch.py --list FILE        lines of "unit function [permute options]"
    python tools/permute_batch.py --dry-run          only print what would run
    python tools/permute_batch.py --results          only print the results so far

Everything goes to build/permute/batch/: results.json, and for each function the best body
(.txt, for --start) and the printed result (.log). results.json is written after each function,
so the run can be stopped at any time. The next run goes on with the functions that have no
result yet. --again runs all of them once more.
"""

import argparse
import ctypes
import json
import os
import re
import shlex
import subprocess
import sys
import time
from typing import Dict, List, Tuple

import match
from permute import MIN_FREE_GB, free_memory_gb

OUT = os.path.join(match.ROOT, "build", "permute", "batch")
RESULTS = os.path.join(OUT, "results.json")
Job = Tuple[str, str, List[str]]


def open_functions(path: str) -> List[Job]:
    """Open functions of the report. Units with much code for each open function go first."""
    with open(path, encoding="utf-8") as f:
        units = json.load(f)["units"]
    found = []
    for u in units:
        name = u["name"].split("/", 1)[1]
        if u.get("metadata", {}).get("complete") or not os.path.exists(match.source_path(name)):
            continue
        # 0 percent means that the function is not written yet, so there is nothing to change.
        todo = [f["name"] for f in u.get("functions", []) if 0 < f.get("fuzzy_match_percent", 0) < 100]
        if todo:
            found.append((int(u["measures"].get("total_code", 0)) / len(todo), name, todo))
    found.sort(key=lambda x: (-x[0], x[1]))
    return [(name, f, []) for _, name, todo in found for f in todo]


def read_list(path: str) -> List[Job]:
    jobs = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            words = shlex.split(line, comments=True)
            if len(words) == 1:
                raise SystemExit(f"no function in this line: {line.strip()}")
            if words:
                jobs.append((match.resolve_unit(words[0]), words[1], words[2:]))
    return jobs


def load() -> Dict[str, dict]:
    if not os.path.exists(RESULTS):
        return {}
    with open(RESULTS, encoding="utf-8") as f:
        return json.load(f)


def store(results: Dict[str, dict]):
    with open(RESULTS + ".new", "w", encoding="utf-8", newline="\n") as f:
        json.dump(results, f, indent=1)
    os.replace(RESULTS + ".new", RESULTS)


def end_children_with_us():
    """Puts this process in a job, so Windows ends the search when the batch is stopped."""
    if sys.platform != "win32":
        return
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.CreateJobObjectW.restype = k.GetCurrentProcess.restype = ctypes.c_void_p
    k.SetInformationJobObject.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p, ctypes.c_uint32]
    k.AssignProcessToJobObject.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
    # JOBOBJECT_EXTENDED_LIMIT_INFORMATION is 144 bytes in a 64-bit process, LimitFlags is at 16.
    info = (ctypes.c_uint32 * 36)()
    info[4] = 0x2000  # JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
    job = k.CreateJobObjectW(None, None)
    if not (job and k.SetInformationJobObject(job, 9, info, ctypes.sizeof(info)) and
            k.AssignProcessToJobObject(job, k.GetCurrentProcess())):
        print("note: a search may go on for a while after the batch is stopped")


def wait_for_memory():
    """A search stops when little memory is free, so wait until there is some more than that."""
    told = False
    while free_memory_gb() < MIN_FREE_GB + 1:
        if not told:
            print(f"waiting until {MIN_FREE_GB + 1:.0f} GB of memory are free", flush=True)
            told = True
        time.sleep(20)


def done(r: dict) -> bool:
    """Whether a search ran to its end. Failed and stopped ones are tried again in the next run."""
    return "start" in r and (r["match"] or not r.get("stopped"))


def describe(r: dict) -> str:
    if "error" in r:
        return "failed: " + r["error"]
    if r["start"] == 0:
        return "matches already"
    text = "MATCH" if r["match"] else f"{r['best']} ({r['best_masked']} masked)"
    note = ", needs a declaration change" if r.get("declarations") else ""
    note += "" if done(r) else f", stopped after {r['seconds']} s because little memory was free"
    return f"{r['start']} -> {text}{note}"


def print_results(results: Dict[str, dict]):
    for r in sorted(results.values(), key=lambda r: (not r.get("match"), r.get("best", 9999))):
        print(f"{r['unit']} {r['function']}: {describe(r)}")


def run_one(job: Job, args) -> dict:
    unit, function, extra = job
    stem = os.path.join(OUT, re.sub(r"[^\w.-]", "_", os.path.basename(unit) + "." + function)[:120])
    result, body = stem + ".json", stem + ".new"
    for path in (result, body):
        if os.path.exists(path):
            os.remove(path)
    slot = os.path.abspath(args.queue)
    command = [sys.executable, slot] if os.path.exists(slot) else []
    command += [sys.executable, os.path.join(match.ROOT, "tools", "match.py"), "permute", unit, function,
                "--time", str(args.time), "-j", str(args.jobs), "--seed", str(args.seed),
                "--save", body, "--result", result, *extra]
    r = subprocess.run(command, cwd=match.ROOT, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, creationflags=match.LOW_PRIORITY)
    text = r.stdout.decode("utf-8", "replace").replace("\r", "")
    with open(stem + ".log", "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    if r.returncode or not os.path.exists(result):
        lines = [l for l in text.splitlines() if l.strip()]
        return {"unit": unit, "function": function, "error": lines[-1][:200] if lines else f"exit code {r.returncode}"}
    with open(result, encoding="utf-8") as f:
        out = {"unit": unit, "function": function, **json.load(f)}
    os.remove(result)
    if os.path.exists(body):
        os.replace(body, stem + ".txt")
        out["body"] = os.path.relpath(stem + ".txt", match.ROOT).replace("\\", "/")
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--list", metavar="FILE", help='lines of "unit function [permute options]"')
    p.add_argument("--report", default=os.path.join(match.BUILD, "report.json"), help="report with the open functions")
    p.add_argument("--time", type=float, default=300, help="seconds to search for each function")
    p.add_argument("-j", "--jobs", type=int, default=2, help="compilers to run at once")
    p.add_argument("--seed", type=int, default=1)
    p.add_argument("--limit", type=int, help="stop after this many functions")
    p.add_argument("--again", action="store_true", help="also run functions that have a result")
    p.add_argument("--dry-run", action="store_true", help="only print the functions")
    p.add_argument("--results", action="store_true", help="only print the results so far")
    p.add_argument("--queue", default=os.path.join(match.ROOT, "..", "search_slot.py"),
                   help="script that waits for a free place before it runs a command, used when it exists")
    args = p.parse_args()
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")

    results = load()
    if args.results:
        print_results(results)
        return
    jobs = read_list(args.list) if args.list else open_functions(args.report)
    if not args.again:
        jobs = [j for j in jobs if not done(results.get(f"{j[0]} {j[1]}", {}))]
    jobs = jobs[:args.limit]
    print(f"{len(jobs)} functions to do, about {len(jobs) * (args.time + 45) / 3600:.1f} hours without waiting",
          flush=True)
    if args.dry_run:
        for unit, function, extra in jobs:
            print(" ".join([unit, function, *extra]))
        return

    os.makedirs(OUT, exist_ok=True)
    end_children_with_us()
    for n, job in enumerate(jobs, 1):
        for _ in range(3):
            wait_for_memory()
            r = run_one(job, args)
            if done(r) or "error" in r:
                break
        r["time"] = time.strftime("%Y-%m-%d %H:%M")
        results = load()  # another batch may have added some
        results[f"{job[0]} {job[1]}"] = r
        store(results)
        print(f"[{n}/{len(jobs)}] {job[0]} {job[1]}: {describe(r)}", flush=True)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("stopped, the results so far are kept")
