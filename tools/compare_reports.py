#!/usr/bin/env python3
"""Compare two objdiff reports function by function, by address.

Usage:
    python tools/compare_reports.py <old report.json> <new report.json> [--area PREFIX] [--all]

Functions are matched by their address (metadata.virtual_address), so unit
and symbol renames between the two builds don't matter. It prints:

- LOST:   100% in the old report, below 100% (or missing) in the new one
- WORSE:  lower score in the new report
- GAINED: below 100% before, 100% now (only with --all)
- units that were linked (complete) in the old report and are not in the new
  one, by the addresses they cover
- overall matched and linked code percentages for both

Exit status is 1 if any function was lost or got worse, so it can gate a step.
--area limits the function checks to units whose name contains PREFIX.
--range START-END (hex addresses) limits them to functions in that range.
"""

import argparse
import json
import sys


def load(path, area=None, lo=0, hi=1 << 32):
    with open(path, encoding="utf-8") as f:
        report = json.load(f)
    funcs = {}
    linked_ranges = []
    for u in report["units"]:
        if area and area not in u["name"]:
            continue
        addrs = []
        for fn in u.get("functions", []):
            va = fn.get("metadata", {}).get("virtual_address")
            if va is None:
                continue
            addr = int(va)
            if not lo <= addr < hi:
                continue
            addrs.append(addr)
            funcs[addr] = (fn.get("fuzzy_match_percent", 0.0), fn["name"], u["name"])
        if u.get("metadata", {}).get("complete") and addrs:
            linked_ranges.append((u["name"], set(addrs)))
    return report["measures"], funcs, linked_ranges


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("old")
    ap.add_argument("new")
    ap.add_argument("--area", help="only units whose name contains this")
    ap.add_argument("--range", help="only functions in START-END, hex")
    ap.add_argument("--all", action="store_true", help="also list gained functions")
    args = ap.parse_args()

    lo, hi = 0, 1 << 32
    if args.range:
        a, b = args.range.split("-")
        lo, hi = int(a, 16), int(b, 16)
    old_m, old_f, old_linked = load(args.old, args.area, lo, hi)
    new_m, new_f, new_linked = load(args.new, args.area, lo, hi)

    lost, worse, gained = [], [], []
    for addr, (pct, name, unit) in old_f.items():
        new = new_f.get(addr)
        npct = new[0] if new else 0.0
        if pct >= 100 and npct < 100:
            lost.append((addr, name, unit, npct, new))
        elif npct + 0.05 < pct:
            worse.append((addr, name, unit, pct, npct))
    for addr, (npct, name, unit) in new_f.items():
        if npct >= 100 and old_f.get(addr, (0,))[0] < 100:
            gained.append((addr, name, unit))

    # A linked unit counts as kept if all its functions sit in linked units now.
    new_linked_addrs = set().union(*(a for _, a in new_linked)) if new_linked else set()
    unlinked = [n for n, a in old_linked if not a <= new_linked_addrs]

    for addr, name, unit, npct, new in sorted(lost):
        where = f"{new[2]} {new[1]}" if new else "missing"
        print(f"LOST   {addr:#010x} {name} ({unit}) -> {npct:.1f}% in {where}")
    for addr, name, unit, pct, npct in sorted(worse):
        print(f"WORSE  {addr:#010x} {name} ({unit}) {pct:.1f}% -> {npct:.1f}%")
    if args.all:
        for addr, name, unit in sorted(gained):
            print(f"GAINED {addr:#010x} {name} ({unit})")
    for n in unlinked:
        print(f"UNLINKED {n}")

    def pct(m, k):
        return f"{float(m.get(k, 0)):.2f}%"
    print(f"\nfunctions: {len(lost)} lost, {len(worse)} worse, {len(gained)} gained; "
          f"{len(unlinked)} linked units no longer fully linked")
    print(f"matched code: {pct(old_m, 'matched_code_percent')} -> {pct(new_m, 'matched_code_percent')}; "
          f"linked code: {pct(old_m, 'complete_code_percent')} -> {pct(new_m, 'complete_code_percent')}")
    sys.exit(1 if lost or worse else 0)


if __name__ == "__main__":
    main()
