"""Puts many variants of one function into one file, for permute.py and try_many.py.

The compiler costs far more for each file than for each function. So every
variant becomes a renamed copy of the function (Calc_pm0007), next to the
original, and one compile gives the code of all of them:
- A copy of a member function also gets a copy of its declaration in the class.
- When a variant changes an inline helper, it gets its own copy of the helper
  and of every inline function that calls the helper.
- The first copy in a file is the unchanged function. If its code is not the
  known one, the file says nothing about the others.
- The compiler names the line of an error, and so the copy that has it.

This is for searching only. A copy can give other code than the function alone,
so compile a result alone before you trust it.
"""

import bisect
import re
from dataclasses import dataclass
from typing import Dict, Generator, List, Optional, Sequence, Set, Tuple

import flip_check
import ppc_object

TAG = re.compile(r"_pm\d{4}")
HERE = "\0"
Edit = Tuple[int, int, str]  # start, end, new text
# A compile is a generator: it yields the files that it needs next, and is sent the
# object (or None) and the messages of each. So one compiler process can serve many.
Answer = List[Tuple[Optional[bytes], str]]
Compile = Generator[List[str], Answer, list]


class NotPossible(Exception):
    """This function cannot be copied under another name."""


def tag(n: int) -> str:
    return f"_pm{n:04d}"


@dataclass
class Span:
    """One declaration or definition: the text from start to end."""
    start: int
    name: int
    end: int
    body: Optional[Tuple[int, int]]
    in_class: bool


@dataclass
class Member:
    """A function that gets copies."""
    name: str
    target: bool  # scored, so it needs code of its own; else an inline helper
    spans: List[Span]


@dataclass
class Variant:
    """New bodies by the index of the member, and edits of the text (const and types)."""
    bodies: Dict[int, str]
    edits: Sequence[Edit] = ()
    helpers: bool = False  # it needs its own copies of the helpers
    # For try_many.py: the first function as a whole and its declaration, with HERE
    # where the number of the copy goes.
    whole: Optional[str] = None
    declaration: Optional[str] = None


def span_of(code: str, name: str, site: flip_check.Site) -> Span:
    """The whole declaration that a site belongs to. code has no comments and strings."""
    pos, depth = site.close - 1, 0
    while True:
        depth += (code[pos] == ")") - (code[pos] == "(")
        if depth == 0:
            break
        pos -= 1
    at = code.rindex(name, 0, pos)
    if code[at + len(name):pos].strip():
        raise NotPossible(f"no name before the parameters of {name}")
    start = at
    while start and code[start - 1] not in ";{}" and not (
            code[start - 1] == ":" and code[start] != ":" and code[start - 2] != ":"):
        start -= 1
    start += len(code[start:at]) - len(code[start:at].lstrip())
    head = code[start:at]
    if re.search(r"\b(template|operator|asm)\b|~\s*$", head) or not head.strip():
        raise NotPossible(f"{name} is a template, an operator, a constructor or assembly")
    end = site.body[1] if site.body else code.index(";", site.const_end) + 1
    return Span(start, at, end, site.body, False)


class Copies:
    """Makes the files. functions: the scored ones first, then the helpers that can change."""

    def __init__(self, text: str, flips: flip_check.Flips, path: str,
                 functions: List[Tuple[flip_check.Function, flip_check.Site]], targets: int, extra: str = ""):
        self.text, self.code, self.extra = text, flips.codes[path], extra
        self.members: List[Member] = []
        chosen = list(functions)
        # Inline functions that call a helper pass its changes on.
        with_body = [(f, s) for f in flips.functions.values() for s in f.sites if s.body]
        names: Set[str] = {f.name for f, _ in functions[targets:]}
        used: Set[str] = set()  # what the scored functions can reach
        new = {f.name for f, _ in functions[:targets]}
        while names and new:
            used |= new
            new = {n for f, s in with_body if f.name in new
                   for n in re.findall(r"\w+(?=\s*\()", self.code[slice(*s.body)])} - used
        self.passed_on = True
        while names:
            called = re.compile(r"\b(?:" + "|".join(map(re.escape, names)) + r")\s*\(")
            more = [(f, s) for f, s in with_body if f.name in used and all(s is not t for _, t in chosen) and
                    called.search(self.code, *s.body)]
            chosen += more
            names = {f.name for f, _ in more}
        for i, (f, site) in enumerate(chosen):
            try:
                self.members.append(self.member(flips, f, site, i < targets))
            except NotPossible:
                if i < targets:
                    raise
                self.passed_on = False  # changes of helpers need a file of their own
        self.helpers = [m for m in self.members if not m.target]
        self.refer = re.compile(r"\b(" + "|".join(sorted({re.escape(m.name) for m in self.helpers})) + r")\b") \
            if self.helpers else None

    def member(self, flips: flip_check.Flips, f: flip_check.Function, site: flip_check.Site, target: bool) -> Member:
        if f.name == f.cls or f.name.startswith("~"):
            raise NotPossible("constructors and destructors have fixed names")
        sites = list(f.sites)
        if all(s.body for s in sites) and f.cls:
            # The declaration can spell the types in another way.
            same = [g for g in flips.functions.values() if g.cls == f.cls and g.name == f.name and g is not f and
                    not any(s.body for s in g.sites)]
            if len(same) == 1:
                sites += same[0].sites
        spans = [span_of(self.code, f.name, s) for s in sites if s is site or not s.body]
        for span in spans:
            # A definition outside of its class has the class in front of the name.
            span.in_class = bool(f.cls) and not re.search(r"::\s*$", self.code[span.start:span.name])
        if target and any(s.body and s.in_class for s in spans):
            raise NotPossible("its body is inside the class")
        return Member(f.name, target, spans)

    def covers(self, start: int, end: int) -> Optional[bool]:
        """Whether an edit is inside of what gets copies: None if not, else True for a helper."""
        for m in self.members:
            for s in m.spans:
                if s.start <= start and end <= s.end:
                    return not m.target
        return None

    def copy(self, index: int, span: Span, v: Variant, n: int) -> str:
        m = self.members[index]
        given = v.whole if span.body else v.declaration
        if index == 0 and given is not None:
            return given.replace(HERE, tag(n))
        edits = [(span.name, span.name + len(m.name), m.name + tag(n))]
        edits += [e for e in set(v.edits) if span.start <= e[0] and e[1] <= span.end]
        if span.body and index in v.bodies:
            edits.append((*span.body, v.bodies[index]))
        # A copy must not take a place in the vtable, and must not be dropped as unused.
        drop = r"\bvirtual\b" + (r"|\binline\b|\bstatic\b" if m.target and not span.in_class else "")
        edits += [(span.start + d.start(), span.start + d.end(), "")
                  for d in re.finditer(drop, self.code[span.start:span.name])]
        parts, last = [], span.start
        for start, end, new in sorted(edits):
            if start < last:
                continue
            parts += [self.text[last:start], new]
            last = end
        out = "".join(parts) + self.text[last:span.end]
        if v.helpers and self.refer:
            out = self.refer.sub(lambda r: r.group() + tag(n), out)
        return out

    def file(self, variants: Sequence[Variant], outer: Sequence[Edit] = ()) -> Tuple[str, List[Tuple[int, int]]]:
        """The text with a copy for each variant, and the first line of every piece with
        the number of its variant (-1 for text that all share).

        outer: edits outside of what is copied, the same for all variants."""
        places: List[Tuple[int, int, int, Optional[Span]]] = [(a, b, -1, None) for a, b, _ in outer]
        news = {(a, b): new for a, b, new in outer}
        for i, m in enumerate(self.members):
            places += [(s.start, s.end, i, s) for s in m.spans]
        pieces: List[Tuple[int, str]] = [(-1, self.extra)]
        last = 0
        for start, end, i, span in sorted(places, key=lambda p: p[:3]):
            if start < last:
                continue
            pieces.append((-1, self.text[last:start]))
            last = end
            if span is None:
                pieces.append((-1, news[start, end]))
                continue
            if not (self.members[i].target and span.body):
                pieces.append((-1, self.text[start:end]))
            for n, v in enumerate(variants):
                if self.members[i].target or v.helpers:
                    pieces.append((n, "\n" + self.copy(i, span, v, n)))
            pieces.append((-1, "\n"))
        pieces.append((-1, self.text[last:]))
        lines, line = [], 1
        for n, piece in pieces:
            lines.append((line + piece.startswith("\n"), n))
            line += piece.count("\n")
        return "".join(p for _, p in pieces), lines

    def compile(self, variants: Sequence[Variant], outer: Sequence[Edit] = (), constants: bool = True) -> Compile:
        """The result (Compiled) of each variant, or None where it does not compile."""
        out: List[Optional[Compiled]] = [None] * len(variants)
        todo = [list(range(len(variants)))] if variants else []
        while todo:
            files = [self.file([Variant({}), *(variants[i] for i in part)], outer) for part in todo]
            answers = yield [text for text, _ in files]
            parts, todo = todo, []
            for part, (_, lines), (data, message) in zip(parts, files, answers):
                if data:
                    obj = ppc_object.Object(data, constants)
                    found = codes(obj)
                    for n, i in enumerate(part, 1):
                        out[i] = Compiled(obj, found, n)
                    continue
                bad = owners(message, lines)
                if 0 in bad or outer and -1 in bad:
                    continue  # a change that all share is wrong
                rest = [i for n, i in enumerate(part, 1) if n not in bad]
                if len(rest) < len(part):
                    todo += [rest] if rest else []
                elif len(part) > 1:  # no line, or one in the shared text
                    todo += [part[:len(part) // 2], part[len(part) // 2:]]
        return out


def together(jobs: Sequence[Compile]) -> Compile:
    """Several compiles as one: what they need at the same time goes to the compiler together."""
    results: list = [None] * len(jobs)
    answers: Dict[int, Optional[Answer]] = dict.fromkeys(range(len(jobs)))
    while answers:
        wanted: Dict[int, List[str]] = {}
        for i, answer in answers.items():
            try:
                wanted[i] = jobs[i].send(answer)
            except StopIteration as e:
                results[i] = e.value
        if not wanted:
            break
        found = iter((yield [text for texts in wanted.values() for text in texts]))
        answers = {i: [next(found) for _ in texts] for i, texts in wanted.items()}
    return results


@dataclass
class Compiled:
    """One copy in an object."""
    obj: ppc_object.Object
    found: Dict[Tuple[str, int], Tuple[str, int]]
    n: int

    def code(self, symbol: str, first: bool = False) -> Optional[ppc_object.Code]:
        """The code of a function, by the symbol of the original. first: of the unchanged copy."""
        key = self.found.get((flip_check.symbol_key(symbol), 0 if first else self.n))
        return untag(self.obj.code(key)) if key else None


def owners(message: str, lines: List[Tuple[int, int]]) -> Set[int]:
    """The variants that the compiler complains about. -1 stands for the shared text."""
    starts = [first for first, _ in lines]
    bad: Set[int] = set()
    for m in re.finditer(r"^#\s*(\d+): ", message, re.M):
        line = int(m.group(1))
        first, n = lines[max(bisect.bisect_right(starts, line) - 1, 0)]
        # After a syntax error the compiler can be lost: it stumbles over the start of what
        # follows, and then nothing that it says counts.
        if bad and (n < 0 or line == first and n not in bad):
            break
        bad.add(n)
    return bad


def codes(obj: ppc_object.Object) -> Dict[Tuple[str, int], Tuple[str, int]]:
    """The copies in an object: name and class of the original, and number, to the key in the object."""
    found = {}
    for full, key in obj.keys.items():
        if m := TAG.search(full):
            found[flip_check.symbol_key(full.replace(m.group(), "", 1)), int(m.group()[3:])] = key
    return found


def untag(code: ppc_object.Code) -> ppc_object.Code:
    """The code of a copy with the names of the original."""
    for tokens in (code.tokens, code.masked):
        for i, (word, target) in enumerate(tokens):
            if "_pm" in target:
                tokens[i] = (word, TAG.sub("", target))
    code.name = TAG.sub("", code.name)
    return code
