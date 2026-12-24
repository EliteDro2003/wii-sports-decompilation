#!/usr/bin/env python3
"""Shows what the register allocator of CodeWarrior GC/3.0a5.2 did with one function.

Usage:
  python tools/mwcc_trace.py <unit> --list
  python tools/mwcc_trace.py <unit> <function> [--nth N] [--src FILE]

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
OBJ_NAME = 0x0C               # Object: HashNameNode *name
HASHNAME_TEXT = 0x0A          # HashNameNode: char text[]
ENTRY_BYTES = {COLORINSTRUCTIONS: bytes.fromhex("5383ec08")}  # to check the compiler build

# Win32
DEBUG_ONLY_THIS_PROCESS = 0x2
BELOW_NORMAL_PRIORITY_CLASS = 0x4000
STARTF_USESTDHANDLES = 0x100
INFINITE_SLICE_MS = 200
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
            if not self.k.WaitForDebugEvent(ctypes.byref(ev), INFINITE_SLICE_MS):
                if time.monotonic() > deadline:
                    raise TraceError(f"the compiler ran longer than {self.timeout:.0f} s; killed")
                continue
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
                return
            elif code == EXCEPTION_DEBUG_EVENT:
                status = self._exception(ev, on_break)
            if time.monotonic() > deadline:
                raise TraceError(f"the compiler ran longer than {self.timeout:.0f} s; killed")
            if self.stopped:
                return
            self.k.ContinueDebugEvent(ev.dwProcessId, ev.dwThreadId, status)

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
            print("note: the source has non-ASCII text; without sjiswrap its strings may differ")
    local = "src/" + os.path.dirname(unit)
    return [*args, "-i", local, "-c", source, "-o", outdir]


class Tracer:
    def __init__(self, dbg: Debugger, want: Optional[str], nth: int):
        self.dbg, self.want, self.nth = dbg, want, nth
        self.functions: List[str] = []
        self.hits = 0
        self.active = False

    def object_name(self, obj: int) -> Optional[str]:
        if not obj:
            return None
        try:
            node = self.dbg.u32(obj + OBJ_NAME)
            return self.dbg.cstr(node + HASHNAME_TEXT) if node else None
        except TraceError:
            return None

    def on_break(self, addr: int) -> None:
        dbg = self.dbg
        if addr == COLORINSTRUCTIONS:
            name = self.object_name(dbg.u32(dbg.context().Esp + 4))
            self.functions.append(name or "?")


def run_trace(unit: str, function: Optional[str], nth: int, src: Optional[str]) -> Tracer:
    with tempfile.TemporaryDirectory(prefix="mwtrace_") as tmp:
        log = os.path.join(tmp, "compiler.log")
        dbg = Debugger(traced_command(unit, src, tmp), match.ROOT, log)
        tracer = Tracer(dbg, function, nth)
        dbg.add_break(COLORINSTRUCTIONS)
        try:
            dbg.run(tracer.on_break)
        except TraceError as e:
            sys.exit(f"trace failed: {e}")
        if dbg.exit_code:
            with open(log, errors="replace") as f:
                sys.exit(f"the compiler failed (exit code {dbg.exit_code}):\n{f.read()[-2000:]}")
        return tracer


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("unit")
    ap.add_argument("function", nargs="?")
    ap.add_argument("--list", action="store_true", help="print the functions in compile order")
    ap.add_argument("--nth", type=int, default=1, help="which function of that name (from 1)")
    ap.add_argument("--src", help="compile this file with the unit's flags instead of the unit")
    args = ap.parse_args()
    if os.name != "nt":
        sys.exit("this tool uses the Win32 debug API and runs on Windows only")
    if not args.function and not args.list:
        ap.error("give a function, or --list")
    unit = match.resolve_unit(args.unit)
    tracer = run_trace(unit, args.function, args.nth, args.src)
    for i, name in enumerate(tracer.functions, 1):
        print(f"{i:4} {name}")


if __name__ == "__main__":
    main()
