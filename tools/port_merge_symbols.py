#!/usr/bin/env python3
"""Merge two symbols.txt files address by address, for the upstream port.

Usage:
    python tools/port_merge_symbols.py <ours> <theirs> <theirs splits.txt> <out> [--skip-unit SUBSTR ...]

The result is <theirs> with these changes:
- Where theirs has an automatic name (fn_, lbl_, ...) and ours has a real one,
  our whole line replaces theirs.
- Symbols only ours has are added.
- Addresses inside units whose name contains a --skip-unit string keep
  theirs unchanged (use it for areas whose sources are still upstream's).
Where both sides have real names that differ, theirs wins; those are listed
on stdout so the code that uses our name can be updated.
"""
import argparse
import re

SYM = re.compile(r"^(\S+) = ([^:\s]+):(0x[0-9A-Fa-f]+);")
AUTO = ("fn_", "lbl_", "jumptable_", "gap_", "@")


def parse(path):
    lines, index = [], {}
    with open(path, encoding="utf-8") as f:
        for line in f.read().splitlines():
            m = SYM.match(line)
            key = (m.group(2), int(m.group(3), 16)) if m else None
            if key:
                index[key] = len(lines)
            lines.append([key, m.group(1) if m else None, line])
    return lines, index


def unit_ranges(splits, skip):
    ranges, cur = [], None
    with open(splits, encoding="utf-8") as f:
        for line in f:
            if line and not line[0].isspace() and line.rstrip().endswith(":"):
                cur = line.rstrip()[:-1]
            elif cur and any(s in cur for s in skip):
                m = re.match(r"\s*(\S+)\s+start:(0x[0-9A-Fa-f]+)\s+end:(0x[0-9A-Fa-f]+)", line)
                if m:
                    ranges.append((m.group(1), int(m.group(2), 16), int(m.group(3), 16)))
    return ranges


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("ours")
    ap.add_argument("theirs")
    ap.add_argument("theirs_splits")
    ap.add_argument("out")
    ap.add_argument("--skip-unit", action="append", default=[])
    args = ap.parse_args()

    ours, ours_idx = parse(args.ours)
    theirs, theirs_idx = parse(args.theirs)
    skip = unit_ranges(args.theirs_splits, args.skip_unit)

    def skipped(key):
        sec, addr = key
        return any(s == sec and a <= addr < b for s, a, b in skip)

    replaced = added = 0
    conflicts = []
    for key, i in ours_idx.items():
        _, oname, oline = ours[i]
        if skipped(key):
            continue
        j = theirs_idx.get(key)
        if j is None:
            theirs.append([key, oname, oline])
            added += 1
            continue
        tname = theirs[j][1]
        if tname == oname:
            continue
        if tname.startswith(AUTO) and not oname.startswith(AUTO):
            theirs[j][2] = oline
            theirs[j][1] = oname
            replaced += 1
        elif not tname.startswith(AUTO) and not oname.startswith(AUTO):
            conflicts.append((key, oname, tname))

    # Keep the file sorted the way dtk writes it: by section order, then address.
    order = []
    for entry in theirs:
        if entry[0] and entry[0][0] not in order:
            order.append(entry[0][0])
    body = [e for e in theirs if e[0]]
    body.sort(key=lambda e: (order.index(e[0][0]), e[0][1]))

    # Our symbols can be larger than theirs (we merged byte symbols, or sized
    # a vtable). Drop their automatic symbols that now sit inside one of ours,
    # and shrink nothing else: dtk refuses overlapping symbols.
    ours_lines = {e[2] for e in ours if e[0]}
    size_re = re.compile(r"size:(0x[0-9A-Fa-f]+)")
    dropped = 0
    kept = []
    end_by_section = {}
    owner_by_section = {}
    for e in body:
        sec, addr = e[0]
        m = size_re.search(e[2])
        size = int(m.group(1), 16) if m else 0
        prev_end = end_by_section.get(sec, 0)
        if addr < prev_end:
            prev = owner_by_section[sec]
            if e[1].startswith(AUTO) and e[2] not in ours_lines:
                dropped += 1
                continue
            if prev[1].startswith(AUTO) and prev[2] not in ours_lines:
                kept.remove(prev)
                dropped += 1
            else:
                print(f"  overlap left for review: {prev[1]} and {e[1]}")
        kept.append(e)
        if addr + size > end_by_section.get(sec, 0) or kept[-1] is e:
            end_by_section[sec] = max(addr + size, addr)
            owner_by_section[sec] = e
    body = kept
    print(f"dropped {dropped} automatic symbols covered by ours")
    with open(args.out, "w", encoding="utf-8", newline="\n") as f:
        for e in body:
            f.write(e[2] + "\n")
    print(f"replaced {replaced} automatic names with ours, added {added} symbols only we had, "
          f"{len(conflicts)} names differ on both sides (kept theirs)")
    for (sec, addr), o, t in sorted(conflicts, key=lambda c: c[0][1]):
        print(f"  {sec}:{addr:#x} ours {o} -> theirs {t}")


if __name__ == "__main__":
    main()
