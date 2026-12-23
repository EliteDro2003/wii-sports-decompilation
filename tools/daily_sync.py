#!/usr/bin/env python3
"""Daily sync: adopt upstream and fork progress, and report progress for each.

Usage (from the main checkout):
    python tools/daily_sync.py            # merge and report
    python tools/daily_sync.py --report   # report only, merge nothing

What it does:
1. Reads tools/sync_sources.txt and fetches every source.
2. Merge step: resets branch sync/daily to master in the worktree .sync/merge,
   then merges each "merge" source in file order. After each merge it builds and
   checks the SHA-1. A merge that conflicts is aborted; a merge that builds badly
   or fails the hash is undone. master itself is never touched here.
3. Report step: builds master, sync/daily and every source in its own worktree
   under .sync/, reads build/RSPE01_01/report.json, and writes
   progress/latest.md plus a line per source in progress/history.csv.

Worktrees are kept between runs so builds stay incremental. Each one gets the
disc through a junction (sys) and a hard link (ISO), like setup_worktree.ps1.
"""

import argparse
import csv
import datetime
import json
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SYNC = os.path.join(ROOT, ".sync")
VERSION = "RSPE01_01"
SYNC_BRANCH = "sync/daily"
PROGRESS = os.path.join(ROOT, "progress")

NINJA_CANDIDATES = [
    r"C:\Tools\ninja.exe",
    r"C:\Users\<user>\AppData\Local\Microsoft\WinGet\Packages"
    r"\Ninja-build.Ninja_Microsoft.Winget.Source_8wekyb3d8bbwe\ninja.exe",
]


def find_ninja():
    found = shutil.which("ninja")
    if found:
        return found
    for path in NINJA_CANDIDATES:
        if os.path.exists(path):
            return path
    sys.exit("ninja not found")


NINJA = find_ninja()
NINJA_ARGS = []


def run(cmd, cwd=ROOT, check=True, quiet=True):
    res = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True,
                         encoding="utf-8", errors="replace")
    if check and res.returncode != 0:
        raise RuntimeError(f"{' '.join(cmd)} failed in {cwd}:\n{res.stdout[-2000:]}{res.stderr[-2000:]}")
    if not quiet:
        print(res.stdout, end="")
    return res


def git(*args, cwd=ROOT, check=True):
    return run(["git", *args], cwd=cwd, check=check).stdout.strip()


def read_sources():
    sources = []
    with open(os.path.join(ROOT, "tools", "sync_sources.txt"), encoding="utf-8") as f:
        for line in f:
            line = line.split("#", 1)[0].strip()
            if not line:
                continue
            name, url, branch, mode = line.split()
            sources.append({"name": name, "url": url, "branch": branch, "mode": mode,
                             "ref": f"{name}/{branch}"})
    return sources


def fetch(sources):
    remotes = git("remote").split()
    for s in sources:
        if s["name"] not in remotes:
            git("remote", "add", s["name"], s["url"])
        git("fetch", "--quiet", s["name"], s["branch"])


def link_disc(wt):
    src = os.path.join(ROOT, "orig", VERSION)
    dst = os.path.join(wt, "orig", VERSION)
    os.makedirs(dst, exist_ok=True)
    if os.path.isdir(os.path.join(src, "sys")) and not os.path.exists(os.path.join(dst, "sys")):
        run(["cmd", "/c", "mklink", "/J", os.path.join(dst, "sys"), os.path.join(src, "sys")])
    for name in os.listdir(src):
        if name.lower().endswith(".iso") and not os.path.exists(os.path.join(dst, name)):
            os.link(os.path.join(src, name), os.path.join(dst, name))


def prepare_worktree(name, ref, branch=None):
    """Check out ref in .sync/<name>. With branch, reset that branch to ref."""
    wt = os.path.join(SYNC, name)
    if not os.path.isdir(wt):
        os.makedirs(SYNC, exist_ok=True)
        if branch:
            git("worktree", "add", "-f", "-B", branch, wt, ref)
        else:
            git("worktree", "add", "-f", "--detach", wt, ref)
    else:
        git("merge", "--abort", cwd=wt, check=False)
        if branch:
            git("checkout", "-f", "-B", branch, ref, cwd=wt)
        else:
            git("checkout", "-f", "--detach", ref, cwd=wt)
    link_disc(wt)
    # Copy tools and compilers once, so nothing is downloaded (the ISP filter
    # blocks files.decomp.dev). Later builds stay incremental.
    if not os.path.isdir(os.path.join(wt, "build")):
        shutil.copytree(os.path.join(ROOT, "build"), os.path.join(wt, "build"),
                        ignore=shutil.ignore_patterns("report.json"))
    return wt


def build(wt):
    """Configure, build and check the hash. Returns (status, measures)."""
    # Use the compilers of the main checkout. In a new worktree ninja would
    # download them again, and the ISP filter blocks files.decomp.dev.
    compilers = os.path.join(ROOT, "build", "compilers")
    res = run([sys.executable, "configure.py", "--compilers", compilers], cwd=wt, check=False)
    if res.returncode != 0:
        return "configure failed", None
    res = run([NINJA, *NINJA_ARGS], cwd=wt, check=False)
    ok = res.returncode == 0
    dtk = os.path.join(wt, "build", "tools", "dtk.exe")
    sha = os.path.join("config", VERSION, "build.sha1")
    hash_ok = ok and run([dtk, "shasum", "-c", sha], cwd=wt, check=False).returncode == 0
    if not ok:
        print(f"{wt}: build failed\n{res.stdout[-1500:]}")
        # A failed build leaves an old report.json behind; don't trust it.
        return "build failed", None
    with open(os.path.join(wt, "build", VERSION, "report.json"), encoding="utf-8") as f:
        measures = json.load(f)["measures"]
    return ("ok" if hash_ok else "hash mismatch"), measures


def merge_step(sources):
    results = []
    wt = prepare_worktree("merge", "master", branch=SYNC_BRANCH)
    status, _ = build(wt)
    if status != "ok":
        return [{"source": "master", "result": f"master itself: {status}; merged nothing"}], wt
    for s in sources:
        if s["mode"] != "merge":
            continue
        before = git("rev-parse", "HEAD", cwd=wt)
        if run(["git", "merge-base", "--is-ancestor", s["ref"], "HEAD"], cwd=wt, check=False).returncode == 0:
            results.append({"source": s["ref"], "result": "already merged"})
            continue
        res = run(["git", "merge", "--no-edit", "--no-ff", s["ref"]], cwd=wt, check=False)
        if res.returncode != 0:
            conflicts = git("diff", "--name-only", "--diff-filter=U", cwd=wt, check=False).split()
            git("merge", "--abort", cwd=wt, check=False)
            results.append({"source": s["ref"], "result": "conflict", "files": conflicts})
            continue
        status, _ = build(wt)
        if status != "ok":
            git("reset", "--hard", before, cwd=wt)
            results.append({"source": s["ref"], "result": f"undone: {status}"})
        else:
            new = int(git("rev-list", "--count", f"{before}..{s['ref']}", cwd=wt))
            results.append({"source": s["ref"], "result": f"merged ({new} new commits), hash OK"})
    return results, wt


def pct(m, key):
    return f"{m[key]:.2f}" if m else ""


def report_step(sources, merge_wt):
    today = datetime.date.today().isoformat()
    rows = []
    targets = [("master", "master", None)]
    if merge_wt:
        targets.append(("sync/daily", SYNC_BRANCH, merge_wt))
    for s in sources:
        targets.append((s["ref"], s["ref"], None))
    for label, ref, wt in targets:
        if wt is None:
            wt = prepare_worktree("r-" + label.replace("/", "-"), ref)
        status, m = build(wt)
        rows.append({"date": today, "source": label, "commit": git("rev-parse", "--short=8", "HEAD", cwd=wt),
                     "matched": pct(m, "matched_code_percent"), "linked": pct(m, "complete_code_percent"),
                     "functions": f"{m['matched_functions']}/{m['total_functions']}" if m else "",
                     "status": status})
    os.makedirs(PROGRESS, exist_ok=True)
    hist = os.path.join(PROGRESS, "history.csv")
    previous = {}
    if os.path.exists(hist):
        with open(hist, encoding="utf-8", newline="") as f:
            for r in csv.DictReader(f):
                if r["date"] != today and r["matched"]:
                    previous[r["source"]] = r
    new_file = not os.path.exists(hist)
    with open(hist, "a", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
        if new_file:
            w.writeheader()
        w.writerows(rows)
    return rows, previous


def delta(row, previous, key):
    p = previous.get(row["source"])
    if not p or not row[key] or not p[key]:
        return ""
    d = float(row[key]) - float(p[key])
    return f" ({d:+.2f})" if abs(d) >= 0.005 else ""


def write_latest(rows, previous, merges):
    today = datetime.date.today().isoformat()
    lines = [f"# Progress, {today}", "",
             "Code matched and linked, % of the US Rev 1 DOL, built locally. "
             "Change since the previous run in brackets.", "",
             "| Source | Commit | Matched | Linked | Functions | Build |",
             "| --- | --- | --- | --- | --- | --- |"]
    for r in rows:
        lines.append(f"| {r['source']} | `{r['commit']}` | {r['matched'] or '-'}%{delta(r, previous, 'matched')} "
                     f"| {r['linked'] or '-'}%{delta(r, previous, 'linked')} | {r['functions'] or '-'} | {r['status']} |")
    if merges is not None:
        lines += ["", "## Merges into sync/daily", ""]
        for m in merges:
            extra = f": {', '.join(m['files'][:15])}" if m.get("files") else ""
            lines.append(f"- {m['source']}: {m['result']}{extra}")
    text = "\n".join(lines) + "\n"
    with open(os.path.join(PROGRESS, "latest.md"), "w", encoding="utf-8") as f:
        f.write(text)
    return text


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--report", action="store_true", help="report only, merge nothing")
    ap.add_argument("-j", "--jobs", type=int, help="limit the parallel build jobs (default: ninja decides)")
    args = ap.parse_args()
    if args.jobs:
        NINJA_ARGS[:] = ["-j", str(args.jobs)]
    sources = read_sources()
    fetch(sources)
    merges, merge_wt = (None, None) if args.report else merge_step(sources)
    rows, previous = report_step(sources, merge_wt)
    print(write_latest(rows, previous, merges))


if __name__ == "__main__":
    main()
