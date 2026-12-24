#!/usr/bin/env python3
"""Shows what CodeWarrior GC/3.0a5.2 did with one function: registers, order, optimizer.

Usage:
  python tools/mwcc_trace.py <unit> --list
  python tools/mwcc_trace.py <unit> <function> [--nth N] [--src FILE] [--class gpr|fpr|all]
                             [--pcode] [--json FILE]
  python tools/mwcc_trace.py <unit> <function> --sched [--run before|after] [--grep RE]
                             [--nth N] [--src FILE] [--json FILE]
  python tools/mwcc_trace.py <unit> <function> --frontend [--full] [--flags] [--grep RE]
                             [--context N] [--log FILE] [--nth N] [--src FILE]
  python tools/mwcc_trace.py <unit> [function] --inline [--full] [--grep RE] [--src FILE]

<function> is the plain name (Calc), the qualified name (RPBoxBoxer::BlendMgr::Calc)
or the mangled name (Calc__Q210RPBoxBoxer8BlendMgrFv; only its name and classes
are used, so overloads still need --nth). --list prints what the unit holds.

For each colouring pass of each register class it prints one line per virtual
register, in the order the allocator coloured them:
  #      position in the colouring order (1 is coloured first)
  lvl    the simplify sweep that removed the node (the last sweep is coloured first)
  vreg   the virtual register number
  ->     the physical register it got
  cost   the spill cost
  deg    the number of registers it interferes with
  flags  "pick": removed by lowest cost/degree because no node had a degree
         below the number of registers; "SPILL": got no register in this pass
  value  the variable's name, or for a temporary the instruction that first sets it
  then the neighbours: physical registers it may not take, and virtual registers
  ("~" marks one that was merged into another by a register copy).
A class is allocated again after spill code was added, so a function may show
several passes of one class; the last one is what reaches the object.
--pcode also prints the instructions before colouring, with virtual registers.

--sched traces the instruction scheduler instead. It runs per basic block, and
from optimization level 2 on it runs twice: before colouring (virtual
registers; this order decides what interferes) and after colouring (real
registers; this order reaches the object). Blocks of one or two instructions
are not scheduled and are not shown. Per block it prints a table in the order
the scheduler received the instructions:
  in     position on entry          out   position the scheduler gave it
  lat    cycles until its result is ready
  hgt    the longest chain of latencies from it to the end of the block
  late   the cycle by which it must start to keep the block's critical path
  waits for   the earlier instructions it depends on, with the kind:
         raw (it reads what that one writes), war (it overwrites what that one
         reads), waw (both write it), mem-raw/mem-war/mem-waw (the same for a
         load and a store the compiler could not tell apart), serial, branch
  A load or store shows what it touches in braces: variable+offset:size,
  variable[*] (anywhere in it), "set N" or "anything".
Then one line per pick: the cycle, the instruction, the ready list, and the
rule that decided. A ready entry is "#in late/unblocks/height". The scheduler
takes the ready instructions in program order and keeps the first, unless a
later one wins by, in this order: late <= cycle (it is due now) against one
that is not; more instructions that wait for it alone ("unblocks"); a greater
height; and, only in the run before colouring, a lower opcode class. "held"
lists instructions that wait for nothing but that the machine model did not
let start in that cycle: its unit is taken, one integer unit is taken and it
uses the result of that or the last cycle's integer instruction, a store is
right behind a store, or six instructions are in flight. mwcc_sched_sim.py has
the full rules, and replays a block with changes.
--run keeps one of the two runs, --grep the blocks with an instruction that
matches the regular expression.

--frontend shows what the optimizer did before any instruction existed. The
compiler still holds the code that logs its intermediate code after each
phase; this switches it on for one function. The first phase is printed in
full: per flowgraph node (a basic block) its successors and predecessors, then
the linear code as "index: operation operands". Operands are indices of
earlier lines; "@123" is a compiler temporary; EASS is an assignment,
EINDIRECT a read through an address. Each later phase prints only what it
changed, as a diff with its own notes ("Found propagation at 93 from 91",
"Removing dead assignment 12", "Replacing common sub at 40", loop and
induction variable notes). Phases that changed nothing are listed in one line.
--full prints every changed phase in full, --flags keeps the <flags> of the
lines, --grep keeps the flowgraph nodes with a line that matches, --log saves
the function's raw log. A constructor is "__ct", a destructor "__dt".

--inline shows what the inliner decided, for one function or for the whole
unit, in the order the compiler generates the functions. The inliner runs after
the parser and before the optimizer. Every function has an own size: about one
for each statement and each node of its expressions, as it is written (after
constant folding, with the calls in it not expanded). The size of a call is the
callee's own size plus, for every call in the callee, the size of that one
minus 1, through all levels. A callee with a body counts there even when it is
too big to be inlined itself. The call is expanded when its size is not above
the limit: inline_max_size (512), halved while the caller with everything
expanded is larger than inline_max_total_size (7000). A size over the limit is
not added up further, so it shows as the limit plus 1: raise the limit in a
copy of the source (#pragma inline_max_size at the top, with --src) to read it.
Per function it prints the caller's expanded size, then per call: the depth
(0 is a call written in the function itself), the size, the limit, the answer
and the callee. "fixed" is a call that no size can expand: the callee is not
inline and was not made inline automatically (its body is not in this file, or
has over 15 statements with the return at its end, or over 1024 bytes of
locals), or the call is virtual. --full also prints what the size
of each callee is made of, --grep keeps the callees that match.

The unit is compiled once with its own build command, without the compile
cache and without sjiswrap, and with the output in a temporary folder. The
compiler runs as a child of this script under the Win32 debug API
(DEBUG_ONLY_THIS_PROCESS). The script stops it at fixed addresses inside the
register allocator and reads its memory. It never attaches to another process,
and the child is killed on any error and after 120 seconds.

The addresses and the structure layouts of mwcceppc.exe are facts taken from
the Wii Play decompilation (github.com/Nikman800/wiiplay, tools/mwcc_trace/addrs.py,
CC0), which found them by reading the same compiler build. The code here is
our own: that project runs the compiler under gdb and wibo on Linux.

Windows only. Needs no extra packages.
"""

import argparse
import ctypes
import json
import msvcrt
import os
import re
import struct
import subprocess
import sys
import tempfile
import threading
import time
from ctypes import wintypes
from typing import Dict, List, Optional

import match

IMAGE_BASE = 0x400000
TIMEOUT = 120.0

# mwcceppc.exe, GC/3.0a5.2 (build 60831). See the note on their origin above.
COLORINSTRUCTIONS = 0x596DF0  # void colorinstructions(Object *proc): the function is at [esp+4]
COLORGRAPH_RET = 0x59728D     # the ret of colorgraph(IGNode *stack_top): eax 1 coloured, 0 spilled
SIMPLIFY_COST_PICK = 0x597551  # in simplifygraph: edi is the node picked by lowest cost/degree
# To check that the program is this compiler build before it is touched.
ENTRY_BYTES = {COLORINSTRUCTIONS: bytes.fromhex("5383ec08"), COLORGRAPH_RET: b"\xC3",
               SIMPLIFY_COST_PICK: bytes.fromhex("66834f1402"),
               0x468750: bytes.fromhex("5356575583ec4c"), 0x5995C0: bytes.fromhex("0fbe15fcef7000"),
               0x599740: bytes.fromhex("5356575583ec0c"), 0x599E90: bytes.fromhex("5356558b6c2410"),
               0x599817: bytes.fromhex("8b35d8706e00"), 0x59985E: bytes.fromhex("e8bd00000089c6"),
               0x59994C: bytes.fromhex("ff561485c0"), 0x5999BE: bytes.fromhex("ff551485c0"),
               0x599A5D: bytes.fromhex("833d9403710000"), 0x59978B: bytes.fromhex("ff570c5966894316"),
               0x577683: bytes.fromhex("a16003710083783800"), 0x5776E0: bytes.fromhex("e81b5e0700eb"),
               0x5ED52B: bytes.fromhex("68d4516b00"), 0x5776F0: bytes.fromhex("53565755803df1386e00")}

COLORING_CLASS = 0x726060          # s8: the class being coloured
N_REAL_REGISTERS = 0x710274        # s32[5]: the first virtual register number of each class
USED_VIRTUAL_REGISTERS = 0x716EA0  # s32[5]: one past the last virtual register of each class
IG_NODES = 0x711AFC                # IGNode *: array indexed by register number
COALESCE_TABLE = 0x6EBF00          # u16 *: the register each register was merged into
RESERVED_REGISTERS = 0x70F2E0      # u8[5][32]: not zero for a register the allocator may not use
CLASS_NAMES = {0: "SPR", 1: "CRF", 2: "VR", 3: "FPR", 4: "GPR"}
CLASS_PREFIX = {0: "spr", 1: "cr", 2: "v", 3: "f", 4: "r"}

IG_SIZE = 0x1E     # IGNode
IG_NEXT = 0x00     # IGNode *: the next node on the simplify stack
IG_OBJ = 0x04      # Object *: the variable, NULL for a compiler temporary
IG_COST = 0x0C     # s32
IG_REG = 0x12      # s16: the physical register, -1 for none
IG_FLAGS = 0x14    # u16
IG_DEGREE = 0x16   # s16: the degree; simplify lowers it for each neighbour it removes
IG_EDGES = 0x1A    # the first interference edge
FLAG_SPILLED = 0x01
FLAG_COALESCED = 0x04       # merged into another register
FLAG_COALESCED_INTO = 0x08  # another register was merged into this one
FLAG_NOSPILL = 0x80
FLAG_PAIR = 0x200           # a register pair: counts twice against its neighbours
EDGE_NEXT_LO = 0x04  # the next edge of the end with the lower number
EDGE_NEXT_HI = 0x08  # the next edge of the end with the higher number
EDGE_LO = 0x0C       # u16
EDGE_HI = 0x0E       # u16

OBJ_NSPACE = 0x08             # Object: NameSpace *
OBJ_NAME = 0x0C               # Object: HashNameNode *name
NSPACE_PARENT = 0x00          # NameSpace: NameSpace *parent
NSPACE_NAME = 0x04            # NameSpace: HashNameNode *name
HASHNAME_TEXT = 0x0A          # HashNameNode: char text[]

PCBASICBLOCKS = 0x7108C8   # PCodeBlock *: the first block of the function
BLOCK_NEXT = 0x00
BLOCK_FIRST = 0x14         # PCode *: the first instruction
BLOCK_LAST = 0x18          # PCode *: the last instruction
PC_NEXT = 0x00
PC_PREV = 0x04
PC_OP = 0x28               # u16: index into the opcode table
PC_ARGC = 0x2A             # s16
PC_ARGS = 0x2C             # PCodeArg[argc]
ARG_SIZE = 0x0E
ARG_KIND = 0x00            # 0 register, 2 immediate, 3 and 4 memory or symbol, 6 label
ARG_CLASS = 0x01
ARG_EFFECT = 0x02          # u16: 1 use, 2 definition
ARG_REG = 0x04             # s16
ARG_IMM = 0x02             # s32
ARG_OBJ = 0x06             # Object *
ARG_LABEL = 0x02           # PCodeLabel *
LABEL_BLOCK = 0x04         # PCodeLabel: PCodeBlock *
OPCODEINFO = 0x6B52EC      # {char *name; ...; u8 class at +9; ...}
OPCODEINFO_SIZE = 0x16
OPCODEINFO_CLASS = 0x09
PC_FLAGS = 0x0C            # u32: 0x20002 load, 0x40004 store
PC_FLAGS2 = 0x10           # u32: 0x100000 the record form (addi.)
PC_ALIAS = 0x1C            # Alias *: what a load or store touches
ALIAS_OBJ = 0x10           # Alias: Object *
ALIAS_OFFSET = 0x14        # s32
ALIAS_SIZE = 0x18          # s32
ALIAS_INDEX = 0x28         # s32
ALIAS_KIND = 0x2C          # u8: 0 object+offset:size, 1 a whole object, 2 a set of aliases
WORST_CASE_ALIAS = 0x715C54  # Alias *: the set that may be anything

# The instruction scheduler (Scheduler.c)
CODEGEN = 0x468750               # the function's Object is at [[esp+4]+4]
SCHEDULEINSTRUCTIONS = 0x5995C0  # (Boolean after_colouring): the flag is at [esp+4]
SCHEDULEBLOCK = 0x599740         # (PCodeBlock *block): at [esp+4]
ADDSUCCESSOR = 0x599E90          # (DGNode *earlier, DGNode *later, ...): [esp] is the caller
SCHED_GRAPH_DONE = 0x599817      # in scheduleblock: the graph is built, ebp is the first node
SCHED_PICKED = 0x599863          # after selectinstruction: eax is the node, u16 [esp+8] the cycle
SCHED_LATENCY_SET = 0x59978E     # in scheduleblock: eax is the latency of the PCode in esi
# In selectinstruction, after the two calls of the machine's "can this start now" test:
SCHED_ISSUE_FIRST = 0x59994F     # eax is the answer for the node in edi
SCHED_ISSUE_REST = 0x5999C1      # eax is the answer for the node in esi
SCHED_BREAKS = (SCHEDULEINSTRUCTIONS, SCHEDULEBLOCK, ADDSUCCESSOR, SCHED_GRAPH_DONE, SCHED_PICKED,
                SCHED_ISSUE_FIRST, SCHED_ISSUE_REST)
SCHED_MAXHEIGHT = 0x6E70DC       # u16: the critical path of the block
SCHED_CLASS_RULE = 0x710394      # s32: not zero when the opcode class breaks the last tie
MACHINEINFO = 0x6E70D8           # MachineInfo *: s32 at +0 is the number of picks per cycle
DG_SIZE = 0x1A      # DGNode
DG_NEXT = 0x00      # DGNode *: the next in program order
DG_SUCC = 0x08      # DGSuccessor *
DG_INSTR = 0x0C     # PCode *
DG_LATENCY = 0x10   # u16
DG_EARLIEST = 0x12  # u16: the first cycle it may start in
DG_LATEST = 0x14    # u16: the critical path minus the height
DG_HEIGHT = 0x16    # u16
DG_NPRED = 0x18     # u16: predecessors that are not picked yet
DGS_NEXT = 0x00     # DGSuccessor
DGS_NODE = 0x04
DGS_LATENCY = 0x08  # u16
# The optimizer's own log of its intermediate code. The release compiler still
# holds the code that writes it; only the switch is never set.
IRO_LOG_ENABLE = 0x725E5C     # u8: the switch
IRO_INIT_TEST = 0x577683      # in the per-file set-up: "if (...) open the log", normally not taken
IRO_INIT_OPEN_LOG = 0x5776E0  # the call that opens the log, then back to the set-up
IRO_LOG_FOPEN = 0x5ED52B      # in the open: the file name (0x100 bytes) is at [esp], fopen is next
IRO_OPTIMIZER = 0x5776F0      # IRO_Optimizer(Object *function, ...): at [esp+4]
IRO_DUMP_ALL = 0x70F24D       # u8: write the whole code after each phase

# The inliner (CInline.c)
INLINE_FUNCTION = 0x5458E0      # expand(Object *function, Statement *): at [esp+4]
INLINE_TOTAL = 0x5459A6         # eax is the size of the caller with everything expanded
INLINE_CHECK = 0x54A670         # may this call be expanded: the call's ENode is at [esp+8]
INLINE_SIZE = 0x54A85C          # eax is the callee's size, esi its InlineData, ebp its Object
INLINE_ANSWER = 0x546766        # the check returned to its only caller: al is the answer
INLINE_BREAKS = (INLINE_FUNCTION, INLINE_TOTAL, INLINE_CHECK, INLINE_SIZE, INLINE_ANSWER)
INLINE_LIMIT = 0x6E2C96         # s32: inline_max_size, maybe halved for this caller
INLINE_MAX_SIZE = 0x70F19A      # s32: the pragmas as they are at the end of the file
INLINE_MAX_TOTAL_SIZE = 0x70F19E
INLINE_DEPTH = 0x6E2DC2         # s16: 0 for the calls written in the function itself
INLINE_CALLER = 0x6E2C90        # Object *
NODE_FUNCREF = 0x10             # ENode of a call: ENode * of the function
NODE_OBJREF = 0x10              # ENode of a function's name: Object *
OBJ_DATATYPE = 0x02             # u8: 3 a function, 4 a virtual function, 6 an alias
OBJ_TYPE = 0x10                 # Type *
FUNCTYPE_FLAGS = 0x16           # u32: with this bit the compiler never looks for a body
FUNCTYPE_NO_BODY = 0x200
OBJ_ALIAS = 0x40
OBJ_INLINE_DATA = 0x40          # InlineData *
INLINE_CALLS = 0x00             # InlineData: the list of what the function refers to
INLINE_OWN = 0x08               # u32: its size without the calls
CALLS_COUNT = 0x14              # u32
CALLS_ARRAY = 0x1A              # {Object *; u8 kind, 1 is a function; ...; u16 calls at +6}[]

# The caller of addsuccessor tells the kind of the dependence.
SCHED_EDGE_KINDS = {0x599B80: "after", 0x599BE1: "serial", 0x599C20: "serial",
                    0x599C47: "branch", 0x599CB2: "mem-war", 0x599D70: "mem-raw",
                    0x599D80: "mem-waw", 0x599DD1: "raw", 0x599E07: "waw", 0x599E5E: "war"}

# Win32
DEBUG_ONLY_THIS_PROCESS = 0x2
BELOW_NORMAL_PRIORITY_CLASS = 0x4000
IDLE_PRIORITY_CLASS = 0x40
STARTF_USESTDHANDLES = 0x100
WAIT_SLICE_MS = 200
DBG_CONTINUE = 0x00010002
DBG_EXCEPTION_NOT_HANDLED = 0x80010001
EXCEPTION_DEBUG_EVENT = 1
CREATE_THREAD_DEBUG_EVENT = 2
CREATE_PROCESS_DEBUG_EVENT = 3
EXIT_THREAD_DEBUG_EVENT = 4
EXIT_PROCESS_DEBUG_EVENT = 5
LOAD_DLL_DEBUG_EVENT = 6
# A 64-bit debugger sees the breakpoints and single steps of 32-bit code under these codes.
STATUS_BREAKPOINT = 0x80000003
STATUS_SINGLE_STEP = 0x80000004
STATUS_WX86_SINGLE_STEP = 0x4000001E
STATUS_WX86_BREAKPOINT = 0x4000001F
WOW64_CONTEXT_CONTROL_INTEGER = 0x10000 | 0x1 | 0x2
TRAP_FLAG = 0x100


class STARTUPINFOW(ctypes.Structure):
    _fields_ = [("cb", wintypes.DWORD), ("lpReserved", wintypes.LPWSTR),
                ("lpDesktop", wintypes.LPWSTR), ("lpTitle", wintypes.LPWSTR),
                ("dwX", wintypes.DWORD), ("dwY", wintypes.DWORD),
                ("dwXSize", wintypes.DWORD), ("dwYSize", wintypes.DWORD),
                ("dwXCountChars", wintypes.DWORD), ("dwYCountChars", wintypes.DWORD),
                ("dwFillAttribute", wintypes.DWORD), ("dwFlags", wintypes.DWORD),
                ("wShowWindow", wintypes.WORD), ("cbReserved2", wintypes.WORD),
                ("lpReserved2", ctypes.c_void_p), ("hStdInput", wintypes.HANDLE),
                ("hStdOutput", wintypes.HANDLE), ("hStdError", wintypes.HANDLE)]


class PROCESS_INFORMATION(ctypes.Structure):
    _fields_ = [("hProcess", wintypes.HANDLE), ("hThread", wintypes.HANDLE),
                ("dwProcessId", wintypes.DWORD), ("dwThreadId", wintypes.DWORD)]


class EXCEPTION_RECORD(ctypes.Structure):
    _fields_ = [("ExceptionCode", wintypes.DWORD), ("ExceptionFlags", wintypes.DWORD),
                ("ExceptionRecord", ctypes.c_void_p), ("ExceptionAddress", ctypes.c_void_p),
                ("NumberParameters", wintypes.DWORD),
                ("ExceptionInformation", ctypes.c_size_t * 15)]


class EXCEPTION_DEBUG_INFO(ctypes.Structure):
    _fields_ = [("ExceptionRecord", EXCEPTION_RECORD), ("dwFirstChance", wintypes.DWORD)]


class CREATE_THREAD_DEBUG_INFO(ctypes.Structure):
    _fields_ = [("hThread", wintypes.HANDLE), ("lpThreadLocalBase", ctypes.c_void_p),
                ("lpStartAddress", ctypes.c_void_p)]


class CREATE_PROCESS_DEBUG_INFO(ctypes.Structure):
    _fields_ = [("hFile", wintypes.HANDLE), ("hProcess", wintypes.HANDLE),
                ("hThread", wintypes.HANDLE), ("lpBaseOfImage", ctypes.c_void_p),
                ("dwDebugInfoFileOffset", wintypes.DWORD), ("nDebugInfoSize", wintypes.DWORD),
                ("lpThreadLocalBase", ctypes.c_void_p), ("lpStartAddress", ctypes.c_void_p),
                ("lpImageName", ctypes.c_void_p), ("fUnicode", wintypes.WORD)]


class EXIT_PROCESS_DEBUG_INFO(ctypes.Structure):
    _fields_ = [("dwExitCode", wintypes.DWORD)]


class LOAD_DLL_DEBUG_INFO(ctypes.Structure):
    _fields_ = [("hFile", wintypes.HANDLE), ("lpBaseOfDll", ctypes.c_void_p),
                ("dwDebugInfoFileOffset", wintypes.DWORD), ("nDebugInfoSize", wintypes.DWORD),
                ("lpImageName", ctypes.c_void_p), ("fUnicode", wintypes.WORD)]


class DEBUG_EVENT_UNION(ctypes.Union):
    _fields_ = [("Exception", EXCEPTION_DEBUG_INFO), ("CreateThread", CREATE_THREAD_DEBUG_INFO),
                ("CreateProcessInfo", CREATE_PROCESS_DEBUG_INFO),
                ("ExitProcess", EXIT_PROCESS_DEBUG_INFO), ("LoadDll", LOAD_DLL_DEBUG_INFO),
                ("pad", ctypes.c_byte * 160)]


class DEBUG_EVENT(ctypes.Structure):
    _fields_ = [("dwDebugEventCode", wintypes.DWORD), ("dwProcessId", wintypes.DWORD),
                ("dwThreadId", wintypes.DWORD), ("u", DEBUG_EVENT_UNION)]


class WOW64_CONTEXT(ctypes.Structure):
    _fields_ = [("ContextFlags", wintypes.DWORD),
                ("Dr0", wintypes.DWORD), ("Dr1", wintypes.DWORD), ("Dr2", wintypes.DWORD),
                ("Dr3", wintypes.DWORD), ("Dr6", wintypes.DWORD), ("Dr7", wintypes.DWORD),
                ("FloatSave", ctypes.c_byte * 112),
                ("SegGs", wintypes.DWORD), ("SegFs", wintypes.DWORD),
                ("SegEs", wintypes.DWORD), ("SegDs", wintypes.DWORD),
                ("Edi", wintypes.DWORD), ("Esi", wintypes.DWORD), ("Ebx", wintypes.DWORD),
                ("Edx", wintypes.DWORD), ("Ecx", wintypes.DWORD), ("Eax", wintypes.DWORD),
                ("Ebp", wintypes.DWORD), ("Eip", wintypes.DWORD), ("SegCs", wintypes.DWORD),
                ("EFlags", wintypes.DWORD), ("Esp", wintypes.DWORD), ("SegSs", wintypes.DWORD),
                ("ExtendedRegisters", ctypes.c_byte * 512)]


def _kernel32():
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    H, D, B, P = wintypes.HANDLE, wintypes.DWORD, wintypes.BOOL, ctypes.c_void_p
    k.CreateProcessW.argtypes = [wintypes.LPCWSTR, wintypes.LPWSTR, P, P, B, D, P,
                                 wintypes.LPCWSTR, ctypes.POINTER(STARTUPINFOW),
                                 ctypes.POINTER(PROCESS_INFORMATION)]
    k.WaitForDebugEvent.argtypes = [ctypes.POINTER(DEBUG_EVENT), D]
    k.ContinueDebugEvent.argtypes = [D, D, D]
    k.ReadProcessMemory.argtypes = [H, P, P, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
    k.WriteProcessMemory.argtypes = [H, P, P, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
    k.FlushInstructionCache.argtypes = [H, P, ctypes.c_size_t]
    k.Wow64GetThreadContext.argtypes = [H, ctypes.POINTER(WOW64_CONTEXT)]
    k.Wow64SetThreadContext.argtypes = [H, ctypes.POINTER(WOW64_CONTEXT)]
    k.TerminateProcess.argtypes = [H, wintypes.UINT]
    k.WaitForSingleObject.argtypes = [H, D]
    k.DebugActiveProcessStop.argtypes = [D]
    k.CloseHandle.argtypes = [H]
    k.GetCurrentProcess.restype = H
    k.GetPriorityClass.argtypes = [H]
    k.GetPriorityClass.restype = D
    k.VirtualAllocEx.argtypes = [H, P, ctypes.c_size_t, D, D]
    k.VirtualAllocEx.restype = P
    for f in (k.CreateProcessW, k.WaitForDebugEvent, k.ContinueDebugEvent, k.ReadProcessMemory,
              k.WriteProcessMemory, k.FlushInstructionCache, k.Wow64GetThreadContext,
              k.Wow64SetThreadContext, k.TerminateProcess, k.CloseHandle):
        f.restype = B
    return k


class TraceError(Exception):
    pass


class Debugger:
    """Runs one 32-bit program as a debugged child and stops it at breakpoints.

    run() calls on_break(address) each time the program reaches a breakpoint.
    The handler may read registers and memory, and may call stop() to end the
    run early. The child never outlives run(): it is killed on every way out."""

    starting = threading.Lock()

    def __init__(self, args: List[str], cwd: str, log_path: str, timeout: float = TIMEOUT):
        self.k = _kernel32()
        self.args, self.cwd, self.log_path, self.timeout = args, cwd, log_path, timeout
        self.process = None
        self.threads: Dict[int, int] = {}
        self.thread = None      # the thread of the current stop
        self.delta = 0          # real image base minus IMAGE_BASE
        self.breaks: Dict[int, bytes] = {}
        self.stepping: Dict[int, int] = {}  # thread id -> breakpoint to put back
        self.stopped = False
        self.exit_code: Optional[int] = None
        self.pending: Optional[tuple] = None  # the debug event the child is stopped in
        self.jump_to: Optional[int] = None

    # Memory and registers. Addresses are the ones of an image at IMAGE_BASE.
    def read(self, addr: int, size: int) -> bytes:
        buf = ctypes.create_string_buffer(size)
        got = ctypes.c_size_t()
        if not self.k.ReadProcessMemory(self.process, addr, buf, size, ctypes.byref(got)) \
                or got.value != size:
            raise TraceError(f"cannot read {size} bytes at {addr:#x}")
        return buf.raw

    def write(self, addr: int, data: bytes) -> None:
        got = ctypes.c_size_t()
        if not self.k.WriteProcessMemory(self.process, addr, data, len(data), ctypes.byref(got)):
            raise TraceError(f"cannot write at {addr:#x}")
        self.k.FlushInstructionCache(self.process, addr, len(data))

    def u8(self, addr: int) -> int:
        return self.read(addr, 1)[0]

    def u16(self, addr: int) -> int:
        return struct.unpack("<H", self.read(addr, 2))[0]

    def u32(self, addr: int) -> int:
        return struct.unpack("<I", self.read(addr, 4))[0]

    def cstr(self, addr: int, limit: int = 256) -> Optional[str]:
        out = b""
        # In small steps: the text may end just before an unmapped page.
        while len(out) < limit:
            try:
                chunk = self.read(addr + len(out), 32)
            except TraceError:
                try:
                    chunk = self.read(addr + len(out), 1)
                except TraceError:
                    return None
            if b"\0" in chunk:
                return (out + chunk.split(b"\0", 1)[0]).decode("latin-1")
            out += chunk
        return out.decode("latin-1")

    def context(self) -> WOW64_CONTEXT:
        ctx = WOW64_CONTEXT()
        ctx.ContextFlags = WOW64_CONTEXT_CONTROL_INTEGER
        if not self.k.Wow64GetThreadContext(self.thread, ctypes.byref(ctx)):
            raise TraceError(f"cannot read the registers (error {ctypes.get_last_error()})")
        return ctx

    def set_context(self, ctx: WOW64_CONTEXT) -> None:
        if not self.k.Wow64SetThreadContext(self.thread, ctypes.byref(ctx)):
            raise TraceError(f"cannot write the registers (error {ctypes.get_last_error()})")

    def add_break(self, addr: int) -> None:
        """May be called before run() and from the handler."""
        if addr in self.breaks:
            return
        self.breaks[addr] = b""
        if self.process:
            self.breaks[addr] = self.read(addr + self.delta, 1)
            self.write(addr + self.delta, b"\xCC")

    def remove_break(self, addr: int) -> None:
        """May be called from the handler, also for the breakpoint it handles."""
        old = self.breaks.pop(addr, b"")
        if old and self.process:
            self.write(addr + self.delta, old)

    def allocate(self, size: int) -> int:
        """New zeroed memory in the child; it goes away with the child."""
        # MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE
        addr = self.k.VirtualAllocEx(self.process, None, size, 0x3000, 0x04)
        if not addr or addr >= 1 << 32:
            raise TraceError("cannot allocate memory in the compiler")
        return addr

    def stop(self) -> None:
        self.stopped = True

    def jump(self, addr: int) -> None:
        """From the handler: go on at this address, not at the breakpoint's instruction."""
        self.jump_to = addr

    def _plant(self) -> None:
        for addr, want in ENTRY_BYTES.items():
            if self.read(addr + self.delta, len(want)) != want:
                raise TraceError("this is not the GC/3.0a5.2 compiler the addresses are for")
        for addr in self.breaks:
            self.breaks[addr] = self.read(addr + self.delta, 1)
            self.write(addr + self.delta, b"\xCC")

    def _start(self) -> None:
        si = STARTUPINFOW()
        si.cb = ctypes.sizeof(si)
        si.dwFlags = STARTF_USESTDHANDLES
        self._log = open(self.log_path, "wb")
        self._nul = open(os.devnull, "rb")
        si.hStdInput = msvcrt.get_osfhandle(self._nul.fileno())
        si.hStdOutput = si.hStdError = msvcrt.get_osfhandle(self._log.fileno())
        pi = PROCESS_INFORMATION()
        line = ctypes.create_unicode_buffer(subprocess.list2cmdline(self.args))
        # Started with `nice -n 19`, this script is idle, and the compiler is too.
        idle = self.k.GetPriorityClass(self.k.GetCurrentProcess()) == IDLE_PRIORITY_CLASS
        flags = DEBUG_ONLY_THIS_PROCESS | (IDLE_PRIORITY_CLASS if idle
                                           else BELOW_NORMAL_PRIORITY_CLASS)
        # One start at a time: a compiler started by another thread would inherit these too.
        with Debugger.starting:
            for f in (self._log, self._nul):
                os.set_handle_inheritable(msvcrt.get_osfhandle(f.fileno()), True)
            started = self.k.CreateProcessW(None, line, None, None, True, flags, None, self.cwd,
                                            ctypes.byref(si), ctypes.byref(pi))
            error = ctypes.get_last_error()
            for f in (self._log, self._nul):
                os.set_handle_inheritable(msvcrt.get_osfhandle(f.fileno()), False)
        if not started:
            raise TraceError(f"cannot start the compiler (error {error})")
        self.process, self.pid = pi.hProcess, pi.dwProcessId
        self.threads[pi.dwThreadId] = pi.hThread

    def _kill(self) -> None:
        if self.process:
            if self.exit_code is None:
                self.k.TerminateProcess(self.process, 1)
                # A debugged process is gone only when its last events are answered.
                ev = DEBUG_EVENT()
                deadline = time.monotonic() + 5
                while self.k.WaitForSingleObject(self.process, 0) != 0 \
                        and time.monotonic() < deadline:
                    if self.pending:
                        self.k.ContinueDebugEvent(*self.pending, DBG_CONTINUE)
                        self.pending = None
                    if self.k.WaitForDebugEvent(ctypes.byref(ev), 50):
                        self.pending = (ev.dwProcessId, ev.dwThreadId)
                        if ev.dwDebugEventCode == LOAD_DLL_DEBUG_EVENT and ev.u.LoadDll.hFile:
                            self.k.CloseHandle(ev.u.LoadDll.hFile)
                self.k.DebugActiveProcessStop(self.pid)
            # Until it is gone it holds its files open.
            self.k.WaitForSingleObject(self.process, 5000)
            for h in set(self.threads.values()):
                self.k.CloseHandle(h)
            self.k.CloseHandle(self.process)
            self.process = None
        for f in (getattr(self, "_log", None), getattr(self, "_nul", None)):
            if f:
                f.close()

    def run(self, on_break) -> None:
        self._start()
        try:
            self._loop(on_break)
        finally:
            self._kill()

    def _loop(self, on_break) -> None:
        deadline = time.monotonic() + self.timeout
        ev = DEBUG_EVENT()
        while not self.stopped:
            if not self.k.WaitForDebugEvent(ctypes.byref(ev), WAIT_SLICE_MS):
                if time.monotonic() > deadline:
                    raise TraceError(f"the compiler ran longer than {self.timeout:.0f} s; killed")
                continue
            self.pending = (ev.dwProcessId, ev.dwThreadId)
            status = DBG_CONTINUE
            code = ev.dwDebugEventCode
            if code == CREATE_PROCESS_DEBUG_EVENT:
                info = ev.u.CreateProcessInfo
                self.delta = (info.lpBaseOfImage or 0) - IMAGE_BASE
                # The handles of this event are closed by the system, except the file.
                if info.hFile:
                    self.k.CloseHandle(info.hFile)
                self._plant()
            elif code == CREATE_THREAD_DEBUG_EVENT:
                self.threads[ev.dwThreadId] = ev.u.CreateThread.hThread
            elif code == EXIT_THREAD_DEBUG_EVENT:
                self.threads.pop(ev.dwThreadId, None)
            elif code == LOAD_DLL_DEBUG_EVENT:
                if ev.u.LoadDll.hFile:
                    self.k.CloseHandle(ev.u.LoadDll.hFile)
            elif code == EXIT_PROCESS_DEBUG_EVENT:
                self.exit_code = ev.u.ExitProcess.dwExitCode
                self.k.ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, DBG_CONTINUE)
                self.pending = None
                return
            elif code == EXCEPTION_DEBUG_EVENT:
                status = self._exception(ev, on_break)
            if time.monotonic() > deadline:
                raise TraceError(f"the compiler ran longer than {self.timeout:.0f} s; killed")
            if self.stopped:
                return
            self.k.ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, status)
            self.pending = None

    def _exception(self, ev: DEBUG_EVENT, on_break) -> int:
        rec = ev.u.Exception.ExceptionRecord
        code = rec.ExceptionCode
        addr = (rec.ExceptionAddress or 0) - self.delta
        self.thread = self.threads.get(ev.dwThreadId)
        if code in (STATUS_WX86_BREAKPOINT, STATUS_BREAKPOINT):
            if addr not in self.breaks or not self.breaks[addr]:
                return DBG_CONTINUE  # the loader's own breakpoints at process start
            on_break(addr)
            if self.stopped:
                return DBG_CONTINUE
            if self.jump_to is not None:
                ctx = self.context()
                ctx.Eip, self.jump_to = self.jump_to + self.delta, None
                self.set_context(ctx)
                return DBG_CONTINUE
            ctx = self.context()
            ctx.Eip = addr + self.delta
            if addr in self.breaks:
                # Run the real instruction alone, then put the breakpoint back.
                self.write(addr + self.delta, self.breaks[addr])
                ctx.EFlags |= TRAP_FLAG
                self.stepping[ev.dwThreadId] = addr
            self.set_context(ctx)
            return DBG_CONTINUE
        if code in (STATUS_WX86_SINGLE_STEP, STATUS_SINGLE_STEP) and ev.dwThreadId in self.stepping:
            addr = self.stepping.pop(ev.dwThreadId)
            if addr in self.breaks:
                self.write(addr + self.delta, b"\xCC")
            return DBG_CONTINUE
        return DBG_EXCEPTION_NOT_HANDLED  # the compiler's own exception handling


def traced_command(unit: str, src: Optional[str], outdir: str) -> List[str]:
    """The unit's compiler call without the compile cache and sjiswrap."""
    args = match.compile_command(unit)
    while args and "mwcceppc" not in args[0]:
        args.pop(0)
    if not args or "3.0a5.2" not in args[0].replace("\\", "/"):
        sys.exit("this unit is not built with GC/3.0a5.2; the addresses are known for that compiler only")
    args[0] = os.path.normpath(os.path.join(match.ROOT, args[0]))
    source = os.path.abspath(src) if src else match.source_path(unit)
    with open(source, "rb") as f:
        if any(b > 0x7F for b in f.read()):
            # sjiswrap would convert the text. Registers do not depend on it.
            print("note: the source has non-ASCII text; without sjiswrap its strings may differ",
                  file=sys.stderr)
    local = "src/" + os.path.dirname(unit)
    return [*args, "-i", local, "-c", source, "-o", outdir]


def split_mangled(name: str):
    """A mangled name -> (plain name, [classes]); None when it is not one."""
    at = name.find("__", 1)
    while at > 0:
        rest = name[at + 2:]
        if re.match(r"Q\d|\d|F", rest):
            break
        at = name.find("__", at + 1)
    if at <= 0:
        return None
    plain, classes = name[:at], []
    count = 1
    if rest.startswith("Q"):
        count, rest = int(rest[1]), rest[2:]
    elif rest.startswith("F"):
        count = 0
    for _ in range(count):
        m = re.match(r"\d+", rest)
        if not m:
            return None
        size = int(m.group())
        classes.append(rest[m.end():m.end() + size])
        rest = rest[m.end() + size:]
    return plain, classes


def name_matches(want: str, plain: str, qualified: str) -> bool:
    if want in (plain, qualified) or qualified.endswith("::" + want):
        return True
    parts = split_mangled(want)
    if not parts or parts[0] != plain:
        return False
    have = [c.split("<")[0] for c in qualified.split("::")[:-1]]
    return have == [c.split("<")[0] for c in parts[1]]


class Tracer:
    """Collects the allocator's state for one function of the unit."""

    def __init__(self, dbg: Debugger, want: Optional[str], nth: int, every: bool = False):
        self.dbg, self.want, self.nth, self.every = dbg, want, nth, every
        self.functions: List[str] = []
        self.hits = 0
        self.active = False
        self.traces: List[dict] = []  # {"function", "passes", "pcode"} per traced function
        self.cost_picks: List[int] = []
        self.names: Dict[int, Optional[str]] = {}
        self.opnames: Dict[int, str] = {}

    def object_name(self, obj: int) -> Optional[str]:
        if obj not in self.names:
            name = None
            if obj:
                try:
                    node = self.dbg.u32(obj + OBJ_NAME)
                    name = self.dbg.cstr(node + HASHNAME_TEXT) if node else None
                except TraceError:
                    pass
            self.names[obj] = name
        return self.names[obj]

    def qualified_name(self, obj: int) -> str:
        """Class::function, from the name spaces around the function."""
        dbg = self.dbg
        parts = [self.object_name(obj) or "?"]
        try:
            space = dbg.u32(obj + OBJ_NSPACE)
            while space and len(parts) < 16:
                node = dbg.u32(space + NSPACE_NAME)
                text = dbg.cstr(node + HASHNAME_TEXT) if node else None
                if text:
                    parts.append(text)
                space = dbg.u32(space + NSPACE_PARENT)
        except TraceError:
            pass
        return "::".join(reversed(parts))

    def on_break(self, addr: int) -> None:
        dbg = self.dbg
        if addr == COLORINSTRUCTIONS:
            if self.active and not self.every:  # the next function: the traced one is complete
                dbg.stop()
                return
            obj = dbg.u32(dbg.context().Esp + 4)
            plain, qualified = self.object_name(obj) or "?", self.qualified_name(obj)
            self.functions.append(qualified)
            if self.want and name_matches(self.want, plain, qualified):
                self.hits += 1
            if self.every or (self.want and self.hits == self.nth and not self.traces):
                self.active = True
                self.traces.append({"function": qualified, "number": len(self.functions),
                                    "passes": [], "pcode": self.read_pcode()})
        elif not self.active:
            return
        elif addr == SIMPLIFY_COST_PICK:
            self.cost_picks.append((dbg.context().Edi - dbg.u32(IG_NODES)) // IG_SIZE)
        elif addr == COLORGRAPH_RET:
            ctx = dbg.context()
            p = self.read_pass(dbg.u32(ctx.Esp + 4), ctx.Eax)
            # Spill code adds instructions and registers, so each pass reads its own.
            first_def, seen = pcode_registers(self.read_pcode(), p["class"])
            for v, node in p["nodes"].items():
                node["def"] = first_def.get(v)
                node["unused"] = v not in seen
            self.traces[-1]["passes"].append(p)
            self.cost_picks = []

    def read_pcode(self) -> List[object]:
        """The function's instructions before colouring: block labels and [name, args]."""
        dbg = self.dbg
        lines: List[object] = []
        blocks = self.block_numbers()
        for block, count in blocks.items():
            lines.append(f"B{count}:")
            pc = dbg.u32(block + BLOCK_FIRST)
            while pc:
                line, raw = self.read_instruction(pc, blocks)
                lines.append(line)
                pc = struct.unpack_from("<I", raw, PC_NEXT)[0]
        return lines

    def block_numbers(self) -> Dict[int, int]:
        """The address of each basic block of the function -> its number."""
        blocks, block = {}, self.dbg.u32(PCBASICBLOCKS)
        while block and len(blocks) < 100000:
            blocks[block] = len(blocks)
            block = self.dbg.u32(block + BLOCK_NEXT)
        return blocks

    def read_instruction(self, pc: int, blocks: Dict[int, int]):
        """One PCode -> ([name, args], its first bytes)."""
        dbg = self.dbg
        raw = dbg.read(pc, PC_ARGS)
        op, argc = struct.unpack_from("<Hh", raw, PC_OP)
        if op not in self.opnames:
            text = dbg.cstr(dbg.u32(OPCODEINFO + OPCODEINFO_SIZE * op), 16)
            self.opnames[op] = (text or f"op{op}").lower()
        args = []
        data = dbg.read(pc + PC_ARGS, ARG_SIZE * argc) if argc > 0 else b""
        for i in range(max(argc, 0)):
            a = data[i * ARG_SIZE:(i + 1) * ARG_SIZE]
            kind = a[ARG_KIND]
            if kind == 0:
                effect, reg = struct.unpack_from("<Hh", a, ARG_EFFECT)
                args.append([0, a[ARG_CLASS], reg, effect])
            elif kind == 2:
                args.append([2, struct.unpack_from("<i", a, ARG_IMM)[0]])
            elif kind in (3, 4):
                imm, obj = struct.unpack_from("<iI", a, ARG_IMM)
                args.append([kind, imm, self.object_name(obj)])
            elif kind == 6:
                label, = struct.unpack_from("<I", a, ARG_LABEL)
                args.append([6, blocks.get(dbg.u32(label + LABEL_BLOCK), -1)])
            else:
                args.append([kind])
        return [self.opnames[op], args], raw

    def read_pass(self, stack_top: int, result: int) -> dict:
        """The interference graph and the colouring, read as colorgraph returns."""
        dbg = self.dbg
        rclass = dbg.u8(COLORING_CLASS)
        n_real = dbg.u32(N_REAL_REGISTERS + 4 * rclass)
        used = dbg.u32(USED_VIRTUAL_REGISTERS + 4 * rclass)
        base = dbg.u32(IG_NODES)
        raw = dbg.read(base, used * IG_SIZE)
        reserved = dbg.read(RESERVED_REGISTERS + 32 * rclass, min(n_real, 32))
        table = dbg.u32(COALESCE_TABLE)
        parents = struct.unpack(f"<{used}H", dbg.read(table, 2 * used)) if table else ()
        nodes = {}
        for v in range(used):
            at = v * IG_SIZE
            obj, = struct.unpack_from("<I", raw, at + IG_OBJ)
            cost, = struct.unpack_from("<i", raw, at + IG_COST)
            reg, flags, left = struct.unpack_from("<hHh", raw, at + IG_REG)
            # Each edge is on the lists of both of its ends.
            neighbours, edge = [], struct.unpack_from("<I", raw, at + IG_EDGES)[0]
            while edge and len(neighbours) < 100000:
                next_lo, next_hi, lo, hi = struct.unpack("<IIHH", dbg.read(edge + EDGE_NEXT_LO, 12))
                if v < hi:
                    neighbours.append(hi)
                    edge = next_lo
                else:
                    neighbours.append(lo)
                    edge = next_hi
            if v < n_real:  # a virtual register lists its physical neighbours itself
                continue
            node = {"cost": cost, "reg": reg, "flags": flags, "degree_left": left,
                    "var": self.object_name(obj), "neighbours": sorted(set(neighbours))}
            if flags & FLAG_COALESCED and parents:
                root, steps = v, 0
                while parents[root] != root and parents[root] < used and steps < 1000:
                    root, steps = parents[root], steps + 1
                node["coalesced_into"] = root
            nodes[v] = node
        order, node = [], stack_top
        while node and len(order) <= used:
            order.append((node - base) // IG_SIZE)
            node = dbg.u32(node + IG_NEXT)
        return {"class": rclass, "n_real": n_real, "used": used,
                "available": [r for r, b in enumerate(reserved) if not b], "order": order,
                "cost_picks": sorted(self.cost_picks), "result": result & 0xFF, "nodes": nodes}


class SchedTracer(Tracer):
    """Collects what the instruction scheduler did with one function, or with all."""

    def __init__(self, dbg: Debugger, want: Optional[str], nth: int, every: bool = False):
        super().__init__(dbg, want, nth, every)
        self.blocks: Dict[int, int] = {}
        self.block: Optional[dict] = None
        self.index: Dict[int, int] = {}   # DGNode address -> position on entry
        self.edges: Dict[tuple, set] = {}
        self.can_issue: Dict[int, bool] = {}  # DGNode address -> the machine lets it start now

    def on_break(self, addr: int) -> None:
        dbg = self.dbg
        if addr == CODEGEN:
            if self.active and not self.every:
                dbg.stop()
                return
            arg = dbg.u32(dbg.context().Esp + 4)
            obj = dbg.u32(arg + 4) if arg else 0
            plain, qualified = self.object_name(obj) or "?", self.qualified_name(obj)
            self.functions.append(qualified)
            if self.want and name_matches(self.want, plain, qualified):
                self.hits += 1
            if self.every or (self.want and self.hits == self.nth and not self.traces):
                self.active = True
                self.traces.append({"function": qualified, "number": len(self.functions),
                                    "runs": []})
                for a in SCHED_BREAKS:  # only now: they are reached very often
                    dbg.add_break(a)
        elif not self.active:
            return
        elif addr == SCHEDULEINSTRUCTIONS:
            self.blocks = self.block_numbers()
            machine = dbg.u32(MACHINEINFO)
            self.traces[-1]["runs"].append({
                "after_colouring": dbg.u8(dbg.context().Esp + 4),
                "width": dbg.u32(machine) if machine else 0, "blocks": []})
        elif addr == SCHEDULEBLOCK:
            number = self.blocks.get(dbg.u32(dbg.context().Esp + 4), -1)
            self.block = {"block": number, "nodes": [], "picks": []}
            self.traces[-1]["runs"][-1]["blocks"].append(self.block)
            self.edges, self.index, self.can_issue = {}, {}, {}
        elif self.block is None:
            return
        elif addr in (SCHED_ISSUE_FIRST, SCHED_ISSUE_REST):
            ctx = dbg.context()
            self.can_issue[ctx.Edi if addr == SCHED_ISSUE_FIRST else ctx.Esi] = bool(ctx.Eax)
        elif addr == ADDSUCCESSOR:
            esp = dbg.context().Esp
            caller, earlier, later = struct.unpack("<III", dbg.read(esp, 12))
            kind = SCHED_EDGE_KINDS.get(caller, f"?{caller:#x}")
            self.edges.setdefault((earlier, later), set()).add(kind)
        elif addr == SCHED_GRAPH_DONE:
            self.read_graph(dbg.context().Ebp)
        elif addr == SCHED_PICKED:
            ctx = dbg.context()
            if ctx.Eax:
                self.read_pick(ctx.Eax, dbg.u16(ctx.Esp + 8))
            self.can_issue = {}

    def node_list(self, head: int) -> List[tuple]:
        """(address, fields) of the dependence nodes that are still on the list."""
        out, node = [], head
        while node and len(out) < 100000:
            raw = self.dbg.read(node, DG_SIZE)
            succ, instr = struct.unpack_from("<II", raw, DG_SUCC)
            latency, earliest, latest, height, npred = struct.unpack_from("<5H", raw, DG_LATENCY)
            out.append((node, {"succ": succ, "instr": instr, "lat": latency, "earliest": earliest,
                               "latest": latest, "height": height, "npred": npred}))
            node, = struct.unpack_from("<I", raw, DG_NEXT)
        return out

    def successors(self, first: int) -> List[tuple]:
        out, edge = [], first
        while edge and len(out) < 100000:
            nxt, node, latency = struct.unpack("<IIH", self.dbg.read(edge, 10))
            out.append((node, latency))
            edge = nxt
        return out

    def alias_text(self, alias: int) -> Optional[str]:
        """What a load or store touches, as the scheduler's alias test sees it."""
        dbg = self.dbg
        if not alias:
            return None
        try:
            if alias == dbg.u32(WORST_CASE_ALIAS):
                return "anything"
            kind = dbg.u8(alias + ALIAS_KIND)
            if kind == 2:
                return f"set {dbg.u32(alias + ALIAS_INDEX)}"
            obj, offset, size = struct.unpack("<Iii", dbg.read(alias + ALIAS_OBJ, 12))
            name = self.object_name(obj) or "?"
            return f"{name}+{offset}:{size}" if kind == 0 else f"{name}[*]"
        except TraceError:
            return None

    def read_graph(self, head: int) -> None:
        """The block as the scheduler received it, with the dependences it found."""
        dbg, nodes = self.dbg, self.node_list(head)
        self.index = {addr: i for i, (addr, _) in enumerate(nodes)}
        for addr, d in nodes:
            line, raw = self.read_instruction(d["instr"], self.blocks)
            flags, flags2 = struct.unpack_from("<II", raw, PC_FLAGS)
            op, = struct.unpack_from("<H", raw, PC_OP)
            alias = None
            if flags & 0x60006:
                alias = self.alias_text(struct.unpack_from("<I", raw, PC_ALIAS)[0])
            succ = [[self.index.get(to, -1), latency, sorted(self.edges.get((addr, to), ()))]
                    for to, latency in self.successors(d["succ"])]
            self.block["nodes"].append({
                "instr": line, "alias": alias, "lat": d["lat"], "height": d["height"],
                "latest": d["latest"], "npred": d["npred"], "succ": succ,
                "load": bool(flags & 0x20002), "store": bool(flags & 0x40004),
                "op": op, "flags": flags, "flags2": flags2,
                "opclass": dbg.u8(OPCODEINFO + OPCODEINFO_SIZE * op + OPCODEINFO_CLASS)})
        self.block["maxheight"] = dbg.u16(SCHED_MAXHEIGHT)

    def read_pick(self, picked: int, cycle: int) -> None:
        """The ready list at the moment of a pick: [position, late, unblocks, height].

        "held" are the ones with nothing to wait for that the machine model did
        not let start in this cycle (its units are taken)."""
        ready, held = [], []
        for addr, d in self.node_list(self.dbg.context().Ebp):
            if d["npred"] == 0 and d["earliest"] <= cycle:
                if not self.can_issue.get(addr, addr == picked):
                    held.append(self.index.get(addr, -1))
                    continue
                unblocks = sum(1 for to, _ in self.successors(d["succ"])
                               if self.dbg.u16(to + DG_NPRED) == 1)
                ready.append([self.index.get(addr, -1), d["latest"], unblocks, d["height"]])
        self.block["picks"].append({"cycle": cycle, "node": self.index.get(picked, -1),
                                    "ready": ready, "held": held,
                                    "class_rule": self.dbg.u32(SCHED_CLASS_RULE)})


class FrontTracer(Tracer):
    """Switches on the optimizer's own log and has it write one function in full."""

    def __init__(self, dbg: Debugger, want: Optional[str], nth: int, log_path: str):
        super().__init__(dbg, want, nth)
        self.log_path = log_path
        self.log_text = ""

    def on_break(self, addr: int) -> None:
        dbg = self.dbg
        if addr == IRO_INIT_TEST:
            dbg.write(IRO_LOG_ENABLE, b"\x01")
            dbg.jump(IRO_INIT_OPEN_LOG)
        elif addr == IRO_LOG_FOPEN:
            dbg.write(dbg.context().Esp, self.log_path.encode("mbcs") + b"\0")
        elif addr == IRO_OPTIMIZER:
            obj = dbg.u32(dbg.context().Esp + 4)
            plain, qualified = self.object_name(obj) or "?", self.qualified_name(obj)
            self.functions.append(qualified)
            wanted = False
            if self.want and name_matches(self.want, plain, qualified):
                self.hits += 1
                wanted = self.hits == self.nth
            if wanted:
                self.traces.append({"function": qualified, "plain": plain,
                                    "number": len(self.functions)})
            dbg.write(IRO_DUMP_ALL, b"\x01" if wanted else b"\0")


class InlineTracer(Tracer):
    """Collects the inliner's decisions, for one function or for the whole unit."""

    def __init__(self, dbg: Debugger, want: Optional[str], nth: int):
        super().__init__(dbg, want, nth, want is None)
        self.call: Optional[dict] = None
        self.kept: set = set()  # calls of the current function that are listed

    def on_break(self, addr: int) -> None:
        dbg, ctx = self.dbg, self.dbg.context()
        if addr == INLINE_FUNCTION:
            obj = dbg.u32(ctx.Esp + 4)
            plain, qualified = self.object_name(obj) or "?", self.qualified_name(obj)
            self.functions.append(qualified)
            self.kept.clear()
            self.active = self.every
            if self.want and name_matches(self.want, plain, qualified):
                self.hits += 1
                self.active = self.hits == self.nth
            if self.active:
                self.traces.append({"function": qualified, "number": len(self.functions),
                                    "max_size": dbg.u32(INLINE_MAX_SIZE),
                                    "max_total": dbg.u32(INLINE_MAX_TOTAL_SIZE),
                                    "total": None, "calls": []})
        elif not self.active:
            return
        elif addr == INLINE_TOTAL:
            self.traces[-1]["total"] = ctx.Eax  # the last one belongs to the final limit
        elif addr == INLINE_CHECK:
            node = dbg.u32(ctx.Esp + 8)
            obj = dbg.u32(dbg.u32(node + NODE_FUNCREF) + NODE_OBJREF)
            if dbg.u8(obj + OBJ_DATATYPE) == 6:
                obj = dbg.u32(obj + OBJ_ALIAS)
            self.call = {"callee": self.qualified_name(obj), "size": None, "parts": None,
                         "limit": dbg.u32(INLINE_LIMIT), "depth": dbg.u16(INLINE_DEPTH),
                         "node": node}
        elif self.call is None:
            return
        elif addr == INLINE_SIZE:
            self.call["size"] = ctx.Eax
            self.call["parts"] = self.parts(ctx.Esi)
        elif addr == INLINE_ANSWER:
            self.call["inlined"] = bool(ctx.Eax & 0xFF)
            # A call that stays is asked about again at every depth: keep the first time.
            key = (self.call["node"], self.call["callee"])
            if self.call["inlined"] or key not in self.kept:
                self.traces[-1]["calls"].append(self.call)
            self.kept.add(key)
            self.call = None

    def parts(self, data: int, seen: tuple = ()) -> dict:
        """The own size of an inlinable function, and the same for each call left in it."""
        dbg = self.dbg
        out = {"own": dbg.u32(data + INLINE_OWN), "calls": []}
        refs = dbg.u32(data + INLINE_CALLS)
        for i in range(dbg.u32(refs + CALLS_COUNT) if refs else 0):
            obj, kind, _, count = struct.unpack("<IBBH", dbg.read(refs + CALLS_ARRAY + 8 * i, 8))
            if kind != 1 or not count or dbg.u8(obj + OBJ_DATATYPE) not in (3, 4):
                continue
            if dbg.u32(dbg.u32(obj + OBJ_TYPE) + FUNCTYPE_FLAGS) & FUNCTYPE_NO_BODY:
                continue
            body = dbg.u32(obj + OBJ_INLINE_DATA)
            if body and obj not in seen:
                out["calls"].append([self.qualified_name(obj), count,
                                     self.parts(body, (*seen, obj))])
        return out


def run_trace(unit: str, function: Optional[str], nth: int = 1, src: Optional[str] = None,
              every: bool = False, sched: bool = False, front: bool = False,
              inline: bool = False) -> Tracer:
    """Compiles the unit and traces one function, or with every=True all of them."""
    with tempfile.TemporaryDirectory(prefix="mwtrace_") as tmp:
        log = os.path.join(tmp, "compiler.log")
        dbg = Debugger(traced_command(unit, src, tmp), match.ROOT, log)
        if front:
            iro_log = os.path.join(tmp, "optimizer.log")
            if len(iro_log.encode("mbcs", "replace")) >= 0x100:
                sys.exit("the temporary folder's path is too long for the compiler's log name")
            tracer: Tracer = FrontTracer(dbg, function, nth, iro_log)
            for a in (IRO_INIT_TEST, IRO_LOG_FOPEN, IRO_OPTIMIZER):
                dbg.add_break(a)
        elif inline:
            tracer = InlineTracer(dbg, function, nth)
            for a in INLINE_BREAKS:
                dbg.add_break(a)
        elif sched:
            tracer = SchedTracer(dbg, function, nth, every)
            dbg.add_break(CODEGEN)
        else:
            tracer = Tracer(dbg, function, nth, every)
            dbg.add_break(COLORINSTRUCTIONS)
            if function or every:
                dbg.add_break(COLORGRAPH_RET)
                dbg.add_break(SIMPLIFY_COST_PICK)
        try:
            dbg.run(tracer.on_break)
        except TraceError as e:
            sys.exit(f"trace failed: {e}")
        if dbg.exit_code:
            with open(log, errors="replace") as f:
                sys.exit(f"the compiler failed (exit code {dbg.exit_code}):\n{f.read()[-2000:]}")
        if front and os.path.exists(tracer.log_path):  # the compiler closes it when it ends
            with open(tracer.log_path, encoding="latin-1") as f:
                tracer.log_text = f.read()
        return tracer


def arg_text(a: list) -> Optional[str]:
    if a[0] == 0:
        return f"{CLASS_PREFIX.get(a[1], '?')}{a[2]}"
    if a[0] == 2:
        return str(a[1])
    if a[0] in (3, 4):
        return (a[2] or "?") + (f"+{a[1]}" if a[1] else "")
    if a[0] == 6:
        return f"B{a[1]}"
    return None


def instruction_text(line: list) -> str:
    op, args = line
    out: List[str] = []
    run: List[list] = []  # physical registers in a row, as a call lists them: r3-r12

    def flush():
        if len(run) > 2:
            out.append(f"{arg_text(run[0])}-{arg_text(run[-1])}")
        else:
            out.extend(arg_text(a) for a in run)
        run.clear()

    for a in args:
        if a[0] == 0 and run and (a[1], a[2]) == (run[-1][1], run[-1][2] + 1):
            run.append(a)
            continue
        flush()
        if a[0] == 0:
            run.append(a)
        elif arg_text(a):
            out.append(arg_text(a))
    flush()
    return f"{op:<8}" + ", ".join(out)


def pcode_registers(pcode: List[object], rclass: int):
    """For one class: the instruction that first sets each register, and the registers in use."""
    first_def: Dict[int, str] = {}
    seen = set()
    for line in pcode:
        if isinstance(line, str):
            continue
        for a in line[1]:
            if a[0] == 0 and a[1] == rclass:
                seen.add(a[2])
                if a[3] & 2 and a[2] not in first_def:
                    first_def[a[2]] = re.sub(r"\s+", " ", instruction_text(line))
    return first_def, seen


def sweep_levels(p: dict) -> Dict[int, int]:
    """The simplify sweep of each node: sweeps go through the registers in rising order."""
    picks, level, levels, prev = set(p["cost_picks"]), 1, {}, -1
    for v in reversed(p["order"]):
        if v in picks or v < prev:
            level += 1
        levels[v] = level
        prev = -1 if v in picks else v
    return levels


def neighbour_text(p: dict, neighbours: List[int]) -> str:
    prefix, nodes = CLASS_PREFIX.get(p["class"], "?"), p["nodes"]
    runs: List[List[int]] = []
    for v in (v for v in neighbours if v < p["n_real"]):
        if runs and v == runs[-1][1] + 1:
            runs[-1][1] = v
        else:
            runs.append([v, v])
    out = [f"{prefix}{a}" if a == b else f"{prefix}{a}-{b}" for a, b in runs]
    for v in (v for v in neighbours if v >= p["n_real"]):
        merged = nodes.get(v, {}).get("flags", 0) & FLAG_COALESCED
        out.append(f"{prefix}{v}{'~' if merged else ''}")
    return " ".join(out)


def print_pass(number: int, p: dict) -> None:
    rclass, nodes = p["class"], p["nodes"]
    prefix = CLASS_PREFIX.get(rclass, "?")
    how = "coloured" if p["result"] else "SPILLED: spill code is added and the class is coloured again"
    print(f"== pass {number}, {CLASS_NAMES.get(rclass, rclass)}: virtual registers "
          f"{prefix}{p['n_real']}..{prefix}{p['used'] - 1}, {len(p['available'])} registers "
          f"to give, {how}")
    print(f"{'#':>3} {'lvl':>3} {'vreg':<6} {'->':<4} {'cost':>6} {'deg':>3}  {'flags':<10} "
          f"{'value':<32} neighbours")
    levels, picks = sweep_levels(p), set(p["cost_picks"])

    def value(v: int, node: dict) -> str:
        name, made = node.get("var") or "", node.get("def")
        if node.get("unused"):
            return f"{name} (in no instruction)".strip()
        return f"{name} = {made}".strip() if made and (not name or name.startswith("@")) else name

    for k, v in enumerate(p["order"], 1):
        node = nodes.get(v, {})
        flags = [text for bit, text in ((FLAG_SPILLED, "SPILL"), (FLAG_PAIR, "pair"),
                                        (FLAG_NOSPILL, "nospill"), (FLAG_COALESCED_INTO, "join"))
                 if node.get("flags", 0) & bit]
        if v in picks:
            flags.insert(0, "pick")
        reg = node.get("reg", -1)
        print(f"{k:>3} {levels.get(v, 0):>3} {prefix + str(v):<6} "
              f"{(prefix + str(reg)) if reg >= 0 else '-':<4} {node.get('cost', 0):>6} "
              f"{len(node.get('neighbours', [])):>3}  {','.join(flags):<10} "
              f"{value(v, node):<32} {neighbour_text(p, node.get('neighbours', []))}")
    merged = [(v, n) for v, n in sorted(nodes.items()) if n["flags"] & FLAG_COALESCED]
    if merged:
        print("merged by a register copy (they still count as neighbours):")
        for v, node in merged:
            print(f"    {prefix + str(v):<6} into {prefix + str(node.get('coalesced_into', -1)):<6} "
                  f"deg {len(node['neighbours']):>3}  {value(v, node)}")
    print()


def decide(block: dict, pick: dict):
    """Applies the scheduler's rules to a ready list -> (position chosen, the reason)."""
    nodes, cycle = block["nodes"], pick["cycle"]
    best, why = pick["ready"][0], "first ready"
    for cand in pick["ready"][1:]:
        due, best_due = cand[1] <= cycle, best[1] <= cycle
        if due != best_due:
            reason = "it is due now" if due else None
        elif cand[2] != best[2]:
            reason = f"it unblocks {cand[2]}, not {best[2]}" if cand[2] > best[2] else None
        elif cand[3] != best[3]:
            reason = f"height {cand[3]} over {best[3]}" if cand[3] > best[3] else None
        elif pick.get("class_rule") and nodes[cand[0]]["opclass"] != nodes[best[0]]["opclass"]:
            lower = nodes[cand[0]]["opclass"] < nodes[best[0]]["opclass"]
            reason = (f"opcode class {nodes[cand[0]]['opclass']} under "
                      f"{nodes[best[0]]['opclass']}") if lower else None
        else:
            reason = None
        if reason:
            why, best = f"beats #{best[0]}: {reason}", cand
    return best[0], why


def sched_text(node: dict) -> str:
    op, args = node["instr"]
    if len(args) > 12:  # a call lists every register it may change
        args = [a for a in args if a[0] != 0][:1]
    text = re.sub(r"\s+$", "", instruction_text([op, args]))
    return text + (f"  {{{node['alias']}}}" if node.get("alias") else "")


def print_sched(trace: dict, want_run: Optional[str], grep: Optional[str]) -> None:
    runs = trace["runs"]
    if not runs:
        print("the scheduler did not run for this function (it runs from optimization level 2 on)")
    for number, run in enumerate(runs, 1):
        when = "after" if run["after_colouring"] else "before"
        if want_run and want_run != when:
            continue
        shown = 0
        for block in run["blocks"]:
            nodes = block["nodes"]
            texts = [sched_text(n) for n in nodes]
            if not nodes or (grep and not any(re.search(grep, t) for t in texts)):
                continue
            shown += 1
            out = {p["node"]: k for k, p in enumerate(block["picks"])}
            waits: Dict[int, List[str]] = {}
            for i, n in enumerate(nodes):
                for to, _, kinds in n["succ"]:
                    waits.setdefault(to, []).append(f"#{i} {'/'.join(kinds) or '?'}")
            width = max(len(t) for t in texts)
            print(f"== run {number} of {len(runs)}, {when} colouring; block B{block['block']}: "
                  f"{len(nodes)} instructions, critical path {block.get('maxheight', '?')}, "
                  f"{run['width']} picks per cycle")
            print(f"{'in':>4} {'out':>4}  {'instruction':<{width}} {'lat':>3} {'hgt':>3} "
                  f"{'late':>4}  waits for")
            for i, (n, text) in enumerate(zip(nodes, texts)):
                print(f"{i:>4} {out.get(i, '-'):>4}  {text:<{width}} {n['lat']:>3} {n['height']:>3} "
                      f"{n['latest']:>4}  {', '.join(waits.get(i, []))}")
            print('picks: cycle, instruction, ready list as "#in late/unblocks/height", the rule')
            for p in block["picks"]:
                ready = " ".join(f"{'*' if r[0] == p['node'] else ''}#{r[0]} {r[1]}/{r[2]}/{r[3]}"
                                 for r in p["ready"])
                if p.get("held"):
                    ready += " held: " + " ".join(f"#{i}" for i in p["held"])
                if p["ready"]:
                    chosen, why = decide(block, p)
                    if chosen != p["node"]:
                        why = f"not explained: the rules give #{chosen}"
                else:
                    why = "not explained: the ready list is empty"
                text = texts[p["node"]] if 0 <= p["node"] < len(texts) else "?"
                print(f"  c{p['cycle']:<3} #{p['node']:<3} {text:<{width}} | {ready} | {why}")
            print("out order: " + " ".join(f"#{p['node']}" for p in block["picks"]))
            print()
        if not shown:
            print(f"run {number} of {len(runs)}, {when} colouring: no block to show")


def print_inline(trace: dict, full: bool, grep: Optional[str]) -> None:
    calls = [c for c in trace["calls"] if not grep or re.search(grep, c["callee"])]
    if grep and not calls:
        return
    total = "not measured" if trace["total"] is None else trace["total"]
    print(f"== {trace['function']}: expanded size {total} of {trace['max_total']}, "
          f"inline_max_size {trace['max_size']}")

    def tree(parts: dict, indent: int) -> None:
        for name, count, sub in parts["calls"]:
            print(f"{'':{indent}}{count} x {name}: own {sub['own']}")
            tree(sub, indent + 4)

    shown = set()
    for c in calls:
        size = "-" if c["size"] is None else str(c["size"])
        answer = "inlined" if c["inlined"] else ("call" if c["size"] is not None else "fixed")
        print(f"  depth {c['depth']}  {size:>6} / {c['limit']:<4} {answer:<8} {c['callee']}")
        if full and c["parts"] and c["callee"] not in shown:
            shown.add(c["callee"])
            print(f"{'':12}own {c['parts']['own']}")
            tree(c["parts"], 12)


def front_sections(text: str, number: int):
    """The log of optimizer run `number` -> [(phase, its notes, its dump lines)]."""
    lines = text.splitlines()
    starts = [i for i, l in enumerate(lines) if l.startswith("Starting function ")]
    if not 0 < number <= len(starts):
        return [], []
    end = starts[number] if number < len(starts) else len(lines)
    raw = lines[starts[number - 1]:end]
    sections, notes = [], []
    for l in raw[1:]:
        m = re.match(r"(?:Dumping|Optimizing) function \S+ ((?:after|before) .*?)(?: \(tick \d+\))?$", l)
        if m:
            sections.append((m.group(1), notes, []))
            notes = []
        elif not l.strip() or l.startswith(("-----", "*****", "Dumps for pass")):
            continue
        elif sections and (l.startswith((" ", "Flowgraph", "Succ =", "Pred =", "MustReach",
                                         "LoopDepth", "Dom:")) or re.match(r"\d+: ", l)):
            # "Nop" is a line a phase deleted; MustReach and Dom say nothing about the code.
            if not re.match(r"\s*\d+: Nop\b|MustReach|Dom:|Flowgraph$", l):
                sections[-1][2].append(l.rstrip())
        else:
            notes.append(l.strip())
    return sections, raw


def front_select(dump: List[str], grep: str) -> List[str]:
    """The flowgraph nodes of a dump that have a line matching the expression."""
    groups: List[List[str]] = []
    for l in dump:
        if l.startswith("Flowgraph node") or not groups:
            groups.append([])
        groups[-1].append(l)
    return [l for g in groups if any(re.search(grep, x) for x in g) for l in g]


def print_front(sections, full: bool, flags: bool, grep: Optional[str], context: int) -> None:
    from difflib import unified_diff

    prev: Optional[List[str]] = None
    quiet: List[str] = []

    def flush():
        if quiet:
            print(f"     no change in {len(quiet)} phase(s): "
                  + ", ".join(q.replace("after ", "").replace("IRO_", "") for q in quiet))
            quiet.clear()

    for number, (phase, notes, dump) in enumerate(sections):
        if not flags:
            dump = [re.sub(r"\s*<[^<>]*>", "", l) for l in dump]
        if grep:
            dump = front_select(dump, grep)
        if prev is not None and dump == prev:
            quiet.append(phase)
            continue
        flush()
        print(f"==== [{number}] {phase}")
        for note in notes if prev is not None else []:
            print(f"   note: {note}")
        if prev is None or full:
            print("\n".join(dump))
        else:
            for d in unified_diff(prev, dump, lineterm="", n=context):
                if not d.startswith(("---", "+++")):
                    print(d)
        prev = dump
    flush()


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("unit")
    ap.add_argument("function", nargs="?")
    ap.add_argument("--list", action="store_true", help="print the functions in compile order")
    ap.add_argument("--nth", type=int, default=1, help="which function of that name (from 1)")
    ap.add_argument("--src", help="compile this file with the unit's flags instead of the unit")
    ap.add_argument("--class", dest="rclass", default="all", choices=["gpr", "fpr", "all"],
                    help="print only the integer or only the float registers")
    ap.add_argument("--pcode", action="store_true", help="print the instructions before colouring")
    ap.add_argument("--json", help="also write the raw trace to this file")
    ap.add_argument("--sched", action="store_true", help="trace the instruction scheduler")
    ap.add_argument("--run", choices=["before", "after"],
                    help="--sched: only the run before or after colouring")
    ap.add_argument("--grep", metavar="RE",
                    help="--sched, --frontend: only the blocks with a line that matches; "
                         "--inline: only the callees that match")
    ap.add_argument("--frontend", action="store_true",
                    help="show the optimizer's intermediate code after each phase")
    ap.add_argument("--inline", action="store_true",
                    help="show the size of each inline candidate and the inliner's decision")
    ap.add_argument("--full", action="store_true",
                    help="--frontend: every changed phase in full, not as a diff; "
                         "--inline: what each size is made of")
    ap.add_argument("--flags", action="store_true", help="--frontend: keep the <flags> of the lines")
    ap.add_argument("--context", type=int, default=3, help="--frontend: lines around a change")
    ap.add_argument("--log", help="--frontend: also save the function's raw log to this file")
    args = ap.parse_args()
    if os.name != "nt":
        sys.exit("this tool uses the Win32 debug API and runs on Windows only")
    if not args.function and not args.list and not args.inline:
        ap.error("give a function, --list or --inline")
    unit = match.resolve_unit(args.unit)
    tracer = run_trace(unit, None if args.list else args.function, args.nth, args.src,
                       sched=args.sched and not args.list,
                       front=args.frontend and not args.list,
                       inline=args.inline and not args.list)
    if args.list:
        for i, name in enumerate(tracer.functions, 1):
            print(f"{i:4} {name}")
        return
    if not tracer.traces:
        print(f"{args.function}: found {tracer.hits} time(s) in this unit, --nth is {args.nth}. "
              "The unit holds:")
        print("  " + "\n  ".join(dict.fromkeys(tracer.functions)))
        sys.exit(1)
    if args.inline:
        for trace in tracer.traces:
            print_inline(trace, args.full, args.grep)
        return
    trace = tracer.traces[0]
    if args.frontend:
        print(f"{trace['function']} (optimizer run {trace['number']} of the unit)")
        sections, raw = front_sections(tracer.log_text, trace["number"])
        if args.log:
            with open(args.log, "w", encoding="utf-8", newline="\n") as f:
                f.write("\n".join(raw) + "\n")
        if not sections:
            sys.exit("the compiler wrote no log for it (is the optimizer on for this unit?)")
        print_front(sections, args.full, args.flags, args.grep, args.context)
        return
    print(f"{trace['function']} (function {trace['number']} of the unit in compile order)")
    if args.json:
        # mwcc_sched_sim.py compiles the unit again from these.
        trace.update(unit=unit, nth=args.nth, src=os.path.abspath(args.src) if args.src else None)
        with open(args.json, "w", encoding="utf-8", newline="\n") as f:
            json.dump(trace, f, indent=1)
    if args.sched:
        print_sched(trace, args.run, args.grep)
        return
    if args.pcode:
        print("instructions before colouring:")
        for line in trace["pcode"]:
            print(line if isinstance(line, str) else "    " + instruction_text(line))
        print()
    if not trace["passes"]:
        print("no colouring pass: the function needs no virtual register")
    for number, p in enumerate(trace["passes"], 1):
        if args.rclass in ("all", CLASS_NAMES.get(p["class"], "").lower()):
            print_pass(number, p)


if __name__ == "__main__":
    main()
