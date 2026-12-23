"""Resolve a conflicted symbols.txt during a merge, address by address (three-way).
Run it from the root of the worktree that is merging. WF_VERSION picks the game version.
Prints addresses that both sides changed differently; those keep OURS and exit code is 1."""
import os, re, subprocess, sys
from collections import OrderedDict
F = f"config/{os.environ.get('WF_VERSION', 'RSPE01_01')}/symbols.txt"
def load(stage):
    t = subprocess.run(["git", "show", f":{stage}:{F}"], capture_output=True, check=True).stdout.decode("utf-8")
    d = OrderedDict()
    for l in t.splitlines():
        if not l.strip(): continue
        m = re.search(r" = ([^:;]+):0x([0-9A-Fa-f]+);", l)
        d.setdefault((m[1], int(m[2], 16)) if m else ("?", l), []).append(l)
    return d
base, ours, theirs = load(1), load(2), load(3)
order, prev = list(ours), None
have, pos = set(ours), {}
out, bad = dict(ours), []
ins = {}
for k in theirs:
    if k not in have: ins.setdefault(prev, []).append(k)
    else: prev = k
for k in set(base) | set(ours) | set(theirs):
    b, o, t = base.get(k), ours.get(k), theirs.get(k)
    if o != t and o != b and t != b: bad.append((k, b, o, t))
    out[k] = t if o == b else o
res = []
def put(k):
    if out.get(k): res.extend(out[k])
    for n in ins.get(k, []):
        if out.get(n): res.extend(out[n])
put(None)
for k in order: put(k)
raw = open(F, "rb").read(); nl = "\r\n" if b"\r\n" in raw else "\n"
open(F, "w", encoding="utf-8", newline="").write(nl.join(res) + nl)
for k, b, o, t in sorted(bad, key=str):
    print(k[0], hex(k[1]) if isinstance(k[1], int) else k[1]); [print("   ", n, x) for n, x in (("base", b), ("ours", o), ("theirs", t))]
print(f"{len(res)} lines, {len(bad)} real conflicts"); sys.exit(bool(bad))
