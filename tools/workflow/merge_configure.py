"""Resolve configure.py conflicts that only differ in Matching/NonMatching flags (three-way per unit).
Run it from the root of the worktree that is merging. Other conflicts stay for a person; exit code 1."""
import re, subprocess, sys
F = "configure.py"
R = re.compile(r'Object\((\w+), "([^"]+)"')
def flags(stage):
    t = subprocess.run(["git", "show", f":{stage}:{F}"], capture_output=True, check=True).stdout.decode("utf-8")
    return {u: f for f, u in R.findall(t)}
b, o, t = flags(1), flags(2), flags(3)
raw = open(F, "rb").read().decode("utf-8"); nl = "\r\n" if "\r\n" in raw else "\n"
s = raw.replace("\r\n", "\n"); bad = []
def fix(m):
    x, y = m[1].split("\n||||||| ")[0].rstrip("\n").split("\n"), m[2].rstrip("\n").split("\n")
    norm = lambda ls: [R.sub(r'Object(?, "\2"', l) for l in ls]
    if norm(x) != norm(y):
        bad.append(m[0]); return m[0]
    out = []
    for l in x:
        k = R.search(l)
        if k:
            u = k[2]; f = t[u] if o[u] == b[u] else o[u]
            l = l.replace(f"Object({k[1]},", f"Object({f},")
        out.append(l)
    return "\n".join(out) + "\n"
s = re.sub(r"<<<<<<< [^\n]*\n(.*?)=======\n(.*?)>>>>>>> [^\n]*\n", fix, s, flags=re.S)
open(F, "w", encoding="utf-8", newline="").write(s.replace("\n", nl))
if bad: print(f"{len(bad)} conflicts need a person:\n" + "\n".join(bad)); sys.exit(1)
now = {u: f for f, u in R.findall(s)}
wrong = [u for u in now if now[u] != (t.get(u, o.get(u)) if o.get(u) == b.get(u) else o[u])]
print("configure.py resolved,", sum(f == "Matching" for f in now.values()), "Matching; wrong flags:", wrong); sys.exit(bool(wrong))
