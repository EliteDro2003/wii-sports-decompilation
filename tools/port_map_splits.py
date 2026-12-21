"""Map our units onto another ref's by .text address range.

Usage: python tools/port_map_splits.py <repo root> <out csv> [ref, default kiwi515/master]
Reads our config/RSPE01_01/splits.txt and build report, and upstream's
splits.txt via `git show kiwi515/master:...`.
"""
import csv, json, re, subprocess, sys, collections

root, out = sys.argv[1], sys.argv[2]
REF = sys.argv[3] if len(sys.argv) > 3 else "kiwi515/master"


def parse(text):
    units, cur = {}, None
    for line in text.splitlines():
        if line and not line[0].isspace() and line.endswith(":") and line != "Sections:":
            cur = line[:-1]
            units[cur] = {}
        elif cur and line.strip().startswith("."):
            m = re.match(r"\s*(\S+)\s+start:(0x[0-9A-Fa-f]+)\s+end:(0x[0-9A-Fa-f]+)", line)
            if m:
                units[cur][m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16))
    return units


ours = parse(open(f"{root}/config/RSPE01_01/splits.txt", encoding="utf-8").read())
theirs = parse(subprocess.run(["git", "-C", root, "show", f"{REF}:config/RSPE01_01/splits.txt"],
                              capture_output=True, text=True, encoding="utf-8").stdout)
report = json.load(open(f"{root}/build/RSPE01_01/report.json", encoding="utf-8"))
matched = {}
for u in report["units"]:
    name = u["name"].split("/", 1)[1] if "/" in u["name"] else u["name"]
    m = u.get("measures", {})
    matched[name] = (int(m.get("matched_code", 0) or 0), int(m.get("matched_functions", 0) or 0),
                     bool(u.get("metadata", {}).get("complete")))

their_text = sorted((r[0], r[1], n) for n, s in theirs.items() for k, r in s.items() if k == ".text")
rows, kinds = [], collections.Counter()
kind_code = collections.Counter()
for n, secs in ours.items():
    if ".text" not in secs:
        continue
    a, b = secs[".text"]
    over = [(max(a, s), min(b, e), tn) for s, e, tn in their_text if s < b and e > a]
    names = [tn for _, _, tn in over]
    if len(over) == 1 and over[0][0] == a and over[0][1] == b and (a, b) == theirs[names[0]][".text"]:
        kind = "same name" if names[0] == n.replace(".cpp", ".cpp") and names[0] == n else "renamed, same range"
    elif len(over) == 1:
        kind = "inside one larger unit"
    elif len(over) > 1:
        kind = "spread over several units"
    else:
        kind = "no upstream unit"
    code, funcs, complete = matched.get(n.rsplit(".", 1)[0], (0, 0, False))
    kinds[kind] += 1
    kind_code[kind] += code
    rows.append([n, hex(a), hex(b), kind, code, funcs, complete, " ".join(names)])

with open(out, "w", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    w.writerow(["our_unit", "start", "end", "kind", "matched_bytes", "matched_functions", "linked", "upstream_units"])
    w.writerows(rows)

print(f"our units with .text: {len(rows)}, upstream units: {len(theirs)}")
for k in kinds:
    print(f"  {k:28} {kinds[k]:4} units, {kind_code[k]:8} matched bytes")
print("\nUnits with matched code whose layout differs (by area):")
area = collections.defaultdict(lambda: [0, 0])
for r in rows:
    if r[3] not in ("same name",) and r[4] > 0:
        key = "/".join(r[0].split("/")[:3]) if r[0].startswith("Pack/") else r[0].split("/")[0]
        area[key][0] += 1
        area[key][1] += r[4]
for k, (c, b) in sorted(area.items(), key=lambda x: -x[1][1]):
    print(f"  {k:45} {c:3} units {b:8} bytes")
