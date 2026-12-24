#!/usr/bin/env python3
"""Replays the instruction scheduler of CodeWarrior GC/3.0a5.2 on one block, with what-ifs.

Usage:
  python tools/mwcc_sched_sim.py F BLOCK [--run before|after] [--picks]
  python tools/mwcc_sched_sim.py F BLOCK --order 0,2,1,3,...     another incoming order
                                         --swap I,J              exchange two instructions
                                         --move I,J              put #I just before #J
                                         --drop-dep I,J          #J no longer waits for #I
                                         --latency I=N           the result of #I takes N cycles
                                         --replace I=OPCODE      another opcode, same operands
                                         --insert AFTER=OPCODE[,deps]   one more instruction
  python tools/mwcc_sched_sim.py F BLOCK --want "5<3,7<4" [--all] [--time 120] [--show 5]
                                         [--object SYMBOL]
  python tools/mwcc_sched_sim.py --check <unit> [--src FILE]

F is the --json file of `mwcc_trace.py <unit> <function> --sched`. BLOCK is the
block number that trace prints (B12 -> 12). Instructions are named by their
"in" number of that trace, also after a reorder. With no option the block is
replayed as it is, which must give the traced order.

--insert puts one instruction after #AFTER of the incoming order (--insert=-1=mr: at the
start). The deps are the instructions whose result it reads, and with ">" the
ones that read its result instead of that of its inputs: "17=mr,17,>18" is a
copy of #17's result that #18 then reads. "17=mr,17" is a dead copy: nobody
reads it. With no deps it waits for nothing. It gets the number after the last
instruction and a new register. An opcode with a dot (rlwinm.) is the record
form. A replaced or inserted load or store touches no memory another one does.

A what-if prints the block in its new incoming order, the picks with the rule
behind each, and the places where the emitted order differs from the traced
one. Several what-ifs can be combined. An incoming order that breaks a traced
dependence (it puts an instruction above one it waits for) is refused unless
--force is given: the compiler would then see another program.

--want searches for the smallest change whose emitted order meets the wanted
relations. "5<3" means #5 is emitted before #3; "5<3<8" is a chain. It goes
through these classes and stops after the first that has a result (--all goes
through all):
  1. another incoming order. The program order only breaks ties between equal
     ready instructions, so the tool follows every way to break the ties. That
     covers all incoming orders that keep the dependences: "none" is final.
  2. one instruction replaced by one of another class, latency or unit that
     leaves the same kind of result
  3. one `mr` or `fmr` added: a copy of any value the block has or reads, at
     every place, dead or read by the next reader or by all later ones. Such a
     copy can vanish before the object. Every place that works is listed.
  4. one instruction of any other kind added, right after its input or right
     before its reader (classes 2 and 4 leave out opcodes that only intrinsics
     and assembly give)
The other what-ifs can be given with --want; the search then starts from them.

--object goes one step further. The block with the what-if stays in the
compiler's memory, the compiler goes on with it through colouring, the second
scheduling run and the rest, and the tool compares the function (give its
mangled name) with the original's. With --want it does that for the results: the
first place of every copy, and the first --show of the others. So a wanted
order of the run before colouring can be tested against the real object.

How it works: the unit is compiled again under the debugger, as mwcc_trace.py
does, and stopped at the block. The tool puts the changed block into the
compiler's memory and lets the compiler's own scheduler run on it, one what-if
per round. A round takes a few milliseconds, so the search looks for candidates
with a model of the scheduler (class Model, many times faster) and has the
compiler confirm the ones it prints. --check compiles a whole unit and compares
both, the compiler's second run and the model, with the traced order of every
block. The source must not have changed since the dump: the tool compares the
block's instructions with the dump and stops if they differ.

What the machine model allows (read from the compiler's code for this machine;
"held:" in the output names a ready instruction that it did not let start):
- Two instructions start per cycle. Nothing more is looked at in that cycle.
- Units: integer 1 (all integer instructions; multiply and divide only here),
  integer 2 (all others), load/store, float, system, branch. An instruction
  waits while its unit's first stage is taken: one load or store and one float
  instruction per cycle, a multiply keeps integer 1 for its whole latency.
- With exactly one integer unit free, an integer instruction is also held if it
  uses the result of the instruction in the other unit, or of an integer
  instruction that left its unit at the start of this cycle. With both free it
  is not. Results of loads do not count.
- A store is held while the store before it is in the second stage.
- At most six instructions are in flight. They leave in the order they were
  started, two per cycle, one cycle after they are done. So a multiply or a
  divide keeps everything started after it in flight, and five more
  instructions after it fill the machine.
Cycles in which nothing starts print no line, so "held:" shows only what waited
while something else was picked.
"""

import argparse
import ctypes
import itertools
import json
import os
import re
import struct
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from typing import Dict, Iterator, List, NamedTuple, Optional, Sequence, Set, Tuple

import match
import mwcc_trace as T

DETAIL_BREAKS = (T.ADDSUCCESSOR, T.SCHED_GRAPH_DONE, T.SCHED_PICKED, T.SCHED_ISSUE_FIRST,
                 T.SCHED_ISSUE_REST, T.SCHED_LATENCY_SET)
GPR = 4
GEKKO = 0x6BE94C           # the MachineInfo the model is written after
OP_ROWS = 0x701049         # s8[OP_COUNT][6]: unit, latency, cycles in stage 1 to 3, serial
OP_DEFAULT = 0x6BE97E      # the row of opcodes the machine has no entry for
OP_COUNT = 496
OPCODEINFO_FLAGS = 0x0A    # u32: the first flags word of a new instruction
MEMORY = 0x60006           # in it: loads and stores
OUTSIDE = -1               # register "number" of a value that no instruction of the block touches
COPIES = "one copy (mr or fmr) added"
RECORD = 0x100000          # in the second flags word: the record form, two cycles more
FLOAT_DIVIDES = (0xA8, 0xA9)   # done after the first float stage
COUNTED = (0x27, 0x36)     # lmw, stmw: the latency grows with the operands
BRANCH, IU1, IU2, LSU1, LSU2, FPU1, FPU2, FPU3, SYSTEM = range(9)
# Opcodes a program only gets from an intrinsic or from assembly: not searched.
RARE = re.compile(r"dcb|icb|tlb|mcr|mtfs|mffs|mftb|m[ft]sr|mtmsr|mfrom|nop|lsw|stsw|stfiw|"
                  r"lwarx|stwcx|fsqrt|fres|ps_|.*brx")
UNIT_NAMES = {BRANCH: "branch", IU1: "integer 1", IU2: "integer", LSU1: "load/store",
              FPU1: "float", SYSTEM: "system"}


# ---------------------------------------------------------------- the model

class Op(NamedTuple):
    name: str
    opclass: int
    unit: int
    latency: int
    stages: Tuple[int, int, int]
    serial: bool
    known: bool


def read_ops(dbg: T.Debugger) -> List[Op]:
    """The machine's table of opcodes, once the scheduler has filled it."""
    if dbg.u32(T.MACHINEINFO) - dbg.delta != GEKKO:
        raise T.TraceError("this unit is compiled for another processor than the model's")
    rows = dbg.read(OP_ROWS + dbg.delta, 6 * OP_COUNT)
    default = dbg.read(OP_DEFAULT + dbg.delta, 6)
    out = []
    for op in range(OP_COUNT):
        row = rows[6 * op:6 * op + 6]
        info = T.OPCODEINFO + dbg.delta + T.OPCODEINFO_SIZE * op
        unit, latency, s1, s2, s3, serial = struct.unpack("6b", row)
        out.append(Op((dbg.cstr(dbg.u32(info), 16) or f"op{op}").lower(),
                      dbg.u8(info + T.OPCODEINFO_CLASS), unit, latency, (s1, s2, s3),
                      bool(serial), row != default))
    return out


class Item:
    """One instruction as the model needs it."""
    __slots__ = ("op", "opclass", "unit", "stages", "latency", "store", "serial", "branch",
                 "after", "regs", "result", "touches", "divide", "flags", "flags2")

    def __init__(self, ops: List[Op], op: int, flags: int, flags2: int, args: Sequence[list]):
        info = ops[op]
        self.op, self.flags, self.flags2 = op, flags, flags2
        self.opclass, self.unit, self.stages = info.opclass, info.unit, info.stages
        self.latency = info.latency + (2 if flags2 & RECORD else 0) \
            + (len(args) - 2 if op in COUNTED else 0)
        self.store = bool(flags & 4)
        self.branch, self.after = bool(flags & 1), bool(flags & 0x80)
        self.serial = bool(flags & 9 and flags2 & 0x800000) or bool(flags & 0x100) or info.serial
        self.divide = op in FLOAT_DIVIDES
        # (class, register, it is written) for every register operand
        self.regs = [((a[1], a[2]), bool(a[3] & 2)) for a in args if a[0] == 0 and a[3] & 3]
        first = args[0] if args else [None]
        self.result = first[2] if first[0] == 0 and first[1] == GPR and first[3] & 2 else None
        self.touches = {reg for (cls, reg), _ in self.regs if cls == GPR}

    def reads(self) -> List[Tuple[int, int]]:
        return [reg for reg, written in self.regs if not written]

    def writes(self) -> List[Tuple[int, int]]:
        return [reg for reg, written in self.regs if written]


class State:
    """The scheduler in the middle of a block."""
    __slots__ = ("npred", "earliest", "left", "cycle", "started", "unit", "rest", "flight",
                 "recent", "out")

    def clone(self) -> "State":
        new = State.__new__(State)
        new.npred, new.earliest, new.left = self.npred[:], self.earliest[:], self.left[:]
        new.cycle, new.started = self.cycle, self.started
        new.unit, new.rest = self.unit[:], self.rest[:]
        new.flight, new.recent, new.out = [f[:] for f in self.flight], self.recent, self.out[:]
        return new


class Model:
    """The scheduler of the compiler, written after its code, for one block."""

    def __init__(self, items: List[Item], order: Sequence[int], memory: Set[Tuple[int, int]],
                 class_rule: bool, drop=(), latency: Optional[Dict[int, int]] = None):
        self.items, self.order, self.class_rule = items, list(order), class_rule
        self.latency = [i.latency for i in items]
        for i, n in (latency or {}).items():
            self.latency[i] = n
        self.build(memory, set(drop))

    def build(self, memory: Set[Tuple[int, int]], drop: Set[Tuple[int, int]]) -> None:
        """The dependence graph. The compiler builds it from the last instruction up."""
        n = len(self.items)
        succ: List[Dict[int, int]] = [{} for _ in range(n)]
        height = self.latency[:]
        top = 0
        uses: Dict[tuple, List[int]] = {}
        defs: Dict[tuple, List[int]] = {}
        later: List[int] = []
        serials: List[int] = []
        afters: List[int] = []
        branch = None
        mem: Dict[int, List[int]] = {}
        for a, b in memory:
            mem.setdefault(a, []).append(b)
        for x in reversed(self.order):
            item, lat, mine = self.items[x], self.latency[x], succ[x]

            def add(to: int, cycles: int) -> None:
                if to != x and (x, to) not in drop and mine.get(to, -1) < cycles:
                    mine[to] = cycles

            for reg, written in item.regs:
                other = lat if reg[0] == 0 else 0
                if written:
                    for to in uses.get(reg, ()):
                        add(to, lat)
                    for to in defs.get(reg, ()):
                        add(to, other)
                    defs.setdefault(reg, []).append(x)
                else:
                    for to in defs.get(reg, ()):
                        add(to, other)
                    uses.setdefault(reg, []).append(x)
            for to in mem.get(x, ()):
                add(to, lat)
            if item.after:
                for to in afters:
                    add(to, 0)
                afters.append(x)
            if item.serial:
                for to in later:
                    add(to, 0)
                serials.append(x)
            for to in serials:
                add(to, 0)
            if not mine and branch is not None:
                add(branch, 0)
            if item.branch:
                branch = x
            later.append(x)
            for to, cycles in mine.items():
                height[x] = max(height[x], cycles + height[to])
            top = max(top, height[x])
        self.succ = [list(s.items()) for s in succ]
        self.height, self.top = height, top
        self.latest = [top - h for h in height]

    def start(self) -> State:
        s = State()
        n = len(self.items)
        s.npred, s.earliest = [0] * n, [0] * n
        for edges in self.succ:
            for to, _ in edges:
                s.npred[to] += 1
        s.left, s.cycle, s.started = self.order[:], 0, 0
        s.unit, s.rest = [None] * 9, [0] * 9
        s.flight, s.recent, s.out = [], (None, None), []
        return s

    def can_start(self, s: State, i: int) -> bool:
        item = self.items[i]
        if len(s.flight) >= 6:
            return False
        if item.unit == IU2:
            one, two = s.unit[IU1], s.unit[IU2]
            if one is not None and two is not None:
                return False
            if one is None and two is None:
                return True
            for other in (one if two is None else two, *s.recent):
                if other is not None and self.items[other].result in item.touches:
                    return False
        elif s.unit[item.unit] is not None:
            return False
        second = s.unit[LSU2]
        return not (item.store and second is not None and self.items[second].store)

    def ready(self, s: State) -> List[int]:
        return [i for i in s.left if s.npred[i] == 0 and s.earliest[i] <= s.cycle
                and self.can_start(s, i)]

    def rank(self, s: State, i: int) -> tuple:
        """The greatest wins; of equal ones the first in program order."""
        unblocks = 0
        for to, _ in self.succ[i]:
            if s.npred[to] == 1:
                unblocks += 1
        return (self.latest[i] <= s.cycle, unblocks, self.height[i],
                -self.items[i].opclass if self.class_rule else 0)

    def pick(self, s: State, i: int) -> None:
        item = self.items[i]
        for to, cycles in self.succ[i]:
            s.npred[to] -= 1
            if s.earliest[to] < s.cycle + cycles:
                s.earliest[to] = s.cycle + cycles
        unit = IU1 if item.unit == IU2 and s.unit[IU1] is None else item.unit
        s.flight.append([i, False])
        s.unit[unit], s.rest[unit] = i, item.stages[0]
        s.left.remove(i)
        s.out.append(i)
        s.started += 1

    def next_cycle(self, s: State) -> None:
        unit, rest, flight = s.unit, s.rest, s.flight
        for u in range(9):
            if unit[u] is not None and rest[u]:
                rest[u] -= 1
        for _ in range(2):
            if flight and flight[0][1]:
                flight.pop(0)
            else:
                break
        recent = [None, None]
        for u in (IU1, LSU2, FPU3, SYSTEM, BRANCH, IU2, FPU1):
            i = unit[u]
            if i is None or rest[u] or (u == FPU1 and not self.items[i].divide):
                continue
            for f in flight:
                if f[0] == i:
                    f[1] = True
            unit[u] = None
            if u in (IU1, IU2):
                recent[u - IU1] = i
        for u, to, stage in ((FPU2, FPU3, 2), (FPU1, FPU2, 1), (LSU1, LSU2, 1)):
            if unit[u] is not None and not rest[u] and unit[to] is None:
                unit[to], rest[to], unit[u] = unit[u], self.items[unit[u]].stages[stage], None
        s.recent = tuple(recent)
        s.cycle += 1
        s.started = 0

    def advance(self, s: State) -> List[int]:
        """Goes on to the next cycle in which something can start -> what can."""
        while True:
            if s.started < 2:
                ready = self.ready(s)
                if ready:
                    return ready
            self.next_cycle(s)
            if s.cycle > 20000:
                raise T.TraceError("the model does not end on this block")

    def emit(self, before: Dict[int, List[int]] = {}) -> Optional[List[int]]:
        """The emitted order; None as soon as #j comes before one of before[j]."""
        s = self.start()
        while s.left:
            best, top = -1, ()
            for i in self.advance(s):
                rank = self.rank(s, i)
                if best < 0 or rank > top:
                    best, top = i, rank
            for i in before.get(best, ()):
                if i not in s.out:
                    return None
            self.pick(s, best)
        return s.out

    def any_order(self, before: Dict[int, List[int]], deadline: float, limit: int = 2000):
        """Follows every way to break the ties between equal ready instructions.

        -> ([(the pairs whose incoming order must be turned round, all pairs)], complete).
        A pair (a, b) means #a must come before #b in the incoming order."""
        place = {v: k for k, v in enumerate(self.order)}
        found: List[Tuple[List[Tuple[int, int]], Set[Tuple[int, int]]]] = []
        firm = {(a, to) for a, edges in enumerate(self.succ) for to, _ in edges}
        stack = [(self.start(), frozenset())]
        seen = set()
        while stack:
            if time.monotonic() > deadline or len(found) >= limit:
                return found, False
            s, pairs = stack.pop()
            if not s.left:
                found.append((sorted(p for p in pairs if place[p[0]] > place[p[1]]), set(pairs)))
                continue
            ready = self.advance(s)
            ranks = {i: self.rank(s, i) for i in ready}
            top = max(ranks.values())
            tied = [i for i in ready if ranks[i] == top]
            branches = []
            for i in tied:
                if any(j not in s.out for j in before.get(i, ())):
                    continue
                new = pairs | {(i, j) for j in tied if j != i}
                if len(tied) > 1 and circular(new | firm):
                    continue
                branches.append((i, new))
            for i, new in reversed(branches):
                nxt = s.clone() if len(branches) > 1 else s
                self.pick(nxt, i)
                key = (tuple(nxt.out), frozenset(p for p in new if place[p[0]] > place[p[1]]))
                if key not in seen:
                    seen.add(key)
                    stack.append((nxt, new))
        return found, True


def circular(pairs: Set[Tuple[int, int]]) -> bool:
    return sorted_order(sorted({v for p in pairs for v in p}), pairs) is None


def sorted_order(base: Sequence[int], pairs: Set[Tuple[int, int]]) -> Optional[List[int]]:
    """The order nearest to base in which a comes before b for every pair."""
    waits: Dict[int, Set[int]] = {v: set() for v in base}
    for a, b in pairs:
        waits[b].add(a)
    out: List[int] = []
    left = list(base)
    done: Set[int] = set()
    while left:
        for v in left:
            if waits[v] <= done:
                break
        else:
            return None
        left.remove(v)
        out.append(v)
        done.add(v)
    return out


# ---------------------------------------------------------------- changes of a block

class Insert(NamedTuple):
    after: int                 # it goes behind this instruction of the incoming order, -1: first
    op: int
    record: bool
    inputs: Tuple[int, ...]    # the instructions whose result it reads
    readers: Tuple[int, ...]   # they read its result instead of the inputs'
    value: Optional[Tuple[int, int]] = None  # (class, register) it reads, when no input makes it


class Job(NamedTuple):
    """One what-if. The order names the block's instructions, not the inserted one."""
    order: Tuple[int, ...]
    detail: bool = False
    drop: frozenset = frozenset()
    latency: Tuple[Tuple[int, int], ...] = ()
    replace: Tuple[Tuple[int, int, bool], ...] = ()  # (instruction, opcode, record form)
    insert: Optional[Insert] = None


def output(instr: Sequence) -> Optional[list]:
    """The operand an instruction leaves its result in."""
    return next((a for a in instr[1] if a[0] == 0 and a[3] & 2), None)


def insert_args(nodes: List[dict], new: Insert, fresh: int) -> Tuple[list, Dict[int, list]]:
    """-> (the operands of the inserted instruction, the new operands of its readers)."""
    inputs = []
    for i in new.inputs:
        out = output(nodes[i]["instr"])
        if out is None:
            sys.exit(f"#{i} leaves its result in no register, so nothing can read it")
        inputs.append([0, out[1], out[2], 1])
    if new.value:
        rclass, reg = new.value
        inputs.append([0, rclass, fresh + 1 if reg == OUTSIDE else reg, 1])
    rclass = inputs[0][1] if inputs else GPR
    changed = {}
    old = {(a[1], a[2]) for a in inputs}
    for r in new.readers:
        args = [list(a) for a in nodes[r]["instr"][1]]
        hits = [a for a in args if a[0] == 0 and (a[1], a[2]) in old and a[3] & 3 == 1]
        for a in hits:
            a[1], a[2] = rclass, fresh
        if not hits:  # it read none of the inputs: one operand more
            args.append([0, rclass, fresh, 1])
        changed[r] = args
    return [[0, rclass, fresh, 2], *inputs], changed


def job_order(job: Job, n: int) -> List[int]:
    order = list(job.order)
    if job.insert:
        order.insert(order.index(job.insert.after) + 1 if job.insert.after >= 0 else 0, n)
    return order


def job_model(ops: List[Op], block: dict, job: Job, class_rule: bool) -> Model:
    nodes = block["nodes"]
    n = len(nodes)
    args = {i: node["instr"][1] for i, node in enumerate(nodes)}
    kind = {i: (node["op"], node["flags2"]) for i, node in enumerate(nodes)}
    for i, op, record in job.replace:
        kind[i] = (op, nodes[i]["flags2"] & ~RECORD | (RECORD if record else 0))
    memory = {(i, to) for i, node in enumerate(nodes) for to, _, kinds in node["succ"]
              if any(k.startswith("mem") for k in kinds)}
    if job.insert:
        args[n], changed = insert_args(nodes, job.insert, 1 << 14)
        args.update(changed)
        kind[n] = (job.insert.op, RECORD if job.insert.record else 0)
    items = [Item(ops, kind[i][0], nodes[i]["flags"] if i < n else 0, kind[i][1], args[i])
             for i in range(len(args))]
    return Model(items, job_order(job, n), memory, class_rule, job.drop, dict(job.latency))


# ---------------------------------------------------------------- the compiler's own scheduler

class Replay(T.SchedTracer):
    """Has the compiler schedule one block many times, each time as `plan` asks.

    plan is a generator: it yields a Job and is sent the result
    {"emitted": [...], "block": the trace of the round or None, "dropped": n}."""

    def __init__(self, dbg: T.Debugger, trace: Optional[dict], run: int, block: Optional[dict],
                 plan: Iterator):
        super().__init__(dbg, None, 1)
        self.trace, self.want_run, self.want_block, self.plan = trace, run, block, plan
        self.run = -1
        self.entry: Optional[dict] = None
        self.ret_addr = -1
        self.pcs: List[int] = []
        self.raw: List[bytes] = []
        self.live: List[list] = []
        self.pc_index: Dict[int, int] = {}
        self.job: Optional[Job] = None
        self.dropped = 0
        self.rounds = 0
        self.ops: List[Op] = []
        self.room = 0
        self.fresh: Dict[int, int] = {}
        self.let_go = False   # when the plan ends, let the compiler finish the unit
        self.gone = False

    def on_break(self, addr: int) -> None:
        dbg = self.dbg
        if self.gone:
            return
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
                self.apply(next(self.plan))
        elif addr == self.ret_addr:
            if self.entry is not None:
                self.finish()
        elif self.entry is None:
            return
        elif addr == T.SCHED_LATENCY_SET:
            ctx = dbg.context()
            latency = dict(self.job.latency)
            which = self.pc_index.get(ctx.Esi)
            if which in latency:
                ctx.Eax = latency[which]
                dbg.set_context(ctx)
        elif addr == T.ADDSUCCESSOR and self.drops_edge():
            return
        else:
            super().on_break(addr)

    def drops_edge(self) -> bool:
        """For a dropped dependence: return from addsuccessor at once."""
        if not self.job.drop:
            return False
        dbg = self.dbg
        ctx = dbg.context()
        caller, earlier, later = struct.unpack("<III", dbg.read(ctx.Esp, 12))
        pair = (self.pc_index.get(dbg.u32(earlier + T.DG_INSTR)),
                self.pc_index.get(dbg.u32(later + T.DG_INSTR)))
        if pair not in self.job.drop:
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
        self.live, self.raw = [], []
        for pc in self.pcs:
            line, raw = self.read_instruction(pc, self.blocks)
            argc = max(struct.unpack_from("<h", raw, T.PC_ARGC)[0], 0)
            self.live.append(line)
            self.raw.append(raw + (dbg.read(pc + T.PC_ARGS, T.ARG_SIZE * argc) if argc else b""))
        if self.want_block is not None:
            dumped = [T.instruction_text(n["instr"]) for n in self.want_block["nodes"]]
            if [T.instruction_text(line) for line in self.live] != dumped:
                raise T.TraceError("the block differs from the dump (the source changed?); "
                                   "trace it again")
        if not self.ops:
            self.ops = read_ops(dbg)
        self.ret_addr = self.entry["ret"] - dbg.delta
        dbg.add_break(self.ret_addr)
        dbg.remove_break(T.SCHEDULEBLOCK)  # the later rounds start by a jump

    def with_args(self, raw: bytes, instr: list, args: list) -> bytes:
        """The bytes of an instruction with changed or added register operands."""
        old = raw[T.PC_ARGS:]
        out = bytearray(raw[:T.PC_ARGS])
        struct.pack_into("<h", out, T.PC_ARGC, len(args))
        for k, a in enumerate(args):
            if k < len(instr[1]) and a == instr[1][k]:
                out += old[k * T.ARG_SIZE:(k + 1) * T.ARG_SIZE]
            else:
                out += struct.pack("<BBHh8x", 0, a[1], a[3], a[2])
        return bytes(out)

    def apply(self, job: Job) -> None:
        """Puts the job's block into the compiler's memory and sets the breakpoints it needs."""
        dbg, e = self.dbg, self.entry
        n = len(self.pcs)
        at = dict(enumerate(self.pcs))
        body = dict(enumerate(self.raw))
        if job.insert:
            if not self.room:
                self.room = dbg.allocate(0x10000)
            nodes = [{"instr": line} for line in self.live]
            fresh = self.fresh_register(job.insert)
            args, changed = insert_args(nodes, job.insert, fresh)
            raw = bytearray(self.raw[max(job.insert.after, 0)][:T.PC_ARGS])  # line and block
            info = T.OPCODEINFO + dbg.delta + T.OPCODEINFO_SIZE * job.insert.op
            struct.pack_into("<H", raw, T.PC_OP, job.insert.op)
            struct.pack_into("<II", raw, T.PC_FLAGS, dbg.u32(info + OPCODEINFO_FLAGS) & ~MEMORY,
                             RECORD if job.insert.record else 0)
            struct.pack_into("<I", raw, T.PC_ALIAS, 0)
            body[n] = self.with_args(bytes(raw), ["", []], args)
            at[n] = self.room
            spot = self.room + 0x400
            for r, new_args in changed.items():
                body[r] = self.with_args(self.raw[r], self.live[r], new_args)
                if len(new_args) > len(self.live[r][1]):  # no room for it in place
                    at[r], spot = spot, spot + 0x400
        for i, op, record in job.replace:
            raw = bytearray(body[i])
            struct.pack_into("<H", raw, T.PC_OP, op)
            flags2, = struct.unpack_from("<I", raw, T.PC_FLAGS2)
            struct.pack_into("<I", raw, T.PC_FLAGS2, flags2 & ~RECORD | (RECORD if record else 0))
            body[i] = bytes(raw)
        order = job_order(job, n)
        for k, i in enumerate(order):
            links = struct.pack("<II", at[order[k + 1]] if k + 1 < len(order) else 0,
                                at[order[k - 1]] if k else 0)
            dbg.write(at[i], links + body[i][8:])
        dbg.write(e["block"] + T.BLOCK_FIRST, struct.pack("<II", at[order[0]], at[order[-1]]))
        for a in DETAIL_BREAKS:
            if job.detail or (a == T.ADDSUCCESSOR and job.drop) \
                    or (a == T.SCHED_LATENCY_SET and job.latency):
                dbg.add_break(a)
            else:
                dbg.remove_break(a)
        self.job, self.dropped = job, 0
        self.pc_index = {pc: i for i, pc in at.items()}
        self.block = {"block": self.blocks.get(e["block"], -1), "nodes": [], "picks": []} \
            if job.detail else None
        self.edges, self.index, self.can_issue = {}, {}, {}

    def fresh_register(self, new: Insert) -> int:
        """A register number no instruction uses. The compiler sizes its tables by the counts."""
        rclass = next((output(self.live[i])[1] for i in new.inputs if output(self.live[i])),
                      new.value[0] if new.value else GPR)
        if rclass not in self.fresh:
            at = T.USED_VIRTUAL_REGISTERS + 4 * rclass
            self.fresh[rclass] = self.dbg.u32(at)
            self.dbg.write(at, struct.pack("<I", self.fresh[rclass] + 2))
        return self.fresh[rclass]

    def finish(self) -> None:
        """scheduleblock has returned: hand the result to the plan and start the next round."""
        dbg, e = self.dbg, self.entry
        self.rounds += 1
        result = {"emitted": [self.pc_index[pc] for pc in self.block_list()],
                  "block": self.block, "dropped": self.dropped}
        try:
            job = self.plan.send(result)
        except StopIteration:
            self.done()
            return
        self.apply(job)
        self.again()

    def again(self) -> None:
        """Calls scheduleblock once more, as the compiler did."""
        dbg, e = self.dbg, self.entry
        ctx = dbg.context()
        ctx.Esp, ctx.Ebx, ctx.Esi, ctx.Edi, ctx.Ebp = e["esp"], e["ebx"], e["esi"], e["edi"], e["ebp"]
        dbg.set_context(ctx)
        dbg.write(e["esp"], struct.pack("<II", e["ret"], e["block"]))
        dbg.jump(T.SCHEDULEBLOCK)

    def done(self) -> None:
        if not self.let_go:
            self.dbg.stop()
            return
        self.gone = True
        for a in list(self.dbg.breaks):
            self.dbg.remove_break(a)


class Checker(Replay):
    """Schedules every block of a unit twice and compares both with the model."""

    def __init__(self, dbg: T.Debugger):
        super().__init__(dbg, None, -1, None, iter(()))
        self.blocks_seen = self.picks_seen = 0
        self.scheduled = 0
        self.faults: List[str] = []
        self.active = True
        self.when = ""

    def on_break(self, addr: int) -> None:
        dbg = self.dbg
        if addr == T.CODEGEN:
            arg = dbg.u32(dbg.context().Esp + 4)
            self.functions.append(self.qualified_name(dbg.u32(arg + 4) if arg else 0))
        elif addr == T.SCHEDULEINSTRUCTIONS:
            self.when = "after" if dbg.u8(dbg.context().Esp + 4) else "before"
            self.blocks = self.block_numbers()
        elif addr == T.SCHEDULEBLOCK:
            ctx = dbg.context()
            self.start(ctx, dbg.u32(ctx.Esp + 4))
            self.plan = self.compare()
            self.apply(next(self.plan))
        else:
            super().on_break(addr)

    def compare(self) -> Iterator[Job]:
        base = tuple(range(len(self.pcs)))
        first = yield Job(base, True)
        second = yield Job(base)
        block = first["block"]
        self.blocks_seen += 1
        self.picks_seen += len(block["picks"])
        where = f"{self.functions[-1]} B{block['block']} {self.when} colouring"
        if second["emitted"] != first["emitted"]:
            self.faults.append(f"{where}: the second run differs from the first")
        rule = bool(block["picks"][0]["class_rule"])
        model = job_model(self.ops, block, Job(base), rule)
        edges = [sorted((to, lat) for to, lat, _ in node["succ"]) for node in block["nodes"]]
        if [sorted(s) for s in model.succ] != edges \
                or model.height != [node["height"] for node in block["nodes"]]:
            self.faults.append(f"{where}: the model has other dependences")
        if model.emit() != first["emitted"]:
            self.faults.append(f"{where}: the model gives another order")
        # The model's ready lists against the machine's answers, pick by pick.
        s = model.start()
        for p in block["picks"]:
            ready = model.advance(s)
            if s.cycle != p["cycle"] or ready != [r[0] for r in p["ready"]]:
                self.faults.append(f"{where}: cycle {p['cycle']}, #{p['node']}: other ready list")
                break
            model.pick(s, p["node"])

    def done(self) -> None:
        """Lets the compiler go on behind the call with the block as it left it."""
        self.entry, self.block = None, None
        for a in DETAIL_BREAKS:
            self.dbg.remove_break(a)
        self.dbg.add_break(T.SCHEDULEBLOCK)


def compile_with(unit: str, src: Optional[str], timeout: float, make, breaks,
                 at_end=None) -> Replay:
    """Compiles the unit under the debugger with the tracer that `make` builds.

    at_end is called with the object file, when the compile got that far."""
    with tempfile.TemporaryDirectory(prefix="mwtrace_") as tmp:
        log = os.path.join(tmp, "compiler.log")
        dbg = T.Debugger(T.traced_command(unit, src, tmp), match.ROOT, log, timeout)
        replay = make(dbg)
        for a in breaks:
            dbg.add_break(a)
        try:
            dbg.run(replay.on_break)
        except T.TraceError as e:
            sys.exit(f"replay failed: {e}")
        if dbg.exit_code:
            with open(log, errors="replace") as f:
                sys.exit(f"the compiler failed (exit code {dbg.exit_code}):\n{f.read()[-2000:]}")
        objects = [os.path.join(tmp, name) for name in os.listdir(tmp) if name.endswith(".o")]
        if at_end and objects:
            at_end(objects[0])
        return replay


def object_lines(trace: dict, run: int, block: dict, job: Job, symbol: str,
                 orig: Optional[str] = None, show: int = 0) -> Optional[int]:
    """Has the compiler finish the unit with the changed block -> the lines of the function
    that differ from the original, or None when the compile did not end well."""
    def plan(box: List[Replay]) -> Iterator[Job]:
        yield job._replace(detail=False)
        box[0].let_go = True

    box: List[Replay] = []
    lines: List[int] = []

    def make(dbg: T.Debugger) -> Replay:
        box.append(Replay(dbg, trace, run, block, plan(box)))
        return box[0]

    try:
        compile_with(trace["unit"], trace.get("src"), 120, make, (T.CODEGEN,),
                     lambda obj: lines.append(match.diff_count(trace["unit"], symbol, show, obj,
                                                               orig)))
    except SystemExit:
        return None
    return lines[0] if lines else None


def check(unit: str, src: Optional[str]) -> None:
    unit = match.resolve_unit(unit)
    got = compile_with(unit, src, 1800, Checker,
                       (T.CODEGEN, T.SCHEDULEINSTRUCTIONS, T.SCHEDULEBLOCK))
    print(f"{unit}: {len(got.functions)} functions, {got.blocks_seen} blocks, "
          f"{got.picks_seen} picks; {len(got.faults)} fault(s)")
    for f in got.faults[:20]:
        print("  " + f)
    sys.exit(1 if got.faults else 0)


# ---------------------------------------------------------------- the search

class Hit(NamedTuple):
    size: tuple
    text: str
    job: Job
    turned: List[Tuple[int, int]]   # pairs of the incoming order that must be turned round


class Search:
    """Looks for the smallest change of the block with the model."""

    def __init__(self, ops: List[Op], block: dict, start: Job, want: List[Tuple[int, int]],
                 class_rule: bool, everything: bool, seconds: float):
        self.ops, self.block, self.base, self.want = ops, block, start, want
        self.rule, self.everything = class_rule, everything
        self.deadline = time.monotonic() + seconds
        self.before: Dict[int, List[int]] = {}
        for a, b in want:
            self.before.setdefault(b, []).append(a)
        self.nodes = block["nodes"]
        self.texts = [text_of(block, i) for i in range(len(self.nodes))]
        self.report: List[dict] = []
        self.lines: Dict[Job, Optional[int]] = {}

    def compiled(self, trace: dict, run: int, block: dict, symbol: str, show: int) -> None:
        """Compiles the unit with the results found: one per copy, and the first of the rest."""
        jobs: Dict[Job, Optional[int]] = {}
        for level in self.report:
            hits = level["hits"]
            if level["title"] == COPIES:
                first: Dict[str, Job] = {}
                for h in hits:
                    first.setdefault(h.text.split("|")[0], h.job)
                jobs.update(dict.fromkeys(first.values()))
            else:
                jobs.update(dict.fromkeys(h.job for h in hits[:show]))
        orig = match.disasm(f"build/{match.VERSION}/obj/{trace['unit']}.o")
        with ThreadPoolExecutor(2) as pool:
            counts = pool.map(lambda j: object_lines(trace, run, block, j, symbol, orig), jobs)
            self.lines = dict(zip(jobs, counts))

    def said(self, job: Job) -> str:
        if job not in self.lines:
            return ""
        n = self.lines[job]
        return " [the compiler fails with it]" if n is None else f" [object: {n} lines differ]"

    def fits(self, job: Job) -> bool:
        return job_model(self.ops, self.block, job, self.rule).emit(self.before) is not None

    def level(self, title: str, jobs: Iterator[Tuple[tuple, str, Job]]) -> bool:
        """Tries one class of changes. True when it found something."""
        hits, tried, complete = [], 0, True
        for size, text, job in jobs:
            if time.monotonic() > self.deadline:
                complete = False
                break
            tried += 1
            if self.fits(job):
                hits.append(Hit(size, text, job, []))
        self.report.append({"title": title, "tried": tried, "complete": complete,
                            "hits": sorted(hits, key=lambda h: h.size)})
        return bool(hits)

    def orders(self) -> bool:
        model = job_model(self.ops, self.block, self.base, self.rule)
        found, complete = model.any_order(self.before, self.deadline)
        n = len(self.nodes)
        hits = []
        for turned, pairs in found:
            firm = {(a, to) for a, edges in enumerate(model.succ) for to, _ in edges}
            order = sorted_order(model.order, pairs | firm)
            job = self.base._replace(order=tuple(i for i in order if i != n))
            if job_order(job, n) != order:
                continue  # the inserted one would have to move as well
            text = "incoming order with " + ", ".join(f"#{a} before #{b}" for a, b in turned) \
                if turned else "no change"
            hits.append(Hit((len(turned), sum(abs(k - i) for k, i in enumerate(order))),
                            text, job, turned))
        self.report.append({"title": "another incoming order", "tried": None,
                            "complete": complete, "hits": sorted(hits, key=lambda h: h.size)})
        return bool(hits)

    def kinds(self) -> List[Tuple[int, bool, str]]:
        """One opcode for every behaviour the machine knows, with the names that share it."""
        groups: Dict[tuple, List[Tuple[int, bool]]] = {}
        for op, info in enumerate(self.ops):
            if not info.known or info.serial or info.unit == BRANCH or RARE.match(info.name):
                continue
            for record in ((False, True) if info.unit in (IU1, IU2) and info.opclass == 2
                           else (False,)):
                key = (info.unit, info.latency + 2 * record, info.stages, info.opclass,
                       op in FLOAT_DIVIDES)
                groups.setdefault(key, []).append((op, record))
        out = []
        for key, members in groups.items():
            names = [self.ops[op].name + "." * record for op, record in members]
            out.append((*members[0], "/".join(names[:4]) + ("/..." if len(names) > 4 else "")
                        + f" ({UNIT_NAMES[key[0]]}, latency {key[1]}, class {key[3]})"))
        return out

    def kind(self, op: int) -> str:
        """What an instruction with this opcode leaves behind, and from what."""
        info = self.ops[op]
        if info.unit == LSU1:
            return "load" if info.opclass == 3 else "store"
        if info.name.startswith(("cmp", "fcmp")):
            return "float compare" if info.unit == FPU1 else "compare"
        if info.name in ("li", "lis"):
            return "constant"
        return "float" if info.unit == FPU1 else "integer"

    def behaviour(self, op: int, record: bool) -> tuple:
        o = self.ops[op]
        return o.unit, o.latency + 2 * record, o.stages, o.opclass, op in FLOAT_DIVIDES

    def cost(self, op: int, record: bool) -> tuple:
        """The plain integer instructions first, then by latency."""
        o = self.ops[op]
        return o.unit not in (IU1, IU2), o.latency + 2 * record

    def replacements(self) -> Iterator[Tuple[tuple, str, Job]]:
        kinds = self.kinds()
        for i, node in enumerate(self.nodes):
            own = self.ops[node["op"]]
            if own.serial or own.unit == BRANCH or node["flags"] & 1 \
                    or any(i == r[0] for r in self.base.replace):
                continue
            mine = self.behaviour(node["op"], bool(node["flags2"] & RECORD))
            made = output(node["instr"])
            if made is None or made[1] not in (3, GPR):  # stores and compares
                allowed = {self.kind(node["op"])}
            else:  # the same kind of register must come out
                allowed = {"load", "float"} if made[1] == 3 else {"load", "integer", "constant"}
            for op, record, text in kinds:
                new = self.behaviour(op, record)
                if new == mine or self.kind(op) not in allowed:
                    continue
                size = (new[0] != mine[0], abs(new[1] - mine[1]), new[3] != mine[3], i)
                yield size, f"#{i} `{self.texts[i]}` as {text}", \
                    self.base._replace(replace=self.base.replace + ((i, op, record),))

    def last_place(self) -> int:
        """The last place for a new instruction: in front of the block's branch or call."""
        order = self.base.order
        end = self.nodes[order[-1]]
        serial = Item(self.ops, end["op"], end["flags"], end["flags2"], []).serial
        return len(order) - (2 if end["flags"] & 1 or serial else 1)

    def sources(self) -> List[Tuple[Optional[int], Optional[Tuple[int, int]], List[int], int, int]]:
        """(maker, register, readers, first and last place) for each value a new
        instruction could read. Places are positions of the incoming order; the
        maker is None for a value that comes from another block."""
        order = self.base.order
        items = [Item(self.ops, n["op"], n["flags"], n["flags2"], n["instr"][1])
                 for n in self.nodes]
        last = self.last_place()
        out = []
        entered = sorted({r for i in order for r in items[i].reads() if r[0] in (3, GPR)})
        for reg in entered:
            readers = []
            for k, i in enumerate(order):
                if reg in items[i].reads():
                    readers.append(i)
                if reg in items[i].writes():
                    break
            else:
                k = last + 1
            if readers:
                out.append((None, reg, readers, -1, min(k - 1, last)))
        for at, i in enumerate(order):
            made = output(self.nodes[i]["instr"])
            if made is None or made[1] not in (3, GPR) or items[i].serial:
                continue
            reg, readers, end = (made[1], made[2]), [], last
            for k in range(at + 1, len(order)):
                if reg in items[order[k]].reads():
                    readers.append(order[k])
                if reg in items[order[k]].writes():
                    end = min(end, k - 1)
                    break
            out.append((i, reg, readers, at, end))
        return out

    def copies(self) -> Iterator[Tuple[tuple, str, Job]]:
        """One `mr` or `fmr` of every value at every place, dead or read."""
        ops = {rclass: next(op for op, info in enumerate(self.ops) if info.name == name)
               for rclass, name in ((GPR, "mr"), (3, "fmr"))}
        order = self.base.order
        sources = self.sources()
        # A dead copy of a value of another block waits for nothing, whichever it is.
        far = [(None, (GPR, OUTSIDE), [], -1, self.last_place())]
        # What a call before the block returned. It holds back a later write of r3.
        writer = next((k for k, i in enumerate(order) if any(
            a[0] == 0 and a[1:3] == [GPR, 3] for a in self.nodes[i]["instr"][1])), None)
        if self.rule and writer is not None:
            far.append((None, (GPR, 3), [], -1, writer - 1))
        for maker, reg, readers, first, last in far + sources:
            op = ops[reg[0]]
            name = f"{T.CLASS_PREFIX[reg[0]]}{reg[1]}"
            of = f"{name} (#{maker} `{self.texts[maker]}`)" if maker is not None \
                else f"{name} (from another block)"
            inputs = (maker,) if maker is not None else ()
            value = None if maker is not None else reg
            if reg == (GPR, OUTSIDE):
                of = "any value from another block"
            elif reg == (GPR, 3) and not readers and maker is None:
                of = "r3 (the result of a call right before the block)"
            groups = [((), "dead")] if maker is not None or not readers else []
            if readers:
                groups.append(((readers[0],), f"read by #{readers[0]}"))
            if len(readers) > 1:
                groups.append((tuple(readers), "read by " + ", ".join(f"#{r}" for r in readers)))
            for used, how in groups:
                end = min([last + 1] + [order.index(r) for r in used])
                for k in range(first, end):
                    after = order[k] if k >= 0 else -1
                    yield (len(used), maker if maker is not None else -1, len(used), k), \
                        f"{self.ops[op].name} of {of}, {how}|{after}", \
                        self.base._replace(insert=Insert(after, op, False, inputs, used, value))

    def insertions(self) -> Iterator[Tuple[tuple, str, Job]]:
        order = self.base.order
        kinds = [k for k in self.kinds() if self.ops[k[0]].name not in ("mr", "fmr")]
        for op, record, text in kinds:
            leaves = self.kind(op)
            alone = Insert(-1, op, record, (), ())
            for after in (-1, order[-2] if len(order) > 1 else -1):
                yield self.cost(op, record) + (0, after), f"{text}, waits for nothing, dead|{after}", \
                    self.base._replace(insert=alone._replace(after=after))
            for maker, reg, readers, first, last in self.sources():
                if leaves == "constant" or (reg[0] == 3) != leaves.startswith("float") \
                        and not (reg[0] == 3 and leaves == "store"):
                    continue
                if leaves not in ("integer", "float", "load"):
                    readers = []  # nothing a later instruction could read
                what = f"reads r{reg[1]}" if reg[0] == GPR else f"reads f{reg[1]}"
                what += f" (#{maker} `{self.texts[maker]}`)" if maker is not None \
                    else " (from another block)"
                inputs, value = ((maker,), None) if maker is not None else ((), reg)
                cases = [((), (first, last))] if maker is not None else []
                if readers:
                    cases.append(((readers[0],), (first, order.index(readers[0]) - 1)))
                if len(readers) > 1:
                    cases.append((tuple(readers), (first, order.index(readers[0]) - 1)))
                for used, places in cases:
                    how = "read by " + ", ".join(f"#{r}" for r in used) if used else "dead"
                    for k in sorted(set(places)):
                        after = order[k] if k >= 0 else -1
                        yield self.cost(op, record) + (len(used), k), \
                            f"{text}, {what}, {how}|{after}", \
                            self.base._replace(insert=Insert(after, op, record, inputs, used,
                                                             value))

    def run(self) -> None:
        if self.orders() and not self.everything:
            return
        if self.level("one instruction replaced, same length", self.replacements()) \
                and not self.everything:
            return
        if self.base.insert:
            return  # one is there already
        if self.level(COPIES, self.copies()) and not self.everything:
            return
        self.level("one other instruction added", self.insertions())


# ---------------------------------------------------------------- printing

def dependences(block: dict, drop=()) -> Set[Tuple[int, int]]:
    """(earlier, later) for every dependence of the traced block."""
    return {(i, to) for i, n in enumerate(block["nodes"]) for to, _, _ in n["succ"]} - set(drop)


def breaks(order: Sequence[int], deps: Set[Tuple[int, int]]) -> List[Tuple[int, int]]:
    place = {v: k for k, v in enumerate(order)}
    return sorted((a, b) for a, b in deps if place[a] > place[b])


def parse_want(text: str, n: int) -> List[Tuple[int, int]]:
    out = []
    for chain in filter(None, re.split(r"[,\s]+", text)):
        items = [int(x) if x.isdigit() else -1 for x in
                 (x.lstrip("#") for x in chain.split("<"))]
        if len(items) < 2 or any(not 0 <= i < n for i in items):
            sys.exit(f"--want: cannot read '{chain}' (use I<J with instruction numbers below {n})")
        out += list(zip(items, items[1:]))
    return out


def meets(emitted: Sequence[int], want: List[Tuple[int, int]]) -> bool:
    place = {v: k for k, v in enumerate(emitted)}
    return all(place[a] < place[b] for a, b in want)


def text_of(block: dict, i: int) -> str:
    return re.sub(r"\s+", " ", T.sched_text(block["nodes"][i]))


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
    emitted = [i for i in result["emitted"] if i in set(traced)]
    differ = [k for k, (a, b) in enumerate(zip(traced, emitted)) if a != b]
    if not differ:
        print("the emitted order is the traced one")
        return
    print(f"{len(differ)} place(s) differ from the traced order:")
    print(f"{'out':>4}  {'traced':<{width + 6}} what-if")
    for k in differ:
        a, b = traced[k], emitted[k]
        print(f"{k:>4}  {'#' + str(a) + ' ' + re.sub(' +', ' ', texts[a]):<{width + 6}} "
              f"#{b} {re.sub(' +', ' ', texts[b])}")


def print_search(search: Search, block: dict, show: int) -> None:
    n = len(block["nodes"])
    for level in search.report:
        hits = level["hits"]
        tried = f"{level['tried']} tried, " if level["tried"] is not None else ""
        state = "" if level["complete"] else " (stopped by --time, not complete)"
        print(f"{level['title']}: {tried}{len(hits)} give the wanted order{state}")
        if not hits:
            continue
        if level["title"] == COPIES:  # every place, one line per copy
            rows: Dict[str, List[Tuple[int, dict]]] = {}
            objects = {h.text.split("|")[0]: search.said(h.job) for h in reversed(hits)}
            for h in hits:
                text, after = h.text.split("|")
                rows.setdefault(text, []).append((int(after), level["confirmed"].get(h.job)))
            for text, places in rows.items():
                print(f"  {text}: after " + ", ".join(
                    ("the start" if a < 0 else f"#{a}") + ("" if ok else " (NOT CONFIRMED)"
                                                          if ok is False else " (not run)")
                    for a, ok in places) + objects[text])
            continue
        for h in hits[:show]:
            text, _, after = h.text.partition("|")
            if after:
                text += f", placed {'at the start' if after == '-1' else 'after #' + after}"
            ok = level["confirmed"].get(h.job)
            print(f"  {text}{'' if ok else ' (NOT CONFIRMED by the compiler)'}"
                  f"{search.said(h.job)}")
            if h.turned:
                print(f"     incoming: {' '.join(map(str, h.job.order))}")
            print(f"     emitted:  {' '.join(str(i) for i in level['emitted'][h.job] if i < n)}")
        if len(hits) > show:
            print(f"  ... and {len(hits) - show} more (--show N)")


# ---------------------------------------------------------------- the command line

def opcode(ops: List[Op], name: str) -> Tuple[int, bool]:
    record = name.endswith(".")
    plain = name.rstrip(".").lower()
    for op, info in enumerate(ops):
        if info.name == plain:
            return op, record
    sys.exit(f"the compiler has no opcode '{plain}' (it uses basic names: rlwinm, not srwi)")


def parse_insert(ops: List[Op], text: str, block: dict) -> Insert:
    m = re.match(r"^#?(-?\d+)=([\w.]+)((?:,>?#?\d+)*)$", text.replace(" ", ""))
    n = len(block["nodes"])
    if not m:
        sys.exit(f"--insert: cannot read '{text}' (AFTER=OPCODE[,I...][,>J...])")
    op, record = opcode(ops, m.group(2))
    parts = [p.replace("#", "") for p in m.group(3).split(",") if p]
    inputs = tuple(int(p) for p in parts if not p.startswith(">"))
    readers = tuple(int(p[1:]) for p in parts if p.startswith(">"))
    if any(not -1 <= i < n for i in (int(m.group(1)), *inputs, *readers)):
        sys.exit(f"--insert: the block has the instructions 0 to {n - 1}")
    return Insert(int(m.group(1)), op, record, inputs, readers)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("trace", nargs="?", help="the --json file of mwcc_trace.py --sched")
    ap.add_argument("block", nargs="?", help="the block number, as the trace prints it (B12 or 12)")
    ap.add_argument("--check", metavar="UNIT",
                    help="replay every block of a unit and compare with the first run and the model")
    ap.add_argument("--src", help="--check: compile this file with the unit's flags")
    ap.add_argument("--run", choices=["before", "after"], help="which run (default: before colouring)")
    ap.add_argument("--order", help="the incoming order, as instruction numbers with commas")
    ap.add_argument("--swap", action="append", default=[], metavar="I,J")
    ap.add_argument("--move", action="append", default=[], metavar="I,J", help="put #I just before #J")
    ap.add_argument("--drop-dep", action="append", default=[], metavar="I,J",
                    help="#J no longer waits for #I")
    ap.add_argument("--latency", action="append", default=[], metavar="I=N",
                    help="the result of #I takes N cycles (it keeps its unit as long as before)")
    ap.add_argument("--replace", action="append", default=[], metavar="I=OPCODE")
    ap.add_argument("--insert", metavar="AFTER=OPCODE[,I][,>J]",
                    help="one more instruction that reads #I and is read by #J")
    ap.add_argument("--object", metavar="SYMBOL",
                    help="let the compiler finish the unit with the what-if (with --want: with "
                         "the results) and compare this function with the original")
    ap.add_argument("--force", action="store_true", help="allow an order that breaks a dependence")
    ap.add_argument("--picks", action="store_true", help="print the replay of the block as it is")
    ap.add_argument("--want", help='search: relations of the emitted order, as "5<3,7<4"')
    ap.add_argument("--all", action="store_true",
                    help="--want: go on to the larger classes of changes after a result")
    ap.add_argument("--time", type=float, default=120, help="--want: seconds to search (default 120)")
    ap.add_argument("--show", type=int, default=5, help="--want: results to print (default 5)")
    args = ap.parse_args()
    if os.name != "nt":
        sys.exit("this tool uses the Win32 debug API and runs on Windows only")
    if args.check:
        check(args.check, args.src)
    if not args.trace or not args.block:
        ap.error("give a dump and a block, or --check")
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
    base = tuple(range(n))
    traced = [p["node"] for p in block["picks"]]
    when = "after" if trace["runs"][run]["after_colouring"] else "before"
    print(f"{trace['function']}, run {when} colouring, block B{number}: {n} instructions")

    def pairs(items: List[str]) -> List[Tuple[int, int]]:
        out = []
        for t in items:
            m = re.match(r"^#?(\d+)[,:]#?(\d+)$", t.replace(" ", ""))
            if not m or int(m.group(1)) >= n or int(m.group(2)) >= n:
                sys.exit(f"cannot read '{t}' (use I,J with instruction numbers below {n})")
            out.append((int(m.group(1)), int(m.group(2))))
        return out

    def settings(items: List[str]) -> List[Tuple[int, str]]:
        out = []
        for t in items:
            m = re.match(r"^#?(\d+)=([\w.]+)$", t.replace(" ", ""))
            if not m or int(m.group(1)) >= n:
                sys.exit(f"cannot read '{t}' (use I=... with an instruction number below {n})")
            out.append((int(m.group(1)), m.group(2)))
        return out

    drop = pairs(args.drop_dep)
    latency = [(i, int(v) if v.isdigit() else sys.exit(f"--latency: '{v}' is not a number"))
               for i, v in settings(args.latency)]
    order = [int(x) for x in re.split(r"[,\s]+", args.order.strip())] if args.order else list(base)
    if sorted(order) != list(base):
        sys.exit(f"--order must name each of the {n} instructions once")
    for i, j in pairs(args.swap):
        a, b = order.index(i), order.index(j)
        order[a], order[b] = order[b], order[a]
    for i, j in pairs(args.move):
        if i != j:
            order.remove(i)
            order.insert(order.index(j), i)
    deps = dependences(block, drop)
    if breaks(order, deps) and not args.force:
        sys.exit("this order breaks dependences of the block: " + ", ".join(
            f"#{b} waits for #{a}" for a, b in breaks(order, deps)[:8])
            + ". Give --force to try it anyway, or --drop-dep.")
    want = parse_want(args.want, n) if args.want else []
    whatif = Job(tuple(order), True, frozenset(drop), tuple(latency))
    results: Dict[str, dict] = {}
    shared: dict = {}

    def plan() -> Iterator[Job]:
        nonlocal whatif
        results["base"] = yield Job(base, True)
        if results["base"]["emitted"] != traced:
            return
        ops = replay_box[0].ops
        whatif = whatif._replace(
            replace=tuple((i, *opcode(ops, v)) for i, v in settings(args.replace)),
            insert=parse_insert(ops, args.insert, block) if args.insert else None)
        if whatif.insert:
            place = {v: k for k, v in enumerate(job_order(whatif, n))}
            wrong = [i for i in whatif.insert.inputs if place[i] > place[n]] \
                + [j for j in whatif.insert.readers if place[j] < place[n]]
            if wrong:
                sys.exit("--insert: put it behind what it reads and before its readers: "
                         + ", ".join(f"#{i}" for i in wrong))
        if whatif != Job(base, True):
            results["whatif"] = yield whatif
        if want:
            fresh = results["base"]["block"]
            rule = bool(fresh["picks"][0]["class_rule"])
            search = Search(ops, fresh, whatif._replace(detail=False), want, rule, args.all,
                            args.time)
            search.run()
            shared["search"] = search
            for level in search.report:
                level["confirmed"], level["emitted"] = {}, {}
                every = level["title"] == COPIES
                for h in level["hits"][:1000 if every else args.show]:
                    got = yield h.job
                    level["confirmed"][h.job] = meets(got["emitted"], want)
                    level["emitted"][h.job] = got["emitted"]
        results["again"] = yield Job(base)

    replay_box: List[Replay] = []

    def make(dbg: T.Debugger) -> Replay:
        replay_box.append(Replay(dbg, trace, run, block, plan()))
        return replay_box[0]

    replay = compile_with(trace["unit"], trace.get("src"), args.time + 120, make, (T.CODEGEN,))
    if replay.entry is None:
        sys.exit("the compiler did not reach that block; trace the function again")
    if results["base"]["emitted"] != traced:
        print("replay of the block as it is: NOT the traced order")
        print("  traced:   " + " ".join(f"#{i}" for i in traced))
        print("  replayed: " + " ".join(f"#{i}" for i in results["base"]["emitted"]))
        sys.exit(1)
    stable = results["again"]["emitted"] == traced
    print("replay of the block as it is: the traced order"
          + ("" if stable else "; a later round of it differed, so do not trust the rest"))
    if args.picks or not ("whatif" in results or want):
        print_detail(block, results["base"], base, traced)
    if "whatif" in results:
        said = [f"order {' '.join(map(str, order))}"] if tuple(order) != base else []
        said += [f"#{j} does not wait for #{i}" for i, j in drop]
        said += [f"latency of #{i} is {v}" for i, v in latency]
        said += [f"#{i} is {v}" for i, v in settings(args.replace)]
        said += [f"#{n} added: {args.insert}"] if args.insert else []
        print(f"\nwhat-if: {'; '.join(said)}")
        if drop:
            print(f"  {results['whatif']['dropped']} dependence(s) dropped")
        print_detail(block, results["whatif"], job_order(whatif, n), traced)
    if want:
        print("\nwanted: " + ", ".join(f"#{a} before #{b}" for a, b in want))
        if meets(traced, want):
            print("the traced order already meets this")
        if args.object:
            shared["search"].compiled(trace, run, block, args.object, args.show)
        print_search(shared["search"], block, args.show)
    if args.object and not want:
        lines = object_lines(trace, run, block, whatif, args.object, show=400)
        print(f"{args.object} compiled with this block: " + (
            "the compiler failed" if lines is None else f"{lines} lines differ from the original"))
    print(f"({replay.rounds} rounds of the compiler's scheduler in one compile)")


if __name__ == "__main__":
    main()
