#!/usr/bin/env python3
"""Searches for source forms of one function that match ("match.py permute").

It changes the body of the function (and of small helpers that it calls) at
random in ways that should keep its meaning, compiles every form and goes on
from the best ones. The source is never changed: the best form is printed as a
diff, for a person to rewrite.

How it is fast:
- The unit is preprocessed once. Every variant is that text with new bodies.
- Declarations that the function does not need are cut, if its code stays equal.
- The compiler takes about 0.25 s to start and 10 to 100 ms per file, so many
  variants go into one file as renamed copies of the function (see copies.py).
  What cannot be copied gets a file of its own, many files for each call
  (-nofail goes on after a file with an error).
- A form that was compiled as a copy is compiled alone before it counts as best.
- Objects are compared as instruction words, without a disassembler.

New locals get the type __typeof__(expression), which this compiler knows. The
diff also has the macros expanded (NULL is 0).
"""

import bisect
import ctypes
import hashlib
import json
import math
import os
import random
import re
import subprocess
import tempfile
import threading
import time
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from difflib import SequenceMatcher, unified_diff
from typing import Callable, Dict, FrozenSet, Iterator, List, Optional, Set, Tuple

import copies
import cpp_tree as ct
import flip_check
import match
import ppc_object
from cpp_tree import Node, Path, get, put, show, walk

MIN_FREE_GB = 6.0
MAX_CHAINS = 8         # searches that share the compiler calls of one job
STEP_SECONDS = 1.5     # what one compiler call should take at most, about
MASKED_WEIGHT = 4      # a line that differs even without its registers
LENGTH_WEIGHT = 10     # an instruction too many or too few: a shorter form can hide a wrong one
SIZE_WEIGHT = 0.02     # per changed line of source, so plain forms win
# Stands for "some inline function returns this": a hint, not a form to keep.
WRAP = "template <typename T> inline T perm_inline(T x) { return x; }\n"


def free_memory_gb() -> float:
    if os.name != "nt":
        return 99.0

    class Status(ctypes.Structure):
        _fields_ = [("length", ctypes.c_ulong), ("load", ctypes.c_ulong)] + \
                   [(n, ctypes.c_ulonglong) for n in "total free a b c d e".split()]
    status = Status(length=ctypes.sizeof(Status))
    ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(status))
    return status.free / 2**30


# --- The preprocessed unit --------------------------------------------------

@dataclass
class Chunk:
    """A declaration outside of classes and functions."""
    start: int
    end: int
    fixed: bool = False                 # a namespace bracket or a directive
    names: FrozenSet[str] = frozenset()
    owner: str = ""                     # the class of a member defined outside of it
    body: Optional[Tuple[int, int]] = None


def split_chunks(code: str, pos: int, end: int) -> Iterator[Chunk]:
    start = pos
    while pos < end:
        c = code[pos]
        head = code[start:pos]
        if not head.strip():
            if c.isspace() or c == "}":
                pos += 1
                start = pos
                continue
        if c in "([":
            pos = flip_check.closing(code, pos)
        elif c == ";":
            pos += 1
            yield Chunk(start, pos)
            start = pos
        elif c == "{":
            after = flip_check.closing(code, pos)
            if re.search(r"\bnamespace\b[^()=;]*$|\bextern\s*$", head):
                yield Chunk(start, pos + 1, True)
                yield from split_chunks(code, pos + 1, after - 1)
                yield Chunk(after - 1, after, True)
                pos = start = after
            elif "(" in head and not re.search(r"=\s*$", head):
                yield Chunk(start, after, body=(pos, after))
                pos = start = after
            else:
                pos = after
        else:
            pos += 1


def describe(code: str, c: Chunk):
    """Fills in what a chunk declares."""
    text = code[c.start:c.end]
    ident = r"[A-Za-z_]\w*"
    if c.body or "(" in text and "{" not in text and "typedef" not in text and "=" not in text.split("(")[0]:
        head = code[c.start:c.body[0]] if c.body else text
        if "operator" in head:
            c.names = frozenset(["operator"])
            if m := re.search(rf"({ident})\s*(?:<[^<>]*>)?\s*::\s*operator", head):
                c.owner = m.group(1)
            return
        m = re.search(rf"(?:({ident})\s*(?:<[^<>()]*>)?\s*::\s*)?~?({ident})\s*(?:<[^<>()]*>\s*)?\(", head)
        if m:
            c.names, c.owner = frozenset([m.group(2)]), m.group(1) or ""
        return
    found: Set[str] = set()
    if m := re.search(rf"\b(?:class|struct|union|enum)\s+({ident})", text):
        found.add(m.group(1))
    if "{" in text:
        first, last = text.index("{"), text.rindex("}")
        if re.search(r"\benum\b", text[:first]):
            found.update(re.findall(ident, text[first:last]))
        tail = text[last:] + (" " + text[:first] if "=" in text[:first] else "")
    else:
        tail = text
    found.update(re.findall(rf"({ident})\s*(?:\[[^\]]*\]\s*)*(?==|;|,|\)|:)", tail))
    c.names = frozenset(found)


class Unit:
    """The preprocessed text of a unit and the ways to compile variants of it."""

    def __init__(self, unit: str, tmp: str, source: Optional[str] = None):
        self.also: Set[str] = set()  # more functions to keep when the text is cut
        self.unit, self.tmp = unit, tmp
        command = match.compile_command(unit)
        while "mwcceppc" not in command[0]:
            command.pop(0)  # the compile cache and sjiswrap
        command[0] = os.path.normpath(os.path.join(match.ROOT, command[0]))
        full, short, items = [], [], iter(command)
        prefix = ""
        for arg in items:
            if arg in ("-maxerrors", "-w"):
                next(items)
            elif arg == "-prefix":
                prefix = next(items)
            elif arg in ("-i", "-ir"):
                full += [arg, next(items)]
            else:
                full.append(arg)
                short.append(arg)
        self.command = [*short, "-w", "off", "-nofail"]
        self.is_c = "-lang=c" in short or not any(a.startswith("-lang") for a in short) and \
            match.source_path(unit).endswith(".c")
        self.text = self.preprocess(full, prefix, source or match.source_path(unit))

    def preprocess(self, command: List[str], prefix: str, source: str) -> str:
        source = os.path.abspath(source).replace("\\", "/")
        text = ""
        if prefix:  # the header in plain text instead of the compiled one
            path = os.path.join(match.ROOT, "include", os.path.splitext(prefix)[0] + ".pch")
            with open(path, encoding="utf-8") as f:
                text = "".join(l for l in f if "precompile_target" not in l)
        name = os.path.join(self.tmp, os.path.basename(source))
        with open(name, "w", encoding="utf-8", newline="\n") as f:
            f.write(f'{text}\n#include "{source}"\n')
        wrap = os.path.join(match.ROOT, "build", "tools", "sjiswrap" + match.EXE)
        r = subprocess.run([wrap, *command, "-w", "off", "-i", "src/" + os.path.dirname(self.unit), "-E", name],
                           cwd=match.ROOT, capture_output=True)
        if r.returncode:
            raise SystemExit("preprocessing failed:\n" + r.stderr.decode("cp932", "replace")[:2000])
        # Getters replace members and the other way round, so access is open.
        text = re.sub(r"\b(private|protected)(?=\s*:(?!:))", "public", r.stdout.decode("cp932").replace("\r", ""))
        return re.sub(r"\s*\n\s*", "\n", text)

    def compile(self, texts: List[str], folder: str) -> List[Optional[bytes]]:
        """The object of each text, or None where it does not compile."""
        answers = self.run_compiler(texts, folder)
        self.message = "".join(m for _, m in answers)
        return [obj for obj, _ in answers]

    def finish(self, job: copies.Compile, folder: str) -> list:
        """Runs a compile to its end."""
        answers = None
        while True:
            try:
                texts = job.send(answers)
            except StopIteration as e:
                return e.value
            answers = self.run_compiler(texts, folder)

    def run_compiler(self, texts: List[str], folder: str) -> copies.Answer:
        """The object of each text, and what the compiler said about it."""
        os.makedirs(folder, exist_ok=True)
        stem = os.path.basename(self.unit)
        sources = []
        for i, text in enumerate(texts):
            # The static initializer is named after the file, so keep its name.
            path = os.path.join(folder, stem + ".cpp" if len(texts) == 1 else f"v{i}.cpp")
            with open(path, "w", encoding="cp932", newline="\n") as f:
                f.write(text)
            sources.append(path)
        objects = [os.path.join(folder, os.path.splitext(os.path.basename(p))[0] + ".o") for p in sources]
        for o in objects:
            if os.path.exists(o):
                os.remove(o)
        message = ""
        try:
            r = subprocess.run([*self.command, "-c", "-o", folder, *sources], cwd=match.ROOT, timeout=120,
                               capture_output=True, creationflags=match.LOW_PRIORITY)
            message = (r.stdout + r.stderr).decode("cp932", "replace")
        except subprocess.TimeoutExpired:
            pass
        out: List[Optional[bytes]] = []
        for o in objects:
            if os.path.exists(o):
                with open(o, "rb") as f:
                    out.append(f.read())
            else:
                out.append(None)
        if len(texts) == 1:
            return [(out[0], message)]
        said, now = [""] * len(texts), 0
        for line in message.splitlines(True):
            if m := re.match(r"#\s+File: .*\bv(\d+)\.cpp\s*$", line):
                now = int(m.group(1))
            said[now] += line
        return list(zip(out, said))

    def trims(self, symbol: str, same: Callable[[bytes], bool], keep: Set[str] = frozenset()) -> Tuple[str, str]:
        """The shortest form of the unit that gives the same code for one function."""
        folder = os.path.join(self.tmp, "trim")
        for strings in (False, True):
            extra: Set[str] = set(keep)
            for _ in range(8):
                text = self.cut(symbol, strings, extra)
                obj, = self.compile([text], folder)
                if obj:
                    if same(obj):
                        return ("cut, strings kept" if strings else "cut"), text
                    break
                missing = {m.split("::")[-1] for m in re.findall(r"undefined identifier '([^']+)'", self.message)}
                if not missing - extra:
                    break
                extra |= missing
        return "whole unit", self.text

    def shrink(self, text: str, jobs: int, seconds: float, same: Callable[[bytes], bool]) -> str:
        """Takes out more declarations by trial. Classes that are only named become "class X;"."""
        end = time.time() + seconds
        code = flip_check.blank(text)
        chunks = list(split_chunks(code, 0, len(code)))
        now = [text[c.start:c.end] for c in chunks]

        def good(trials: List[List[str]]) -> List[bool]:
            size = 8
            parts = [trials[i:i + size] for i in range(0, len(trials), size)]
            with ThreadPoolExecutor(jobs) as pool:
                found = pool.map(lambda p: self.compile(["\n".join(t) + "\n" for t in p[1]],
                                                        os.path.join(self.tmp, f"shrink{p[0]}")), enumerate(parts))
                return [bool(o) and same(o) for part in found for o in part]

        for forward in (True, False):
            small: Dict[int, str] = {}
            for i, c in enumerate(chunks):
                if c.fixed:
                    continue
                m = re.match(r"\s*(class|struct)\s+(\w+)[^()=;]*\{", code[c.start:c.end])
                if forward and m and re.search(r"\}\s*;\s*$", code[c.start:c.end]):
                    small[i] = f"{m.group(1)} {m.group(2)};"
                elif not forward:
                    small[i] = ""
            groups = 32
            while time.time() < end:
                left = [i for i in small if now[i] != small[i]]
                if not left:
                    break
                step = max(1, len(left) // groups)
                parts = [left[i:i + step] for i in range(0, len(left), step)]

                def without(sets: List[List[int]]) -> List[str]:
                    gone = {i for s in sets for i in s}
                    return [small[i] if i in gone else t for i, t in enumerate(now)]
                works = [p for p, ok in zip(parts, good([without([p]) for p in parts])) if ok]
                # Together they can fail, so take the largest halves that work.
                queue = [works] if works else []
                while queue and time.time() < end:
                    sets = queue.pop()
                    if good([without(sets)])[0]:
                        now = without(sets)
                    elif len(sets) > 1:
                        queue += [sets[:len(sets) // 2], sets[len(sets) // 2:]]
                if step == 1:
                    break
                groups *= 3
        return re.sub(r"\s*\n\s*", "\n", "\n".join(now)) + "\n"

    def cut(self, symbol: str, strings: bool, extra: Set[str]) -> str:
        """The unit without what the function does not need. extra: names to keep."""
        code = flip_check.blank(self.text)
        chunks = list(split_chunks(code, 0, len(code)))
        for c in chunks:
            if not c.fixed:
                describe(code, c)
        ident = re.compile(r"[A-Za-z_]\w*")
        name = symbol.split("__")[0] if "__" in symbol[1:] and not self.is_c else symbol
        target = [c for c in chunks if c.body and c.names & {name, *self.also}]
        # Names used by the function and by every body it can reach.
        called: Set[str] = {name, "operator", *extra, *self.also}
        for m in re.finditer(r"\boperator\b[^;{}()]*(?:\(\s*\))?\s*\([^;{}]*\{", code):
            called.update(ident.findall(code[m.start():flip_check.closing(code, m.end() - 1)]))
        bodies: Dict[str, List[str]] = {}
        every = list(flip_check.scan("", code, 0, len(code), ""))
        sites = [(fn, before, site) for _, fn, before, site in every if site.body]
        for fn, _, site in sites:
            bodies.setdefault(fn.strip("~"), []).append(code[site.close:site.body[1]])
        # Getters and setters of the members that it uses, to try them instead.
        used = set(ident.findall(" ".join(t for n in (name, *self.also) for t in bodies.get(n, ()))))
        for fn, texts in bodies.items():
            for t in texts:
                m = re.search(r"\{\s*(?:return\s+(\w+)|(\w+)\s*=\s*\w+)\s*;\s*\}$", t)
                if m and (m.group(1) or m.group(2)) in used:
                    called.add(fn)
            if RESET.match(fn) and any(len(t) < 400 for t in texts):
                called.add(fn)
        work = list(called)
        while work:
            for text in bodies.get(work.pop(), ()):
                for n in set(ident.findall(text)) - called:
                    called.add(n)
                    work.append(n)
        # Bodies inside classes that it cannot reach become declarations.
        texts, codes = list(self.text), list(code)
        outside = {c.body[1] for c in chunks if c.body}
        for fn, before, site in sites:
            if site.body[1] not in outside and fn.strip("~") not in called and not re.search(r"\basm\b", before):
                start, end = site.const_end, site.body[1]
                empty = ";" + re.sub(r"[^\n]", " ", self.text[start + 1:end])
                texts[start:end] = codes[start:end] = empty
        # Other members that are not virtual can go completely, with their types.
        spans = [(c.start, c.end) for c in chunks if not c.fixed and not c.body and "{" in code[c.start:c.end]]
        starts = [a for a, _ in spans]
        for cls, fn, before, site in every:
            n = bisect.bisect_right(starts, site.close) - 1
            if n < 0 or site.close >= spans[n][1] or fn in called or fn.strip("~") == cls or \
                    re.search(r"\b(virtual|operator|friend|typedef)\b", before):
                continue
            start, depth = site.close - 1, 0
            while True:
                depth += (code[start] == ")") - (code[start] == "(")
                if depth == 0:
                    break
                start -= 1
            while code[start - 1] not in ";{}" and not (code[start - 1] == ":" and code[start - 2] != ":" and
                                                        code[start] != ":"):
                start -= 1
            end = site.body[1] if site.body else code.index(";", site.close) + 1
            texts[start:end] = codes[start:end] = re.sub(r"[^\n]", " ", self.text[start:end])
        text, code = "".join(texts), "".join(codes)
        need: Set[str] = {name, "operator", *extra, *self.also, *(c.owner for c in target)} - {""}
        kept: Dict[int, str] = {}
        changed = True
        while changed:
            changed = False
            for i, c in enumerate(chunks):
                if i in kept or c.fixed or not c.names & need:
                    continue
                head = code[c.start:c.body[0]] if c.body else ""
                if c.body and not c.names & called:
                    if c.owner or re.search(r"\basm\b", head):
                        continue  # class bodies can still name the others
                    kept[i] = text[c.start:c.body[0]] + ";"
                    need.update(ident.findall(head))
                    changed = True
                    continue
                if c.body and c.owner and c.owner not in need:
                    continue
                kept[i] = text[c.start:c.end]
                need.update(ident.findall(code[c.start:c.end]))
                changed = True
        parts = []
        for i, c in enumerate(chunks):
            keep = c.fixed or i in kept or c in target
            if keep:
                parts.append(kept.get(i, text[c.start:c.end]))
            elif strings and '"' in text[c.start:c.end]:
                if c.body:  # keep its strings: the pool offsets depend on them
                    found = re.findall(r'(?<!L)"(?:\\.|[^"\\])*"', text[slice(*c.body)])
                    if found and not re.search(r"\binline\b|\btemplate\b", code[c.start:c.body[0]]):
                        parts.append(f"extern void perm_use(const char*); void perm_{i}() {{ " +
                                     " ".join(f"perm_use({s});" for s in found) + " }")
                elif "=" in code[c.start:c.end] and not re.search(
                        r"\b(class|struct|union|enum|typedef)\b", code[c.start:c.end]):
                    parts.append(text[c.start:c.end])
        return re.sub(r"\s*\n\s*", "\n", "\n".join(parts)) + "\n"


# --- What a statement reads and writes --------------------------------------

Item = Tuple[str, FrozenSet[str]]  # root local ("" for memory), member names
PURE = re.compile(r"(?:.*::)?~?(?:[Gg]et|[Ii]s|[Hh]as|VEC[23]Len|VEC[23]Dot|Len|Clamp|Map|Approach|DegToRad|"
                  r"f?abs|FAbs|__fabsf?|sqrtf?|FSqrt|sin|cos|Sin|Cos|min|max|Min|Max)\w*$")
JUMP = re.compile(r"(break|continue|goto|case|default|asm|\w+ :)")


class Scope:
    """The locals of a function, and which statements depend on each other."""

    def __init__(self, tree: Node, params: Dict[str, str]):
        self.types = dict(params)
        self.count: Counter = Counter()
        self.addressed: Set[str] = set()
        for _, n in walk(tree):
            if n[0] == "decl":
                self.types[n[2]] = n[1]
                self.count[n[2]] += 1
            elif n[0] == "un" and n[1] == "&" and n[2][0] == "atom":
                self.addressed.add(n[2][1])
            elif n[0] == "call":
                self.addressed.update(a[1] for a in n[2:] if a[0] == "atom")
        self.cache: Dict[int, Tuple[Node, tuple]] = {}

    def item(self, e: Node) -> Item:
        members: Set[str] = set()
        while True:
            if e[0] == "member":
                members.add(e[3])
                if e[1] == "->":
                    return "", frozenset(members)
                e = e[2]
            elif e[0] in ("cast", "named"):
                e = e[2]
            elif e[0] == "index":
                if e[1][0] == "atom" and "*" in self.types.get(e[1][1], ""):
                    return "", frozenset(members)
                e = e[1]
            elif e[0] == "atom":
                kind = self.types.get(e[1])
                if kind is not None and "&" not in kind:
                    return e[1], frozenset(members)
                return "", frozenset(members | ({e[1]} if kind is None else set()))
            else:
                return "", frozenset(members)

    def effects(self, node: Node) -> Tuple[Set[Item], Set[Item], bool]:
        """Reads, writes, and whether control can leave the statement."""
        if (hit := self.cache.get(id(node))) and hit[0] is node:
            return hit[1]
        reads: Set[Item] = set()
        writes: Set[Item] = set()
        jump = False

        def visit(n: Node):
            nonlocal jump
            k = n[0]
            if k == "atom":
                if ct.IDENT.match(n[1]) or "::" in n[1]:
                    reads.add(self.item(n))
            elif k == "assign":
                writes.add(self.item(n[2]))
                inner(n[2])
                if n[1] != "=":
                    reads.add(self.item(n[2]))
                visit(n[3])
            elif k in ("un", "post") and n[1] in ("++", "--"):
                writes.add(self.item(n[2]))
                reads.add(self.item(n[2]))
                inner(n[2])
            elif k == "call":
                name = n[1][3] if n[1][0] == "member" else n[1][1] if n[1][0] == "atom" else ""
                pure = bool(PURE.match(name)) or re.match(r"(?:.*::)?(?:VEC[234]|MTX34|Vector[23]f)$", name)
                reads.add(("", frozenset()))
                if n[1][0] == "member":
                    visit(n[1][2])
                for a in n[2:]:
                    visit(a)
                    if a[0] == "un" and a[1] == "&":
                        writes.add(self.item(a[2]))
                    elif not pure and a[0] == "atom" and a[1] in self.types and \
                            not re.match(r"(?:const )?(?:[su]\d+|int|f32|bool|BOOL)$", self.types[a[1]]):
                        writes.add(self.item(a))
                if not pure:
                    writes.add(("", frozenset()))
            elif k == "decl":
                writes.add((n[2], frozenset()))
                if n[5]:
                    visit(n[5])
                    if n[4] == "(":
                        reads.add(("", frozenset()))
            elif k == "raw":
                jump = jump or bool(JUMP.match(n[1]))
                reads.add(("", frozenset()))
                if not n[1].startswith("sizeof"):
                    writes.add(("", frozenset()))
                for w in re.findall(r"[A-Za-z_]\w*", n[1]):
                    if w in self.types:
                        reads.add((w, frozenset()))
                        writes.add((w, frozenset()))
            else:
                if k == "return":
                    jump = True
                if k in ("member", "index"):
                    reads.add(self.item(n))
                    inner(n)
                    return
                for f in n[1:]:
                    if isinstance(f, tuple):
                        visit(f)

        def inner(n: Node):
            """The parts of an address."""
            while n[0] in ("member", "index", "cast", "named"):
                if n[0] == "index":
                    visit(n[2])
                n = n[2] if n[0] != "index" else n[1]
            if n[0] != "atom":
                visit(n)
            elif n[1] in self.types:
                reads.add((n[1], frozenset(["->"])) if "&" not in self.types[n[1]] else ("", frozenset(["->"])))

        visit(node)
        result = (reads, writes, jump)
        self.cache[id(node)] = (node, result)
        return result

    def clash(self, a: Set[Item], b: Set[Item]) -> bool:
        for root, members in a:
            for root2, members2 in b:
                if root and root == root2 and (not members or not members2 or members & members2 or
                                               "->" in members or "->" in members2):
                    return True
                if not root and not root2 and (not members or not members2 or members & members2):
                    return True
                if (root in self.addressed and not root2 and not members2) or \
                        (root2 in self.addressed and not root and not members):
                    return True
        return False

    def independent(self, a: Node, b: Node) -> bool:
        ra, wa, ja = self.effects(a)
        rb, wb, jb = self.effects(b)
        return not (ja or jb or self.clash(wa, rb) or self.clash(ra, wb) or self.clash(wa, wb))


# --- Changes ----------------------------------------------------------------

Site = Callable[[], Optional[Node]]
FLOAT = re.compile(r"[\d.]+(?:[eE][+-]?\d+)?f$")
INTS = ("int", "s32", "u32", "u8", "u16", "s16", "long")
NEGATED = {"==": "!=", "!=": "==", "<": ">=", ">": "<=", "<=": ">", ">=": "<"}
MIRROR = {"==": "==", "!=": "!=", "<": ">", ">": "<", "<=": ">=", ">=": "<="}
ONE, ZERO = ("atom", "1"), ("atom", "0")


FINE: Dict[int, Node] = {}  # nodes that as_c leaves as they are, by id


def as_c(tree: Optional[Node]) -> Optional[Node]:
    """Moves late declarations to the start of their block, as C89 wants. None if that fails."""
    if tree is None or tree[0] in ("expr", "decl", "return", "raw", "empty") or id(tree) in FINE:
        return tree
    fields = [as_c(f) if isinstance(f, tuple) else f for f in tree]
    if any(isinstance(old, tuple) and new is None for old, new in zip(tree, fields)):
        return None
    if tree[0] == "for" and tree[1][0] == "decl":
        return None
    late = tree[0] == "block" and any(a[0] != "decl" == b[0] for a, b in zip(tree[1:], tree[2:]))
    if not late and all(new is old for new, old in zip(fields, tree)):
        if len(FINE) > 100000:
            FINE.clear()
        FINE[id(tree)] = tree
        return tree  # the same object, so that its text is known
    if tree[0] != "block":
        return tuple(fields)
    first, rest = [], []
    for s in fields[1:]:
        if s[0] != "decl" or not rest:
            (rest if s[0] != "decl" else first).append(s)
            continue
        if s[4] and (s[3] or s[1].startswith("static") or s[1].endswith("const") or
                     s[5][0] == "raw" and s[5][1].startswith("{")):
            return None
        first.append(("decl", re.sub(r"^const (?!.*\*)", "", s[1]), s[2], s[3], None, None))
        if s[4]:
            rest.append(("expr", ("assign", "=", ("atom", s[2]), s[5])))
    return ("block", *first, *rest)


def as_block(s: Node) -> Node:
    return s if s[0] == "block" else ("block", s)


def names_in(e: Node, atom: Node) -> bool:
    return any(n == atom for _, n in walk(e))


def negate(e: Node) -> Node:
    if e[0] == "un" and e[1] == "!":
        return e[2]
    if e[0] == "bin" and e[1] in ("==", "!="):
        return ("bin", NEGATED[e[1]], e[2], e[3])
    return ("un", "!", e)


class Changer:
    """Finds the places in one body where each kind of change is possible."""

    def __init__(self, tree: Node, params: Dict[str, str], getters: Dict[str, List[str]],
                 members: Dict[str, str], setters: Dict[str, str], is_c: bool = False, resets: Tuple[str, ...] = ()):
        self.tree = tree
        self.is_c, self.resets = is_c, resets
        self.scope = Scope(tree, params)
        self.params = params
        self.getters, self.members, self.setters = getters, members, setters
        self.nodes = list(walk(tree))
        self.blocks = [(p, n) for p, n in self.nodes if n[0] == "block"]
        self.found: Dict[str, List[Site]] = {}

    def sites(self, kind: str) -> List[Site]:
        if kind not in self.found:
            if self.is_c:
                found = [] if kind in NOT_IN_C else getattr(self, "do_" + kind)()
                self.found[kind] = [lambda f=f: as_c(f()) for f in found]
            else:
                self.found[kind] = list(getattr(self, "do_" + kind)())
        return self.found[kind]

    def new_name(self) -> str:
        n = 0
        while f"v{n}" in self.scope.types:
            n += 1
        return f"v{n}"

    def set(self, path: Path, new: Node) -> Site:
        return lambda: put(self.tree, path, new)

    # Statements

    def do_move(self) -> Iterator[Site]:
        """A statement or declaration to another place in its block."""
        for path, b in self.blocks:
            for i in range(1, len(b)):
                for step in (-1, 1):
                    j = i + step
                    while 0 < j < len(b) and self.scope.independent(b[i], b[j]) and \
                            not JUMP.match(str(b[j][1]) if b[j][0] == "raw" else ""):
                        rest = b[:i] + b[i + 1:]
                        yield self.set(path, rest[:j] + (b[i],) + rest[j:])
                        j += step

    def do_split(self) -> Iterator[Site]:
        """T x = e; to T x; x = e; with the declaration here or at the top."""
        for path, b in self.blocks:
            for i in range(1, len(b)):
                s = b[i]
                if s[0] != "decl" or s[4] != "=" or s[3] or s[5][0] == "raw" and s[5][1].startswith("{"):
                    continue
                kind = re.sub(r"^const (?!.*[*&])|(?<=\*) const$", "", s[1])
                if "&" in kind or "static" in kind:
                    continue
                kind = kind.strip()
                decl = ("decl", kind, s[2], "", None, None)
                store = ("expr", ("assign", "=", ("atom", s[2]), s[5]))
                yield self.set(path, b[:i] + (decl, store) + b[i + 1:])
                if self.scope.count[s[2]] == 1 and "__typeof__" not in kind:
                    changed = put(self.tree, path, b[:i] + (store,) + b[i + 1:])
                    top = 1
                    while top < len(changed) and changed[top][0] == "decl":
                        yield lambda c=changed, t=top, d=decl: c[:t] + (d,) + c[t:]
                        top += 1
                    yield lambda c=changed, t=top, d=decl: c[:t] + (d,) + c[t:]

    def do_join(self) -> Iterator[Site]:
        for path, b in self.blocks:
            for i in range(1, len(b)):
                if b[i][0] != "decl" or b[i][4] or b[i][3]:
                    continue
                name = b[i][2]
                for j in range(i + 1, len(b)):
                    s = b[j]
                    if s[0] == "expr" and s[1][0] == "assign" and s[1][1] == "=" and s[1][2] == ("atom", name):
                        decl = b[i][:4] + ("=", s[1][3])
                        yield self.set(path, b[:i] + b[i + 1:j] + (decl,) + b[j + 1:])
                        break
                    if name in ct.names(s):
                        break

    def do_sink(self) -> Iterator[Site]:
        """A declaration without a value into the innermost block that uses it."""
        for path, b in self.blocks:
            for i in range(1, len(b)):
                if b[i][0] != "decl" or b[i][4]:
                    continue
                uses = [j for j in range(1, len(b)) if j != i and b[i][2] in ct.names(b[j])]
                if len(uses) != 1:
                    continue
                for p, n in walk(b[uses[0]]):
                    if n[0] == "block" and b[i][2] in ct.names(n):
                        inner = put(b[uses[0]], p, ("block", b[i]) + n[1:])
                        yield self.set(path, tuple(inner if j == uses[0] else x for j, x in enumerate(b) if j != i))

    def do_extract(self) -> Iterator[Site]:
        """A new local for an expression, for one use or for all until it changes."""
        name = self.new_name()
        for path, b in self.blocks:
            for i in range(1, len(b)):
                s = b[i]
                heads = {"expr": (1,), "decl": (5,), "return": (1,), "if": (1,), "switch": (1,)}.get(s[0], ())
                for h in heads:
                    if s[h] is None:
                        continue
                    for p, e in walk(s[h], (h,)):
                        if e[0] in ("args", "raw") or e[0] == "atom" and not (
                                e[1] in self.scope.types or FLOAT.match(e[1]) or re.match(r"m[A-Z]\w*$", e[1])):
                            continue
                        if e[0] in ("assign", "comma", "post") or e[0] == "un" and e[1] in ("&", "++", "--"):
                            continue
                        parents = [get(s, p[:n]) for n in range(1, len(p))]
                        parent = parents[-1] if parents else s
                        if parent[0] == "assign" and p[-1] == 2 or parent[0] == "un" and parent[1] in ("&", "++", "--") \
                                or parent[0] == "post" or parent[0] == "call" and p[-1] == 1:
                            continue
                        if any(x[0] == "cond" and p[n + 1] != 1 or x[0] == "bin" and x[1] in ("&&", "||") and
                               p[n + 1] == 3 for n, x in enumerate(parents)) and self.scope.effects(e)[1]:
                            continue
                        if s[0] == "expr" and not parents and e is s[1]:
                            continue
                        yield from self.extraction(path, b, i, p, e, name)

    def extraction(self, path: Path, b: Node, i: int, p: Path, e: Node, name: str) -> Iterator[Site]:
        kind = f"__typeof__({show(e)})"
        if e[0] == "atom" and e[1] in self.scope.types:
            kind = self.scope.types[e[1]].replace("&", "").strip()
            kind = re.sub(r"^const (?!.*\*)", "", kind)
        elif e[0] == "atom" and FLOAT.match(e[1]):
            kind = "f32"
        elif e[0] == "bin" and e[1] in NEGATED or e[0] == "un" and e[1] == "!":
            kind = "int" if self.is_c else "bool"
        elif e[0] in ("cast", "named"):
            kind = re.sub(r"^\(\s*|\s*\)$|^\w+_cast\s*<\s*|\s*>$", "", e[1])
        var = ("atom", name)
        decl = ("decl", kind, name, "", "=", e)
        yield self.set(path, b[:i] + (decl, put(b[i], p, var)) + b[i + 1:])
        swap = lambda n: var if n == e else None

        def everywhere() -> Optional[Node]:
            """All later uses, until something changes the value."""
            reads = self.scope.effects(e)[0]
            rest = list(b[i:])
            count = 0
            for j, s in enumerate(rest):
                hit = self.scope.clash(self.scope.effects(s)[1], reads)
                if hit and s[0] not in ("expr", "decl"):
                    break
                if hit and s[0] == "expr" and s[1][0] == "assign":
                    rest[j] = ("expr", s[1][:3] + (ct.transform(s[1][3], swap),))
                else:
                    rest[j] = ct.transform(s, swap)
                count += rest[j] != s
                if hit:
                    break
            if count > 1 or count and put(b[i], p, var) != rest[0]:
                return put(self.tree, path, b[:i] + (decl,) + tuple(rest))
            return None
        yield everywhere
        if e[0] in ("member", "index"):  # a reference or a pointer to it
            ref = ("decl", kind + " &", name, "", "=", e)
            pointer = ("decl", kind + " *", name, "", "=", ("un", "&", e))
            deref = ("un", "*", var)

            def through(n: Node) -> Optional[Node]:
                if n[0] == "member" and n[1] == "." and n[2] == e:
                    return ("member", "->", var, n[3])
                return deref if n == e else None
            if not self.is_c:
                yield lambda: put(self.tree, path, b[:i] + (ref,) + tuple(ct.transform(s, swap) for s in b[i:]))
            yield lambda: put(self.tree, path, b[:i] + (pointer,) + tuple(ct.transform(s, through) for s in b[i:]))

    def do_inline(self) -> Iterator[Site]:
        """A local that is set once, put back where it is used."""
        for path, b in self.blocks:
            for i in range(1, len(b)):
                s = b[i]
                if s[0] != "decl" or s[4] != "=" or s[3] or s[5][0] == "raw" and s[5][1].startswith("{"):
                    continue
                name = s[2]
                uses = sum(n == ("atom", name) for x in b[i + 1:] for _, n in walk(x))
                if not 0 < uses <= 4:
                    continue
                if any(self.writes_to(x, name) for x in b[i + 1:]):
                    continue
                value = s[5]
                if uses > 1 and self.scope.effects(value)[1]:
                    continue
                # Nothing before the last use may change what it reads.
                last = max(j for j in range(i + 1, len(b)) if name in ct.names(b[j]))
                if any(self.scope.clash(self.scope.effects(b[j])[1], self.scope.effects(value)[0])
                       for j in range(i + 1, last)):
                    continue
                swap = lambda n, a=("atom", name), v=value: v if n == a else None
                yield self.set(path, b[:i] + tuple(ct.transform(x, swap) for x in b[i + 1:]))

    @staticmethod
    def writes_to(s: Node, name: str) -> bool:
        atom = ("atom", name)
        for _, n in walk(s):
            if n[0] == "assign" and n[2] == atom or n[0] in ("un", "post") and n[1] in ("++", "--", "&") and n[2] == atom:
                return True
        return False

    def do_type(self) -> Iterator[Site]:
        for path, n in self.nodes:
            if n[0] != "decl" or n[3]:
                continue
            kind = n[1]
            forms: List[str] = []
            if kind.endswith("*"):
                forms.append(kind + " const" if n[4] else "")
                forms.append(kind[6:] if kind.startswith("const ") else "const " + kind)
            elif kind.endswith("* const"):
                forms.append(kind[:-6])
            elif kind.endswith("&"):
                forms.append(kind[6:] if kind.startswith("const ") else "const " + kind)
                forms.append(kind[:-1].strip())
            else:
                plain = kind[6:] if kind.startswith("const ") else kind
                if n[4]:
                    forms.append(plain if plain != kind else "const " + kind)
                if plain in INTS:
                    forms += [t for t in INTS if t != plain]
                if plain in ("bool", "BOOL"):
                    forms += [t for t in ("bool", "BOOL", "u8", "int") if t != plain]
                if plain in ("u8", "u16"):
                    forms.append("bool")
                if n[4] == "=" and n[5][0] in ("member", "index", "atom") and plain[:1].isupper():
                    forms.append("const " + plain + " &")
            for f in forms:
                if f and not (self.is_c and ("&" in f or f in ("bool", "BOOL"))):
                    yield self.set(path, n[:1] + (f,) + n[2:])

    def do_refptr(self) -> Iterator[Site]:
        """T& r = e; to T* r = &e; and back."""
        for path, b in self.blocks:
            for i in range(1, len(b)):
                s = b[i]
                if s[0] != "decl" or s[4] != "=":
                    continue
                atom = ("atom", s[2])
                if s[1].endswith("&"):
                    def change(n, a=atom):
                        if n[0] == "member" and n[1] == "." and n[2] == a:
                            return ("member", "->", a, n[3])
                        return ("un", "*", a) if n == a else None
                    new = s[:1] + (s[1][:-1] + "*",) + s[2:5] + (("un", "&", s[5]),)
                elif s[1].endswith("*") and s[5][0] == "un" and s[5][1] == "&":
                    def change(n, a=atom):
                        if n[0] == "member" and n[1] == "->" and n[2] == a:
                            return ("member", ".", a, n[3])
                        if n == ("un", "*", a):
                            return a
                        return ("un", "&", a) if n == a else None
                    new = s[:1] + (s[1][:-1] + "&",) + s[2:5] + (s[5][2],)
                else:
                    continue
                if any(self.writes_to(x, s[2]) for x in b[i + 1:]) and s[1].endswith("*"):
                    continue
                yield self.set(path, b[:i] + (new,) + tuple(ct.transform(x, change) for x in b[i + 1:]))

    # Expressions

    def do_operands(self) -> Iterator[Site]:
        for path, n in self.nodes:
            if n[0] != "bin":
                continue
            op, a, b = n[1:]
            if op in ("+", "*", "|", "&", "^"):
                yield self.set(path, ("bin", op, b, a))
                if a[0] == "bin" and a[1] == op:  # (x + y) + z
                    yield self.set(path, ("bin", op, a[2], ("bin", op, a[3], b)))
                    yield self.set(path, ("bin", op, ("bin", op, a[2], b), a[3]))
                if b[0] == "bin" and b[1] == op:
                    yield self.set(path, ("bin", op, ("bin", op, a, b[2]), b[3]))
            elif op in MIRROR:
                yield self.set(path, ("bin", MIRROR[op], b, a))
            if op == "+" and b[0] == "un" and b[1] == "-":
                yield self.set(path, ("bin", "-", a, b[2]))
            elif op == "-":
                yield self.set(path, ("bin", "+", ("un", "-", b), a))

    def do_compound(self) -> Iterator[Site]:
        for path, n in self.nodes:
            if n[0] == "assign":
                _, op, x, e = n
                if op != "=":
                    yield self.set(path, ("assign", "=", x, ("bin", op[:-1], x, e)))
                    if op in ("+=", "*="):
                        yield self.set(path, ("assign", "=", x, ("bin", op[:-1], e, x)))
                elif e[0] == "bin" and e[1] in ("+", "-", "*", "/", "|", "&", "^", "<<", ">>"):
                    if e[2] == x:
                        yield self.set(path, ("assign", e[1] + "=", x, e[3]))
                    elif e[3] == x and e[1] in "+*|&^":
                        yield self.set(path, ("assign", e[1] + "=", x, e[2]))
            elif n[0] in ("un", "post") and n[1] in ("++", "--"):
                parent = get(self.tree, path[:-1])
                if parent[0] in ("expr", "for"):
                    other = "un" if n[0] == "post" else "post"
                    yield self.set(path, (other,) + n[1:])
                    yield self.set(path, ("assign", n[1][0] + "=", n[2], ONE))

    def do_steps(self) -> Iterator[Site]:
        """x = a / b; to x = a; x /= b; and back."""
        for path, b in self.blocks:
            for i in range(1, len(b)):
                s = b[i]
                if s[0] == "decl" and s[4] == "=" and s[5][0] == "bin" and s[5][1] in "+-*/" and \
                        not re.search(r"const|&|static", s[1]):
                    x, e = ("atom", s[2]), s[5]
                    first: Node = s[:5] + (e[2],)
                elif s[0] == "expr" and s[1][0] == "assign" and s[1][1] == "=" and s[1][3][0] == "bin" and \
                        s[1][3][1] in "+-*/" and s[1][2][0] == "atom" and not names_in(s[1][3][3], s[1][2]):
                    x, e = s[1][2], s[1][3]
                    first = ("expr", ("assign", "=", x, e[2]))
                else:
                    if i > 1 and s[0] == "expr" and s[1][0] == "assign" and s[1][1] in ("+=", "-=", "*=", "/="):
                        old, x = b[i - 1], s[1][2]
                        if old[0] == "decl" and old[4] == "=" and ("atom", old[2]) == x:
                            yield self.set(path, b[:i - 1] + (
                                old[:5] + (("bin", s[1][1][0], old[5], s[1][3]),),) + b[i + 1:])
                    continue
                yield self.set(path, b[:i] + (first, ("expr", ("assign", e[1] + "=", x, e[3]))) + b[i + 1:])

    def do_dead(self) -> Iterator[Site]:
        """A store that the next one overwrites. The compiler drops it only after it has ordered the code."""
        bases = list(dict.fromkeys(n[2] for _, n in self.nodes if n[0] == "member" and n[1] == "." and
                                   n[2][0] in ("atom", "member", "index")))
        for path, b in self.blocks:
            done = None
            for i in range(1, len(b)):
                s = b[i]
                if s[0] != "expr" or s[1][0] != "assign" or s[1][1] != "=":
                    done = None
                    continue
                to = s[1][2]
                if to[0] == "member" and to[1] == "." and to[2] != done:
                    done = to[2]  # copy a whole struct before the stores to its members
                    for e in bases:
                        if e != done:
                            copy = ("expr", ("assign", "=", done, e))
                            yield lambda c=copy, i=i, b=b, path=path: put(self.tree, path, b[:i] + (c,) + b[i:])
                elif to[0] != "member" or to[1] != ".":
                    done = None
                if not self.scope.clash(self.scope.effects(s[1][3])[0], self.scope.effects(s)[1]):
                    yield self.set(path, b[:i] + (("expr", ("assign", "=", to, ("atom", "0"))),) + b[i:])

    def do_chain(self) -> Iterator[Site]:
        """a = 0; b = 0; as a = b = 0; and back."""
        for path, b in self.blocks:
            for i in range(1, len(b)):
                s = b[i]
                if s[0] != "expr" or s[1][0] != "assign" or s[1][1] != "=":
                    continue
                to, e = s[1][2], s[1][3]
                if e[0] == "assign" and e[1] == "=":
                    first, second = ("expr", e), ("expr", ("assign", "=", to, e[3]))
                    yield self.set(path, b[:i] + (first, second) + b[i + 1:])
                    yield self.set(path, b[:i] + (second, first) + b[i + 1:])
                    yield self.set(path, b[:i] + (("expr", e[:2] + (e[2], ("assign", "=", to, e[3]))),) + b[i + 1:])
                last = e
                while last[0] == "assign":
                    last = last[3]
                after = b[i + 1] if i + 1 < len(b) else ("empty",)
                if after[0] == "expr" and after[1][:2] == ("assign", "=") and after[1][3] == last and \
                        not self.scope.effects(last)[1] and \
                        not self.scope.clash(self.scope.effects(s)[1], self.scope.effects(last)[0]):
                    yield self.set(path, b[:i] + (("expr", ("assign", "=", after[1][2], s[1])),) + b[i + 2:])
                    if e == last:
                        yield self.set(path, b[:i] + (("expr", ("assign", "=", to, after[1])),) + b[i + 2:])

    def do_reset(self) -> Iterator[Site]:
        """x.Clear(); before another call on x or a store to its members sets it up."""
        for path, b in self.blocks:
            seen = set()
            for i in range(1, len(b)):
                s = b[i]
                if s[0] != "expr":
                    continue
                e = s[1][1] if s[1][0] == "call" else s[1][2] if s[1][:2] == ("assign", "=") else None
                if not e or e[0] != "member" or e[1:3] in seen:
                    continue
                seen.add(e[1:3])
                for name in self.resets:
                    if e[3] != name:
                        call = ("expr", ("call", ("member", e[1], e[2], name)))
                        yield self.set(path, b[:i] + (call,) + b[i:])

    def do_counter(self) -> Iterator[Site]:
        """A second counter in the loop header, at the end of the body, or computed from the first."""
        for path, b in self.blocks:
            for i in range(1, len(b)):
                s = b[i]
                if s[0] != "for" or not s[3] or not s[2]:
                    continue
                _, init, cond, step, body = s
                block = as_block(body)
                if any(n[0] == "raw" and n[1].startswith("continue") for _, n in walk(body)):
                    continue
                last = block[-1] if len(block) > 1 else ("empty",)
                if last[0] == "expr" and (last[1][0] in ("post", "un") and last[1][1] in ("++", "--") or
                                          last[1][0] == "assign" and last[1][1] in ("+=", "-=")) and \
                        not ct.names(last) & {n[2] for n in block[1:] if n[0] == "decl"}:
                    for both in (("comma", step, last[1]), ("comma", last[1], step)):
                        yield self.set(path + (i,), ("for", init, cond, both, block[:-1]))
                if step[0] == "comma":
                    for one, other in ((step[1], step[2]), (step[2], step[1])):
                        yield self.set(path + (i,), ("for", init, cond, one, block + (("expr", other),)))
                counter = ("atom", init[2]) if init[0] == "decl" else \
                    init[1][2] if init[0] == "expr" and init[1][0] == "assign" else None
                start = init[5] if init[0] == "decl" else init[1][3] if counter else None
                if not counter or start != ZERO or self.writes_to(body, counter[1]):
                    continue
                if step in (("un", "++", counter), ("post", "++", counter)):  # i * 2 + 1 as its own counter
                    name = self.new_name()
                    for e in dict.fromkeys(n for _, n in walk(body) if n[0] == "bin"):
                        first, by = ZERO, e
                        if e[1] == "+" and e[2][0] == "bin" and e[3][0] == "atom" and e[3][1].isdigit():
                            first, by = e[3], e[2]
                        if by[1] != "*" or by[2] != counter or by[3][0] != "atom" or not by[3][1].isdigit():
                            continue
                        var = ("atom", name)
                        new = ct.transform(body, lambda n, e=e, var=var: var if n == e else None)
                        more = ("assign", "+=", var, by[3])
                        for both in (("comma", step, more), ("comma", more, step)):
                            yield self.set(path, b[:i] + (("decl", "int", name, "", "=", first),
                                                          ("for", init, cond, both, new)) + b[i + 1:])
                if step[0] == "comma" and i > 1 and b[i - 1][0] == "decl" and b[i - 1][4] == "=":
                    var, first = ("atom", b[i - 1][2]), b[i - 1][5]
                    for one, other in ((step[1], step[2]), (step[2], step[1])):
                        by = other[3] if other[:3] == ("assign", "+=", var) else \
                            ONE if other[0] in ("un", "post") and other[1:3] == ("++", var) else None
                        if by is None or first[0] != "atom" or by[0] != "atom" or counter not in one or \
                                any(names_in(x, var) for x in b[i + 1:]) or self.writes_to(body, var[1]):
                            continue
                        e = counter if by == ONE else ("bin", "*", counter, by)
                        e = e if first == ZERO else ("bin", "+", e, first)
                        inside = (("decl", b[i - 1][1], var[1], "", "=", e),)
                        yield self.set(path, b[:i - 1] + (("for", init, cond, one, block[:1] + inside + block[1:]),) +
                                       b[i + 1:])

    def do_wrap(self) -> Iterator[Site]:
        """A value as the result of an inline function, and back."""
        for path, n in self.nodes:
            if n[0] == "call" and n[1] == ("atom", "perm_inline"):
                yield self.set(path, n[2])
            elif n[0] in ("bin", "member", "index", "call") and path and "perm_inline" not in show(n):
                parent = get(self.tree, path[:-1])
                if parent[0] in ("bin", "call", "args", "cond", "decl", "return") and not (
                        parent[0] == "call" and path[-1] == 1) or parent[0] == "assign" and path[-1] == 3:
                    yield self.set(path, ("call", ("atom", "perm_inline"), n))

    def do_half(self) -> Iterator[Site]:
        """x / 2.0f and x * 0.5f."""
        for path, n in self.nodes:
            if n[0] == "bin" and n[1] in "*/":
                for x, c in ((n[2], n[3]), (n[3], n[2])):
                    if c[0] == "atom" and FLOAT.match(c[1]) and (n[1] == "*" or c is n[3]):
                        value = float(c[1][:-1])
                        if value and math.log2(value) % 1 == 0 and value != 1:
                            new = repr(1 / value) + "f"
                            yield self.set(path, ("bin", "/" if n[1] == "*" else "*", x, ("atom", new)))

    def do_test(self) -> Iterator[Site]:
        """p and p != 0, !p and p == 0, a test and ? 1 : 0, and conditions in another order."""
        for path, n in self.nodes:
            place = {"assign": 3, "decl": 5, "return": 1}.get(n[0])
            e = n[place] if place else None
            if e and (e[0] == "bin" and (e[1] in NEGATED or e[1] in ("&&", "||")) or e[0] == "un" and e[1] == "!"):
                yield self.set(path + (place,), ("cond", e, ONE, ZERO))
            if n[0] in ("if", "while"):
                e = n[1]
                if e[0] in ("atom", "member", "call"):
                    yield self.set(path + (1,), ("bin", "!=", e, ZERO))
                    if not self.is_c:
                        yield self.set(path + (1,), ("bin", "==", e, ("atom", "true")))
            if n[0] == "un" and n[1] == "!":
                yield self.set(path, ("bin", "==", n[2], ZERO))
                if n[2][0] == "bin" and n[2][1] in NEGATED:
                    yield self.set(path, ("bin", NEGATED[n[2][1]]) + n[2][2:])
            if n[0] == "bin" and n[1] in ("==", "!=") and n[3] == ZERO:
                yield self.set(path, ("un", "!", n[2]) if n[1] == "==" else n[2])
            if n[0] == "bin" and n[1] in ("&&", "||"):
                if not self.scope.effects(n)[1]:
                    yield self.set(path, ("bin", n[1], n[3], n[2]))

    def do_cond(self) -> Iterator[Site]:
        """if/else against ?:, and a value that is set first."""
        def store(s) -> Optional[Tuple[Node, Node]]:
            if s is not None and s[0] == "block" and len(s) == 2:
                s = s[1]
            if s is not None and s[0] == "expr" and s[1][0] == "assign" and s[1][1] == "=":
                return s[1][2], s[1][3]
            return None
        for path, b in self.blocks:
            for i in range(1, len(b)):
                s = b[i]
                if s[0] == "if":
                    a, c = store(s[2]), store(s[3])
                    if a and c and a[0] == c[0]:
                        set_ = lambda e, x=a[0]: ("expr", ("assign", "=", x, e))
                        yield self.set(path, b[:i] + (set_(("cond", s[1], a[1], c[1])),) + b[i + 1:])
                        if not self.scope.effects(c[1])[1]:
                            yield self.set(path, b[:i] + (set_(c[1]), ("if", s[1], s[2], None)) + b[i + 1:])
                        if not self.scope.effects(a[1])[1]:
                            yield self.set(path, b[:i] + (set_(a[1]), ("if", negate(s[1]), s[3], None)) + b[i + 1:])
                    old = b[i - 1]
                    if a and s[3] is None and i > 1 and old[0] == "decl" and old[4] == "=" and not old[3] and \
                            a[0] == ("atom", old[2]) and "&" not in old[1] and not names_in(s[1], a[0]):
                        decl = ("decl", re.sub(r"^const (?!.*\*)", "", old[1]), old[2], "", None, None)
                        other = ("block", ("expr", ("assign", "=", a[0], old[5])))
                        yield self.set(path, b[:i - 1] + (decl, ("if", s[1], s[2], other)) + b[i + 1:])
                    before = store(b[i - 1]) if i > 1 else None
                    if a and s[3] is None and before and before[0] == a[0]:
                        yield self.set(path, b[:i - 1] + (("if", s[1], s[2], ("block", b[i - 1])),) + b[i + 1:])
                elif s[0] == "expr" and s[1][0] == "assign" and s[1][3][0] == "cond":
                    _, op, x, e = s[1]
                    yield self.set(path, b[:i] + (("if", e[1], ("block", ("expr", ("assign", op, x, e[2]))),
                                                   ("block", ("expr", ("assign", op, x, e[3])))),) + b[i + 1:])
                elif s[0] == "decl" and s[4] == "=" and s[5][0] == "cond" and "&" not in s[1]:
                    e, x = s[5], ("atom", s[2])
                    decl = ("decl", re.sub(r"^const (?!.*\*)", "", s[1]), s[2], "", None, None)
                    yield self.set(path, b[:i] + (decl, (
                        "if", e[1], ("block", ("expr", ("assign", "=", x, e[2]))),
                        ("block", ("expr", ("assign", "=", x, e[3]))))) + b[i + 1:])
                elif s[0] == "return" and s[1] and s[1][0] == "cond":
                    e = s[1]
                    yield self.set(path, b[:i] + (("if", e[1], ("block", ("return", e[2])), None),
                                                  ("return", e[3])) + b[i + 1:])
        for path, n in self.nodes:
            if n[0] == "cond":
                yield self.set(path, ("cond", negate(n[1]), n[3], n[2]))
                if n[2] in (("atom", "true"), ONE) and n[3] in (("atom", "false"), ZERO):
                    yield self.set(path, n[1])

    def do_branch(self) -> Iterator[Site]:
        """Swapped branches, nested tests, and early returns."""
        for path, b in self.blocks:
            for i in range(1, len(b)):
                s = b[i]
                if s[0] != "if":
                    continue
                if s[3] is not None:
                    yield self.set(path + (i,), ("if", negate(s[1]), as_block(s[3]), s[2]))
                elif s[1][0] == "bin" and s[1][1] == "&&":
                    yield self.set(path + (i,), ("if", s[1][2], ("block", ("if", s[1][3], s[2], None)), None))
                then = as_block(s[2])
                if s[3] is None and len(then) == 2 and then[1][0] == "if" and then[1][3] is None:
                    yield self.set(path + (i,), ("if", ("bin", "&&", s[1], then[1][1]), then[1][2], None))
                if s[3] is None and len(then) == 2 and then[1][0] == "return":
                    rest = b[i + 1:]
                    if then[1][1] is None and not path and rest:
                        yield self.set(path, b[:i] + (("if", negate(s[1]), ("block",) + rest, None),))
                    if len(rest) == 1 and rest[0][0] == "return" and rest[0][1] and then[1][1]:
                        yield self.set(path, b[:i] + (("if", negate(s[1]), ("block", rest[0]), None), then[1]))
                        yield self.set(path, b[:i] + (("return", ("cond", s[1], then[1][1], rest[0][1])),))
                    if rest:
                        yield self.set(path, b[:i] + (("if", s[1], s[2], ("block",) + rest),))
                if not path and i == len(b) - 1 and s[3] is None:
                    yield self.set(path, b[:i] + (("if", negate(s[1]), ("block", ("return", None)), None),) + then[1:])
                if s[3] is not None and then[-1:] and then[-1][0] == "return":
                    yield self.set(path, b[:i] + (("if", s[1], s[2], None),) + as_block(s[3])[1:] + b[i + 1:])

    def do_result(self) -> Iterator[Site]:
        """One result variable for a value that is returned at the end."""
        b = self.tree
        last = b[-1] if len(b) > 1 else None
        name = self.new_name()
        if last and last[0] == "return" and last[1] and last[1][0] != "atom":
            decl = ("decl", f"__typeof__({show(last[1])})", name, "", "=", last[1])
            yield self.set((), b[:-1] + (decl, ("return", ("atom", name))))
        if last and last[0] == "return" and len(b) > 2 and b[-2][0] == "if" and b[-2][3] is None and last[1]:
            then = as_block(b[-2][2])
            if then[-1][0] == "return" and then[-1][1]:
                x = ("atom", name)
                kind = ("int" if self.is_c else "BOOL") if last[1][0] == "atom" else f"__typeof__({show(last[1])})"
                store = ("block",) + then[1:-1] + (("expr", ("assign", "=", x, then[-1][1])),)
                yield self.set((), b[:-2] + (("decl", kind, name, "", "=", last[1]),
                                             ("if", b[-2][1], store, None), ("return", x)))

    def do_loop(self) -> Iterator[Site]:
        for path, b in self.blocks:
            for i in range(1, len(b)):
                s = b[i]
                if s[0] == "for":
                    _, init, cond, step, body = s
                    raw = any(n[0] == "raw" and n[1].startswith("continue") for _, n in walk(body))
                    if init[0] == "decl" and init[4] == "=":
                        store = ("expr", ("assign", "=", ("atom", init[2]), init[5]))
                        decl = init[:4] + (None, None)
                        if not any(n[0] == "decl" and n[2] == init[2] for n in b[1:]):
                            yield self.set(path, b[:i] + (decl, ("for", store) + s[2:]) + b[i + 1:])
                            yield self.set(path, b[:i] + (init, ("for", ("empty",)) + s[2:]) + b[i + 1:])
                    if cond and step and not raw:
                        looped = as_block(body) + (("expr", step),)
                        yield self.set(path, b[:i] + (("block", init, ("while", cond, looped)),) + b[i + 1:])
                        yield self.set(path, b[:i] + (("block", init, ("do", looped, cond)),) + b[i + 1:])
                    if cond and cond[0] == "bin" and cond[1] in ("<", "!="):
                        yield self.set(path + (i, 2), ("bin", "!=" if cond[1] == "<" else "<") + cond[2:])
                        if cond[3][0] == "atom" and cond[3][1].isdigit() and cond[1] == "<":
                            yield self.set(path + (i, 2), ("bin", "<=", cond[2], ("atom", str(int(cond[3][1]) - 1))))
                    yield from self.stepping(path, b, i)
                elif s[0] == "while" and i > 1 and b[i - 1][0] in ("decl", "expr"):
                    yield self.set(path, b[:i - 1] + (("for", b[i - 1], s[1], None, s[2]),) + b[i + 1:])

    def stepping(self, path: Path, b: Node, i: int) -> Iterator[Site]:
        """base[i] in a loop from 0 as a pointer that steps along."""
        _, init, cond, step, body = b[i]
        if init[0] != "decl" or init[5] != ZERO or not step or step[0] not in ("un", "post"):
            return
        counter, name = ("atom", init[2]), self.new_name()
        for base in dict.fromkeys(n[1] for _, n in walk(body) if n[0] == "index" and n[2] == counter):
            if init[2] in ct.names(base):
                continue
            x, var = ("index", base, counter), ("atom", name)

            def change(n: Node) -> Optional[Node]:
                if n[0] == "member" and n[1] == "." and n[2] == x:
                    return ("member", "->", var, n[3])
                return ("un", "*", var) if n == x else None
            kind = f"__typeof__(&{show(base, 30)}[0])"
            decl = ("decl", kind, name, "", "=", base)
            new = ct.transform(body, change)
            for steps in (("comma", step, ("post", "++", var)), ("comma", ("post", "++", var), step)):
                yield self.set(path, b[:i] + (decl, ("for", init, cond, steps, new)) + b[i + 1:])
            yield self.set(path + (i, 4), as_block(ct.transform(body, change))[:1] + (
                ("decl", kind, name, "", "=", ("bin", "+", base, counter)),) + as_block(new)[1:])

    def do_getter(self) -> Iterator[Site]:
        """A member against the inline getter or setter of that member."""
        for path, n in self.nodes:
            parent = get(self.tree, path[:-1]) if path else ("",)
            stored = parent[0] == "assign" and path[-1] == 2 or parent[0] == "un" and parent[1] in ("&", "++", "--")
            if n[0] == "member" and not (parent[0] == "call" and path[-1] == 1) and not stored:
                for g in self.getters.get(n[3], ()):
                    yield self.set(path, ("call", n[:3] + (g,)))
            elif n[0] == "atom" and n[1] in self.getters and n[1] not in self.scope.types and not stored:
                for g in self.getters[n[1]]:
                    yield self.set(path, ("call", ("atom", g)))
            elif n[0] == "call" and len(n) == 2:
                f = n[1]
                if f[0] == "member" and f[3] in self.members:
                    yield self.set(path, f[:3] + (self.members[f[3]],))
                elif f[0] == "atom" and f[1] in self.members:
                    yield self.set(path, ("atom", self.members[f[1]]))
            elif n[0] == "assign" and n[1] == "=" and parent[0] == "expr":
                x = n[2]
                name = x[3] if x[0] == "member" else x[1] if x[0] == "atom" else ""
                if name in self.setters and name not in self.scope.types:
                    f = x[:3] + (self.setters[name],) if x[0] == "member" else ("atom", self.setters[name])
                    yield self.set(path, ("call", f, n[3]))

    def do_vector(self) -> Iterator[Site]:
        """VEC3 v(a, b, c); against one store per member."""
        for path, b in self.blocks:
            for i in range(1, len(b)):
                s = b[i]
                if s[0] != "decl" or not re.search(r"(?i)vec(?:tor)?([23])f?$", s[1]):
                    continue
                v = ("atom", s[2])
                if s[4] == "(" and len(s[5]) in (3, 4):
                    stores = tuple(("expr", ("assign", "=", ("member", ".", v, m), e)) for m, e in zip("xyz", s[5][1:]))
                    yield self.set(path, b[:i] + (s[:4] + (None, None),) + stores + b[i + 1:])
                elif s[4] is None:
                    n = int(re.search(r"([23])f?$", s[1]).group(1))
                    stores = b[i + 1:i + 1 + n]
                    if len(stores) == n and all(
                            x[0] == "expr" and x[1][:3] == ("assign", "=", ("member", ".", v, m))
                            for x, m in zip(stores, "xyz")):
                        args = ("args",) + tuple(x[1][3] for x in stores)
                        yield self.set(path, b[:i] + (s[:4] + ("(", args),) + b[i + 1 + n:])


WEIGHTS = {"move": 5, "split": 3, "join": 2, "sink": 1, "extract": 6, "inline": 3, "type": 5, "refptr": 2,
           "operands": 4, "compound": 2, "half": 1, "test": 2, "cond": 2, "branch": 2, "result": 1, "loop": 2,
           "getter": 3, "vector": 1, "steps": 1, "wrap": 1, "dead": 2, "chain": 1,
           "reset": 1, "counter": 2}
NOT_IN_C = ("refptr", "wrap", "vector", "getter", "reset")
RESET = re.compile(r"(?:[Cc]lear|[Rr]eset)$")


# --- The search -------------------------------------------------------------

@dataclass(frozen=True)
class State:
    trees: Tuple[Node, ...]              # the bodies that may change, the target first
    flips: FrozenSet[int] = frozenset()  # changes of declarations
    how: Tuple[str, ...] = ()


@dataclass
class Result:
    state: State
    raw: int
    masked: int
    cost: float
    code: Optional[tuple] = None


NEXT = (0xFFFFFFFF, "next function")


def join(codes: List[ppc_object.Code]) -> ppc_object.Code:
    """Several functions as one, to score them together."""
    if len(codes) == 1:
        return codes[0]
    return ppc_object.Code(codes[0].name, [t for c in codes for t in (*c.tokens, NEXT)], [t for c in codes for t in (*c.masked, NEXT)])


def parts(tokens) -> List[list]:
    out: List[list] = [[]]
    for t in tokens:
        if t == NEXT:
            out.append([])
        else:
            out[-1].append(t)
    return out


class Search:
    def __init__(self, unit: str, function: str, helpers: List[str], jobs: int, seed: int, tmp: str,
                 use_flips: bool = True, start: Optional[str] = None, also: Tuple[str, ...] = (),
                 use_copies: bool = True, u: Optional[Unit] = None, keep: Set[str] = frozenset()):
        """u, keep: for try_many.py, a prepared unit and the names that its variants use."""
        self.jobs, self.seed, self.tmp = jobs, seed, tmp
        self.u = u or Unit(unit, tmp)
        self.wrap = "" if self.u.is_c else WRAP
        self.lock = threading.Lock()
        self.seen: Set[int] = set()
        self.tried = self.failed = self.same = self.wrong = 0
        self.known: Dict[tuple, Tuple[int, int]] = {}  # the score of each code
        self.use_copies = use_copies
        self.stop = False
        self.offsets: Dict[int, int] = {}

        with open(os.path.join(match.BUILD, "obj", unit + ".o"), "rb") as f:
            data = f.read()
        self.orig = ppc_object.Object(data)
        self.key = self.lookup(function)
        self.keys = [self.key]  # and the functions that are scored together with it
        self.constants = self.orig.code(self.key).complete
        self.orig = ppc_object.Object(data, self.constants)

        built, = self.u.compile([self.u.text], os.path.join(tmp, "full"))
        if built is None:
            raise SystemExit("the preprocessed unit does not compile")
        self.full = ppc_object.Object(built, self.constants)
        if self.full.code(self.key) is None:
            raise SystemExit(f"{function} is not in our object")
        with open(os.path.join(match.BUILD, "src", unit + ".o"), "rb") as f:
            real = ppc_object.Object(f.read(), self.constants)
        if real.code(self.key).tokens != self.full.code(self.key).tokens:
            raise SystemExit("the preprocessed unit gives other code than the real one")
        self.others = self.other_scores(self.full)
        for name in also:
            found = self.callers(helpers) if name == "callers" else [self.lookup(name)]
            self.keys += [k for k in found if k not in self.keys]
        if None in [self.full.code(k) for k in self.keys]:
            raise SystemExit("a function of --also is not in our object")
        self.goal = join([self.orig.code(k) for k in self.keys])
        self.base_code = join([self.full.code(k) for k in self.keys])
        self.u.also = {k[0] if self.u.is_c else k[0].split("__")[0] for k in self.keys[1:]}

        def same(data: bytes) -> bool:
            return self.string_offsets(ppc_object.Object(data, self.constants)) is not None
        self.how, self.text = self.u.trims(self.symbol(), same, keep)
        if u is None:
            self.text = self.cached(self.text, jobs, same)
        obj, = self.u.compile([self.text], os.path.join(tmp, "trim"))
        self.offsets = self.string_offsets(ppc_object.Object(obj, self.constants)) or {}
        self.prepare(helpers, use_flips)
        if start:
            with open(start, encoding="utf-8") as f:
                self.base = State((ct.Parser(f.read(), self.types).block(),) + self.base.trees[1:])
        self.lines0 = self.lines(State(self.originals))
        self.top = self.measure(self.base, self.base_code) if not start else None

    def string_offsets(self, obj: ppc_object.Object) -> Optional[Dict[int, int]]:
        """How offsets of strings and tables differ in the cut unit. None if more differs."""
        code = self.find(obj)
        if code is None or len(code.tokens) != len(self.base_code.tokens):
            return None
        moved: Dict[int, int] = {}
        fixed: Set[int] = set()
        for (word, name), (full, name2) in zip(code.tokens, self.base_code.tokens):
            if name != name2 or word >> 16 != full >> 16 or word != full and word >> 26 != 14:
                return None
            if word >> 26 == 14:
                if word == full:
                    fixed.add(word & 0xFFFF)
                elif moved.setdefault(word & 0xFFFF, full & 0xFFFF) != full & 0xFFFF:
                    return None
        return None if fixed & set(moved) else moved

    def cached(self, text: str, jobs: int, same: Callable[[bytes], bool]) -> str:
        """The shrunk text, from an earlier search if the unit is still the same."""
        folder = os.path.join(match.ROOT, "build", "permute")
        os.makedirs(folder, exist_ok=True)
        h = hashlib.sha1(("".join(map(self.symbol, self.keys)) + text).encode()).hexdigest()[:16]
        path = os.path.join(folder, h + ".cpp")
        if not os.path.exists(path):
            small = self.u.shrink(text, jobs, 45, same)
            obj, = self.u.compile([small], os.path.join(self.tmp, "trim"))
            with open(path, "w", encoding="utf-8", newline="\n") as f:
                f.write(small if obj and same(obj) else text)
        with open(path, encoding="utf-8") as f:
            return f.read()

    def lookup(self, function: str) -> tuple:
        full = {self.orig.symbols[i][0]: k for k, i in self.orig.functions.items()}
        keys = [full[function]] if function in full else \
            [k for k in self.orig.functions if k[0] == function or k[0].startswith(function + "__")]
        keys = keys or [k for k in self.orig.functions if function in k[0]]
        if len(keys) != 1:
            raise SystemExit(f"{function} matches {len(keys)} functions: "
                             + ", ".join(self.orig.symbols[self.orig.functions[k]][0] for k in keys[:8]))
        return keys[0]

    def callers(self, helpers: List[str]) -> List[tuple]:
        """The open functions of the unit that name one of the helpers."""
        code = flip_check.blank(self.u.text)
        names = "|".join(re.escape(h.split("::")[-1]) for h in helpers)
        nested = flip_check.nested_names(code)
        users = [flip_check.Function(nested.get(cls, cls), fn) for cls, fn, _, site in flip_check.scan("", code, 0, len(code), "")
                 if site.body and names and re.search(rf"\b(?:{names})\s*\(", code[slice(*site.body)])]
        return [k for k, n in self.others.items() if n > 0 and
                any(flip_check.Flips.is_function(f, k[0]) for f in users)]

    def symbol(self, key: Optional[tuple] = None) -> str:
        return self.full.symbols[self.full.functions[key or self.key]][0]

    def find(self, obj: ppc_object.Object) -> Optional[ppc_object.Code]:
        """The functions in an object of the cut unit, where overloads can be missing."""
        codes: List[Optional[ppc_object.Code]] = []
        for wanted in self.keys:
            if (key := obj.keys.get(self.symbol(wanted))) is None:
                same = [k for k in obj.functions if k[0] == wanted[0]]
                if not same:
                    return None
                key = same[min(wanted[1], len(same) - 1)]
            codes.append(obj.code(key))
        return self.joined(codes)

    def joined(self, codes: List[Optional[ppc_object.Code]]) -> Optional[ppc_object.Code]:
        """The scored functions as one, with the string offsets of the whole unit."""
        if None in codes:
            return None
        code = join(codes)
        if self.offsets:
            for tokens in (code.tokens, code.masked):
                for i, (word, name) in enumerate(tokens):
                    if word >> 26 == 14 and (new := self.offsets.get(word & 0xFFFF)) is not None:
                        tokens[i] = (word & 0xFFFF0000 | new, name)
        return code

    def other_scores(self, obj: ppc_object.Object) -> Dict[tuple, int]:
        out = {}
        for k in self.orig.functions:
            if k not in self.keys:
                code = obj.code(k)
                out[k] = -1 if code is None else ppc_object.distance(self.orig.code(k).tokens, code.tokens)
        return out

    def prepare(self, helpers: List[str], use_flips: bool):
        """Finds the bodies to change, the getters and the const changes."""
        text = self.text
        path = os.path.join(self.tmp, "cut.cpp")
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        flips = flip_check.Flips.__new__(flip_check.Flips)
        flips.source, flips.texts, flips.codes, flips.functions, flips.nested = path, {}, {}, {}, {}
        flips.read(path)
        code = flips.codes[path]
        self.types = set(re.findall(r"\b(?:class|struct|union|enum)\s+(\w+)", code))
        self.types |= set(re.findall(r"\btypedef\b[^;{}]*?(\w+)\s*;", code)) | set(re.findall(r"\}\s*(\w+)\s*;", code))

        with_body = [(f, s) for f in flips.functions.values() for s in f.sites if s.body]
        mine = [(f, s) for f, s in with_body if flips.is_function(f, self.key[0])]
        mine = [m for m in mine if m[0].cls] or mine
        if not mine:
            raise SystemExit("the function is not in the preprocessed text")
        mine.sort(key=lambda x: x[1].close)
        # Overloads: the one whose removal changes the function is the right one.
        chosen = mine[0]
        if len(mine) > 1:
            trials = []
            for _, s in mine:
                trials.append(text[:s.body[0]] + "{ for (;;) {} }" + text[s.body[1]:])
            for m, obj in zip(mine, self.u.compile(trials, os.path.join(self.tmp, "pick"))):
                code_ = self.find(ppc_object.Object(obj, self.constants)) if obj else None
                if code_ is None or len(code_.tokens) < 4 or code_.tokens != self.base_code.tokens and obj is None:
                    chosen = m
                    break
        self.functions = [chosen]
        for name in helpers:
            cls, _, fn = name.rpartition("::")
            hits = [(f, s) for f, s in with_body if f.name == fn and (not cls or f.cls == flips.nested.get(cls, cls)) and s is not chosen[1]]
            if not hits:
                raise SystemExit(f"helper {name} is not in the preprocessed text (or was cut)")
            self.functions += hits

        self.params: List[Dict[str, str]] = []
        trees = []
        for f, s in self.functions:
            params = {}
            for p in s.params:
                m = re.match(r"\s*(.*?)\s*\b(\w+)\s*(?:=.*)?$", text[slice(*p)], re.S)
                if m and m.group(1):
                    params[m.group(2)] = " ".join(m.group(1).split())
            self.params.append(params)
            trees.append(ct.Parser(text[slice(*s.body)], self.types).block())
        self.originals = tuple(trees)
        self.base = State(self.originals)

        self.getters: Dict[str, List[str]] = {}
        self.members: Dict[str, str] = {}
        self.setters: Dict[str, str] = {}
        used = {n[3] for t in trees for _, n in walk(t) if n[0] == "member"}
        used |= {n[1] for t in trees for _, n in walk(t) if n[0] == "atom"}
        self.resets = tuple(sorted({f.name for f in flips.functions.values() for s in f.sites
                                    if f.cls and RESET.match(f.name) and not s.params}))
        by_reference = []
        for f, s in with_body:
            body = text[slice(*s.body)]
            if f.name in used and len(f.sites) == 1 and not f.fixed and re.fullmatch(r"\{\s*return\s+m[A-Z]\w*(?:\s*(?:\.|->)\s*\w+)*\s*;\s*\}", body):
                by_reference += self.return_flips(text, f, s)
            if m := re.fullmatch(r"\{\s*return\s+(\w+)\s*;\s*\}", body):
                if not s.params and not m.group(1).isdigit():
                    self.getters.setdefault(m.group(1), [])
                    if f.name not in self.getters[m.group(1)]:
                        self.getters[m.group(1)].append(f.name)
                    self.members[f.name] = m.group(1)
            elif m := re.fullmatch(r"\{\s*(\w+)\s*=\s*\w+\s*;\s*\}", body):
                if len(s.params) == 1:
                    self.setters[m.group(1)] = f.name
        # Const and type changes of the function and what it calls.
        self.flips = flips.flips(chosen[0]) + by_reference if use_flips else []
        if self.u.is_c:
            self.flips = [f for f in self.flips if not any("&" in new for *_, new in f.edits)]
        self.start_copies(flips, path, with_body)

    # --- Many variants in one file ---

    def start_copies(self, flips: flip_check.Flips, path: str, with_body: list):
        """Prepares the copies, and tries them with the unchanged function."""
        self.copies: Optional[copies.Copies] = None
        self.why = "it was turned off"
        if not self.use_copies:
            return
        try:
            targets = [self.functions[0]]
            for key in self.keys[1:]:
                hits = [(f, s) for f, s in with_body if flips.is_function(f, key[0])]
                if len(hits) != 1:
                    raise copies.NotPossible(f"{key[0]} is not clear in the text")
                targets += hits
            if len({flip_check.symbol_key(self.symbol(k)) for k in self.keys}) < len(self.keys):
                raise copies.NotPossible("two of the functions have the same name")
            helpers = [h for h in self.functions[1:] if all(h[1] is not t[1] for t in targets)]
            if len(helpers) < len(self.functions) - 1:
                raise copies.NotPossible("a function is both scored and a helper")
            maker = copies.Copies(self.text, flips, path, targets + helpers, len(targets), self.wrap)
        except copies.NotPossible as e:
            self.why = str(e)
            return
        self.targets = len(targets)
        kinds = [maker.covers(*edits[0][1:3]) if (edits := f.edits) else None for f in self.flips]
        self.inner = {i for i, k in enumerate(kinds) if k is not None}
        self.deep = {i for i, k in enumerate(kinds) if k}
        folder = os.path.join(self.tmp, "copies")
        started = time.time()
        self.u.run_compiler([self.text], folder)
        alone = time.time() - started
        for deep in (False, True):
            if deep and not (maker.passed_on and maker.helpers):
                break
            found = self.u.finish(maker.compile([copies.Variant({}, (), deep)] * 12, (), self.constants), folder)
            if all((c := self.copied(f)) and c.tokens == self.base_code.tokens for f in found):
                self.copies = maker
                if not deep:
                    # Half of the calls only find errors, which is quick.
                    each = max(time.time() - started - 2 * alone, 0.03) / 12
                    self.chains = min(max(round(max(STEP_SECONDS, 2 * alone) / (24 * each)), 1), MAX_CHAINS)
            elif deep:
                maker.passed_on = False
            else:
                self.why = "the unchanged function gives other code there" if any(found) else "that does not compile"
                break

    def copied(self, found: Optional[copies.Compiled]) -> Optional[ppc_object.Code]:
        return found and self.joined([found.code(self.symbol(k)) for k in self.keys])

    def as_variant(self, state: State, texts: List[str]) -> Optional[copies.Variant]:
        """The state as a copy, or None when it needs a file of its own."""
        deep = any(t is not o for t, o in zip(state.trees[1:], self.originals[1:])) or bool(state.flips & self.deep)
        if deep and not self.copies.passed_on:
            return None
        bodies = {i + (self.targets - 1 if i else 0): text for i, text in enumerate(texts)
                  if state.trees[i] is not self.originals[i]}
        edits = [e[1:] for i in state.flips & self.inner for e in self.flips[i].edits]
        return copies.Variant(bodies, edits, deep)

    def codes(self, states: List[State], texts: List[List[str]]) -> copies.Compile:
        """The code of each state, None where it does not compile."""
        out: List[Optional[ppc_object.Code]] = [None] * len(states)
        groups: Dict[FrozenSet[int], List[Tuple[int, copies.Variant]]] = {}
        alone = []
        for i, state in enumerate(states):
            if self.copies and (v := self.as_variant(state, texts[i])):
                groups.setdefault(state.flips - self.inner, []).append((i, v))
            else:
                alone.append(i)
        for flips in [f for f, group in groups.items() if len(group) == 1]:
            alone.append(groups.pop(flips)[0][0])

        def single(which: List[int]) -> copies.Compile:
            answers = yield [self.render(states[i]) for i in which]
            for i, (obj, _) in zip(which, answers):
                out[i] = self.find(ppc_object.Object(obj, self.constants)) if obj else None

        def group(flips: FrozenSet[int], which: List[Tuple[int, copies.Variant]]) -> copies.Compile:
            outer = {e[1:] for i in flips for e in self.flips[i].edits}
            found = yield from self.copies.compile([v for _, v in which], sorted(outer), self.constants)
            first = next((f for f in found if f), None)
            if first and not flips:
                code = self.joined([first.code(self.symbol(k), True) for k in self.keys])
                if code is None or code.tokens != self.base_code.tokens:
                    yield from single([i for i, _ in which])
                    return
            for (i, _), f in zip(which, found):
                out[i] = self.copied(f)

        yield from copies.together([group(*g) for g in groups.items()] + ([single(alone)] if alone else []))
        return out

    def compare(self, states: List[State], folder: str) -> Tuple[int, int]:
        """Compiles states both ways. How many give other code as copies, and how many compile."""
        texts = [self.bodies(s) for s in states]
        together = self.u.finish(self.codes(states, texts), folder)
        maker, self.copies = self.copies, None
        apart = self.u.finish(self.codes(states, texts), folder)
        self.copies = maker
        pairs = [(a and a.tokens, b and b.tokens) for a, b in zip(together, apart)]
        return sum(a != b for a, b in pairs), sum(b is not None for _, b in pairs)

    def return_flips(self, text: str, f, s) -> List:
        """An inline getter that returns by value or by const reference."""
        name = text.rfind(f.name, 0, s.close)
        start = max(text.rfind(c, 0, name) for c in ";{}\n") + 1
        m = re.fullmatch(r"\s*(?:(?:public|private|protected)\s*:\s*)?((?:static |inline |virtual )*)(.*?)\s*", text[start:name])
        kind = m.group(2) if m else ""
        if not kind or re.search(r"\bvoid\b(?!.*\*)|[=:]\s*$|\b(return|operator)\b", kind):
            return []
        a = start + m.start(2)
        if bare := re.fullmatch(r"const (.*?)\s*&", kind):
            new = bare.group(1)
        elif kind.endswith("&"):
            return []
        else:
            new = f"const {kind}&" if "*" not in kind else f"{kind} const&"
        return [flip_check.Flip(f"{f.cls}::{f.name} returns {new}", [(os.path.join(self.tmp, "cut.cpp"), a, a + len(kind), new)],
                                "&" in new)]

    def render(self, state: State) -> str:
        edits = [(s.body[0], s.body[1], "\n".join(ct.lines(t))) for (_, s), t, o in
                 zip(self.functions, state.trees, self.originals) if t is not o]
        for i in state.flips:
            edits += [(start, end, new) for _, start, end, new in self.flips[i].edits]
        parts, last = [], 0
        for start, end, new in sorted(set(edits)):
            if start < last:
                continue
            parts += [self.text[last:start], new]
            last = end
        return self.wrap + "".join(parts) + self.text[last:]

    @staticmethod
    def bodies(state: State) -> List[str]:
        return ["\n".join(ct.lines(t)) for t in state.trees]

    def lines(self, state: State) -> List[str]:
        out = []
        for (f, _), t in zip(self.functions, state.trees):
            out += [f.label, *ct.lines(t)]
        return out

    def size(self, state: State) -> int:
        a, b = self.lines0, self.lines(state)
        same = sum(m.size for m in SequenceMatcher(None, a, b, False).get_matching_blocks())
        return len(a) + len(b) - 2 * same + 2 * len(state.flips)

    def measure(self, state: State, code: ppc_object.Code) -> Result:
        tokens = tuple(code.tokens)
        if (known := self.known.get(tokens)) is None:
            known = self.known[tokens] = (ppc_object.distance(self.goal.tokens, code.tokens),
                                          ppc_object.distance(self.goal.masked, code.masked))
        raw, masked = known
        length = abs(len(self.goal.tokens) - len(code.tokens))
        cost = raw + MASKED_WEIGHT * masked + LENGTH_WEIGHT * length + SIZE_WEIGHT * self.size(state)
        return Result(state, raw, masked, cost, tokens)

    def score(self, states: List[State]) -> copies.Compile:
        """Compiles states that were not seen before; None for the others."""
        out: List[Optional[Result]] = [None] * len(states)
        todo, texts = [], []
        for i, s in enumerate(states):
            bodies = self.bodies(s)
            h = hash((*bodies, s.flips))
            with self.lock:
                if h in self.seen:
                    continue
                self.seen.add(h)
            todo.append(i)
            texts.append(bodies)
        if not todo:
            return out
        for i, code in zip(todo, (yield from self.codes([states[i] for i in todo], texts))):
            with self.lock:
                self.tried += 1
                if code is None:
                    self.failed += 1
                    continue
                self.same += tuple(code.tokens) == tuple(self.base_code.tokens)
            out[i] = self.measure(states[i], code)
        return out

    def confirm(self, r: Result) -> bool:
        """Compiles a result alone and corrects it. False when it does not compile alone."""
        if self.copies is None:
            return True
        obj, = self.u.compile([self.render(r.state)], os.path.join(self.tmp, f"alone{threading.get_ident()}"))
        code = self.find(ppc_object.Object(obj, self.constants)) if obj else None
        if code is None:
            r.cost += 1000
            return False
        if tuple(code.tokens) != r.code:
            alone = self.measure(r.state, code)
            r.raw, r.masked, r.cost, r.code = alone.raw, alone.masked, alone.cost, alone.code
            with self.lock:
                self.wrong += 1
                if self.wrong == 10 and self.copies:
                    self.copies = None
                    print(f"   [{self.clock():5.0f} s] many forms give other code alone than as copies: "
                          "one variant per file from here", flush=True)
        return True

    def broken(self, state: State, raw: int) -> List[str]:
        """Functions of the whole unit that match now and would not with this state."""
        whole = self.u.text
        edits = []
        for (f, s), new, old in zip(self.functions, state.trees, self.originals):
            if new is not old:
                # The same function in the whole unit, found by its text.
                name = self.text[:s.body[0]].rfind(f.name)
                head = self.text[name:s.body[1]]
                at = whole.find(head)
                if at < 0:
                    return ["(could not check the whole unit)"]
                edits.append((at + s.body[0] - name, at + len(head), "\n".join(ct.lines(new))))
        if state.flips:
            return []  # report() says that this needs a check
        for start, end, new in sorted(edits, reverse=True):
            whole = whole[:start] + new + whole[end:]
        obj, = self.u.compile([self.wrap + whole], os.path.join(self.tmp, f"whole{threading.get_ident()}"))
        if obj is None:
            return ["(the whole unit does not compile)"]
        parsed = ppc_object.Object(obj, self.constants)
        codes = [parsed.code(k) for k in self.keys]
        code = None if None in codes else join(codes)
        lost = [k[0] for k, n in self.other_scores(parsed).items() if n and not self.others[k]]
        if code is None or ppc_object.distance(self.goal.tokens, code.tokens) != raw:
            lost.append("(other result in the whole unit)")
        return lost

    # --- Steps ---

    def changer(self, state: State, which: int, cache: Dict) -> Changer:
        key = (id(state.trees[which]), which)
        if key not in cache:
            if len(cache) > 40:
                cache.clear()
            cache[key] = Changer(state.trees[which], self.params[which], self.getters, self.members, self.setters,
                                 self.u.is_c, self.resets)
        return cache[key]

    def singles(self) -> List[State]:
        """Every single change of the start."""
        out = []
        cache: Dict = {}
        for w in range(len(self.functions)):
            c = self.changer(self.base, w, cache)
            for kind in WEIGHTS:
                for site in c.sites(kind):
                    if (tree := site()) is not None:
                        trees = self.base.trees[:w] + (tree,) + self.base.trees[w + 1:]
                        out.append(State(trees, self.base.flips, (kind,)))
        out += [State(self.base.trees, frozenset([i]), ("flip",)) for i in range(len(self.flips))]
        return out

    def mutate(self, state: State, rng: random.Random, cache: Dict,
               shared: Optional[Dict[int, List[State]]] = None) -> Optional[State]:
        """The state with 1 to 5 random changes.

        To find the places for a change takes longer than to make it. So the variants of
        one batch share their first changes: shared has the forms with 1, 2... changes."""
        count = rng.choices((1, 2, 3, 5), (55, 25, 14, 6))[0]
        for step in range(1, count):
            known = shared.setdefault(step, []) if shared is not None else []
            if len(known) >= max(16 >> step, 2):
                state = rng.choice(known)
            else:
                state = self.change(state, rng, cache)
                known.append(state)
        return self.change(state, rng, cache)

    def change(self, state: State, rng: random.Random, cache: Dict) -> State:
        """The state with one random change."""
        if self.flips and rng.random() < 0.04:
            return State(state.trees, state.flips ^ {rng.randrange(len(self.flips))}, state.how + ("flip",))
        w = 0 if len(self.functions) == 1 or rng.random() < 0.6 else rng.randrange(1, len(self.functions))
        c = self.changer(state, w, cache)
        for _ in range(8):
            kind = rng.choices(list(WEIGHTS), list(WEIGHTS.values()))[0]
            if sites := c.sites(kind):
                tree = rng.choice(sites)()
                if tree is not None:
                    trees = state.trees[:w] + (tree,) + state.trees[w + 1:]
                    return State(trees, state.flips, state.how + (kind,))
        return state

    def revert(self, state: State, rng: random.Random) -> Optional[State]:
        """Takes one changed piece of text back, so that needless changes go away."""
        if state.flips and rng.random() < 0.3:
            return State(state.trees, state.flips - {rng.choice(sorted(state.flips))}, state.how)
        w = rng.randrange(len(state.trees))
        a, b = list(ct.lines(self.originals[w])), list(ct.lines(state.trees[w]))
        hunks = [o for o in SequenceMatcher(None, a, b, False).get_opcodes() if o[0] != "equal"]
        if not hunks:
            return None
        _, i1, i2, j1, j2 = rng.choice(hunks)
        try:
            tree = ct.Parser("\n".join(b[:j1] + a[i1:i2] + b[j2:]), self.types).block()
        except ct.ParseError:
            return None
        if self.u.is_c and (tree := as_c(tree)) is None:
            return None
        return State(state.trees[:w] + (tree,) + state.trees[w + 1:], state.flips, state.how + ("revert",))

    def offer(self, r: Result, verbose: bool = True):
        """Keeps a result if it is the best so far and breaks nothing else."""
        with self.lock:
            if self.top and r.cost >= self.top.cost - 1e-9:
                return
        if not self.confirm(r) or self.top and r.cost >= self.top.cost - 1e-9:
            return
        better = not self.top or (r.raw, r.masked) < (self.top.raw, self.top.masked)
        lost = self.broken(r.state, r.raw) if better else []
        if lost:
            with self.lock:
                if better and verbose:
                    print(f"   [{self.clock():5.0f} s] {r.raw} lines, {r.masked} masked, but it breaks: "
                          f"{', '.join(lost[:4])}", flush=True)
                    self.show(r.state)
            r.cost += 1000
            return
        with self.lock:
            if self.top and r.cost >= self.top.cost:
                return
            self.top = r
            if better and verbose:
                print(f"   [{self.clock():5.0f} s] {r.raw} lines differ, {r.masked} with registers masked "
                      f"({' '.join(r.state.how[-4:])})", flush=True)

    def clock(self) -> float:
        return time.time() - self.started

    def run(self, seconds: float, batch: int = 48):
        self.started = time.time()
        end = self.started + seconds
        singles = self.singles()
        random.Random(self.seed).shuffle(singles)
        pool: List[Result] = []
        position = 0

        def over() -> bool:
            return self.stop or time.time() > end

        def work(n: int):
            folder = os.path.join(self.tmp, f"job{n}")
            chains = self.chains if self.copies else 1
            self.u.finish(copies.together([search(n + i * self.jobs) for i in range(chains)]), folder)

        def search(n: int) -> copies.Compile:
            nonlocal position
            rng = random.Random(self.seed * 1000 + n)
            while not over():
                with self.lock:
                    part = singles[position:position + batch]
                    position += len(part)
                if not part:
                    break
                for r in (yield from self.score(part)):
                    if r:
                        self.offer(r)
                        with self.lock:
                            pool.append(r)
            if n == 0 and not over():
                print(f"   [{self.clock():5.0f} s] all {len(singles)} single changes tried", flush=True)
            yield from chain(n, rng)

        def chain(n: int, rng: random.Random) -> copies.Compile:
            cache: Dict = {}
            start = Result(self.base, self.base_raw[0], self.base_raw[1], self.base_raw[2], None)
            cur, idle, heat = start, 0, 2.0
            while not over() and (self.copies or n < self.jobs):
                if n == 0 and free_memory_gb() < MIN_FREE_GB:
                    print(f"   stopped: less than {MIN_FREE_GB} GB of memory free", flush=True)
                    self.stop = True
                    break
                done = self.top and self.top.raw == 0
                if done and cur.raw:
                    cur, idle = self.top, 0
                states: List[Optional[State]] = []
                shared: Dict[int, List[State]] = {}
                for _ in range(batch):
                    s = self.revert(cur.state, rng) if rng.random() < (0.5 if done else 0.06) else None
                    states.append(s or self.mutate(cur.state, rng, cache, shared))
                results = [r for r in (yield from self.score([s for s in states if s])) if r]
                for r in results:
                    self.offer(r)
                if not results:
                    idle += 1
                else:
                    good = [r for r in results if r.cost <= cur.cost + 0.1]
                    new = [r for r in good if r.code != cur.code]
                    if best := min(new or good, key=lambda r: r.cost + rng.random() * 0.3, default=None):
                        idle = 0 if best.cost < cur.cost - 0.5 else idle + 1
                        cur = best
                    else:
                        r = min(results, key=lambda r: r.cost + rng.random())
                        if rng.random() < math.exp(-(r.cost - cur.cost) / heat):
                            cur = r
                        idle += 1
                if idle > 40:  # start again from the top, the base or a promising change
                    idle, heat = 0, rng.choice((1.0, 2.0, 4.0))
                    limit = start.cost + 8
                    near = [r for r in pool if r.cost <= limit and r.code != tuple(self.base_code.tokens)]
                    pick = rng.random()
                    cur = self.top if pick < 0.45 and self.top else rng.choice(near) if near and pick < 0.85 else start

        first = self.measure(self.base, self.base_code) if self.top else None
        if first is None:  # a form given by the user
            first = self.u.finish(self.score([self.base]), os.path.join(self.tmp, "job0"))[0]
            if first is None:
                raise SystemExit("the given start does not compile. It must be preprocessed text as --save writes it: "
                                 "macros and constants from #define are not known here")
            self.top = first
        self.base_raw = (first.raw, first.masked, first.cost)
        if self.copies:
            rng, cache = random.Random(self.seed), {}
            wrong, good = self.compare([self.mutate(self.base, rng, cache) for _ in range(48)], os.path.join(self.tmp, "job0"))
            if wrong * 10 > good:
                self.copies, self.why = None, f"{wrong} of {good} trial forms gave other code there"
        if self.copies:
            print("   many variants per file" + ("" if self.copies.passed_on else
                                                 ", but one per file when a helper changes"), flush=True)
        else:
            print(f"   one variant per file, which is slower: {self.why}", flush=True)
        threads = [threading.Thread(target=work, args=(n,), daemon=True) for n in range(self.jobs)]
        for t in threads:
            t.start()
        while any(t.is_alive() for t in threads):
            time.sleep(0.2)
            # After a match, use a little more time to make it plain.
            if self.top.raw == 0 and end > time.time() + 30:
                end = time.time() + 30
        self.seconds = self.clock()

    def show(self, state: State):
        for l in list(unified_diff(self.lines0, self.lines(state), "now", "best", n=2, lineterm=""))[2:]:
            print("   " + l, flush=True)

    def report(self):
        top = self.top
        print(f"\nBest: {top.raw} lines differ, {top.masked} with registers masked"
              f"{'  MATCH' if top.raw == 0 else ''}. Changes: {' '.join(top.state.how) or 'none'}")
        if len(self.keys) > 1:
            for k, goal, now, best in zip(self.keys, *map(parts, (self.goal.tokens, self.base_code.tokens, top.code))):
                print(f"   {k[0]}: {ppc_object.distance(goal, now)} -> {ppc_object.distance(goal, best)}")
        for i in top.state.flips:
            print(f"   declaration: {self.flips[i].label} (effect on other functions not checked)")
        self.show(top.state)
        rate = self.tried / max(self.seconds, 1)
        if self.wrong:
            print(f"{self.wrong} good results were wrong as copies and were corrected")
        print(f"{self.tried} variants in {self.seconds:.0f} s ({rate:.0f} per second, {self.how}, "
              f"{len(self.text) // 1024} KB): {self.failed} did not compile, {self.same} gave the same code")


def write_result(path: str, values: Dict):
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        json.dump(values, f)


def run(unit: str, function: str, helpers: List[str], jobs: int, seconds: float, seed: int, use_flips: bool,
        start: Optional[str], save: Optional[str], result: Optional[str] = None, also: Tuple[str, ...] = ()):
    # For tests and measurements: one variant per file, as before copies.py.
    use_copies = os.environ.get("PERMUTE_COPIES", "1") != "0"
    with tempfile.TemporaryDirectory(prefix="permute_", ignore_cleanup_errors=True) as tmp:
        t = time.time()
        search = Search(unit, function, helpers, jobs, seed, tmp, use_flips, start, also, use_copies)
        print(f"{search.key[0]}: ready after {time.time() - t:.1f} s ({search.how}, {len(search.text) // 1024} KB, "
              f"{len(search.flips)} declaration changes)", flush=True)
        if len(search.keys) > 1:
            print("scored together with " + ", ".join(k[0] for k in search.keys[1:]), flush=True)
        if result and not start and search.base_code.tokens == search.goal.tokens:
            print("the function matches already")
            write_result(result, {"start": 0, "start_masked": 0, "best": 0, "best_masked": 0, "match": True})
            return
        search.run(seconds)
        search.report()
        if result:
            top = search.top
            write_result(result, {
                "start": search.base_raw[0], "start_masked": search.base_raw[1], "best": top.raw,
                "best_masked": top.masked, "match": top.raw == 0, "changes": list(top.state.how),
                "declarations": [search.flips[i].label for i in top.state.flips],
                "variants": search.tried, "seconds": round(search.seconds), "stopped": search.stop})
        if save:
            with open(save, "w", encoding="utf-8", newline="\n") as f:
                f.write("\n".join(ct.lines(search.top.state.trees[0])) + "\n")
