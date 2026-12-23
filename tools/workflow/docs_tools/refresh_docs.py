"""refresh_docs.py <report.json> [--date YYYY-MM-DD] [--print]: refresh the numbers in HANDOFF.md and ROADMAP.md.

Run it from the root of the worktree where the docs are edited, with the report of a landed build
(.sync/baseline.json). It changes only numbers and lists, never the prose around them:
- HANDOFF.md: "Last updated", the start of the "Local build on" line, the table per area, "What is left".
- ROADMAP.md: "Last updated" and the lines that hold a progress figure.
Each place is found by its text. A place that is gone is reported and skipped.
--print shows the table and the list and writes nothing.
"""
import argparse
import collections
import datetime
import json
import re

# Rows of the table in HANDOFF.md: title, category in the report.
AREAS = [
    ("NW4R", "nw4r"), ("EGG", "egg"), ("RVL SDK", "sdk"), ("RVLFaceLib", "rfl"), ("Home Menu lib", "hbm"),
    ("RP Kernel", "kernel"), ("RP System", "system"), ("RP Graphics", "graphics"), ("RP Audio", "audio"),
    ("RP Utility", "utility"), ("RP Sports Common", "sports"), ("Tennis", "tennis"), ("Baseball", "baseball"),
    ("Golf", "golf"), ("Boxing", "boxing"), ("Bowling", "bowling"),
]
# "What is left": title and the part of the unit name that puts a unit there, first hit wins.
LEFT = [
    ("Tennis", "RPTnsScene"), ("Baseball", "RPBsbScene"), ("Golf", "RPGolScene"), ("Boxing", "RPBoxScene"),
    ("Bowling", "RPBowScene"), ("Sports Common", "RPSportsCommon"), ("RP Utility", "Pack/RPUtility"),
    ("RP Graphics", "Pack/RPGraphics"), ("EGG", "egg/"), ("NW4R", "nw4r/"), ("RVL SDK and C library", ""),
]

ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
ap.add_argument("report")
ap.add_argument("--date", default=datetime.date.today().isoformat())
ap.add_argument("--print", action="store_true", dest="show")
args = ap.parse_args()
with open(args.report, encoding="utf-8") as f:
    report = json.load(f)
cats = {c["id"]: c["measures"] for c in report["categories"]}


def num(m, key):
    return int(m.get(key, 0))


def percent(m, key):
    return f"{float(m.get(key, 0)):.2f}%"


def state(cat):
    m = cats[cat]
    return (f"{percent(m, 'matched_code_percent')} matched, {percent(m, 'complete_code_percent')} linked "
            f"({num(m, 'matched_functions'):,}/{num(m, 'total_functions'):,} functions, "
            f"{num(m, 'complete_units')}/{num(m, 'total_units')} units)")


def size(cat):
    return f"{num(cats[cat], 'total_code') // 1024} KB"


def what_is_left():
    left, total = collections.defaultdict(list), 0
    for u in report["units"]:
        funcs = u.get("functions", [])
        if u.get("metadata", {}).get("complete") or not (funcs or u.get("measures", {}).get("total_data")):
            continue
        ok = sum(float(f.get("fuzzy_match_percent", 0)) >= 100 for f in funcs)
        total += len(funcs) - ok
        area = next(title for title, part in LEFT if part in u["name"])
        left[area].append((len(funcs) - ok, u["name"].split("/")[-1], ok, len(funcs)))
    lines = []
    for title, _ in LEFT:
        units, extra = sorted(left[title]), ""
        if not units:
            continue
        empty = [u for u in units if u[2] == 0]
        if len(empty) > 8:
            units = [u for u in units if u[2]]
            extra = f"; and {len(empty)} small units or data blocks with nothing matched yet"
        lines.append(f"- **{title}:** " + ", ".join(f"`{n}` {a}/{b}" for _, n, a, b in units) + extra)
    return total, "\n".join(lines)


table = "| Area | Progress | Size |\n| --- | --- | --- |\n" + "\n".join(
    f"| {title} | {state(c)} | {size(c)} |" for title, c in AREAS if c in cats)
total, left_list = what_is_left()
if args.show:
    print(f"{table}\n\n{total} functions left\n\n{left_list}")
    raise SystemExit


def edit(path, rules):
    raw = open(path, "rb").read()
    text = raw.replace(b"\r\n", b"\n").decode("utf-8")
    for pattern, new in rules:
        text, n = re.subn(pattern, lambda m: m.expand(r"\g<1>") + new if m.re.groups else new, text,
                          count=1, flags=re.M | re.S)
        if not n:
            print(f"{path}: not found, skipped: {pattern}")
    with open(path, "wb") as f:
        f.write((text.replace("\n", "\r\n") if b"\r\n" in raw else text).encode("utf-8"))


m, day = report["measures"], args.date
updated = (r"^_Last updated: [^\n]*?_$", f"_Last updated: {day}_")
edit("HANDOFF.md", [
    updated,
    (r"^Local build on [^\n]*? functions\)\.",
     f"Local build on {day}: {percent(m, 'matched_code_percent')} matched overall, "
     f"{percent(m, 'complete_code_percent')} fully linked ({num(m, 'complete_units'):,} of {num(m, 'total_units'):,} units, "
     f"{num(m, 'matched_functions'):,} of {num(m, 'total_functions'):,} functions)."),
    (r"^\| Area \| Progress \| Size \|\n(?:\|[^\n]*\n)+", table + "\n"),
    (r"^(### What is left\n.*?)\d+ functions are unmatched", f"{total} functions are unmatched"),
    (r"^(### What is left\n.*?\n\n)(?:- \*\*[^\n]*\n)+", left_list + "\n"),
])
FIGURE = r"[\d.]+% matched, [\d.]+% linked \([^)]*\)(?:, \d+ KB)? \([\d-]+\)"
edit("ROADMAP.md", [updated] + [
    (rf"^({start}){FIGURE}", f"{state(c)}{', ' + size(c) if kb else ''} ({day})") for start, c, kb in [
        (r"- \[.\] \*\*RP Utility\*\*: ", "utility", True), (r"- \[.\] \*\*RP Sports Common\*\*: ", "sports", True),
        (r"- \[.\] Baseball: ", "baseball", False), (r"- \[.\] Golf: ", "golf", False),
        (r"- \[.\] Boxing: ", "boxing", False), (r"- \[.\] NW4R: ", "nw4r", False),
        (r"- \[.\] EGG: ", "egg", False), (r"- \[.\] RVL SDK: ", "sdk", False)]
] + [
    (r"^(- \[.\] Sports Common \(shared by every sport\): )[^\n]*",
     f"{num(cats['sports'], 'complete_units')} of {num(cats['sports'], 'total_units')} units linked ({day})"),
    (rf"^(- \[.\] Tennis.*?\n  - Now: ){FIGURE}", f"{state('tennis')} ({day})"),
    (rf"^(## Phase 3.*?\n  - Now: ){FIGURE}", f"{state('bowling')} ({day})"),
])
print(f"{percent(m, 'matched_code_percent')} matched, {percent(m, 'complete_code_percent')} linked, {total} functions left in open units")
