#!/usr/bin/env python3
"""Shows what the register allocator of CodeWarrior GC/3.0a5.2 did with one function.

Usage:
  python tools/mwcc_trace.py <unit> --list
  python tools/mwcc_trace.py <unit> <function> [--nth N] [--src FILE] [--class gpr|fpr|all]
                             [--pcode] [--json FILE]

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
               SIMPLIFY_COST_PICK: bytes.fromhex("66834f1402")}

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
PC_NEXT = 0x00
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
OPCODEINFO = 0x6B52EC      # {char *name; ...}
OPCODEINFO_SIZE = 0x16

# Win32
DEBUG_ONLY_THIS_PROCESS = 0x2
BELOW_NORMAL_PRIORITY_CLASS = 0x4000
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
        self.breaks[addr] = b""

    def stop(self) -> None:
        self.stopped = True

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
        for f in (self._log, self._nul):
            os.set_handle_inheritable(msvcrt.get_osfhandle(f.fileno()), True)
        si.hStdInput = msvcrt.get_osfhandle(self._nul.fileno())
        si.hStdOutput = si.hStdError = msvcrt.get_osfhandle(self._log.fileno())
        pi = PROCESS_INFORMATION()
        line = ctypes.create_unicode_buffer(subprocess.list2cmdline(self.args))
        flags = DEBUG_ONLY_THIS_PROCESS | BELOW_NORMAL_PRIORITY_CLASS
        if not self.k.CreateProcessW(None, line, None, None, True, flags, None, self.cwd,
                                     ctypes.byref(si), ctypes.byref(pi)):
            raise TraceError(f"cannot start the compiler (error {ctypes.get_last_error()})")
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
            # Run the real instruction alone, then put the breakpoint back.
            self.write(addr + self.delta, self.breaks[addr])
            ctx = self.context()
            ctx.Eip = addr + self.delta
            ctx.EFlags |= TRAP_FLAG
            self.set_context(ctx)
            self.stepping[ev.dwThreadId] = addr
            return DBG_CONTINUE
        if code in (STATUS_WX86_SINGLE_STEP, STATUS_SINGLE_STEP) and ev.dwThreadId in self.stepping:
            self.write(self.stepping.pop(ev.dwThreadId) + self.delta, b"\xCC")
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
        blocks, block = {}, dbg.u32(PCBASICBLOCKS)
        while block and len(blocks) < 100000:
            blocks[block] = len(blocks)
            block = dbg.u32(block + BLOCK_NEXT)
        for block, count in blocks.items():
            lines.append(f"B{count}:")
            pc = dbg.u32(block + BLOCK_FIRST)
            while pc:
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
                lines.append([self.opnames[op], args])
                pc = struct.unpack_from("<I", raw, PC_NEXT)[0]
        return lines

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


def run_trace(unit: str, function: Optional[str], nth: int = 1, src: Optional[str] = None,
              every: bool = False) -> Tracer:
    """Compiles the unit and traces one function, or with every=True all of them."""
    with tempfile.TemporaryDirectory(prefix="mwtrace_") as tmp:
        log = os.path.join(tmp, "compiler.log")
        dbg = Debugger(traced_command(unit, src, tmp), match.ROOT, log)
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
    args = ap.parse_args()
    if os.name != "nt":
        sys.exit("this tool uses the Win32 debug API and runs on Windows only")
    if not args.function and not args.list:
        ap.error("give a function, or --list")
    unit = match.resolve_unit(args.unit)
    tracer = run_trace(unit, None if args.list else args.function, args.nth, args.src)
    if args.list:
        for i, name in enumerate(tracer.functions, 1):
            print(f"{i:4} {name}")
        return
    if not tracer.traces:
        print(f"{args.function}: found {tracer.hits} time(s) in this unit, --nth is {args.nth}. "
              "The unit holds:")
        print("  " + "\n  ".join(dict.fromkeys(tracer.functions)))
        sys.exit(1)
    trace = tracer.traces[0]
    print(f"{trace['function']} (function {trace['number']} of the unit in compile order)")
    if args.json:
        with open(args.json, "w", encoding="utf-8", newline="\n") as f:
            json.dump(trace, f, indent=1)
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
