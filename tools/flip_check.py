#!/usr/bin/env python3
"""Tries const changes for functions that do not match yet ("match.py flips").

`const` on a member function, or on what a parameter points to, decides which
loads MWCC may move across stores and calls. This module finds the functions of
a unit and of its own headers with a small scanner (not a real C++ parser),
changes one const at a time in temporary copies, and scores each result.
The tree itself is never changed.

A function is found again by its name and class, and by its place among those
with the same name and class, because const changes the rest of the symbol.
"""

import os
import re
import subprocess
import tempfile
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from difflib import unified_diff
from itertools import combinations
from typing import Dict, Iterator, List, Optional, Set, Tuple

import match

# --- Symbols and assembly ---------------------------------------------------

SYMBOL = re.compile(r'"[^"\s]*__[^"]*"|[A-Za-z_][\w$<>]*__[\w<>,]+')
REGISTER = re.compile(r"\b[rf]\d+\b")


def symbol_key(symbol: str) -> str:
    """The name and class of a mangled symbol, without const and parameters."""
    symbol = symbol.strip('"')
    for m in re.finditer("__", symbol[1:]):
        pos = start = m.end() + 1
        count = 1
        if q := re.match(r"Q(\d)", symbol[pos:]):
            count, pos = int(q.group(1)), pos + 2
        for _ in range(count):
            if n := re.match(r"\d+", symbol[pos:]):
                pos += n.end() + int(n.group())
        if re.match(r"C?F", symbol[pos:]):
            return symbol[:start] + symbol[start:pos]
    return symbol


@dataclass
class Asm:
    """One function of an object."""
    name: str
    raw: List[str]    # with the full symbols
    lines: List[str]  # with symbol_key instead of the symbols
    masked: List[str]  # and with register names masked


def functions_of(asm: str) -> Dict[Tuple[str, int], Asm]:
    """All functions of a disassembly by key and place among equal keys."""
    found: Dict[Tuple[str, int], Asm] = {}
    count: Dict[str, int] = {}
    body: Optional[List[str]] = None
    for line in asm.splitlines():
        if line.startswith(".fn "):
            body = []
        if body is None:
            continue
        line = match.ADDR.sub("", line).rstrip()
        if not line or line.startswith("#"):
            continue
        body.append(line)
        if line.startswith(".endfn"):
            name = line.split(None, 1)[1]
            body[0] = f".fn {name}"  # without global, weak or local
            raw = [match.LABEL.sub(".L", l) for l in body]
            lines = [match.DATA.sub("LBL", SYMBOL.sub(lambda m: symbol_key(m.group()), l)) for l in raw]
            key = symbol_key(name)
            n = count[key] = count.get(key, -1) + 1
            found[key, n] = Asm(name, raw, lines, [REGISTER.sub("R", l) for l in lines])
            body = None
    return found


def distance(a: List[str], b: List[str]) -> int:
    return sum(l[:1] in "+-" and l[:3] not in ("+++", "---")
               for l in unified_diff(a, b, n=0, lineterm=""))


# --- C++ source -------------------------------------------------------------


@dataclass
class Site:
    """One declaration or definition of a function."""
    path: str
    params: List[Tuple[int, int]]  # text range of each parameter
    close: int                     # just after the closing parenthesis
    const_end: int                 # end of " const", or same as close
    body: Optional[Tuple[int, int]]


@dataclass
class Function:
    cls: str
    name: str
    fixed: bool = False    # virtual: a change would no longer override
    static: bool = False
    sites: List[Site] = field(default_factory=list)

    @property
    def label(self) -> str:
        return f"{self.cls}::{self.name}" if self.cls else self.name


def blank(text: str) -> str:
    """Replaces comments, strings, preprocessor and macro lines by spaces."""
    def spaces(m):
        return re.sub(r"[^\n]", " ", m.group())
    text = re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', spaces, text, flags=re.S)
    text = re.sub(r"^[ \t]*#(?:[^\n]*\\\n)*[^\n]*", spaces, text, flags=re.M)
    return re.sub(r"^[ \t]*[A-Z][A-Z0-9_]{3,}\([^()\n]*\);?[ \t]*$", spaces, text, flags=re.M)


def closing(code: str, pos: int) -> int:
    """The position after the bracket that closes the one at pos."""
    depth = 0
    for i in range(pos, len(code)):
        depth += (code[i] in "({[") - (code[i] in ")}]")
        if depth == 0:
            return i + 1
    return len(code)


def split_params(code: str, start: int, end: int) -> List[Tuple[int, int]]:
    parts, depth, first = [], 0, start
    for i in range(start, end):
        depth += (code[i] in "(<[{") - (code[i] in ")>]}")
        if code[i] == "," and depth == 0:
            parts.append((first, i))
            first = i + 1
    parts.append((first, end))
    return [p for p in parts if code[slice(*p)].strip() not in ("", "void")]


def param_type(text: str) -> str:
    """A parameter type without name, default value and scopes, for comparing."""
    text = re.sub(r"\w+::", "", text.split("=")[0]).strip()
    text = re.sub(r"(?<=[\w*&>\s])\b(?!const\b)\w+$", "", text) if re.search(r"[\w>*&]\s*[\s*&]\w+$", text) else text
    return re.sub(r"\s+", "", text)


def scan(path: str, code: str, pos: int, end: int, cls: str) -> Iterator[Tuple[str, str, str, Site]]:
    """Yields class, name, text before the name, and place of every function."""
    start = pos
    while pos < end:
        c = code[pos]
        if c in ";}":
            pos += 1
            start = pos
        elif c == ":" and re.fullmatch(r"\s*(public|protected|private)\s*", code[start:pos]):
            pos += 1
            start = pos
        elif c == "{":
            head, after = code[start:pos], closing(code, pos)
            if re.search(r"\bnamespace\b|\bextern\s*$", head):
                yield from scan(path, code, pos + 1, after - 1, cls)
            elif m := re.search(r"\b(?:class|struct)\s+(?:\w+::)*(\w+)[^()]*$", head):
                yield from scan(path, code, pos + 1, after - 1, m.group(1))
            pos = after
            start = pos
        elif c == "(":
            after = closing(code, pos)
            m = re.search(r"(?:(\w+)\s*::\s*)?(~?\w+)\s*$", code[start:pos])
            const = re.match(r"\s*\bconst\b", code[after:])
            const_end = after + (const.end() if const else 0)
            # Initializer lists have parentheses too, so search the end by hand.
            stop = const_end
            while stop < end and code[stop] not in ";{":
                stop = closing(code, stop) if code[stop] == "(" else stop + 1
            body = (stop, closing(code, stop)) if code[stop:stop + 1] == "{" else None
            if m and "=" not in code[start:pos]:
                yield (m.group(1) or cls, m.group(2), code[start:start + m.start()],
                       Site(path, split_params(code, pos + 1, after - 1), after, const_end, body))
            pos = body[1] if body else stop + 1
            start = pos
        else:
            pos += 1


# --- Changes ----------------------------------------------------------------

Edit = Tuple[str, int, int, str]  # path, start, end, new text


@dataclass
class Flip:
    label: str
    edits: List[Edit]
    adds: bool  # makes something const


def param_flips(text: str) -> List[Tuple[str, str, bool]]:
    """Other forms of one parameter: description, new text, adds const."""
    m = re.match(r"(\s*)(.*?)(\s*(?:=.*)?)$", text, re.S)
    lead, decl, tail = m.groups()
    bare = re.sub(r"^const\s+|\s+const(?=\s*[*&])", "", decl)
    is_const = bare != decl
    if re.search(r"[(\[]|\.\.\.", decl) or decl.count("*") + decl.count("&") > 1:
        return []
    forms = []
    if "*" in decl or "&" in decl:
        forms.append((bare, False) if is_const else (f"const {decl}", True))
        if "&" in decl and is_const:
            forms.append((re.sub(r"\s*&\s*", " ", bare), False))
    elif m := re.fullmatch(r"(?:const\s+)?((?:\w+::)*(\w+))\s+(\w+)", decl):
        if m.group(2) in ("f32", "float") or re.match(r"(?!E[A-Z])[A-Z]", m.group(2)):
            forms.append((f"const {m.group(1)}& {m.group(3)}", True))
    return [(f"{decl} -> {new}", lead + new + tail, adds) for new, adds in forms]


def nested_names(code: str) -> Dict[str, str]:
    """Other names of nested classes: "typedef A::B C;" makes C another name of B."""
    return {new: old for old, new in re.findall(r"\btypedef\s+(?:\w+\s*::\s*)+(\w+)\s+(\w+)\s*;", code)}


class Flips:
    """The const changes of one unit."""

    def __init__(self, unit: str, jobs: int, limit: int):
        self.unit, self.jobs, self.limit = unit, jobs, limit
        self.source = os.path.relpath(match.source_path(unit), match.ROOT).replace("\\", "/")
        self.command = match.compile_command(unit)
        # A compile cache in front of the compiler has no use for these copies.
        while not re.search(r"sjiswrap|mwcceppc", self.command[0]):
            self.command.pop(0)
        self.command[0] = os.path.normpath(os.path.join(match.ROOT, self.command[0]))
        self.orig = functions_of(match.disasm(f"build/{match.VERSION}/obj/{unit}.o"))
        self.ours = functions_of(match.disasm(f"build/{match.VERSION}/src/{unit}.o"))
        self.texts: Dict[str, str] = {}
        self.codes: Dict[str, str] = {}
        self.functions: Dict[tuple, Function] = {}
        self.nested: Dict[str, str] = {}
        paths = [self.source, *self.own_headers()]
        for path in paths:
            with open(os.path.join(match.ROOT, path), encoding="utf-8") as f:
                self.nested.update(nested_names(f.read()))
        for path in paths:
            self.read(path)
        self.base = {k: self.score(k, self.ours) for k in self.orig if k in self.ours}

    def own_headers(self) -> List[str]:
        """The headers this unit includes from its own library or scene."""
        r = subprocess.run([match.find_ninja(), "-t", "deps", f"build/{match.VERSION}/src/{self.unit}.o"],
                           cwd=match.ROOT, capture_output=True, text=True, check=True)
        depth = 3 if self.unit.startswith("Pack/RPSports/") else 1 if self.unit.startswith("egg/") else 2
        near = "/".join(["include", *self.unit.split("/")[:-1][:depth]]) + "/"
        root = match.ROOT.replace("\\", "/") + "/"
        paths = [l.strip().replace("\\", "/") for l in r.stdout.splitlines()[1:]]
        paths = [p[len(root):] if p.lower().startswith(root.lower()) else p for p in paths]
        return [p for p in dict.fromkeys(paths) if p.startswith(near) and p.endswith((".h", ".hpp"))]

    def read(self, path: str):
        with open(os.path.join(match.ROOT, path), encoding="utf-8") as f:
            self.texts[path] = f.read()
        code = self.codes[path] = blank(self.texts[path])
        self.nested.update(nested_names(code))
        for cls, name, before, site in scan(path, code, 0, len(code), ""):
            cls = self.nested.get(cls, cls)
            types = tuple(param_type(code[slice(*p)]) for p in site.params)
            is_const = site.const_end > site.close
            fn = self.functions.setdefault((cls, name, types, is_const), Function(cls, name))
            fn.fixed |= bool(re.search(r"\bvirtual\b", before))
            fn.static |= bool(re.search(r"\bstatic\b", before)) or not cls
            fn.sites.append(site)

    def score(self, key, functions: Dict) -> Optional[Tuple[int, int]]:
        if key not in functions:
            return None
        a, b = self.orig[key], functions[key]
        return distance(a.lines, b.lines), distance(a.masked, b.masked)

    def callees(self, fn: Function) -> List[Function]:
        """Functions of the own headers that fn may call, its own class first."""
        found: Dict[int, Function] = {}
        for site in fn.sites:
            if not site.body:
                continue
            for m in re.finditer(r"(?:(\w+)\s*::\s*|(\.|->)\s*)?\b(\w+)\s*\(", self.codes[site.path][slice(*site.body)]):
                scope, member, name = m.groups()
                for f in self.functions.values():
                    if f.name == name and f is not fn and (not scope or f.cls == self.nested.get(scope, scope)) and (f.cls or not member):
                        found[id(f)] = f
        return sorted(found.values(), key=lambda f: f.cls not in ("", fn.cls))

    def const_flip(self, fn: Function) -> List[Flip]:
        if fn.fixed or fn.static or fn.name.strip("~") == fn.cls:
            return []
        adds = fn.sites[0].const_end == fn.sites[0].close
        return [Flip(f"{fn.label}: {'add' if adds else 'remove'} const",
                     [(s.path, s.close, s.const_end, " const" if adds else "") for s in fn.sites], adds)]

    def parameter_flips(self, fn: Function) -> Tuple[List[Flip], List[Flip]]:
        """The pointer and reference flips, and those between value and reference."""
        near, value = [], []
        if fn.fixed:
            return near, value
        for i in range(len(fn.sites[0].params)):
            forms = [param_flips(self.texts[s.path][slice(*s.params[i])]) for s in fn.sites]
            for variants in zip(*forms):
                flip = Flip(f"{fn.label}: {variants[-1][0]}",
                            [(s.path, *s.params[i], v[1]) for s, v in zip(fn.sites, variants)], variants[0][2])
                by_value = ("&" in variants[0][0].split("->")[0]) != ("&" in variants[0][0].split("->")[1])
                if not by_value:
                    near.append(flip)
                elif any(s.body for s in fn.sites):  # else its other callers show the type
                    value.append(flip)
        return near, value

    def flips(self, fn: Function) -> List[Flip]:
        """All single changes for a function, the most likely ones first."""
        first, value = self.parameter_flips(fn)
        result = self.const_flip(fn) + first
        level, seen = [fn], {id(fn)}
        for _ in range(2):  # what it calls, and what those inline functions call
            level = [f for g in level for f in self.callees(g) if id(f) not in seen]
            level = list({id(f): f for f in level}.values())
            seen |= {id(f) for f in level}
            for f in level:
                result += self.const_flip(f)
            for f in level:
                near, by_value = self.parameter_flips(f)
                result += near
                value += by_value
        return result + value

    def compile(self, edits: List[Edit]) -> Optional[Dict]:
        """The functions of the unit with these changes, or None on an error."""
        texts: Dict[str, str] = {self.source: self.texts[self.source]}
        for path, start, end, new in sorted(set(edits), key=lambda e: e[1], reverse=True):
            text = texts.get(path, self.texts[path])
            texts[path] = text[:start] + new + text[end:]
        with tempfile.TemporaryDirectory(prefix="flips_") as tmp:
            inc = os.path.join(tmp, "include")
            os.mkdir(inc)
            source = os.path.join(tmp, os.path.basename(self.source))
            for path, text in texts.items():
                out = source if path == self.source else os.path.join(tmp, path)
                os.makedirs(os.path.dirname(out), exist_ok=True)
                with open(out, "w", encoding="utf-8", newline="\n") as f:
                    f.write(text)
            i = self.command.index("-i")
            local = "src/" + os.path.dirname(self.unit)
            r = subprocess.run([*self.command[:i], "-i", inc, *self.command[i:], "-i", local,
                                "-c", source, "-o", tmp], cwd=match.ROOT, capture_output=True,
                               creationflags=match.LOW_PRIORITY)
            obj = os.path.splitext(source)[0] + ".o"
            if r.returncode != 0 or not os.path.exists(obj):
                return None
            return functions_of(match.disasm(obj))

    def run(self, key: Tuple[str, int], show: int):
        """Tries the flips of one function and prints the best ones."""
        name = self.orig[key].name
        before = self.base[key]
        print(f"\n{name}: {before[0]} lines differ, {before[1]} with registers masked", flush=True)
        source_fns = [f for f in self.functions.values()
                      if any(s.body for s in f.sites) and self.is_function(f, key[0])]
        source_fns = [f for f in source_fns if f.cls] or source_fns
        if not source_fns:
            print("   not found in the source")
            return
        fn = source_fns[min(key[1], len(source_fns) - 1)]
        singles = self.flips(fn)
        results: List[tuple] = []
        failed: Set[int] = set()
        self.used = same = errors = 0
        matched = False

        def batch(trials: List[List[Flip]]):
            nonlocal same, errors, matched
            trials = trials[: self.limit - self.used]
            with ThreadPoolExecutor(self.jobs) as pool:
                for i in range(0, len(trials), self.jobs):
                    if matched:
                        break
                    part = trials[i:i + self.jobs]
                    self.used += len(part)
                    for trial, fns in zip(part, pool.map(lambda t: self.compile([e for f in t for e in f.edits]), part)):
                        score = self.score(key, fns) if fns else None
                        if score is None:
                            errors += 1
                            failed.update(id(f) for f in trial if len(trial) == 1)
                            continue
                        if fns[key].lines == self.ours[key].lines:
                            same += 1
                            score_kind = "same"
                        else:
                            score_kind = ""
                        others = [self.score(k, fns) for k in self.base if k != key]
                        olds = [s for k, s in self.base.items() if k != key]
                        better = sum(bool(o[0]) and n == (0, 0) for o, n in zip(olds, others))
                        worse = sum(not o[0] and n != (0, 0) for o, n in zip(olds, others))
                        results.append((score, trial, better, worse, score_kind, fns))
                        matched |= score[0] == 0

        batch([[f] for f in singles])
        if not matched:
            # A const that did not compile may need const functions below it.
            works = [f for f in singles if id(f) not in failed]
            getters = [f for f in works if f.adds and f.label.endswith("add const")]
            retry = [[f, *(g for g in getters if g is not f)] for f in singles if id(f) in failed and f.adds and getters]
            own = [f for f in works[:1] if f.label.startswith(fn.label + ":")]
            retry += [[f, *own] for f in singles if id(f) in failed and not f.adds and own and not own[0].adds]
            batch(retry[: max(0, (self.limit - self.used) // 2)])
        if not matched:
            changed = sorted((r for r in results if not r[4] and len(r[1]) == 1), key=lambda r: r[0])
            top = [r[1][0] for r in changed[:5]]
            batch([list(c) for n in (2, 3) for c in combinations(top, n)
                   if len({(e[0], e[1]) for f in c for e in f.edits}) == sum(len(f.edits) for f in c)])

        results.sort(key=lambda r: (r[0], len(r[1])))
        shown = [r for r in results if not r[4]][:show]
        for score, trial, better, worse, _, fns in shown:
            others = f"  (others: {better} new matches, {worse} lost)" if better or worse else ""
            word = "MATCH" if score[0] == 0 else f"{before[0]} -> {score[0]}"
            print(f"   {word:>10}  masked {before[1]} -> {score[1]}  " + "; ".join(f.label for f in trial) + others)
            if score[0] == 0:
                self.print_names(key, fns)
        print(f"   {self.used} compiled of {len(singles)} single flips and their combinations: "
              f"{len(results) - same} changed it, {same} did not, {errors} failed", flush=True)

    @staticmethod
    def is_function(fn: Function, key: str) -> bool:
        name, _, scope = key.rpartition("__") if "__" in key[1:] else (key, "", "")
        if not fn.cls:
            return fn.name in (key, name)  # a scope is then its namespace, or a class: members go first
        return fn.name == name and re.search(r"\d" + re.escape(fn.cls) + r"$", scope) is not None

    def print_names(self, key, fns: Dict):
        """The symbols that a match needs under another name."""
        old, new = self.orig[key].raw, fns[key].raw
        names = {}
        for a, b in zip(old, new):
            for x, y in zip(SYMBOL.findall(a), SYMBOL.findall(b)):
                if x != y and symbol_key(x) == symbol_key(y):
                    names[x] = y
        for x, y in names.items():
            print(f"               symbols.txt: {x} -> {y}")


def run(unit: str, function: Optional[str], jobs: int, limit: int, show: int):
    flips = Flips(unit, jobs, limit)
    todo = [k for k, s in flips.base.items() if s[0]]
    if function:
        exact = [k for k in todo if function in (k[0], flips.orig[k].name) or k[0].startswith(function + "__")]
        todo = exact or [k for k in todo if function in k[0]]
    missing = [flips.orig[k].name for k in flips.orig if k not in flips.ours]
    print(f"{unit}: {len(todo)} functions to try" + (f", {len(missing)} not in our object" if missing else ""))
    for key in todo:
        flips.run(key, show)
