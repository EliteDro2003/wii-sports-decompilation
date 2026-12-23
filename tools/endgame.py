#!/usr/bin/env python3
"""Write the section "Endgame: what is left" of ROADMAP.md.

It lists the units that do not link yet, with their open functions and what
differs in each (see "match.py triage"). Run it again after a merge: it replaces
the section. Refresh the report and the objects first.

    python tools/endgame.py
"""

import datetime
import json
import os
import re

import match

ROADMAP = os.path.join(match.ROOT, "ROADMAP.md")
START = "<!-- endgame:start (written by tools/endgame.py) -->"
END = "<!-- endgame:end -->"
NEXT_HEADING = "## Risks to watch"


def unlinked_units():
    """The units that are not complete, as (name, code bytes)."""
    with open(os.path.join(match.BUILD, "report.json"), encoding="utf-8") as f:
        report = json.load(f)
    return [(u["name"].split("/", 1)[-1], int(u["measures"].get("total_code", 0)))
            for u in report["units"] if not u.get("metadata", {}).get("complete")]


def section(rows, units):
    today = datetime.date.today()
    counts = []
    for kind in match.TRIAGE_CLASSES:
        n = sum(r["class"] == kind for r in rows)
        if n:
            counts.append(f"{kind} {n}")
    lines = [
        START,
        "## Endgame: what is left",
        "",
        f"{len(units)} units do not link yet, and {len(rows)} of their functions do not match "
        f"({today:%Y-%m-%d}). What differs in them: {', '.join(counts)}. The units where one match "
        "links the most code come first. For the number of lines that differ in each function, run "
        "`python tools/match.py triage`.",
        "",
        "| Unit | Code | Open functions |",
        "| --- | ---: | --- |",
    ]
    by_unit = {}
    for r in rows:
        by_unit.setdefault(r["unit"], []).append(r)
    for unit, fns in by_unit.items():
        cells = "<br>".join(f"`{r['function']}` ({r['class']})" for r in fns)
        lines.append(f"| `{unit}` | {fns[0]['code']:,} | {cells} |")
    for unit, code in sorted(units, key=lambda u: -u[1]):
        if unit not in by_unit:
            lines.append(f"| `{unit}` | {code:,} | none: its data or the order of its functions differs |")
    lines.append(END)
    return "\n".join(lines)


def main():
    os.chdir(match.ROOT)
    rows = match.triage_rows()
    text = section(rows, unlinked_units())
    with open(ROADMAP, encoding="utf-8") as f:
        roadmap = f.read()
    if START in roadmap:
        pattern = re.escape(START) + ".*?" + re.escape(END)
        roadmap = re.sub(pattern, lambda _: text, roadmap, count=1, flags=re.S)
    else:
        roadmap = roadmap.replace(NEXT_HEADING, text + "\n\n" + NEXT_HEADING, 1)
    with open(ROADMAP, "w", encoding="utf-8", newline="\n") as f:
        f.write(roadmap)
    print(f"ROADMAP.md: {len(rows)} open functions, "
          f"{len({r['unit'] for r in rows})} units")


if __name__ == "__main__":
    main()
