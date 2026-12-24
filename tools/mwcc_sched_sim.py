#!/usr/bin/env python3
"""Replays the instruction scheduler of CodeWarrior GC/3.0a5.2 on one block, with what-ifs.

Usage:
  python tools/mwcc_sched_sim.py F BLOCK [--run before|after] [--picks]
  python tools/mwcc_sched_sim.py F BLOCK --order 0,2,1,3,...     another incoming order
                                         --swap I,J              exchange two instructions
                                         --move I,J              put #I just before #J
                                         --drop-dep I,J          #J no longer waits for #I
                                         --latency I=N           the result of #I takes N cycles
  python tools/mwcc_sched_sim.py F BLOCK --want "5<3,7<4" [--moves 2] [--all] [--time 60]

F is the --json file of `mwcc_trace.py <unit> <function> --sched`. BLOCK is the
block number that trace prints (B12 -> 12). Instructions are named by their
"in" number of that trace, also after a reorder. With no option the block is
replayed as it is, which must give the traced order.

A what-if prints the block in its new incoming order, the picks with the rule
behind each, and the places where the emitted order differs from the traced
one. Several what-ifs can be combined. An incoming order that breaks a traced
dependence (it puts an instruction above one it waits for) is refused unless
--force is given: the compiler would then see another program.

--want searches the incoming orders that keep the dependences for one whose
emitted order meets the wanted relations. "5<3" means #5 is emitted before #3;
"5<3<8" is a chain. It tries every single move of one instruction, then every
pair of moves (--moves 2 is the default limit), smallest moves first, and
prints the smallest changes that work. --all tries every incoming order that
keeps the dependences instead. If that finishes with nothing found, no
incoming order gives the wanted order: then the instructions or the
dependences themselves must differ from the original's.

How it works: this is not a model. The unit is compiled again under the
debugger, as mwcc_trace.py does, and stopped at the block. The tool puts the
block's instructions into the wanted order in the compiler's memory and lets
the compiler's own scheduler run on it, again and again, one candidate per
round. So the machine model and the dependence rules are the compiler's own.
The source must not have changed since the dump: the tool compares the
block's instructions with the dump and stops if they differ.
"""

import argparse
import itertools
import json
import os
import re
import struct
import sys
import tempfile
import time
from typing import Dict, Iterator, List, Optional, Sequence, Set, Tuple

import match
import mwcc_trace as T

DETAIL_BREAKS = (T.ADDSUCCESSOR, T.SCHED_GRAPH_DONE, T.SCHED_PICKED, T.SCHED_ISSUE_FIRST,
                 T.SCHED_ISSUE_REST, T.SCHED_LATENCY_SET)


def job(order: Sequence[int], detail: bool = False, drop: Sequence[Tuple[int, int]] = (),
        latency: Optional[Dict[int, int]] = None) -> dict:
    return {"order": list(order), "detail": detail, "drop": set(drop), "latency": latency or {}}


class Replay(T.SchedTracer):
    """Has the compiler schedule one block many times, each time as `plan` asks.

    plan is a generator: it yields a job and is sent the result
    {"emitted": [...], "block": the trace of the round or None, "dropped": n}."""

    def __init__(self, dbg: T.Debugger, trace: dict, run: int, block: dict, plan: Iterator):
        super().__init__(dbg, None, 1)
        self.trace, self.want_run, self.want_block, self.plan = trace, run, block, plan
        self.run = -1
        self.entry: Optional[dict] = None
        self.ret_addr = -1
        self.pcs: List[int] = []
        self.pc_index: Dict[int, int] = {}
        self.job: dict = {}
        self.dropped = 0
        self.rounds = 0

    def on_break(self, addr: int) -> None:
        dbg = self.dbg
        if addr == T.CODEGEN:
            if self.active:  # the function is over and the block did not come
                dbg.stop()
                return
            arg = dbg.u32(dbg.context().Esp + 4)
            self.functions.append(self.qualified_name(dbg.u32(arg + 4) if arg else 0))
            if len(self.functions) == self.trace["number"]:
                if self.functions[-1] != self.trace["function"]:
                    raise T.TraceError("the unit's functions changed since the dump; trace it again")
                self.active = True
                dbg.add_break(T.SCHEDULEINSTRUCTIONS)
                dbg.add_break(T.SCHEDULEBLOCK)
        elif not self.active:
            return
        elif addr == T.SCHEDULEINSTRUCTIONS:
            self.run += 1
            self.blocks = self.block_numbers()
        elif addr == T.SCHEDULEBLOCK:
            ctx = dbg.context()
            block = dbg.u32(ctx.Esp + 4)
            if self.entry is None and self.run == self.want_run \
                    and self.blocks.get(block) == self.want_block["block"]:
                self.start(ctx, block)
        elif addr == self.ret_addr:
            self.finish()
        elif self.entry is None:
            return
        elif addr == T.SCHED_LATENCY_SET:
            ctx = dbg.context()
            which = self.pc_index.get(ctx.Esi)
            if which in self.job["latency"]:
                ctx.Eax = self.job["latency"][which]
                dbg.set_context(ctx)
        elif addr == T.ADDSUCCESSOR and self.drops_edge():
            return
        else:
            super().on_break(addr)

    def drops_edge(self) -> bool:
        """For a dropped dependence: return from addsuccessor at once."""
        if not self.job["drop"]:
            return False
        dbg = self.dbg
        ctx = dbg.context()
        caller, earlier, later = struct.unpack("<III", dbg.read(ctx.Esp, 12))
        pair = (self.pc_index.get(dbg.u32(earlier + T.DG_INSTR)),
                self.pc_index.get(dbg.u32(later + T.DG_INSTR)))
        if pair not in self.job["drop"]:
            return False
        ctx.Esp += 4  # the caller removes the arguments
        dbg.set_context(ctx)
        dbg.jump(caller - dbg.delta)
        self.dropped += 1
        return True

    def block_list(self) -> List[int]:
        out, pc = [], self.dbg.u32(self.entry["block"] + T.BLOCK_FIRST)
        while pc and len(out) < 100000:
            out.append(pc)
            pc = self.dbg.u32(pc + T.PC_NEXT)
        return out

    def start(self, ctx, block: int) -> None:
        dbg = self.dbg
        self.entry = {"esp": ctx.Esp, "ebx": ctx.Ebx, "esi": ctx.Esi, "edi": ctx.Edi,
                      "ebp": ctx.Ebp, "ret": dbg.u32(ctx.Esp), "block": block}
        self.pcs = self.block_list()
        self.pc_index = {pc: i for i, pc in enumerate(self.pcs)}
        live = [T.instruction_text(self.read_instruction(pc, self.blocks)[0]) for pc in self.pcs]
        dumped = [T.instruction_text(n["instr"]) for n in self.want_block["nodes"]]
        if live != dumped:
            raise T.TraceError("the block differs from the dump (the source changed?); "
                               "trace it again")
        self.ret_addr = self.entry["ret"] - dbg.delta
        dbg.add_break(self.ret_addr)
        dbg.remove_break(T.SCHEDULEBLOCK)  # the later rounds start by a jump
        self.apply(next(self.plan))

    def apply(self, new: dict) -> None:
        """Puts the block into the job's incoming order and sets the breakpoints it needs."""
        dbg, e = self.dbg, self.entry
        pcs = [self.pcs[i] for i in new["order"]]
        for k, pc in enumerate(pcs):
            dbg.write(pc, struct.pack("<II", pcs[k + 1] if k + 1 < len(pcs) else 0,
                                      pcs[k - 1] if k else 0))
        dbg.write(e["block"] + T.BLOCK_FIRST, struct.pack("<II", pcs[0], pcs[-1]))
        for a in DETAIL_BREAKS:
            if new["detail"]:
                dbg.add_break(a)
            else:
                dbg.remove_break(a)
        self.job, self.dropped = new, 0
        self.block = {"block": self.want_block["block"], "nodes": [], "picks": []} \
            if new["detail"] else None
        self.edges, self.index, self.can_issue = {}, {}, {}

    def finish(self) -> None:
        """scheduleblock has returned: hand the result to the plan and start the next round."""
        dbg, e = self.dbg, self.entry
        self.rounds += 1
        result = {"emitted": [self.pc_index[pc] for pc in self.block_list()],
                  "block": self.block, "dropped": self.dropped}
        try:
            new = self.plan.send(result)
        except StopIteration:
            dbg.stop()
            return
        self.apply(new)
        ctx = dbg.context()
        ctx.Esp, ctx.Ebx, ctx.Esi, ctx.Edi, ctx.Ebp = e["esp"], e["ebx"], e["esi"], e["edi"], e["ebp"]
        dbg.set_context(ctx)
        dbg.write(e["esp"], struct.pack("<II", e["ret"], e["block"]))
        dbg.jump(T.SCHEDULEBLOCK)


def run_plan(trace: dict, run: int, block: dict, plan: Iterator, timeout: float) -> Replay:
    """Compiles the dump's unit and feeds the block to the plan."""
    with tempfile.TemporaryDirectory(prefix="mwtrace_") as tmp:
        log = os.path.join(tmp, "compiler.log")
        dbg = T.Debugger(T.traced_command(trace["unit"], trace.get("src"), tmp), match.ROOT, log,
                         timeout)
        replay = Replay(dbg, trace, run, block, plan)
        dbg.add_break(T.CODEGEN)
        try:
            dbg.run(replay.on_break)
        except T.TraceError as e:
            sys.exit(f"replay failed: {e}")
        if dbg.exit_code:
            with open(log, errors="replace") as f:
                sys.exit(f"the compiler failed (exit code {dbg.exit_code}):\n{f.read()[-2000:]}")
        if replay.entry is None:
            sys.exit("the compiler did not reach that block; trace the function again")
        return replay


def dependences(block: dict, drop: Sequence[Tuple[int, int]] = ()) -> Set[Tuple[int, int]]:
    """(earlier, later) for every dependence of the traced block."""
    return {(i, to) for i, n in enumerate(block["nodes"]) for to, _, _ in n["succ"]} - set(drop)


def breaks(order: Sequence[int], deps: Set[Tuple[int, int]]) -> List[Tuple[int, int]]:
    place = {v: k for k, v in enumerate(order)}
    return sorted((a, b) for a, b in deps if place[a] > place[b])


def moved(order: Sequence[int], which: int, to: int) -> Tuple[int, ...]:
    """The order with instruction `which` taken out and put back at position `to`."""
    rest = [v for v in order if v != which]
    return tuple(rest[:to] + [which] + rest[to:])


def single_moves(order: Sequence[int]) -> List[Tuple[int, Tuple[int, ...]]]:
    """(distance, new order) for every move of one instruction, shortest first."""
    out = {}
    for at, which in enumerate(order):
        for to in range(len(order)):
            if to != at:
                new = moved(order, which, to)
                if new not in out or abs(to - at) < out[new]:
                    out[new] = abs(to - at)
    return sorted((d, new) for new, d in out.items())


def all_orders(n: int, deps: Set[Tuple[int, int]]) -> Iterator[Tuple[int, ...]]:
    """Every order of 0..n-1 that keeps the dependences."""
    waits = {i: {a for a, b in deps if b == i} for i in range(n)}
    order: List[int] = []
    placed: Set[int] = set()

    def step() -> Iterator[Tuple[int, ...]]:
        if len(order) == n:
            yield tuple(order)
            return
        for i in range(n):
            if i not in placed and waits[i] <= placed:
                order.append(i)
                placed.add(i)
                yield from step()
                placed.discard(order.pop())

    return step()


def parse_want(text: str, n: int) -> List[Tuple[int, int]]:
    out = []
    for chain in filter(None, re.split(r"[,\s]+", text)):
        items = [int(x.lstrip("#")) for x in chain.split("<")]
        if len(items) < 2 or any(not 0 <= i < n for i in items):
            sys.exit(f"--want: cannot read '{chain}' (use I<J with instruction numbers below {n})")
        out += list(zip(items, items[1:]))
    return out


def meets(emitted: Sequence[int], want: List[Tuple[int, int]]) -> bool:
    place = {v: k for k, v in enumerate(emitted)}
    return all(place[a] < place[b] for a, b in want)


def text_of(block: dict, i: int) -> str:
    return re.sub(r"\s+", " ", T.sched_text(block["nodes"][i]))


def describe_change(block: dict, order: Sequence[int]) -> str:
    """The moves that turn the traced incoming order into this one, in words."""
    n = len(order)
    base = tuple(range(n))
    for _, one in single_moves(base):
        if one == tuple(order):
            return describe_move(block, base, one)
    for _, one in single_moves(base):
        for _, two in single_moves(one):
            if two == tuple(order):
                return describe_move(block, base, one) + "; then " + describe_move(block, one, two)
    return "incoming order " + " ".join(map(str, order))


def describe_move(block: dict, old: Sequence[int], new: Sequence[int]) -> str:
    # The moved one is the one whose removal makes both orders equal.
    for which in old:
        if [v for v in old if v != which] == [v for v in new if v != which]:
            at, to = list(old).index(which), list(new).index(which)
            if abs(to - at) == 1:  # a swap of neighbours: name both
                other = old[to]
                return (f"swap #{which} `{text_of(block, which)}` and "
                        f"#{other} `{text_of(block, other)}`")
            where = f"before #{new[to + 1]} `{text_of(block, new[to + 1])}`" \
                if to + 1 < len(new) else "to the end"
            return (f"move #{which} `{text_of(block, which)}` {'up' if to < at else 'down'} "
                    f"{abs(to - at)}, {where}")
    return "?"


def print_detail(block: dict, result: dict, order: Sequence[int], traced: Sequence[int]) -> None:
    """One replayed round, with the instructions under their numbers of the dump."""
    live = result["block"]
    nodes = {order[k]: n for k, n in enumerate(live["nodes"])}
    out = {v: k for k, v in enumerate(result["emitted"])}
    waits: Dict[int, List[str]] = {}
    for k, n in enumerate(live["nodes"]):
        for to, _, kinds in n["succ"]:
            waits.setdefault(order[to], []).append(f"#{order[k]} {'/'.join(kinds) or '?'}")
    texts = {i: T.sched_text(n) for i, n in nodes.items()}
    width = max(len(t) for t in texts.values())
    print(f"{'in':>4} {'out':>4}  {'instruction':<{width}} {'lat':>3} {'hgt':>3} {'late':>4}  waits for")
    for i in order:
        n = nodes[i]
        print(f"{i:>4} {out[i]:>4}  {texts[i]:<{width}} {n['lat']:>3} {n['height']:>3} "
              f"{n['latest']:>4}  {', '.join(waits.get(i, []))}")
    print('picks: cycle, instruction, ready list as "#in late/unblocks/height", the rule')
    for p in live["picks"]:
        named = dict(p, node=order[p["node"]], held=[order[i] for i in p.get("held", [])],
                     ready=[[order[r[0]], *r[1:]] for r in p["ready"]])
        ready = " ".join(f"{'*' if r[0] == named['node'] else ''}#{r[0]} {r[1]}/{r[2]}/{r[3]}"
                         for r in named["ready"])
        if named["held"]:
            ready += " held: " + " ".join(f"#{i}" for i in named["held"])
        chosen, why = T.decide({"nodes": nodes}, named) if named["ready"] else (-1, "")
        if chosen != named["node"]:
            why = "not explained by the rules"
        print(f"  c{p['cycle']:<3} #{named['node']:<3} {texts[named['node']]:<{width}} | {ready} | {why}")
    print("out order: " + " ".join(f"#{i}" for i in result["emitted"]))
    differ = [k for k, (a, b) in enumerate(zip(traced, result["emitted"])) if a != b]
    if not differ:
        print("the emitted order is the traced one")
        return
    print(f"{len(differ)} place(s) differ from the traced order:")
    print(f"{'out':>4}  {'traced':<{width + 6}} what-if")
    for k in differ:
        a, b = traced[k], result["emitted"][k]
        print(f"{k:>4}  {'#' + str(a) + ' ' + re.sub(' +', ' ', texts[a]):<{width + 6}} "
              f"#{b} {re.sub(' +', ' ', texts[b])}")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("trace", help="the --json file of mwcc_trace.py --sched")
    ap.add_argument("block", help="the block number, as the trace prints it (B12 or 12)")
    ap.add_argument("--run", choices=["before", "after"], help="which run (default: before colouring)")
    ap.add_argument("--order", help="the incoming order, as instruction numbers with commas")
    ap.add_argument("--swap", action="append", default=[], metavar="I,J")
    ap.add_argument("--move", action="append", default=[], metavar="I,J", help="put #I just before #J")
    ap.add_argument("--drop-dep", action="append", default=[], metavar="I,J",
                    help="#J no longer waits for #I")
    ap.add_argument("--latency", action="append", default=[], metavar="I=N")
    ap.add_argument("--force", action="store_true", help="allow an order that breaks a dependence")
    ap.add_argument("--picks", action="store_true", help="print the replay of the block as it is")
    ap.add_argument("--want", help='search: relations of the emitted order, as "5<3,7<4"')
    ap.add_argument("--moves", type=int, default=2, choices=[1, 2], help="--want: moves to combine")
    ap.add_argument("--all", action="store_true",
                    help="--want: try every incoming order that keeps the dependences")
    ap.add_argument("--time", type=float, default=60, help="--want: seconds to search (default 60)")
    ap.add_argument("--show", type=int, default=5, help="--want: results to print (default 5)")
    args = ap.parse_args()
    if os.name != "nt":
        sys.exit("this tool uses the Win32 debug API and runs on Windows only")
    with open(args.trace, encoding="utf-8") as f:
        trace = json.load(f)
    if "runs" not in trace or "unit" not in trace:
        sys.exit("not a scheduler dump: make it with mwcc_trace.py <unit> <function> --sched --json F")
    number = int(args.block.lstrip("Bb"))
    found = [(r, b) for r, run in enumerate(trace["runs"]) for b in run["blocks"]
             if b["block"] == number and b["nodes"]
             and (args.run or "before") == ("after" if run["after_colouring"] else "before")]
    if not found:
        sys.exit(f"the dump has no scheduled block B{number} in the run "
                 f"{args.run or 'before'} colouring")
    run, block = found[0]
    n = len(block["nodes"])
    base = list(range(n))
    traced = [p["node"] for p in block["picks"]]
    when = "after" if trace["runs"][run]["after_colouring"] else "before"
    print(f"{trace['function']}, run {when} colouring, block B{number}: {n} instructions")

    pairs = lambda items: [tuple(int(x.lstrip("#")) for x in re.split(r"[,:]", t)) for t in items]
    drop = pairs(args.drop_dep)
    latency = {int(k.lstrip("#")): int(v) for k, v in (t.split("=") for t in args.latency)}
    order = [int(x) for x in re.split(r"[,\s]+", args.order.strip())] if args.order else list(base)
    if sorted(order) != base:
        sys.exit(f"--order must name each of the {n} instructions once")
    for i, j in pairs(args.swap):
        a, b = order.index(i), order.index(j)
        order[a], order[b] = order[b], order[a]
    for i, j in pairs(args.move):
        order.remove(i)
        order.insert(order.index(j), i)
    deps = dependences(block, drop)
    whatif = order != base or drop or latency
    if breaks(order, deps) and not args.force:
        sys.exit("this order breaks dependences of the block: " + ", ".join(
            f"#{b} waits for #{a}" for a, b in breaks(order, deps)[:8])
            + ". Give --force to try it anyway, or --drop-dep.")

    results: Dict[str, dict] = {}
    found_orders: List[Tuple[int, Tuple[int, ...], List[int]]] = []
    stats = {"tried": 0, "level": "", "complete": True}
    want = parse_want(args.want, n) if args.want else []
    deadline = time.monotonic() + args.time

    def search() -> Iterator[Tuple[int, Tuple[int, ...]]]:
        """(size of the change, order) for the candidates, smallest change first."""
        seen = {tuple(base)}
        if args.all:
            stats["level"] = "every order that keeps the dependences"
            for cand in all_orders(n, deps):
                if cand not in seen:
                    yield sum(1 for a, b in zip(cand, base) if a != b), cand
            return
        stats["level"] = "single moves"
        singles = single_moves(base)
        for d, cand in singles:
            seen.add(cand)
            if not breaks(cand, deps):
                yield d, cand
        if found_orders or args.moves < 2:
            return
        stats["level"] = "single moves, then pairs of moves"
        for total in range(2, 2 * n):
            for d1, first in singles:
                if d1 >= total:
                    break
                for d2, cand in single_moves(first):
                    if d1 + d2 == total and cand not in seen:
                        seen.add(cand)
                        if not breaks(cand, deps):
                            yield total, cand
            if found_orders:  # all changes of this size are tried: stop at the smallest
                return

    def plan():
        results["base"] = yield job(base, detail=True)
        if whatif:
            results["whatif"] = yield job(order, True, drop, latency)
        if want:
            for size, cand in search():
                if time.monotonic() > deadline:
                    stats["complete"] = False
                    break
                got = yield job(cand)
                stats["tried"] += 1
                if meets(got["emitted"], want):
                    found_orders.append((size, cand, got["emitted"]))
        results["again"] = yield job(base)

    replay = run_plan(trace, run, block, plan(), args.time + 120)
    same = results["base"]["emitted"] == traced
    stable = results.get("again", {}).get("emitted") == traced
    print(f"replay of the block as it is: {'the traced order' if same else 'NOT the traced order'}"
          + ("" if stable or not same else "; a later round of it differed, so do not trust the rest"))
    if not same:
        print("  traced:   " + " ".join(f"#{i}" for i in traced))
        print("  replayed: " + " ".join(f"#{i}" for i in results["base"]["emitted"]))
        sys.exit(1)
    if args.picks or not (whatif or want):
        print_detail(block, results["base"], base, traced)
    if whatif:
        said = [f"order {' '.join(map(str, order))}"] if order != base else []
        said += [f"#{j} does not wait for #{i}" for i, j in drop]
        said += [f"latency of #{i} is {v}" for i, v in latency.items()]
        print(f"\nwhat-if: {'; '.join(said)}")
        if drop:
            print(f"  {results['whatif']['dropped']} dependence(s) dropped")
        print_detail(block, results["whatif"], order, traced)
    if want:
        asked = ", ".join(f"#{a} before #{b}" for a, b in want)
        print(f"\nwanted: {asked}")
        if meets(traced, want):
            print("the traced order already meets this")
        print(f"tried {stats['tried']} incoming orders that keep the dependences "
              f"({stats['level']}{'' if stats['complete'] else '; stopped by --time'}), "
              f"{len(found_orders)} give the wanted order")
        if not found_orders:
            if args.all and stats["complete"]:
                print("no incoming order of these instructions with these dependences gives it: "
                      "the instructions or the dependences must differ from the original's")
            else:
                print("nothing found within these limits (try --all, more --time, or --drop-dep "
                      "and --latency to see which dependence is in the way)")
        smallest = min((s for s, _, _ in found_orders), default=0)
        for k, (size, cand, emitted) in enumerate(sorted(found_orders)[:args.show], 1):
            print(f"{k:>3}. {describe_change(block, cand)}")
            print(f"     incoming: {' '.join(map(str, cand))}")
            print(f"     emitted:  {' '.join(map(str, emitted))}")
        if len(found_orders) > args.show:
            print(f"     ... and {len(found_orders) - args.show} more (--show N); "
                  f"the smallest change has size {smallest}")
    print(f"({replay.rounds} rounds of the compiler's scheduler in one compile)")


if __name__ == "__main__":
    main()
