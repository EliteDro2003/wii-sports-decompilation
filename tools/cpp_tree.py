"""A small parser for C++ function bodies, for permute.py.

It works on preprocessed text and turns the tokens of one body into nested
tuples: (kind, field, ...). A field is a string, None or another tuple. Tuples
make it cheap to change one place and share the rest. It is not a real C++
parser: what it does not know becomes a "raw" node, which is printed unchanged.

Statements: block, if, for, while, do, switch, return, decl, expr, raw, empty
Expressions: atom, bin, assign, un, post, call, index, member, cast, cond, raw
"""

import re
from typing import Callable, Dict, Iterator, List, Optional, Set, Tuple

Node = tuple
Path = Tuple[int, ...]

TOKEN = re.compile(r"""
    L?"(?:\\.|[^"\\])*" | L?'(?:\\.|[^'\\])*' |
    0[xX][0-9A-Fa-f]+[uUlL]* | 0[bB][01]+ | (?:\d+\.\d*|\.\d+|\d+)(?:[eE][+-]?\d+)?[fFuUlL]* |
    [A-Za-z_]\w* |
    <<=|>>=|\.\.\.|->\*|::|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]= |
    [^\s\w]
""", re.X)

BUILTIN = set("void bool char short int long float double signed unsigned "
              "s8 u8 s16 u16 s32 u32 s64 u64 f32 f64 BOOL size_t wchar_t".split())
PRECEDENCE = {op: i for i, ops in enumerate(
    ("||", "&&", "|", "^", "&", "== !=", "< > <= >=", "<< >>", "+ -", "* / %")) for op in ops.split()}
ASSIGN = set("= += -= *= /= %= &= |= ^= <<= >>=".split())
IDENT = re.compile(r"[A-Za-z_]\w*$")


class ParseError(Exception):
    pass


def tokenize(text: str) -> List[str]:
    return TOKEN.findall(text)


class Parser:
    def __init__(self, text: str, types: Set[str]):
        self.t = tokenize(text)
        self.i = 0
        self.types = types

    def peek(self, n: int = 0) -> str:
        return self.t[self.i + n] if self.i + n < len(self.t) else ""

    def next(self) -> str:
        self.i += 1
        return self.t[self.i - 1]

    def expect(self, token: str):
        if self.peek() != token:
            raise ParseError(f"expected {token}, found {' '.join(self.t[self.i:self.i + 8])}")
        self.i += 1

    def balanced(self) -> List[str]:
        """The tokens of one bracket pair, with the brackets."""
        start, depth = self.i, 0
        while self.i < len(self.t):
            token = self.next()
            depth += (token in "({[") - (token in ")}]")
            if depth == 0:
                break
        return self.t[start:self.i]

    # --- Types ---

    def qualified(self, i: int) -> int:
        """The position after a possibly qualified name with template arguments."""
        if i < len(self.t) and self.t[i] == "::":
            i += 1
        while i < len(self.t) and IDENT.match(self.t[i]):
            i += 1
            if i < len(self.t) and self.t[i] == "<":
                j, depth = i, 0
                while j < len(self.t) and (re.match(r"[\w:<>,*&]+$", self.t[j])):
                    depth += (self.t[j] == "<") - (self.t[j] == ">") - 2 * (self.t[j] == ">>")
                    j += 1
                    if depth <= 0:
                        break
                if depth == 0 and j < len(self.t) and self.t[j] in ("(", "::", ">", ",", "*", "&") or \
                        depth == 0 and j < len(self.t) and IDENT.match(self.t[j]):
                    i = j
            if i + 1 < len(self.t) and self.t[i] == "::" and (IDENT.match(self.t[i + 1]) or self.t[i + 1] == "~"):
                i += 1
                continue
            break
        return i

    def type_end(self, i: int) -> int:
        """The position after a type that starts at i, or i if there is none."""
        start = i
        while self.t[i:i + 1] and self.t[i] in ("const", "volatile", "static", "register"):
            i += 1
        if self.t[i:i + 1] and self.t[i] in BUILTIN:
            while self.t[i:i + 1] and self.t[i] in BUILTIN:
                i += 1
        else:
            if self.t[i:i + 1] and self.t[i] in ("struct", "class", "enum"):
                i += 1
            j = self.qualified(i)
            if j == i:
                return start
            i = j
        while self.t[i:i + 1] and self.t[i] in ("const", "*", "&"):
            i += 1
        return i

    # --- Statements ---

    def block(self) -> Node:
        self.expect("{")
        out: List[Node] = []
        while self.peek() != "}":
            if not self.peek():
                raise ParseError("unexpected end")
            out += self.statement()
        self.i += 1
        return ("block", *out)

    def one(self) -> Node:
        s = self.statement()
        return s[0] if len(s) == 1 else ("block", *s)

    def paren(self) -> Node:
        self.expect("(")
        e = self.expr()
        self.expect(")")
        return e

    def statement(self) -> List[Node]:
        t = self.peek()
        if t == "{":
            return [self.block()]
        if t == ";":
            self.i += 1
            return [("empty",)]
        if t == "if":
            self.i += 1
            cond, then, other = self.paren(), self.one(), None
            if self.peek() == "else":
                self.i += 1
                other = self.one()
            return [("if", cond, then, other)]
        if t == "for":
            self.i += 1
            self.expect("(")
            init = self.statement()
            if len(init) != 1:
                raise ParseError("several variables in for")
            cond = None if self.peek() == ";" else self.expr()
            self.expect(";")
            step = None if self.peek() == ")" else self.expr()
            self.expect(")")
            return [("for", init[0], cond, step, self.one())]
        if t == "while":
            self.i += 1
            return [("while", self.paren(), self.one())]
        if t == "do":
            self.i += 1
            body = self.one()
            self.expect("while")
            cond = self.paren()
            self.expect(";")
            return [("do", body, cond)]
        if t == "switch":
            self.i += 1
            return [("switch", self.paren(), self.one())]
        if t == "return":
            self.i += 1
            e = None if self.peek() == ";" else self.expr()
            self.expect(";")
            return [("return", e)]
        if t in ("case", "default"):
            start = self.i
            while self.next() != ":":
                pass
            return [("raw", " ".join(self.t[start:self.i]))]
        if IDENT.match(t) and self.peek(1) == ":" and t not in ("public", "private"):
            self.i += 2
            return [("raw", t + " :")]
        if t in ("break", "continue", "goto", "asm", "typedef", "struct", "class", "enum", "using", "#", "static"):
            return [self.raw_statement()]
        start = self.i
        try:
            if (decl := self.declaration()) is not None:
                return decl
        except ParseError:
            pass
        self.i = start
        try:
            e = self.expr()
            self.expect(";")
            return [("expr", e)]
        except ParseError:
            self.i = start
            return [self.raw_statement()]

    def raw_statement(self) -> Node:
        start = self.i
        while self.i < len(self.t):
            if self.peek() in ("(", "{", "["):
                self.balanced()
            elif self.next() == ";":
                break
        return ("raw", " ".join(self.t[start:self.i]))

    def declaration(self) -> Optional[List[Node]]:
        end = self.type_end(self.i)
        if end == self.i or not IDENT.match(self.t[end]) or self.t[end + 1] not in ("=", ";", "(", "[", ","):
            return None
        kind = self.t[self.i:end]
        stem = list(kind)
        while stem and stem[-1] in ("*", "&", "const"):
            stem.pop()
        self.i = end
        out: List[Node] = []
        while True:
            name = self.next()
            dims = ""
            while self.peek() == "[":
                dims += " ".join(self.balanced())
            init, style = None, None
            if self.peek() == "=":
                self.i += 1
                style = "="
                init = ("raw", " ".join(self.balanced())) if self.peek() == "{" else self.expr()
            elif self.peek() == "(":
                args = self.arguments()
                style, init = "(", ("args", *args)
            out.append(("decl", " ".join(kind), name, dims, style, init))
            if self.next() == ";":
                return out
            if self.t[self.i - 1] != ",":
                raise ParseError("declaration")
            kind = list(stem)
            while self.peek() in ("*", "&", "const"):
                kind.append(self.next())

    # --- Expressions ---

    def expr(self) -> Node:
        e = self.assignment()
        while self.peek() == ",":
            self.i += 1
            e = ("comma", e, self.assignment())
        return e

    def assignment(self) -> Node:
        left = self.conditional()
        if self.peek() in ASSIGN:
            op = self.next()
            if self.peek() == "{":
                return ("assign", op, left, ("raw", " ".join(self.balanced())))
            return ("assign", op, left, self.assignment())
        return left

    def conditional(self) -> Node:
        cond = self.binary(0)
        if self.peek() == "?":
            self.i += 1
            a = self.expr()
            self.expect(":")
            return ("cond", cond, a, self.assignment())
        return cond

    def binary(self, level: int) -> Node:
        left = self.unary()
        while (p := PRECEDENCE.get(self.peek(), -1)) >= level:
            op = self.next()
            left = ("bin", op, left, self.binary(p + 1))
        return left

    def is_cast(self) -> int:
        """The position of the closing bracket if "(" starts a cast, or 0."""
        end = self.type_end(self.i + 1)
        if end == self.i + 1 or self.t[end:end + 1] != [")"]:
            return 0
        inside, after = self.t[self.i + 1:end], self.t[end + 1:end + 2] or [""]
        if not re.match(r"[\w\"'(~!.{&*:-]", after[0]) or after[0] == "->":
            return 0
        known = inside[-1] in ("*", "&") or any(t in BUILTIN or t == "const" for t in inside) or inside[-1] in self.types
        if not known or after[0] in ("&", "*", "-") and not (inside[-1] in "*&" or inside[-1] in BUILTIN):
            return 0
        return end

    def unary(self) -> Node:
        t = self.peek()
        if t in ("-", "+", "!", "~", "*", "&", "++", "--"):
            self.i += 1
            return ("un", t, self.unary())
        if t == "(" and (end := self.is_cast()):
            text = " ".join(self.t[self.i:end + 1])
            self.i = end + 1
            if self.peek() == "{":
                return self.postfix(("raw", text + " " + " ".join(self.balanced())))
            return ("cast", text, self.unary())
        if t in ("new", "delete", "sizeof", "throw", "::") and (t != "::" or self.peek(1) in ("new", "delete")):
            start = self.i
            while self.peek() not in (";", ",", ")", ""):
                if self.peek() in ("(", "[", "{"):
                    self.balanced()
                    if t == "sizeof":
                        break
                else:
                    self.i += 1
            return ("raw", " ".join(self.t[start:self.i]))
        return self.postfix(self.primary())

    def primary(self) -> Node:
        t = self.peek()
        if t == "(":
            return self.paren()
        if t.endswith("_cast") and self.peek(1) == "<":
            start, depth = self.i, 0
            self.i += 1
            while True:
                token = self.next()
                depth += (token == "<") - (token == ">") - 2 * (token == ">>")
                if depth <= 0:
                    break
            text = " ".join(self.t[start:self.i])
            return ("named", text, self.paren())
        if re.match(r"L?[\"'\d.]", t):
            self.i += 1
            while t[-1:] == '"' and self.peek()[-1:] == '"':
                t += " " + self.next()
            return ("atom", t)
        if t in BUILTIN or t == "::" or t == "operator" or IDENT.match(t):
            if t == "operator":
                start = self.i
                while self.peek() != "(":
                    self.i += 1
                return ("atom", " ".join(self.t[start:self.i]))
            end = self.qualified(self.i)
            if end == self.i:
                raise ParseError(t)
            text = "".join(self.t[self.i:end])
            self.i = end
            return ("atom", text)
        raise ParseError(f"expression at {' '.join(self.t[self.i:self.i + 8])}")

    def arguments(self) -> List[Node]:
        self.expect("(")
        args: List[Node] = []
        while self.peek() != ")":
            args.append(self.assignment())
            if self.peek() == ",":
                self.i += 1
            elif self.peek() != ")":
                raise ParseError("arguments")
        self.i += 1
        return args

    def postfix(self, e: Node) -> Node:
        while True:
            t = self.peek()
            if t == "(":
                e = ("call", e, *self.arguments())
            elif t == "[":
                self.i += 1
                e = ("index", e, self.expr())
                self.expect("]")
            elif t in (".", "->"):
                self.i += 1
                if self.peek() == "operator" or self.peek() == "~":
                    raise ParseError("operator call")
                end = self.qualified(self.i)
                e = ("member", t, e, "".join(self.t[self.i:end]))
                self.i = end
            elif t in ("++", "--"):
                self.i += 1
                e = ("post", t, e)
            else:
                return e


# --- Printing ---------------------------------------------------------------

LEVEL = {"comma": 0, "assign": 1, "cond": 2, "bin": 3, "un": 20, "cast": 20}


def level(e: Node) -> int:
    if e[0] == "bin":
        return 3 + PRECEDENCE[e[1]]
    if e[0] == "raw" and re.match(r"(::\s*)?(new|delete|throw|\()", e[1]):
        return 20
    return LEVEL.get(e[0], 30)


def show(e: Node, least: int = 0) -> str:
    """The text of an expression, in brackets if it binds weaker than least."""
    k = e[0]
    if k in ("atom", "raw"):
        s = e[1]
    elif k == "bin":
        p = level(e)
        s = f"{show(e[2], p)} {e[1]} {show(e[3], p + 1)}"
    elif k == "assign":
        s = f"{show(e[2], 2)} {e[1]} {show(e[3], 1)}"
    elif k == "un":
        x = show(e[2], 20)
        s = e[1] + (" " if x[:1] == e[1][-1] else "") + x
    elif k == "post":
        s = show(e[2], 30) + e[1]
    elif k == "call":
        s = f"{show(e[1], 30)}({', '.join(show(a, 1) for a in e[2:])})"
    elif k == "args":
        s = f"({', '.join(show(a, 1) for a in e[1:])})"
    elif k == "index":
        s = f"{show(e[1], 30)}[{show(e[2])}]"
    elif k == "member":
        s = f"{show(e[2], 30)}{e[1]}{e[3]}"
    elif k == "cast":
        s = f"{e[1]} {show(e[2], 20)}"
    elif k == "named":
        s = f"{e[1]}({show(e[2])})"
    elif k == "cond":
        s = f"{show(e[1], 3)} ? {show(e[2])} : {show(e[3], 1)}"
    elif k == "comma":
        s = f"{show(e[1])}, {show(e[2], 1)}"
    else:
        raise ValueError(k)
    return f"({s})" if level(e) < least else s


def simple(s: Node) -> str:
    """A declaration or expression statement without its semicolon."""
    if s[0] == "expr":
        return show(s[1])
    if s[0] == "decl":
        _, kind, name, dims, style, init = s
        if kind.startswith("__typeof__"):
            kind = re.sub(r" *(::|->|[.()]) *", r"\1", kind).replace(")*", ") *")
        head = f"{kind} {name}{dims}"
        return head if init is None else head + show(init) if style == "(" else f"{head} = {show(init, 1)}"
    if s[0] == "empty":
        return ""
    return s[1].rstrip("; ")


KEPT: Dict[tuple, Tuple[Node, str]] = {}


def kept(function: Callable[[Node], str], node: Node) -> str:
    """The text of a node. Variants share most of their nodes, so it is remembered."""
    key = (function, id(node))
    if (found := KEPT.get(key)) is None:
        if len(KEPT) > 100000:
            KEPT.clear()
        found = KEPT[key] = (node, function(node))  # the node stays, and so its id
    return found[1]


def lines(s: Node, pad: str = "") -> Iterator[str]:
    """The text of a statement, one line per simple statement."""
    k = s[0]
    deep = pad + "    "

    def body(b: Node) -> Iterator[str]:
        for x in b[1:] if b[0] == "block" else (b,):
            yield from lines(x, deep)

    if k == "block":
        yield pad + "{"
        yield from body(s)
        yield pad + "}"
    elif k == "if":
        yield f"{pad}if ({kept(show, s[1])}) {{"
        yield from body(s[2])
        if s[3] is not None:
            yield pad + "} else {"
            yield from body(s[3])
        yield pad + "}"
    elif k == "for":
        cond = kept(show, s[2]) if s[2] else ""
        yield f"{pad}for ({kept(simple, s[1])}; {cond}; {kept(show, s[3]) if s[3] else ''}) {{"
        yield from body(s[4])
        yield pad + "}"
    elif k in ("while", "switch"):
        yield f"{pad}{k} ({kept(show, s[1])}) {{"
        yield from body(s[2])
        yield pad + "}"
    elif k == "do":
        yield pad + "do {"
        yield from body(s[1])
        yield f"{pad}}} while ({kept(show, s[2])});"
    elif k == "return":
        yield f"{pad}return{' ' + kept(show, s[1]) if s[1] else ''};"
    elif k == "raw":
        yield pad + s[1]
    else:
        yield f"{pad}{kept(simple, s)};"


# --- Walking and changing ---------------------------------------------------

def walk(node: Node, path: Path = ()) -> Iterator[Tuple[Path, Node]]:
    """Every node with its path, the outer ones first."""
    todo = [(path, node)]
    while todo:
        item = todo.pop()
        yield item
        path, node = item
        for i in range(len(node) - 1, 0, -1):
            if isinstance(node[i], tuple):
                todo.append((path + (i,), node[i]))


def get(node: Node, path: Path) -> Node:
    for i in path:
        node = node[i]
    return node


def put(node: Node, path: Path, new) -> Node:
    if not path:
        return new
    i = path[0]
    return node[:i] + (put(node[i], path[1:], new),) + node[i + 1:]


def transform(node: Node, change: Callable[[Node], Optional[Node]]) -> Node:
    """Replaces every node for which change returns one."""
    new = change(node)
    if new is not None:
        return new
    fields = tuple(transform(f, change) if isinstance(f, tuple) else f for f in node)
    return fields if fields != node else node


def names(node: Node) -> Set[str]:
    """All identifiers in a node, also those in raw text."""
    found: Set[str] = set()
    for _, n in walk(node):
        if n[0] in ("atom", "raw"):
            found.update(re.findall(r"[A-Za-z_]\w*", n[1]))
        elif n[0] in ("member",):
            found.add(n[3])
    return found
