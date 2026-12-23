"""Predicts whether a unit can be marked Matching, without linking the game.

Used by `tools/match.py unit`. It does for one unit what the linker does for
the whole game:

  1. drop the symbols nothing refers to (MWLD strips symbol by symbol),
  2. drop weak symbols that another object provides,
  3. pack what is left at the unit's addresses from splits.txt,
  4. apply the relocations with the addresses from symbols.txt,

and then compares the bytes with the original DOL. That comparison decides the
verdict. The rest of this file explains a difference in terms of functions,
strings, constants and vtables.

What it reads: our object, every object from the split (build/<ver>/obj), the
objects the current link uses (from build.ninja), splits.txt, symbols.txt, the
linker script and orig/<ver>/sys/main.dol.
"""

import os
import re
import struct
from bisect import bisect_right
from difflib import SequenceMatcher
from typing import Dict, List, NamedTuple, Optional, Set, Tuple

TEXT = (".init", ".text")
NOBITS = (".bss", ".sbss", ".sbss2")
R_ADDR32, R_LO, R_HI, R_HA, R_REL24, R_REL14, R_SDA21 = 1, 4, 5, 6, 10, 11, 109
SHN_ABS = 0xFFF1
LOCAL, GLOBAL, WEAK = 0, 1, 2
# Defined by the linker itself, so in no object and not in symbols.txt.
LINKER_SYMBOL = re.compile(
    r"_(SDA2?_BASE_|stack_(addr|end)|db_stack_(addr|end)|[fe]_\w+|rom_copy_info|bss_init_info|"
    r"eti_init_info|ctors(\$\d+)?|dtors(\$\d+)?)$|__Arena(Lo|Hi)$|_(f|e|s)?(rodata|data|bss|text)\w*$")


class Sym(NamedTuple):
    name: str
    value: int
    size: int
    bind: int
    type: int
    shndx: int


class Reloc(NamedTuple):
    offset: int
    type: int
    sym: int
    addend: int


class Elf:
    """The parts of a relocatable PowerPC ELF file that matter for linking."""

    def __init__(self, path: str, full: bool = True):
        self.path = path
        with open(path, "rb") as f:
            b = self.raw = f.read()
        head = struct.unpack(">16sHHIIIIIHHHHHH", b[:52])
        shoff, shnum, shstr = head[6], head[12], head[13]
        self.sections = [struct.unpack_from(">10I", b, shoff + 40 * i) for i in range(shnum)]
        strs = self.sections[shstr][4]
        self.names = [self._str(strs + s[0]) for s in self.sections]
        self.syms: List[Sym] = []
        for s in self.sections:
            if s[1] == 2:
                base = self.sections[s[6]][4]
                for n, v, sz, info, _, sh in struct.iter_unpack(">IIIBBH", b[s[4]:s[4] + s[5]]):
                    self.syms.append(Sym(self._str(base + n), v, sz, info >> 4, info & 15, sh))
        self.relocs: Dict[int, List[Reloc]] = {}
        self.align: List[int] = []
        if not full:
            return
        for s in self.sections:
            if s[1] == 4:
                self.relocs[s[7]] = [Reloc(o, i & 0xFF, i >> 8, a) for o, i, a in
                                     struct.iter_unpack(">IIi", b[s[4]:s[4] + s[5]])]
        # MWCC records each symbol's alignment in .comment: 0x2C bytes of
        # header, then 8 bytes per symbol.
        if ".comment" in self.names:
            s = self.sections[self.names.index(".comment")]
            self.align = [a for a, _ in struct.iter_unpack(">II", b[s[4] + 0x2C:s[4] + s[5]])]

    def _str(self, off: int) -> str:
        return self.raw[off:self.raw.index(0, off)].decode("latin1")

    def data(self, sec: int) -> bytes:
        s = self.sections[sec]
        return bytes(s[5]) if s[1] == 8 else self.raw[s[4]:s[4] + s[5]]


class Dol:
    def __init__(self, path: str):
        with open(path, "rb") as f:
            b = f.read()
        off = struct.unpack(">18I", b[0:72])
        addr = struct.unpack(">18I", b[72:144])
        size = struct.unpack(">18I", b[144:216])
        self.segments = [(a, b[o:o + n]) for o, a, n in zip(off, addr, size) if n]

    def read(self, addr: int, size: int) -> Optional[bytes]:
        for a, d in self.segments:
            if a <= addr and addr + size <= a + len(d):
                return d[addr - a:addr - a + size]
        return None

    def cstr(self, addr: int, limit: int = 0x400) -> bytes:
        for a, d in self.segments:
            if a <= addr < a + len(d):
                return d[addr - a:addr - a + limit].split(b"\0")[0]
        return b""


class OrigSym(NamedTuple):
    name: str
    addr: int
    size: int
    section: str
    scope: str
    is_func: bool


class Project:
    """Everything about the game that does not depend on the unit checked."""

    def __init__(self, root: str, version: str):
        self.root, self.version = root, version
        cfg = os.path.join(root, "config", version)
        self.build = os.path.join(root, "build", version)
        self.dol = Dol(os.path.join(root, "orig", version, "sys", "main.dol"))

        self.by_name: Dict[str, List[OrigSym]] = {}
        self.by_section: Dict[str, List[OrigSym]] = {}
        line_re = re.compile(r"^(\S+) = (\S+?):0x([0-9A-Fa-f]+); // (.*)$")
        with open(os.path.join(cfg, "symbols.txt"), encoding="utf-8") as f:
            for line in f:
                m = line_re.match(line)
                if not m:
                    continue
                attrs = m.group(4)
                size = re.search(r"size:0x([0-9A-Fa-f]+)", attrs)
                scope = re.search(r"scope:(\w+)", attrs)
                s = OrigSym(m.group(1), int(m.group(3), 16), int(size.group(1), 16) if size else 0,
                            m.group(2), scope.group(1) if scope else "global", "type:function" in attrs)
                self.by_name.setdefault(s.name, []).append(s)
                self.by_section.setdefault(s.section, []).append(s)
        self.exported = {n for n, v in self.by_name.items() if any(s.scope != "local" for s in v)}
        for v in self.by_section.values():
            v.sort(key=lambda s: s.addr)
        self.addrs = {k: [s.addr for s in v] for k, v in self.by_section.items()}

        self.splits: Dict[str, Dict[str, Tuple[int, int]]] = {}
        cur: Dict[str, Tuple[int, int]] = {}
        with open(os.path.join(cfg, "splits.txt"), encoding="utf-8") as f:
            for line in f:
                m = re.match(r"^\s+(\S+)\s+start:0x([0-9A-Fa-f]+) end:0x([0-9A-Fa-f]+)", line)
                if m:
                    lo, hi = int(m.group(2), 16), int(m.group(3), 16)
                    if m.group(1) in cur:  # .dtors$10 and .dtors$15 are listed apart
                        lo, hi = min(lo, cur[m.group(1)][0]), max(hi, cur[m.group(1)][1])
                    cur[m.group(1)] = (lo, hi)
                elif re.match(r"^\S.*:\s*$", line):
                    cur = self.splits.setdefault(os.path.splitext(line.strip()[:-1])[0], {})
        starts = {s: min(a[s][0] for a in self.splits.values() if s in a) for s in (".sdata", ".sdata2")}
        self.sda = {".sdata": (13, starts[".sdata"] & ~0x1F), ".sdata2": (2, starts[".sdata2"] & ~0x1F)}
        # The first split of a section is not always at the section's start.
        for s in self.sda:
            first = min((x.addr for x in self.by_section.get(s, [])), default=starts[s])
            self.sda[s] = (self.sda[s][0], (min(first, starts[s]) & ~0x1F) + 0x8000)
        self.sda[".sbss"], self.sda[".sbss2"] = self.sda[".sdata"], self.sda[".sdata2"]

        self.elfs: Dict[str, Elf] = {}
        self.ends: Dict[str, Dict[str, int]] = {}  # unit -> section -> end address
        self.link_order = self.read_link_order(root)
        with open(os.path.join(self.build, "ldscript.lcf"), encoding="utf-8") as f:
            text = f.read()
        self.force_active = set(text.split("FORCEACTIVE", 1)[-1].replace("{", " ").replace("}", " ").split())
        self._load_objects()

    @staticmethod
    def read_link_order(root: str) -> List[Tuple[str, bool]]:
        """[(unit, linked from our source)] in link order."""
        order, inside = [], False
        with open(os.path.join(root, "build.ninja"), encoding="utf-8") as f:
            for line in f:
                if re.match(r"^build \S*main\.elf: link", line):
                    inside = True
                    continue
                if inside:
                    # Several objects can share a line; "|" starts the implicit inputs
                    for m in re.finditer(r"build[\\/][^\\/\s]+[\\/](src|obj)[\\/](\S+)\.o\b", line.split("|")[0]):
                        order.append((m.group(2).replace("\\", "/"), m.group(1) == "src"))
                    if "|" in line or not line.startswith("    "):
                        break
        return order

    def path(self, kind: str, unit: str) -> str:
        return os.path.join(self.build, kind, unit + ".o")

    def elf(self, path: str) -> Elf:
        if path not in self.elfs:
            self.elfs[path] = Elf(path)
        return self.elfs[path]

    def _load_objects(self):
        # name -> [(link index, bind)] over the objects that are linked now
        self.definers: Dict[str, List[Tuple[int, int]]] = {}
        # name -> units whose original object refers to it from outside
        self.referrers: Dict[str, List[str]] = {}
        self.index = {u: i for i, (u, _) in enumerate(self.link_order)}
        for i, (unit, ours) in enumerate(self.link_order):
            orig = Elf(self.path("obj", unit), full=False)
            for s in orig.syms:
                if s.bind != LOCAL and s.shndx == 0:
                    self.referrers.setdefault(s.name, []).append(unit)
            linked = orig
            if ours and os.path.exists(self.path("src", unit)):
                linked = Elf(self.path("src", unit), full=False)
            for s in linked.syms:
                if s.bind != LOCAL and s.shndx != 0:
                    self.definers.setdefault(s.name, []).append((i, s.bind))

    def address(self, name: str) -> Optional[int]:
        c = self.by_name.get(name)
        if not c:
            return None
        return ([s for s in c if s.scope != "local"] or c)[0].addr

    def at(self, addr: int, section: Optional[str] = None) -> Optional[OrigSym]:
        """The original symbol that covers an address."""
        for sec in [section] if section else self.by_section:
            i = bisect_right(self.addrs.get(sec, []), addr) - 1
            if i >= 0:
                s = self.by_section[sec][i]
                if s.addr <= addr < s.addr + max(s.size, 1):
                    return s
        return None

    def section_of(self, addr: int) -> Optional[str]:
        s = self.at(addr)
        return s.section if s else None

    def owner(self, addr: int) -> str:
        for unit, secs in self.splits.items():
            for a, b in secs.values():
                if a <= addr < b:
                    return unit
        return "a part of the game with no source file"


class Item:
    """A symbol the linker keeps or strips as a whole."""

    def __init__(self, sym: Sym, sec: str, align: int):
        self.sym, self.sec, self.align = sym, sec, max(align, 1)
        self.start, self.size = sym.value, sym.size
        self.aliases = [sym]
        self.relocs: List[Reloc] = []
        self.live = False
        self.pinned = False  # keeps its space even if another unit's copy is used
        self.addr: Optional[int] = None

    @property
    def name(self) -> str:
        return self.sym.name


class Check:
    def __init__(self, proj: Project, unit: str):
        self.p, self.unit = proj, unit
        self.elf = proj.elf(proj.path("src", unit))
        self.orig = proj.elf(proj.path("obj", unit))
        self.split = proj.splits[unit]
        self.link: List[str] = []       # breaks the link
        self.functions: List[str] = []  # differences in .text
        self.data: List[str] = []       # differences in data sections
        self.notes: List[str] = []
        self.items: List[Item] = []
        self.item_at: Dict[int, List[Item]] = {}
        self.sections_ok: Dict[str, bool] = {}
        self.image: Dict[str, bytes] = {}

    @property
    def ok(self) -> bool:
        return not self.link and all(self.sections_ok.values())

    # --- the link, for one unit ---

    def _make_items(self):
        e = self.elf
        for idx, name in enumerate(e.names):
            if e.sections[idx][1] not in (1, 8) or not e.sections[idx][2] & 2:
                continue
            found: List[Item] = []
            order = [(s.value, -s.size, i) for i, s in enumerate(e.syms)
                     if s.shndx == idx and s.type in (0, 1, 2) and not s.name.startswith("...")]
            for _, _, i in sorted(order):
                s = e.syms[i]
                if found and s.value + s.size <= found[-1].start + found[-1].size and \
                        s.value < found[-1].start + found[-1].size:
                    found[-1].aliases.append(s)
                elif s.size:
                    found.append(Item(s, re.sub(r"\$\d+$", "", name), e.align[i] if i < len(e.align) else 4))
            if not found and e.sections[idx][5]:
                # .ctors and friends have no symbols of their own
                found.append(Item(Sym("", 0, e.sections[idx][5], LOCAL, 0, idx),
                                  re.sub(r"\$\d+$", "", name), e.sections[idx][8]))
            starts = [it.start for it in found]
            for r in e.relocs.get(idx, []):
                k = bisect_right(starts, r.offset) - 1
                if k >= 0:
                    found[k].relocs.append(r)
            self.item_at[idx] = found
            self.items += found

    def _find(self, shndx: int, offset: int) -> Optional[Item]:
        found = self.item_at.get(shndx, [])
        k = bisect_right([it.start for it in found], offset) - 1
        return found[k] if k >= 0 else None

    def _other_definers(self, name: str) -> List[Tuple[int, int]]:
        me = self.p.index[self.unit]
        return [d for d in self.p.definers.get(name, []) if d[0] != me]

    def _resolve_weak(self):
        """Decides which of our global and weak symbols the linker takes."""
        me = self.p.index[self.unit]
        self.lost: Set[str] = set()
        for it in self.items:
            for s in it.aliases:
                if s.bind == LOCAL:
                    continue
                others = self._other_definers(s.name)
                if s.bind == GLOBAL:
                    dup = [i for i, b in others if b == GLOBAL]
                    if dup:
                        self.link.append(f"{s.name} is also defined in {self.p.link_order[dup[0]][0]}")
                elif any(b == GLOBAL or i < me for i, b in others):
                    self.lost.add(s.name)

    def _target(self, r: Reloc) -> Tuple[Optional[Item], int, str]:
        """(our item, offset in it, name). The item is None when it lives elsewhere."""
        s = self.elf.syms[r.sym]
        if s.shndx in (0, SHN_ABS) or s.name in self.lost:
            return None, r.addend, s.name
        off = s.value + r.addend
        # A plain symbol owns its reference even when the addend points past it
        it = self._find(s.shndx, off if s.name.startswith("...") or s.type == 3 else s.value)
        return it, off - (it.start if it else 0), s.name

    def _mark_live(self):
        todo: List[Item] = []

        def keep(it: Item):
            if not it.live:
                it.live = True
                todo.append(it)

        mine = {s.name for s in self.orig.syms if s.bind != LOCAL and s.shndx}
        for it in self.items:
            if it.sec in (".ctors", ".dtors"):
                keep(it)
            for s in it.aliases:
                if s.bind == LOCAL:
                    if s.name in self.p.force_active and s.name.startswith("__sinit"):
                        keep(it)
                elif s.name in self.lost:
                    continue
                elif s.name == "__start" or s.name in self.p.force_active or s.name in self.p.referrers:
                    keep(it)
                elif s.name in self.p.exported and s.name not in mine:
                    # The original has it in another unit, which will now use ours
                    keep(it)
        while todo:
            it = todo.pop()
            for r in it.relocs:
                s = self.elf.syms[r.sym]
                if s.name.startswith("...") or (s.type == 3 and s.shndx):
                    # A reference to the section itself ("...data.0") keeps all
                    # of it, including weak data that another unit provides
                    for x in self.item_at.get(s.shndx, []):
                        x.pinned = True
                        keep(x)
                else:
                    t = self._target(r)[0]
                    if t:
                        keep(t)
            if not todo:
                # Exception tables follow their function
                for x in self.items:
                    if x.sec == "extabindex" and not x.live and \
                            any((t := self._target(r)[0]) and t.live and t.sec in TEXT for r in x.relocs):
                        keep(x)
        for it in self.items:
            if it.live and not it.pinned and all(s.name in self.lost for s in it.aliases):
                it.live = False

    def _layout(self):
        self.kept: Dict[str, List[Item]] = {}
        self.end: Dict[str, int] = {}
        for it in self.items:
            if it.live:
                self.kept.setdefault(it.sec, []).append(it)
        for sec, items in self.kept.items():
            pos = self.split[sec][0] if sec in self.split else 0
            for it in items:
                pos = (pos + it.align - 1) & -it.align
                it.addr = pos if sec in self.split else None
                pos += it.size
            self.end[sec] = pos

    def _address(self, r: Reloc) -> Optional[int]:
        it, off, name = self._target(r)
        if it:
            return None if it.addr is None else it.addr + off
        a = self.p.address(name)
        return None if a is None else a + off

    def _apply(self, it: Item) -> bytes:
        out = bytearray(self.elf.data(it.sym.shndx)[it.start:it.start + it.size])
        unused = it.pinned and all(s.name in self.lost for s in it.aliases)
        for r in it.relocs:
            o, t = r.offset - it.start, self._address(r)
            name = self.elf.syms[r.sym].name
            if unused and r.type == R_ADDR32:
                # A weak copy that only keeps its space: the linker leaves its
                # references at zero (seen in the vtables of
                # RPUtlSequenceStateBase in RPBsbSequenceManager and of
                # RPGrpScreen in RPSportsNunchukCheckScene and
                # RPSportsWipeText3D, which also refers to global functions)
                struct.pack_into(">I", out, o, 0)
                continue
            if t is None and it.addr is not None and LINKER_SYMBOL.search(name):
                # Only the linker knows this address: take the original's word
                out[o & ~3:(o & ~3) + 4] = self.p.dol.read(it.addr + (o & ~3), 4) or bytes(4)
                self.notes.append(f"{name} in {it.name} is set by the linker and was not checked")
                continue
            if t is None or it.addr is None:
                out[o & ~3:(o & ~3) + 4] = b"\xDE\xAD\xBE\xEF"  # cannot match
                continue
            if r.type == R_ADDR32:
                struct.pack_into(">I", out, o, t)
            elif r.type in (R_LO, R_HI, R_HA):
                v = {R_LO: t, R_HI: t >> 16, R_HA: (t + 0x8000) >> 16}[r.type]
                struct.pack_into(">H", out, o, v & 0xFFFF)
            elif r.type in (R_REL24, R_REL14):
                mask = 0x03FFFFFC if r.type == R_REL24 else 0xFFFC
                w, = struct.unpack_from(">I", out, o)
                struct.pack_into(">I", out, o, w & ~mask | (t - (it.addr + o)) & mask)
            elif r.type == R_SDA21:
                w, = struct.unpack_from(">I", out, o)
                tgt = self._target(r)[0]
                reg, base = self.p.sda.get(tgt.sec if tgt else self.p.section_of(t) or "", (0, 0))
                struct.pack_into(">I", out, o, w & ~0x1FFFFF | reg << 16 | (t - base) & 0xFFFF)
            else:
                out[o:o + 4] = b"\xDE\xAD\xBE\xEF"
                self.notes.append(f"unknown relocation type {r.type} in {it.name}")
        return bytes(out)

    # --- comparing what a reference points to ---

    def _orig_relocs(self) -> Dict[int, int]:
        """Address of each relocated original word -> address it refers to."""
        out: Dict[int, int] = {}
        for idx, relocs in self.orig.relocs.items():
            sec = self.orig.names[idx]
            if sec not in self.split:
                continue
            for r in relocs:
                s = self.orig.syms[r.sym]
                if s.shndx and s.shndx != SHN_ABS and self.orig.names[s.shndx] in self.split:
                    a: Optional[int] = self.split[self.orig.names[s.shndx]][0] + s.value
                else:
                    a = self.p.address(s.name)
                if a is not None:
                    out[(self.split[sec][0] + r.offset) & ~3] = a + r.addend
        return out

    def _same_target(self, r: Reloc, orig: int, seen: frozenset = frozenset()) -> Optional[str]:
        """None if our reference means the same thing as the original address."""
        it, off, name = self._target(r)
        o = self.p.at(orig)
        oname = o.name if o else f"0x{orig:08X}"
        if it is None:
            a = self.p.address(name)
            if a is None:
                return f"{name} is not in symbols.txt, the original uses {oname}"
            return None if a + off == orig else f"uses {name}, the original uses {oname}"
        if any(s.bind != LOCAL and self.p.address(s.name) == orig - off for s in it.aliases):
            return None if it.sec in TEXT else self._same_content(it, orig - off, seen)
        if it.sec in TEXT:
            if o and o.name in {s.name for s in it.aliases}:
                return None
            if o and self.p.at(orig, it.sec) and o.size == it.size and it.sym.bind == LOCAL:
                return None  # static function: its own comparison decides
            return f"uses {name}, the original uses {oname}"
        return self._same_content(it, orig - off, seen)

    def _same_content(self, it: Item, addr: int, seen: frozenset) -> Optional[str]:
        sec = self.p.section_of(addr)
        label = it.name or it.sec
        if sec != it.sec:
            return f"uses {label} in {it.sec}, the original has it in {sec}"
        if it.sec in NOBITS or (it.start, it.sym.shndx, addr) in seen:
            return None
        ours, theirs = self.elf.data(it.sym.shndx)[it.start:it.start + it.size], self.p.dol.read(addr, it.size)
        if theirs is None:
            return f"{label} runs past the end of {sec}"
        rel = {r.offset - it.start: r for r in it.relocs}
        seen = seen | {(it.start, it.sym.shndx, addr)}
        for o in range(0, it.size):
            if o & ~3 in rel:
                if o & 3 == 0:
                    w = struct.unpack(">I", theirs[o:o + 4])[0]
                    why = self._same_target(rel[o], w, seen) if rel[o].type == R_ADDR32 else None
                    if why:
                        return f"{label}+0x{o:X}: {why}"
            elif ours[o] != theirs[o]:
                return f"{label}+0x{o:X}: " + describe(ours, theirs, o)
        return None

    # --- the report ---

    def _compare_functions(self):
        for sec in TEXT:
            if sec not in self.split and sec not in self.kept:
                continue
            lo, hi = self.split.get(sec, (0, 0))
            orig = [s for s in self.p.by_section.get(sec, []) if lo <= s.addr < hi and s.is_func and s.size]
            ours = self.kept.get(sec, [])
            named: Dict[str, Item] = {s.name: it for it in ours for s in it.aliases}
            defined: Dict[str, Item] = {s.name: it for it in self.items if it.sec == sec for s in it.aliases}
            pairs: List[Tuple[OrigSym, Item]] = [(s, named[s.name]) for s in orig if s.name in named]
            used = {id(i) for _, i in pairs}
            free = [i for i in ours if id(i) not in used]
            for s in [s for s in orig if s.name not in named]:
                # A static function may have any name: accept one at the same address
                twin = next((i for i in free if i.addr == s.addr and i.size == s.size), None)
                if twin:
                    free.remove(twin)
                    pairs.append((s, twin))
                    self.notes.append(f"{twin.name} stands where symbols.txt has {s.name}")
                elif s.name in self.lost:
                    d = min(self._other_definers(s.name), key=lambda d: (d[1] != GLOBAL, d[0]))
                    self.functions.append(f"{s.name}: the linker takes the copy in {self.p.link_order[d[0]][0]}")
                elif s.name in defined:
                    self.functions.append(f"{s.name}: STRIPPED, nothing refers to it")
                else:
                    self.functions.append(f"{s.name}: MISSING (not defined, inlined, or renamed?)")
            for i in free:
                known = [s for s in self.p.by_name.get(i.name, []) if s.scope != "local"]
                where = f"the original has it in {self.p.owner(known[0].addr)}" if known else "not in the original"
                kind = {LOCAL: "static", GLOBAL: "global", WEAK: "weak"}[i.sym.bind]
                self.functions.append(f"{i.name}: EXTRA {kind} function, 0x{i.size:X} bytes, {where}")
            pairs.sort(key=lambda p: p[0].addr)
            seq = sorted(range(len(pairs)), key=lambda k: (pairs[k][1].sym.shndx, pairs[k][1].start))
            for run in moved_runs(seq):
                names = ", ".join(pairs[k][0].name for k in run[:4]) + (", ..." if len(run) > 4 else "")
                after = seq[seq.index(run[0]) - 1] if seq.index(run[0]) else None
                self.functions.append(
                    f"ORDER: {names} comes " +
                    (f"after {pairs[after][0].name}" if after is not None else "first") + " in our object, but " +
                    (f"after {pairs[run[0] - 1][0].name}" if run[0] else "first") + " in the original")
            for s, i in pairs:
                self._compare_function(s, i)

    def _compare_function(self, s: OrigSym, it: Item):
        theirs = self.p.dol.read(s.addr, s.size)
        if it.addr == s.addr and it.size == s.size and self._apply(it) == theirs:
            return
        ours = self.elf.data(it.sym.shndx)[it.start:it.start + it.size]
        if len(ours) != len(theirs):
            self.functions.append(f"{s.name}: size 0x{len(ours):X}, the original has 0x{len(theirs):X}")
            return
        rel: Dict[int, Reloc] = {(r.offset - it.start) & ~3: r for r in it.relocs}
        code, refs = [], []
        for o in range(0, len(ours), 4):
            a, b = struct.unpack(">I", ours[o:o + 4])[0], struct.unpack(">I", theirs[o:o + 4])[0]
            r = rel.get(o)
            if r is None:
                if a != b:
                    code.append(o)
                continue
            mask = {R_REL24: 0x03FFFFFC, R_REL14: 0xFFFC, R_SDA21: 0x1FFFFF, R_ADDR32: 0xFFFFFFFF}.get(r.type, 0xFFFF)
            if a & ~mask != b & ~mask:
                code.append(o)
                continue
            to = self.orig_refs.get(s.addr + o)
            if to is None and r.type == R_REL24:
                to = (s.addr + o + (((b & mask) ^ 0x2000000) - 0x2000000)) & 0xFFFFFFFF
            if to is None:
                if self._address(r) is None or it.addr is None or \
                        self._apply(it)[o:o + 4] != theirs[o:o + 4]:
                    refs.append(f"+0x{o:X}: uses {self._target(r)[2]}, the original has no reference there")
                continue
            why = self._same_target(r, to)
            if why is None and all(self.sections_ok.values()):
                t = self._target(r)[0]
                if t and t.sec not in TEXT and self._address(r) != to:
                    o2 = self.p.at(to)
                    why = f"uses another copy of the same value than the original ({o2.name if o2 else hex(to)})"
            if why:
                refs.append(f"+0x{o:X}: {why}")
        if code:
            self.functions.append(f"{s.name}: {len(code)} instructions differ, first at +0x{code[0]:X}")
        if refs:
            uniq = list(dict.fromkeys(re.sub(r"^\+0x[0-9A-F]+: ", "", x) for x in refs))
            self.functions.append(f"{s.name}: {refs[0]}" + (f" (and {len(uniq) - 1} more)" if len(uniq) > 1 else ""))

    def _next_align(self, sec: str) -> int:
        """Alignment of the next object in the link that has this section."""
        for unit, ours in self.p.link_order[self.p.index[self.unit] + 1:]:
            path = self.p.path("src" if ours else "obj", unit)
            if not os.path.exists(path):
                path = self.p.path("obj", unit)
            e = self.p.elf(path)
            if sec in e.names and e.sections[e.names.index(sec)][5]:
                if not ours or unit not in self.p.splits or sec in self.p.splits[unit]:
                    return max(e.sections[e.names.index(sec)][8], 1)
        return 32

    def _ends_section(self, sec: str) -> bool:
        return self.p.addrs[sec][-1] < self.split[sec][1]

    def _previous_end(self, sec: str) -> Optional[int]:
        """Where the unit linked before this one ends, if that is our source."""
        lo = self.split[sec][0]
        for unit, secs in self.p.splits.items():
            if sec in secs and secs[sec][1] == lo and unit in self.p.index and \
                    self.p.link_order[self.p.index[unit]][1] and os.path.exists(self.p.path("src", unit)):
                if unit not in self.p.ends:
                    other = Check(self.p, unit)
                    other._link()
                    self.p.ends[unit] = other.end
                end = self.p.ends[unit].get(sec)
                # Further off means that the other unit is broken, not this one
                return end if end is not None and lo - 32 < end <= lo else None
        return None

    def _compare_section(self, sec: str) -> bool:
        items = self.kept.get(sec, [])
        if sec not in self.split:
            size = sum(i.size for i in items)
            names = ", ".join(i.name for i in items[:4]) + (", ..." if len(items) > 4 else "")
            self.report(sec, f"0x{size:X} bytes, but the original unit has no {sec}: {names}")
            return False
        lo, hi = self.split[sec]
        if not items:
            self.report(sec, f"missing, the original has 0x{hi - lo:X} bytes")
            return False
        ok = True
        # The linker aligns a unit by its section header, whatever is stripped
        align = max(self.elf.sections[items[0].sym.shndx][8], 1)
        before = self._previous_end(sec)
        if lo % align or (before is not None and (before + align - 1) & -align != lo):
            self.report(sec, f"starts at another address: the original is at 0x{lo:08X}, our section has alignment "
                             f"{align}" + (f" and the unit before ends at 0x{before:08X}" if before else ""))
            ok = False
        end = self.end[sec]
        if end != hi:
            align = self._next_align(sec)
            padded = 0 <= hi - end < 32 and self._ends_section(sec) or (end + align - 1) & -align == hi
            if end > hi or not padded:
                self.report(sec, f"size 0x{end - lo:X}, the original has 0x{hi - lo:X}")
                ok = False
        image = bytearray(max(end, hi) - lo)
        for it in items:
            image[it.addr - lo:it.addr - lo + it.size] = self._apply(it)
        self.image[sec] = bytes(image)
        if sec in NOBITS:
            for it in items:
                want = [self.p.address(s.name) for s in it.aliases if s.bind != LOCAL]
                if any(w is not None and w != it.addr for w in want) and ok:
                    self.report(sec, f"ORDER: {it.name} is at 0x{it.addr:08X}, the original has 0x{want[0]:08X}")
                    ok = False
            return ok
        orig = self.p.dol.read(lo, hi - lo)
        if orig is None or bytes(image[:hi - lo]) != orig:
            ok = False
            if sec not in TEXT:
                self._explain_data(sec, orig or b"")
        return ok

    def report(self, sec: str, msg: str):
        (self.functions if sec in TEXT else self.data).append(f"{sec}: {msg}")

    def _explain_data(self, sec: str, orig: bytes):
        """Lines up our values with the original ones, then prints the differences."""
        lo, hi = self.split[sec]
        theirs = [s for s in self.p.by_section.get(sec, []) if lo <= s.addr < hi and s.size]
        ours = self.kept[sec]
        lines: List[str] = []
        if self.end[sec] <= hi:
            # Everything may be in place, with only some contents wrong
            why = [(i, self._same_content(i, i.addr, frozenset())) for i in ours]
            wrong = [f"{i.name} at 0x{i.addr:08X}: {w.split(': ', 1)[-1]}" for i, w in why if w]
            if len(wrong) <= max(1, len(ours) // 4):
                lines = wrong
        if not lines:
            a, b = [], []  # (what to compare, what to print)
            for s in theirs:
                raw = self.p.dol.read(s.addr, s.size) or b""
                if s.addr >= self.end[sec] and not raw.strip(b"\0"):
                    continue  # padding at the end that symbols.txt has as a symbol
                a += atoms(raw, f"0x{s.addr:08X} {s.name}", raw)
            for i in ours:
                # Pointers in it differ when anything moved: a symbol that means
                # the same as the original's counts as equal
                raw = shown = self._apply(i)
                for s in theirs:
                    if (s.name == i.name or s.addr == i.addr) and s.size >= i.size and i.relocs \
                            and self._same_content(i, s.addr, frozenset()) is None:
                        raw = self.p.dol.read(s.addr, s.size) or b""
                        break
                b += atoms(raw, f"0x{i.addr:08X} {i.name}", shown)
            matcher = SequenceMatcher(None, [x[0] for x in a], [x[0] for x in b], autojunk=False)
            for tag, i1, i2, j1, j2 in matcher.get_opcodes():
                if tag != "equal":
                    lines += ["- original " + x[1] for x in a[i1:i2]] + ["+ ours     " + x[1] for x in b[j1:j2]]
        if not lines:
            # Same values in the same order: only the positions or pointers are off
            image = self.image[sec]
            o = next(k for k in range(hi - lo) if image[k] != orig[k])
            s = self.p.at(lo + o, sec)
            i = next((i for i in ours if i.addr <= lo + o < i.addr + i.size), None)
            r = next((r for r in i.relocs if (r.offset - i.start) & ~3 == (lo + o - i.addr) & ~3), None) if i else None
            what = f"{i.name if i else 'padding'} at 0x{lo + o & ~3:08X}"
            if r and all(ok for x, ok in self.sections_ok.items() if x != sec):
                what += f" points to {self._target(r)[2]} at another address than the original"
            elif r:
                what += " points into a section or function that moved"
            else:
                what += f" does not line up with {s.name if s else 'the original'}"
            lines.append(what)
        for line in lines[:12]:
            self.report(sec, line)
        if len(lines) > 12:
            self.report(sec, f"... {len(lines) - 12} more lines")

    def _check_links(self):
        dead_refs = set()
        for it in self.items:
            for r in it.relocs:
                s = self.elf.syms[r.sym]
                if s.shndx != 0 or LINKER_SYMBOL.search(s.name):
                    continue
                if s.name in self.p.by_name and self._other_definers(s.name):
                    continue
                if not it.live:
                    dead_refs.add(s.name)
                elif s.name not in self.p.by_name:
                    where = self._other_definers(s.name)
                    msg = f"{s.name} (used by {it.name or it.sec}) is not in symbols.txt"
                    if where:
                        msg += f", only our source for {self.p.link_order[where[0][0]][0]} defines it"
                    self.link.append(msg)
                else:
                    self.link.append(f"{s.name} (used by {it.name or it.sec}) is in symbols.txt, "
                                     "but no linked object exports it")
        if dead_refs:
            self.notes.append("undefined, but only used by code that is stripped: " + ", ".join(sorted(dead_refs)))
        # Names other units need from this one
        have = {s.name for s in self.elf.syms if s.bind != LOCAL and s.shndx}
        for s in self.orig.syms:
            if s.bind != LOCAL and s.shndx and s.name in self.p.referrers and s.name not in have \
                    and not self._other_definers(s.name):
                users = self.p.referrers[s.name]
                self.link.append(f"{s.name} is used by {users[0]}" +
                                 (f" and {len(users) - 1} more" if len(users) > 1 else "") +
                                 ", but our object does not export that name")
        self.link = list(dict.fromkeys(self.link))

    def _link(self):
        self._make_items()
        self._resolve_weak()
        self._mark_live()
        self._layout()

    def run(self) -> bool:
        self._link()
        self.orig_refs = self._orig_relocs()
        self._check_links()
        order = [s for s in (*self.split, *self.kept) if s not in TEXT] + \
                [s for s in (*self.split, *self.kept) if s in TEXT]
        for sec in dict.fromkeys(order):
            self.sections_ok[sec] = self._compare_section(sec)
        if not self.ok:
            sizes, self.functions = self.functions, []
            text_ok = {s: self.sections_ok.pop(s) for s in list(self.sections_ok) if s in TEXT}
            self._compare_functions()
            self.sections_ok.update(text_ok)
            self.functions += sizes
            if not self.functions and not all(text_ok.values()):
                self.functions.append(".text: the code is the same, but it refers to data or code that moved")
        return self.ok

    def print(self, verbose: bool = True):
        if verbose:
            for sec in self.sections_ok:
                n = len(self.kept.get(sec, []))
                size = self.end.get(sec, 0) - self.split.get(sec, (0, 0))[0] if n else 0
                print(f"  {sec:<11} {'ok  ' if self.sections_ok[sec] else 'FAIL'} {n} symbols, 0x{size:X} bytes")
        for title, lines in (("link errors", self.link), ("functions", self.functions), ("data", self.data)):
            if lines:
                print(f"  {title}:")
                for line in lines:
                    print("    " + line)
        if verbose:
            for n in dict.fromkeys(self.notes):
                print("  note: " + n)
        print(f"{self.unit}: " + ("SAFE to mark Matching" if self.ok else "NOT SAFE to mark Matching"))


def moved_runs(seq: List[int]) -> List[List[int]]:
    """Fewest elements to move to sort seq, grouped into runs."""
    best: List[Tuple[int, int]] = []  # (length, previous index) of the longest rising run ending here
    for i, x in enumerate(seq):
        prev = max((j for j in range(i) if seq[j] < x), key=lambda j: best[j][0], default=-1)
        best.append((best[prev][0] + 1 if prev >= 0 else 1, prev))
    stay, i = set(), max(range(len(seq)), key=lambda k: best[k][0], default=-1)
    while i >= 0:
        stay.add(seq[i])
        i = best[i][1]
    runs: List[List[int]] = []
    last = None
    for x in seq:
        if x not in stay:
            if last is not None and x == last + 1:
                runs[-1].append(x)
            else:
                runs.append([x])
            last = x
        else:
            last = None
    return runs


def atoms(raw: bytes, label: str, shown: bytes) -> List[Tuple[bytes, str]]:
    """Splits pooled strings into single strings; anything else stays whole."""
    parts = [x for x in raw.rstrip(b"\0").split(b"\0") if x]
    if len(raw) not in (4, 8) and parts and all(text_of(x) for x in parts):
        return [(x, f"{label} {text_of(x)}") for x in parts]
    return [(raw.rstrip(b"\0"), f"{label} {preview(shown)}")]


def text_of(b: bytes) -> Optional[str]:
    s = b.rstrip(b"\0")
    if len(s) >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
        return repr(s.decode("ascii"))
    return None


def preview(b: bytes) -> str:
    parts = b.rstrip(b"\0").split(b"\0")
    if len(b) not in (4, 8) and all(text_of(x + b"\0") for x in parts if x) and any(parts):
        s = " ".join(text_of(x) or "" for x in parts if x)
        return s if len(s) < 100 else s[:97] + "..."
    if len(b) == 4 and b[0] == 0x80:
        return "0x" + b.hex().upper()
    if len(b) == 4:
        return f"{b.hex()} ({struct.unpack('>f', b)[0]:g}f)"
    if len(b) == 8:
        return f"{b.hex()} ({struct.unpack('>d', b)[0]:g})"
    return b[:16].hex() + ("..." if len(b) > 16 else "") + f" (0x{len(b):X} bytes)"


def describe(ours: bytes, theirs: bytes, o: int) -> str:
    """Explains a difference at offset o: whole strings if it is in one."""
    def around(b: bytes) -> Optional[str]:
        start = b.rfind(b"\0", 0, o) + 1
        end = b.find(b"\0", o)
        return text_of(b[start:end if end >= 0 else len(b)])
    a, b = around(ours), around(theirs)
    if a and b and len(ours) > 4:
        return f"string {a}, the original has {b}"
    w = o & ~3
    return f"{preview(ours[w:w + 4])}, the original has {preview(theirs[w:w + 4])}"
