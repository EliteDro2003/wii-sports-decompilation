"""Reads the functions of a PowerPC object quickly, for permute.py.

dtk writes a whole object as text. A search needs only one function, thousands
of times, so this compares instruction words. Each instruction becomes a token
without addresses: branch targets inside the function are left out, and data
labels count as equal, as in match.py. The value of a float constant is part of
its token when it is known.
"""

import re
import struct
from dataclasses import dataclass
from difflib import SequenceMatcher
from typing import Dict, List, Optional, Tuple

from flip_check import symbol_key

DATA_NAME = re.compile(r"lbl_|jumptable_|@|\.\.\.|\.(?:s?data|s?bss|rodata)")
LOCAL_SUFFIX = re.compile(r"\$\d+")
Token = Tuple[int, str]


def register_bits(word: int) -> int:
    """The bits of an instruction that name registers."""
    op = word >> 26
    d, a, b, c = 0x1F << 21, 0x1F << 16, 0x1F << 11, 0x1F << 6
    if op in (7, 8, 12, 13, 14, 15, 20, 21, 24, 25, 26, 27, 28, 29) or 32 <= op <= 57 or op in (60, 61):
        return d | a
    if op in (10, 11):
        return a
    if op == 23:
        return d | a | b
    if op == 31:
        xo = word >> 1 & 0x3FF
        if xo in (0, 32):
            return a | b
        if xo in (339, 467, 19, 144, 83, 146):
            return d
        return d | a if xo in (824, 597, 725) else d | a | b
    if op in (4, 59, 63):
        xo = word >> 1 & 0x3FF
        if op != 59 and xo in (0, 32, 64, 96):
            return a | b
        return d | a | b | c if xo & 0x1F >= 18 or op == 4 and xo & 0x1F >= 10 else d | a | b
    return 0


@dataclass
class Code:
    name: str
    tokens: List[Token]
    masked: List[Token]

    @property
    def complete(self) -> bool:
        """False when a float constant of the function is in another object."""
        return not any(t[1] == "LBL@109" and t[0] >> 26 in (48, 50) for t in self.tokens)


class Object:
    """The functions of an ELF object, read when they are asked for."""

    def __init__(self, data: bytes, constants: bool = True):
        self.data = data
        self.constants = constants
        shoff, = struct.unpack_from(">I", data, 0x20)
        shnum, shstr = struct.unpack_from(">HH", data, 0x30)
        self.sections = [struct.unpack_from(">10I", data, shoff + i * 40) for i in range(shnum)]
        self.symbols: List[Tuple[str, int, int, int, int]] = []  # name, value, size, info, section
        self.relocs: Dict[int, Dict[int, Tuple[int, int]]] = {}
        for sec in self.sections:
            if sec[1] == 2:
                names = self.sections[sec[6]][4]
                for off in range(sec[4], sec[4] + sec[5], 16):
                    n, value, size, info, _, shndx = struct.unpack_from(">IIIBBH", data, off)
                    end = data.index(b"\0", names + n)
                    self.symbols.append((data[names + n:end].decode("latin-1"), value, size, info, shndx))
        self.functions: Dict[Tuple[str, int], int] = {}
        self.keys: Dict[str, Tuple[str, int]] = {}
        count: Dict[str, int] = {}
        order = sorted((s[4], s[1], i) for i, s in enumerate(self.symbols) if s[3] & 15 == 2 and s[4])
        for _, _, i in order:
            name = self.symbols[i][0]
            key = symbol_key(name)
            n = count[key] = count.get(key, -1) + 1
            self.functions[key, n] = i
            self.keys[name] = (key, n)

    def section_relocs(self, section: int) -> Dict[int, Tuple[int, int]]:
        if section not in self.relocs:
            table = self.relocs[section] = {}
            for sec in self.sections:
                if sec[1] == 4 and sec[7] == section:
                    for off, info, add in struct.iter_unpack(">IIi", self.data[sec[4]:sec[4] + sec[5]]):
                        table[off & ~3] = (info, add)
        return self.relocs[section]

    def constant(self, symbol: int, addend: int, size: int) -> str:
        name, value, _, _, shndx = self.symbols[symbol]
        if not 0 < shndx < len(self.sections) or self.sections[shndx][1] != 1:
            return ""
        start = self.sections[shndx][4] + value + addend
        return self.data[start:start + size].hex()

    def code(self, key: Tuple[str, int]) -> Optional[Code]:
        if key not in self.functions:
            return None
        name, value, size, _, shndx = self.symbols[self.functions[key]]
        relocs = self.section_relocs(shndx)
        start = self.sections[shndx][4] + value
        tokens: List[Token] = []
        masked: List[Token] = []
        for i, (word,) in enumerate(struct.iter_unpack(">I", self.data[start:start + size])):
            op, target = word >> 26, ""
            if reloc := relocs.get(value + i * 4):
                info, addend = reloc
                kind = info & 0xFF
                target = LOCAL_SUFFIX.sub("$", symbol_key(self.symbols[info >> 8][0]))
                if op == 18:
                    word &= 0xFC000003
                else:
                    word &= 0xFFE00000 if kind == 109 else 0xFFFF0000
                    if not target or DATA_NAME.match(target):
                        target = "LBL"
                        if self.constants and kind == 109 and op in (48, 50):
                            target += self.constant(info >> 8, addend, 4 if op == 48 else 8)
                    elif addend:
                        target += f"+{addend:x}"
                target += f"@{kind}"
            elif op == 18:
                word &= 0xFC000003
            elif op == 16:
                word &= 0xFFFF0003
            tokens.append((word, target))
            masked.append((word & ~register_bits(word), target))
        return Code(name, tokens, masked)


def distance(a: List[Token], b: List[Token]) -> int:
    """Lines that differ: a changed instruction counts twice, as in match.py."""
    start, end = 0, 0
    top = min(len(a), len(b))
    while start < top and a[start] == b[start]:
        start += 1
    while end < top - start and a[-1 - end] == b[-1 - end]:
        end += 1
    a, b = a[start:len(a) - end], b[start:len(b) - end]
    if not a or not b:
        return len(a) + len(b)
    same = sum(m.size for m in SequenceMatcher(None, a, b, False).get_matching_blocks())
    result = len(a) + len(b) - 2 * same
    if len(a) == len(b):
        result = min(result, 2 * sum(x != y for x, y in zip(a, b)))
    return result
