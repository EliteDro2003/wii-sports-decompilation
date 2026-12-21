"""Compare our symbols.txt with another ref's, address by address.

Usage: python tools/port_map_symbols.py <repo root> [ref, default kiwi515/master]
"""
import collections, re, subprocess, sys

root = sys.argv[1]
REF = sys.argv[2] if len(sys.argv) > 2 else "kiwi515/master"
SYM = re.compile(r"^(\S+) = (\.\S+):(0x[0-9A-Fa-f]+);")
AUTO = re.compile(r"^(fn|lbl|jumptable|gap|@\d+|\.\.)_?[0-9A-Fa-f]*")


def parse(text):
    out = {}
    for line in text.splitlines():
        m = SYM.match(line)
        if m:
            out[(m.group(2), int(m.group(3), 16))] = m.group(1)
    return out


def auto(n):
    return n.startswith(("fn_", "lbl_", "jumptable_", "gap_", "@"))


ours = parse(open(f"{root}/config/RSPE01_01/symbols.txt", encoding="utf-8").read())
theirs = parse(subprocess.run(["git", "-C", root, "show", f"{REF}:config/RSPE01_01/symbols.txt"],
                              capture_output=True, text=True, encoding="utf-8").stdout)
c = collections.Counter()
both_named = []
for k in set(ours) | set(theirs):
    a, b = ours.get(k), theirs.get(k)
    if a is None or b is None:
        c["only one side has a symbol here"] += 1
    elif a == b:
        c["same"] += 1
    elif auto(a) and not auto(b):
        c["upstream named, ours auto"] += 1
    elif auto(b) and not auto(a):
        c["we named, upstream auto"] += 1
    elif auto(a) and auto(b):
        c["both auto, differ"] += 1
    else:
        c["both named, differ"] += 1
        both_named.append((k, a, b))
for k, v in c.most_common():
    print(f"{k:34} {v}")
print("\nSample of 'both named, differ' (ours -> upstream), code only:")
for (sec, addr), a, b in sorted(x for x in both_named if x[0][0] == ".text")[:25]:
    print(f"  {addr:#x} {a} -> {b}")
