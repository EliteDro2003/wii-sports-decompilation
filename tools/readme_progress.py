#!/usr/bin/env python3
"""Update the progress tracker near the top of README.md from a build report.

Run it after a full build:

    python tools/readme_progress.py [path/to/report.json]
"""

import datetime
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
README = os.path.join(ROOT, "README.md")
REPORT = os.path.join(ROOT, "build", "RSPE01_01", "report.json")

START = "<!-- progress:start (written by tools/readme_progress.py) -->"
END = "<!-- progress:end -->"
SPORTS = ["bowling", "tennis", "baseball", "golf", "boxing"]
BAR_WIDTH = 25


def percent(measures, key):
    # The report leaves out values that are zero
    return float(measures.get(key, 0))


def bar(value):
    filled = int(value / 100 * BAR_WIDTH)
    return "`" + "█" * filled + "░" * (BAR_WIDTH - filled) + "`"


def tracker(report):
    m = report["measures"]
    matched = percent(m, "matched_code_percent")
    linked = percent(m, "complete_code_percent")
    today = datetime.date.today()

    lines = [
        START,
        "## Progress",
        "",
        f"### {matched:.2f}% matched, {linked:.2f}% linked",
        "",
        "| Whole game | | Code | Count |",
        "| --- | --- | ---: | ---: |",
        f"| **Matched** | {bar(matched)} | **{matched:.2f}%** "
        f"| {int(m['matched_functions']):,} of {int(m['total_functions']):,} functions |",
        f"| **Linked** | {bar(linked)} | **{linked:.2f}%** "
        f"| {int(m['complete_units']):,} of {int(m['total_units']):,} units |",
        "",
        "- **Matched**: our C++ compiles to exactly the same machine code as the original.",
        "- **Linked**: the whole source file matches, so the built game uses our version of it.",
        "",
        "| Sport | | Matched | Linked |",
        "| --- | --- | ---: | ---: |",
    ]
    categories = {c["id"]: c for c in report["categories"]}
    for sport in SPORTS:
        c = categories[sport]["measures"]
        value = percent(c, "matched_code_percent")
        lines.append(
            f"| {sport.capitalize()} | {bar(value)} | {value:.2f}% "
            f"| {percent(c, 'complete_code_percent'):.2f}% |"
        )
    lines += [
        "",
        f"US Revision 1, share of code size, from a local build on {today.day} {today:%B %Y}.",
        END,
    ]
    return "\n".join(lines)


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else REPORT
    with open(path, encoding="utf-8") as f:
        block = tracker(json.load(f))
    with open(README, encoding="utf-8") as f:
        text = f.read()
    pattern = re.escape(START) + ".*?" + re.escape(END)
    text, count = re.subn(pattern, lambda _: block, text, flags=re.S)
    if count != 1:
        sys.exit(f"README.md must have one progress block, found {count}")
    with open(README, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    print(block.split("\n")[3].removeprefix("### "))


if __name__ == "__main__":
    main()
