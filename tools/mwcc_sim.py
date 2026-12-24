#!/usr/bin/env python3
"""Replays the register colouring of CodeWarrior GC/3.0a5.2 from a trace.

Usage:
  python tools/mwcc_sim.py <trace.json> [--class gpr|fpr] [--pass N] [VREG=KEY ...]
  python tools/mwcc_sim.py --check <unit>

The trace is the --json file of tools/mwcc_trace.py. Without VREG=KEY the
replay only says whether the model gives the traced order and registers. With
them it answers "what if this value had another number": each VREG=KEY moves
one virtual register to another place in the numbering (33=40.5 puts r33
between r40 and r41) and the changed registers are printed. The interference
graph stays as traced, so this is right only for a source change that moves
the number and nothing else.

--check traces every function of a unit and counts the passes the model
reproduces. Use it to see how far the model can be trusted.

The model (the rules are the ones the Wii Play decompilation measured,
github.com/Nikman800/wiiplay tools/mwcc_trace/sim.py, CC0; this code and the
checks against the degree field and the cost picks are ours):
- Simplify goes through the virtual registers in rising number, again and
  again, and removes each node whose degree is below the number of registers
  of the class (29 integer registers). Removing a node lowers the degree of
  its neighbours.
- When no node can be removed, the one with the lowest cost / degree is
  removed (a possible spill).
- The nodes are coloured in the reverse order. A node takes the lowest
  register free of its neighbours among the volatile ones (r0, r3-r12;
  f0-f13) and the saved ones already in use, else it opens the next saved
  register, counting down from r31 or f31.
"""

import argparse
import json
import sys
from typing import Callable, Dict, List, Optional

FLAG_COALESCED = 0x04
FLAG_NOSPILL = 0x80
FLAG_PAIR = 0x200
CLASSES = {"fpr": 3, "gpr": 4}
PREFIX = {3: "f", 4: "r"}
VOLATILE = {3: range(0, 14), 4: range(0, 13)}


def load_pass(trace: dict, rclass: int, number: Optional[int] = None) -> Optional[dict]:
    """A pass of the trace with integer node keys: pass N, or the last one of the class."""
    passes = [p for p in trace["passes"] if p["class"] == rclass]
    if number is not None:
        p = trace["passes"][number - 1] if 0 < number <= len(trace["passes"]) else None
    else:
        p = passes[-1] if passes else None
    if p:
        p["nodes"] = {int(v): n for v, n in p["nodes"].items()}
    return p


def weight(node: dict) -> int:
    return 2 if node["flags"] & FLAG_PAIR else 1


def replay(p: dict, key: Callable[[int], float] = lambda v: v):
    """Returns (colouring order, {vreg: register or -1}, {vreg: degree at the end}, picks)."""
    nodes, n_real = p["nodes"], p["n_real"]
    count = len(p["available"])
    live = sorted(p["order"], key=key)
    degree = {}
    for v in live:
        degree[v] = sum(weight(nodes[u]) if u in nodes else 1 for u in nodes[v]["neighbours"])
    removed, stack, picks = set(), [], []

    def remove(v: int) -> None:
        removed.add(v)
        stack.append(v)
        for u in nodes[v]["neighbours"]:
            if u in degree:  # the compiler lowers it for removed neighbours too
                degree[u] -= weight(nodes[v])

    while len(removed) < len(live):
        progress = False
        for v in live:
            if v not in removed and degree[v] < count:
                remove(v)
                progress = True
        if not progress:
            rest = [v for v in live if v not in removed]
            # Of equal ones the last in the numbering is taken.
            v = min(rest, key=lambda v: (spill_metric(nodes[v], degree[v]), -key(v)))
            picks.append(v)
            remove(v)
    order = stack[::-1]
    volatile = [r for r in VOLATILE[p["class"]] if r in p["available"]]
    saved = [r for r in sorted(p["available"], reverse=True) if r not in volatile]
    reg: Dict[int, int] = {}
    opened: List[int] = []
    for v in order:
        taken = set()
        for u in nodes[v]["neighbours"]:
            if u < n_real:
                taken.add(u)
            elif u in reg:
                taken.add(reg[u])
        free = [r for r in volatile + sorted(opened) if r not in taken]
        if free:
            reg[v] = free[0]
        elif len(opened) < len(saved):
            reg[v] = saved[len(opened)]
            opened.append(reg[v])
        else:
            reg[v] = -1  # spilled
    return order, reg, degree, picks


def spill_metric(node: dict, degree: int) -> float:
    if node["flags"] & FLAG_NOSPILL:
        return float("inf")
    return node["cost"] / degree if degree > 0 else float("inf")


def compare(p: dict) -> List[str]:
    """What the replay of the traced numbering gets wrong; empty when it reproduces the pass."""
    order, reg, degree, picks = replay(p)
    nodes, wrong = p["nodes"], []
    if order != p["order"]:
        wrong.append("order")
    if sorted(picks) != sorted(p["cost_picks"]):
        wrong.append("picks")
    if any(degree[v] != nodes[v]["degree_left"] for v in order):
        wrong.append("degree")
    if any(reg[v] != nodes[v]["reg"] for v in order):
        wrong.append("registers")
    return wrong


def value_text(node: dict) -> str:
    name, made = node.get("var") or "", node.get("def")
    return f"{name} = {made}".strip() if made and (not name or name.startswith("@")) else name


def check(unit: str) -> None:
    import match
    import mwcc_trace

    tracer = mwcc_trace.run_trace(match.resolve_unit(unit), None, every=True)
    total, good, spilled = 0, 0, 0
    for trace in tracer.traces:
        for number, p in enumerate(trace["passes"], 1):
            if p["class"] not in PREFIX:
                continue
            total += 1
            spilled += not p["result"]
            wrong = compare(p)
            good += not wrong
            if wrong:
                print(f"{trace['function']} (function {trace['number']}), pass {number} "
                      f"{PREFIX[p['class']]}: differs in {', '.join(wrong)}"
                      f"{'' if p['result'] else ' (a pass that spilled)'}")
    print(f"{good} of {total} integer and float passes reproduced "
          f"({len(tracer.traces)} functions, {spilled} passes that spilled)")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("trace", nargs="?", help="the --json file of mwcc_trace.py")
    ap.add_argument("moves", nargs="*", metavar="VREG=KEY",
                    help="give a virtual register another place in the numbering")
    ap.add_argument("--class", dest="rclass", default="gpr", choices=sorted(CLASSES))
    ap.add_argument("--pass", dest="number", type=int, help="the pass number, as the trace prints it")
    ap.add_argument("--check", metavar="UNIT", help="test the model on every function of a unit")
    args = ap.parse_args()
    if args.check:
        check(args.check)
        return
    if not args.trace:
        ap.error("give a trace file, or --check UNIT")
    with open(args.trace, encoding="utf-8") as f:
        p = load_pass(json.load(f), CLASSES[args.rclass], args.number)
    if not p or p["class"] not in PREFIX:
        sys.exit("the trace has no such pass")
    prefix, nodes = PREFIX[p["class"]], p["nodes"]
    wrong = compare(p)
    print("replay of the traced numbering: " +
          (f"differs in {', '.join(wrong)}; do not trust the what-if" if wrong else "reproduced"))
    if not args.moves:
        return
    keys: Dict[int, float] = {}
    for move in args.moves:
        v, _, k = move.partition("=")
        keys[int(v.lstrip("rf"))] = float(k.lstrip("rf"))
        if int(v.lstrip("rf")) not in nodes:
            sys.exit(f"{prefix}{int(v.lstrip('rf'))} is not in this pass")
    order, reg, _, picks = replay(p, lambda v: keys.get(v, v))
    base_order, base_reg, _, _ = replay(p)
    changed = [v for v in base_order if reg[v] != base_reg[v]]
    print(f"with {' '.join(args.moves)}: {len(changed)} register(s) change"
          + (f", {len(picks)} cost pick(s)" if picks else ""))
    for v in changed:
        was = f"{prefix}{base_reg[v]}" if base_reg[v] >= 0 else "spill"
        now = f"{prefix}{reg[v]}" if reg[v] >= 0 else "spill"
        print(f"  {prefix + str(v):<6} {was:<5} -> {now:<5} {value_text(nodes[v])}")


if __name__ == "__main__":
    main()
