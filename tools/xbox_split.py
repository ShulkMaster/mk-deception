#!/usr/bin/env python3

from __future__ import annotations

import argparse
import bisect
import hashlib
import json
import re
import struct
import sys
import zlib
from dataclasses import dataclass, field
from pathlib import Path
from typing import Dict, Iterable, List, Optional, Set, Tuple, Union


ENTRY_KEYS = {"retail": 0xA8FC57AB, "debug": 0x94859D4B}
THUNK_KEYS = {"retail": 0x5B6D40B6, "debug": 0xEFB1F152}

SECTION_FLAG_EXECUTABLE = 0x4


@dataclass
class XbeSection:
    name: str
    flags: int
    vaddr: int
    vsize: int
    raddr: int
    rsize: int

    @property
    def end(self) -> int:
        return self.vaddr + self.vsize


@dataclass
class XbeLibrary:
    name: str
    major: int
    minor: int
    build: int
    flags: int

    @property
    def qfe(self) -> int:
        return self.flags & 0x1FFF

    @property
    def debug(self) -> bool:
        return bool(self.flags & 0x8000)


@dataclass
class XbeCertificate:
    title_id: int
    title_name: str
    region: int
    version: int
    timestamp: int


class Xbe:
    def __init__(self, data: bytes):
        if data[:4] != b"XBEH":
            raise ValueError("not an XBE image (bad magic)")
        self.data = data
        (
            self.base,
            self.headers_size,
            self.image_size,
            self.image_header_size,
            self.timestamp,
            cert_addr,
            section_count,
            section_addr,
            self.init_flags,
            entry_raw,
            self.tls_addr,
        ) = struct.unpack_from("<11I", data, 0x104)
        thunk_raw, = struct.unpack_from("<I", data, 0x158)
        lib_count, lib_addr, kernel_lib_addr, xapi_lib_addr = struct.unpack_from("<4I", data, 0x160)
        self.debug_path = self._header_cstring(struct.unpack_from("<I", data, 0x14C)[0])
        self.sections: List[XbeSection] = []
        for index in range(section_count):
            flags, vaddr, vsize, raddr, rsize, name_addr = struct.unpack_from(
                "<6I", data, section_addr - self.base + index * 56
            )
            self.sections.append(
                XbeSection(self._header_cstring(name_addr), flags, vaddr, vsize, raddr, rsize)
            )
        self.kind = "retail"
        for kind in ("retail", "debug"):
            if self.section_at(entry_raw ^ ENTRY_KEYS[kind]) is not None:
                self.kind = kind
                break
        self.entry = entry_raw ^ ENTRY_KEYS[self.kind]
        self.kernel_thunk = thunk_raw ^ THUNK_KEYS[self.kind]
        self.kernel_imports: List[Tuple[int, int]] = []
        address = self.kernel_thunk
        while True:
            value = self.u32(address)
            if value == 0:
                break
            self.kernel_imports.append((address, value & 0x7FFFFFFF))
            address += 4
        self.libraries = [self._library(lib_addr + i * 16) for i in range(lib_count)]
        self.kernel_library = self._library(kernel_lib_addr) if kernel_lib_addr else None
        self.xapi_library = self._library(xapi_lib_addr) if xapi_lib_addr else None
        cert = cert_addr - self.base
        size, timestamp, title_id = struct.unpack_from("<3I", data, cert)
        name = data[cert + 0x0C:cert + 0x5C].decode("utf-16-le").split("\0", 1)[0]
        region, = struct.unpack_from("<I", data, cert + 0xA0)
        version, = struct.unpack_from("<I", data, cert + 0xAC)
        self.certificate = XbeCertificate(title_id, name, region, version, timestamp)

    def _header_cstring(self, addr: int) -> str:
        if addr == 0:
            return ""
        start = addr - self.base
        return self.data[start:self.data.index(b"\0", start)].decode("latin1")

    def _library(self, addr: int) -> XbeLibrary:
        start = addr - self.base
        name = self.data[start:start + 8].rstrip(b"\0").decode("latin1")
        major, minor, build, flags = struct.unpack_from("<4H", self.data, start + 8)
        return XbeLibrary(name, major, minor, build, flags)

    def section_at(self, addr: int) -> Optional[XbeSection]:
        for section in self.sections:
            if section.vaddr <= addr < section.end:
                return section
        return None

    def section(self, name: str) -> XbeSection:
        for section in self.sections:
            if section.name == name:
                return section
        raise KeyError(name)

    def read(self, addr: int, size: int) -> bytes:
        if self.base <= addr and addr + size <= self.base + self.headers_size:
            return self.data[addr - self.base:addr - self.base + size]
        section = self.section_at(addr)
        if section is None or addr + size > section.end:
            raise ValueError(f"0x{addr:08X}+0x{size:X} is outside the image")
        offset = addr - section.vaddr
        raw = self.data[section.raddr + offset:section.raddr + min(offset + size, section.rsize)]
        return raw + b"\0" * (size - len(raw))

    def u32(self, addr: int) -> int:
        return struct.unpack("<I", self.read(addr, 4))[0]


def read_import_library(path: Path) -> Dict[int, str]:
    data = path.read_bytes()
    if data[:8] != b"!<arch>\n":
        raise ValueError(f"{path}: not an archive")
    names: Dict[int, str] = {}
    offset = 8
    while offset + 60 <= len(data):
        size = int(data[offset + 48:offset + 58].decode("latin1").strip())
        body = data[offset + 60:offset + 60 + size]
        if len(body) >= 20 and body[:4] == b"\0\0\xff\xff":
            ordinal, info = struct.unpack_from("<HH", body, 16)
            if (info >> 2) & 7 == 0:
                symbol = body[20:body.index(b"\0", 20)].decode("latin1")
                names[ordinal] = "__imp_" + symbol
        offset += 60 + size + (size & 1)
    return names


SECTION_HEADER_RE = re.compile(
    r"^\s+(\S+)\s+type:(\w+)(?:\s+align:(\d+))?"
    r"(?:\s+start:(0x[0-9A-Fa-f]+)\s+end:(0x[0-9A-Fa-f]+))?\s*$"
)
UNIT_RE = re.compile(r"^(\S.*):\s*$")
UNIT_SECTION_RE = re.compile(r"^\s+(\S+)\s+start:(0x[0-9A-Fa-f]+)\s+end:(0x[0-9A-Fa-f]+)\s*$")
SYMBOL_RE = re.compile(r"^(\S+)\s*=\s*(\S+):(0x[0-9A-Fa-f]+);\s*(?://\s*(.*))?$")


@dataclass
class SectionInfo:
    name: str
    kind: str
    align: Optional[int]
    start: Optional[int] = None
    end: Optional[int] = None


@dataclass
class UnitSection:
    name: str
    start: int
    end: int


@dataclass
class Unit:
    name: str
    sections: List[UnitSection] = field(default_factory=list)
    auto: bool = False


@dataclass
class Symbol:
    name: str
    section: str
    address: int
    kind: Optional[str]
    size: Optional[int]
    scope: Optional[str]


def read_splits(path: Path) -> Tuple[Dict[str, SectionInfo], List[Unit]]:
    sections: Dict[str, SectionInfo] = {}
    units: List[Unit] = []
    in_sections = False
    unit: Optional[Unit] = None
    for lineno, line in enumerate(path.read_text().splitlines(), 1):
        if not line.strip() or line.lstrip().startswith("//"):
            continue
        if line.strip() == "Sections:":
            in_sections = True
            unit = None
            continue
        match = UNIT_RE.match(line)
        if match:
            in_sections = False
            unit = Unit(match.group(1))
            units.append(unit)
            continue
        if in_sections:
            match = SECTION_HEADER_RE.match(line)
            if not match:
                sys.exit(f"{path}:{lineno}: bad section line")
            sections[match.group(1)] = SectionInfo(
                match.group(1),
                match.group(2),
                int(match.group(3)) if match.group(3) else None,
                int(match.group(4), 16) if match.group(4) else None,
                int(match.group(5), 16) if match.group(5) else None,
            )
            continue
        match = UNIT_SECTION_RE.match(line)
        if unit is None or not match:
            sys.exit(f"{path}:{lineno}: bad split line")
        if match.group(1) not in sections:
            sys.exit(f"{path}:{lineno}: section {match.group(1)} is not declared")
        unit.sections.append(
            UnitSection(match.group(1), int(match.group(2), 16), int(match.group(3), 16))
        )
    return sections, units


def read_symbols(path: Path) -> List[Symbol]:
    symbols = []
    for lineno, line in enumerate(path.read_text().splitlines(), 1):
        if not line.strip() or line.lstrip().startswith("//"):
            continue
        match = SYMBOL_RE.match(line.strip())
        if not match:
            sys.exit(f"{path}:{lineno}: bad symbol line")
        attrs = {}
        for pair in (match.group(4) or "").split():
            key, _, value = pair.partition(":")
            attrs[key] = value
        symbols.append(
            Symbol(
                match.group(1),
                match.group(2),
                int(match.group(3), 16),
                attrs.get("type"),
                int(attrs["size"], 0) if "size" in attrs else None,
                attrs.get("scope"),
            )
        )
    return symbols


def check_layout(
    xbe: Xbe, sections: Dict[str, SectionInfo], units: List[Unit], symbols: List[Symbol], where: str
) -> None:
    for name, info in sections.items():
        try:
            real = xbe.section(name)
        except KeyError:
            sys.exit(f"{where}: section {name} is not in the XBE")
        if info.start is not None and (real.vaddr != info.start or real.end != info.end):
            sys.exit(f"{where}: section {name} range does not match the XBE")
    claimed: List[Tuple[int, int, str]] = []
    for unit in units:
        for split in unit.sections:
            real = xbe.section(split.name)
            if not real.vaddr <= split.start < split.end <= real.end:
                sys.exit(f"{where}: {unit.name}: {split.name} range outside the section")
            claimed.append((split.start, split.end, unit.name))
    claimed.sort()
    for (s0, e0, n0), (s1, _, n1) in zip(claimed, claimed[1:]):
        if s1 < e0:
            sys.exit(f"{where}: {n0} and {n1} overlap at 0x{s1:08X}")
    for sym in symbols:
        real = xbe.section_at(sym.address)
        if real is None or real.name != sym.section:
            sys.exit(f"symbols.txt: {sym.name} at 0x{sym.address:08X} is not in {sym.section}")


def auto_units(sections: Dict[str, SectionInfo], units: List[Unit], kinds: Set[str]) -> List[Unit]:
    taken: Dict[str, List[Tuple[int, int]]] = {}
    for unit in units:
        for split in unit.sections:
            taken.setdefault(split.name, []).append((split.start, split.end))
    autos: List[Unit] = []
    for index, info in enumerate(sections.values()):
        if info.kind not in kinds or info.start is None:
            continue
        cursor = info.start
        for start, end in sorted(taken.get(info.name, [])) + [(info.end, info.end)]:
            if start > cursor:
                name = f"auto_{index:02}_{cursor:08X}_{info.name.strip('.$').lower()}.o"
                autos.append(Unit(name, [UnitSection(info.name, cursor, start)], True))
            cursor = max(cursor, end)
    return autos


FLOW_NONE, FLOW_CALL, FLOW_JMP, FLOW_JCC, FLOW_RET, FLOW_JMP_IND, FLOW_CALL_IND, FLOW_STOP = range(8)

PREFIX_BYTES = frozenset((0xF0, 0xF2, 0xF3, 0x2E, 0x36, 0x3E, 0x26, 0x64, 0x65, 0x66))


def _one_byte_table() -> List[Optional[Tuple[bool, Optional[str]]]]:
    table: List[Optional[Tuple[bool, Optional[str]]]] = [None] * 256
    for base in range(0x00, 0x40, 8):
        for op in range(base, base + 4):
            table[op] = (True, None)
        table[base + 4] = (False, "b")
        table[base + 5] = (False, "z")
    for op in (0x06, 0x07, 0x0E, 0x16, 0x17, 0x1E, 0x1F, 0x27, 0x2F, 0x37, 0x3F):
        table[op] = (False, None)
    for op in range(0x40, 0x62):
        table[op] = (False, None)
    table[0x62] = table[0x63] = (True, None)
    table[0x68] = (False, "z")
    table[0x69] = (True, "z")
    table[0x6A] = (False, "b")
    table[0x6B] = (True, "b")
    for op in range(0x6C, 0x70):
        table[op] = (False, None)
    for op in range(0x70, 0x80):
        table[op] = (False, "j8")
    table[0x80] = table[0x82] = table[0x83] = (True, "b")
    table[0x81] = (True, "z")
    for op in range(0x84, 0x90):
        table[op] = (True, None)
    for op in range(0x90, 0xA0):
        table[op] = (False, None)
    table[0x9A] = (False, "p")
    for op in range(0xA0, 0xA4):
        table[op] = (False, "a")
    for op in range(0xA4, 0xB0):
        table[op] = (False, None)
    table[0xA8] = (False, "b")
    table[0xA9] = (False, "z")
    for op in range(0xB0, 0xB8):
        table[op] = (False, "b")
    for op in range(0xB8, 0xC0):
        table[op] = (False, "z")
    table[0xC0] = table[0xC1] = (True, "b")
    table[0xC2] = table[0xCA] = (False, "w")
    table[0xC3] = table[0xCB] = table[0xC9] = table[0xCC] = table[0xCE] = table[0xCF] = (False, None)
    table[0xC4] = table[0xC5] = (True, None)
    table[0xC6] = (True, "b")
    table[0xC7] = (True, "z")
    table[0xC8] = (False, "wb")
    table[0xCD] = (False, "b")
    for op in range(0xD0, 0xD4):
        table[op] = (True, None)
    table[0xD4] = table[0xD5] = (False, "b")
    table[0xD6] = table[0xD7] = (False, None)
    for op in range(0xD8, 0xE0):
        table[op] = (True, None)
    for op in range(0xE0, 0xE4):
        table[op] = (False, "j8")
    for op in range(0xE4, 0xE8):
        table[op] = (False, "b")
    table[0xE8] = table[0xE9] = (False, "j32")
    table[0xEA] = (False, "p")
    table[0xEB] = (False, "j8")
    for op in range(0xEC, 0xF0):
        table[op] = (False, None)
    for op in (0xF1, 0xF4, 0xF5, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD):
        table[op] = (False, None)
    table[0xF6] = (True, "g3b")
    table[0xF7] = (True, "g3z")
    table[0xFE] = table[0xFF] = (True, None)
    return table


def _two_byte_table() -> List[Optional[Tuple[bool, Optional[str]]]]:
    table: List[Optional[Tuple[bool, Optional[str]]]] = [(True, None)] * 256
    for op in (0x04, 0x0A, 0x0C, 0x24, 0x25, 0x26, 0x27, 0x36, 0x39, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0xFF):
        table[op] = None
    for op in (0x05, 0x06, 0x07, 0x08, 0x09, 0x0B, 0x0E, 0x77, 0xA0, 0xA1, 0xA2, 0xA8, 0xA9, 0xAA):
        table[op] = (False, None)
    for op in range(0x30, 0x36):
        table[op] = (False, None)
    table[0x37] = (False, None)
    table[0x0F] = (True, "b")
    for op in (0x70, 0x71, 0x72, 0x73, 0xA4, 0xAC, 0xBA, 0xC2, 0xC4, 0xC5, 0xC6):
        table[op] = (True, "b")
    for op in range(0x80, 0x90):
        table[op] = (False, "j32")
    for op in range(0xC8, 0xD0):
        table[op] = (False, None)
    return table


ONE_BYTE = _one_byte_table()
TWO_BYTE = _two_byte_table()


@dataclass
class Insn:
    addr: int
    size: int
    opcode: int
    mod: int = -1
    reg: int = -1
    base: Optional[int] = None
    index: Optional[int] = None
    scale: int = 0
    disp_off: int = 0
    disp_size: int = 0
    disp: int = 0
    imm_off: int = 0
    imm_size: int = 0
    imm: int = 0
    flow: int = FLOW_NONE
    target: Optional[int] = None

    @property
    def end(self) -> int:
        return self.addr + self.size

    @property
    def absolute_disp(self) -> bool:
        return self.disp_size == 4 and (self.base is None or self.mod == 2)

    def fpu_real_size(self) -> int:
        if self.mod in (-1, 3):
            return 0
        if self.opcode == 0xD8 or (self.opcode == 0xD9 and self.reg in (0, 2, 3)):
            return 4
        if self.opcode == 0xDC or (self.opcode == 0xDD and self.reg in (0, 2, 3)):
            return 8
        return 0


def decode(code: bytes, pos: int, addr: int) -> Optional[Insn]:
    end = len(code)
    p = pos
    opsize = False
    while p < end and code[p] in PREFIX_BYTES:
        opsize |= code[p] == 0x66
        p += 1
        if p - pos > 4:
            return None
    if p >= end or code[p] == 0x67:
        return None
    op = code[p]
    p += 1
    if op == 0x0F:
        if p >= end:
            return None
        op2 = code[p]
        p += 1
        if op2 in (0x38, 0x3A):
            if p >= end:
                return None
            opcode = 0x0F0000 | (op2 << 8) | code[p]
            p += 1
            entry: Optional[Tuple[bool, Optional[str]]] = (True, "b" if op2 == 0x3A else None)
        else:
            opcode = 0x0F00 | op2
            entry = TWO_BYTE[op2]
    else:
        opcode = op
        entry = ONE_BYTE[op]
    if entry is None:
        return None
    has_modrm, imm_kind = entry
    insn = Insn(addr, 0, opcode)
    if has_modrm:
        if p >= end:
            return None
        modrm = code[p]
        p += 1
        mod, reg, rm = modrm >> 6, (modrm >> 3) & 7, modrm & 7
        insn.mod, insn.reg = mod, reg
        if mod != 3:
            base: Optional[int] = rm
            if rm == 4:
                if p >= end:
                    return None
                sib = code[p]
                p += 1
                insn.scale = sib >> 6
                index = (sib >> 3) & 7
                insn.index = None if index == 4 else index
                base = sib & 7
                if base == 5 and mod == 0:
                    base = None
                    insn.disp_size = 4
            elif rm == 5 and mod == 0:
                base = None
                insn.disp_size = 4
            insn.base = base
            if mod == 1:
                insn.disp_size = 1
            elif mod == 2:
                insn.disp_size = 4
            if insn.disp_size:
                insn.disp_off = p - pos
                if p + insn.disp_size > end:
                    return None
                insn.disp = int.from_bytes(code[p:p + insn.disp_size], "little")
                p += insn.disp_size
    imm_size = 0
    if imm_kind == "b" or imm_kind == "j8":
        imm_size = 1
    elif imm_kind == "w":
        imm_size = 2
    elif imm_kind == "z" or imm_kind == "j32":
        imm_size = 2 if opsize else 4
    elif imm_kind == "wb":
        imm_size = 3
    elif imm_kind == "p":
        imm_size = 4 if opsize else 6
    elif imm_kind == "g3b":
        imm_size = 1 if insn.reg in (0, 1) else 0
    elif imm_kind == "g3z":
        imm_size = (2 if opsize else 4) if insn.reg in (0, 1) else 0
    elif imm_kind == "a":
        if p + 4 > end:
            return None
        insn.disp_off = p - pos
        insn.disp_size = 4
        insn.disp = int.from_bytes(code[p:p + 4], "little")
        p += 4
    if imm_size:
        if p + imm_size > end:
            return None
        insn.imm_off = p - pos
        insn.imm_size = imm_size
        insn.imm = int.from_bytes(code[p:p + imm_size], "little")
        p += imm_size
    insn.size = p - pos
    if imm_kind in ("j8", "j32"):
        rel = insn.imm - (1 << (8 * imm_size)) if insn.imm >> (8 * imm_size - 1) else insn.imm
        insn.target = (addr + insn.size + rel) & 0xFFFFFFFF
        if opcode == 0xE8:
            insn.flow = FLOW_CALL
        elif opcode in (0xE9, 0xEB):
            insn.flow = FLOW_JMP
        else:
            insn.flow = FLOW_JCC
    elif opcode in (0xC2, 0xC3, 0xCA, 0xCB, 0xCF):
        insn.flow = FLOW_RET
    elif opcode in (0xCC, 0xF4, 0x0F0B):
        insn.flow = FLOW_STOP
    elif opcode == 0xFF and insn.reg in (2, 3):
        insn.flow = FLOW_CALL_IND
    elif opcode == 0xFF and insn.reg in (4, 5):
        insn.flow = FLOW_JMP_IND
    return insn


@dataclass
class Table:
    kind: str
    start: int
    end: int
    entries: List[int] = field(default_factory=list)


@dataclass
class Function:
    start: int
    end: int
    insns: Dict[int, Insn]
    tables: List[Table]
    warnings: List[str] = field(default_factory=list)


class CodeSection:
    def __init__(self, xbe: Xbe, section: XbeSection):
        self.xbe = xbe
        self.section = section
        self.code = xbe.read(section.vaddr, section.vsize)

    def byte(self, addr: int) -> int:
        return self.code[addr - self.section.vaddr]

    def u32(self, addr: int) -> int:
        offset = addr - self.section.vaddr
        return struct.unpack_from("<I", self.code, offset)[0]

    def decode(self, addr: int) -> Optional[Insn]:
        return decode(self.code, addr - self.section.vaddr, addr)

    def is_padding(self, start: int, end: int) -> bool:
        return all(self.byte(a) == 0xCC for a in range(start, end))

    def analyze(self, start: int, limit: int) -> Function:
        insns: Dict[int, Insn] = {}
        tables: List[Table] = []
        index_reads: List[int] = []
        warnings: List[str] = []
        work = [start]
        while work:
            addr = work.pop()
            while start <= addr < limit and addr not in insns:
                insn = self.decode(addr)
                if insn is None or insn.end > limit:
                    warnings.append(f"undecodable at 0x{addr:08X}")
                    break
                insns[addr] = insn
                if insn.flow == FLOW_JCC:
                    if start <= insn.target < limit:
                        work.append(insn.target)
                elif insn.flow == FLOW_JMP:
                    if start <= insn.target < limit:
                        work.append(insn.target)
                    break
                elif insn.flow in (FLOW_RET, FLOW_STOP):
                    break
                elif insn.flow == FLOW_JMP_IND:
                    table = self._jump_table(insn, start, limit)
                    if table is not None:
                        tables.append(table)
                        work.extend(table.entries)
                    break
                elif (
                    insn.opcode in (0x8A, 0x0FB6)
                    and insn.disp_size == 4
                    and insn.absolute_disp
                    and start <= insn.disp < limit
                ):
                    index_reads.append(insn.disp)
                addr = insn.end
        cases = max((len(t.entries) for t in tables), default=0)
        for addr in index_reads:
            cursor = addr
            while cursor < limit and cursor not in insns and self.byte(cursor) < cases:
                cursor += 1
            if cursor > addr:
                tables.append(Table("index", addr, cursor))
        end = max([i.end for i in insns.values()] + [t.end for t in tables] + [start + 1])
        function = Function(start, end, insns, tables, warnings)
        self._fill_gaps(function, limit)
        return function

    def _jump_table(self, insn: Insn, start: int, limit: int) -> Optional[Table]:
        if not (insn.disp_size == 4 and insn.absolute_disp and insn.index is not None and insn.scale == 2):
            return None
        table = insn.disp
        if not start <= table < limit:
            return None
        entries = []
        cursor = table
        while cursor + 4 <= limit:
            value = self.u32(cursor)
            if not start <= value < table:
                break
            entries.append(value)
            cursor += 4
        if not entries:
            return None
        return Table("jump", table, cursor, entries)

    def _fill_gaps(self, function: Function, limit: int) -> None:
        covered = sorted(
            [(i.addr, i.end) for i in function.insns.values()]
            + [(t.start, t.end) for t in function.tables]
        )
        gaps = []
        cursor = function.start
        for lo, hi in covered:
            if lo > cursor:
                gaps.append((cursor, lo))
            cursor = max(cursor, hi)
        for lo, hi in gaps:
            addr = lo
            while addr < hi:
                insn = self.decode(addr)
                if insn is None or insn.end > hi:
                    function.warnings.append(f"undecoded gap 0x{addr:08X}-0x{hi:08X}")
                    break
                function.insns[addr] = insn
                addr = insn.end
        end = function.end
        while end < limit and end % 16 and not self.is_padding(end, min(limit, (end + 15) & ~15)):
            insn = self.decode(end)
            if insn is None or insn.end > limit:
                function.warnings.append(f"undecodable tail at 0x{end:08X}")
                break
            function.insns[end] = insn
            end = insn.end
        function.end = end

    def sweep(self, start: int, end: int, known: Set[int]) -> List[Function]:
        functions: List[Function] = []
        bounds = sorted(a for a in known if start < a < end)
        cursor = start
        while cursor < end:
            while cursor < end and self.byte(cursor) == 0xCC:
                cursor += 1
            if cursor >= end:
                break
            limit = end
            for bound in bounds:
                if bound > cursor:
                    limit = bound
                    break
            function = self.analyze(cursor, limit)
            functions.append(function)
            cursor = max(function.end, cursor + 1)
        return functions


@dataclass
class Reloc:
    offset: int
    kind: str
    target: int
    insn: Optional[Insn] = None
    real_size: int = 0


LOGIC_IMMEDIATE_OPCODES = frozenset((0x0D, 0x15, 0x1D, 0x25, 0x35, 0x69, 0xA9))
LOGIC_IMMEDIATE_GROUP = {0x81: (1, 2, 3, 4, 6), 0xF7: (0, 1)}
REL32 = "REL32"
DIR32 = "DIR32"


class Image:
    def __init__(
        self,
        xbe: Xbe,
        infos: Dict[str, SectionInfo],
        symbols: List[Symbol],
        kernel_names: Dict[int, str],
    ):
        self.xbe = xbe
        self.infos = infos
        self.symbols = {s.address: s for s in symbols}
        self.sized = sorted((s.address, s.address + s.size, s.name, s.kind) for s in symbols if s.size)
        self.sized_starts = [entry[0] for entry in self.sized]
        self.thunk_names: Dict[int, str] = {}
        for addr, ordinal in xbe.kernel_imports:
            self.thunk_names[addr] = kernel_names.get(ordinal, f"__imp_xboxkrnl@{ordinal}")
        self.thunk_range = (xbe.kernel_thunk, xbe.kernel_thunk + 4 * len(xbe.kernel_imports))
        self.code_sections: Dict[str, CodeSection] = {}
        for info in infos.values():
            if info.kind == "code":
                self.code_sections[info.name] = CodeSection(xbe, xbe.section(info.name))
        self.function_starts: Set[int] = {s.address for s in symbols if s.kind == "function"}
        self.functions: Dict[int, Function] = {}

    def kind_at(self, addr: int) -> Optional[str]:
        section = self.xbe.section_at(addr)
        if section is None:
            return None
        info = self.infos.get(section.name)
        if info is not None:
            return info.kind
        return "code" if section.flags & SECTION_FLAG_EXECUTABLE else "data"

    def discover(self) -> None:
        calls: Set[int] = set()
        for section in self.code_sections.values():
            first = section.sweep(section.section.vaddr, section.section.end, self.function_starts)
            for function in first:
                for insn in function.insns.values():
                    if insn.flow == FLOW_CALL and self.kind_at(insn.target) == "code":
                        calls.add(insn.target)
        self.function_starts |= calls
        for section in self.code_sections.values():
            for function in section.sweep(section.section.vaddr, section.section.end, self.function_starts):
                self.functions[function.start] = function
        self.function_starts |= set(self.functions)

    def sized_symbol_at(self, addr: int) -> Optional[Tuple[int, str, Optional[str]]]:
        index = bisect.bisect_right(self.sized_starts, addr) - 1
        if index >= 0:
            start, end, name, kind = self.sized[index]
            if addr < end:
                return start, name, kind
        return None

    def pointer_target(self, value: int) -> bool:
        if self.thunk_range[0] <= value < self.thunk_range[1]:
            return True
        kind = self.kind_at(value)
        if kind == "code":
            return value in self.function_starts
        return kind is not None

    def address_immediate(self, insn: Insn) -> bool:
        if insn.opcode in LOGIC_IMMEDIATE_OPCODES:
            return False
        if insn.opcode in (0x81, 0xF7) and insn.reg in LOGIC_IMMEDIATE_GROUP[insn.opcode]:
            return False
        if insn.imm % 0x10000 == 0 and insn.imm not in self.symbols:
            return False
        return True

    def function_relocs(self, function: Function) -> List[Reloc]:
        relocs: List[Reloc] = []
        inside = range(function.start, function.end)
        for insn in sorted(function.insns.values(), key=lambda i: i.addr):
            if insn.flow == FLOW_CALL or (insn.flow in (FLOW_JMP, FLOW_JCC) and insn.imm_size == 4):
                if insn.flow == FLOW_CALL or insn.target not in inside:
                    relocs.append(Reloc(insn.addr + insn.imm_off, REL32, insn.target, insn))
                continue
            if insn.disp_size == 4 and insn.absolute_disp:
                value = insn.disp
                accept = value in inside or (
                    self.pointer_target(value)
                    if insn.base is None
                    else self.kind_at(value) in ("data", "rodata", "bss")
                )
                if accept:
                    relocs.append(
                        Reloc(insn.addr + insn.disp_off, DIR32, value, insn, insn.fpu_real_size())
                    )
            if insn.imm_size == 4 and insn.flow == FLOW_NONE and self.address_immediate(insn):
                value = insn.imm
                if value in inside or self.pointer_target(value):
                    relocs.append(Reloc(insn.addr + insn.imm_off, DIR32, value, insn))
        for table in function.tables:
            if table.kind == "jump":
                for i, value in enumerate(table.entries):
                    relocs.append(Reloc(table.start + 4 * i, DIR32, value))
        relocs.sort(key=lambda r: r.offset)
        return relocs

    def data_relocs(self, start: int, end: int) -> List[Reloc]:
        relocs = []
        aligned = (start + 3) & ~3
        for addr in range(aligned, end - 3, 4):
            value = self.xbe.u32(addr)
            if value >= 0x10000 and self.pointer_target(value):
                relocs.append(Reloc(addr, DIR32, value))
        return relocs


MANGLE_SPECIAL = ",/\\:. \n\t'-"


def ms_number(value: int) -> str:
    if value == 0:
        return "A@"
    if 1 <= value <= 10:
        return str(value - 1)
    digits = ""
    while value:
        digits = chr(ord("A") + (value & 15)) + digits
        value >>= 4
    return digits + "@"


def ms_string_literal_name(data: bytes) -> str:
    crc = ~zlib.crc32(data) & 0xFFFFFFFF
    text = []
    for byte in data[:32]:
        char = chr(byte)
        if char.isascii() and (char.isalnum() or char in "_$"):
            text.append(char)
        elif byte >= 0x80 and chr(byte & 0x7F).isalpha():
            text.append("?" + chr(byte & 0x7F))
        elif char in MANGLE_SPECIAL:
            text.append("?" + str(MANGLE_SPECIAL.index(char)))
        else:
            text.append("?$" + chr(ord("A") + (byte >> 4)) + chr(ord("A") + (byte & 15)))
    return "??_C@_0" + ms_number(len(data)) + ms_number(crc) + "".join(text) + "@"


def decorate(name: str) -> str:
    if name.startswith(("?", "@", "__imp_")) or "@" not in name:
        return name
    return "_" + name


STRING_BYTES = frozenset(range(0x20, 0x7F)) | {0x09, 0x0A, 0x0D} | frozenset(range(0xA0, 0x100))


@dataclass
class Target:
    name: str
    addend: int
    function: bool
    literal: Optional[bytes] = None
    align: int = 4


class Namer:
    def __init__(self, image: Image):
        self.image = image

    def string_literal(self, addr: int) -> Optional[bytes]:
        if addr % 4 or self.image.kind_at(addr) != "rodata":
            return None
        section = self.image.xbe.section_at(addr)
        window = self.image.xbe.read(addr, min(4096, section.end - addr))
        end = window.find(b"\0")
        if end < 0 or any(byte not in STRING_BYTES for byte in window[:end]):
            return None
        return window[:end + 1]

    def target(self, reloc: Reloc) -> Target:
        addr = reloc.target
        image = self.image
        if addr in image.thunk_names:
            return Target(image.thunk_names[addr], 0, False)
        symbol = image.symbols.get(addr)
        kind = image.kind_at(addr)
        if symbol is not None:
            return Target(decorate(symbol.name), 0, kind == "code" or symbol.kind == "function")
        sized = image.sized_symbol_at(addr)
        if sized is not None:
            start, name, sized_kind = sized
            return Target(decorate(name), addr - start, sized_kind == "function")
        if kind == "code":
            return Target(decorate(f"fn_{addr:08X}"), 0, True)
        if kind == "rodata":
            if reloc.real_size in (4, 8):
                value = image.xbe.read(addr, reloc.real_size)
                digits = int.from_bytes(value, "little")
                width = 2 * reloc.real_size
                return Target(f"__real@{digits:0{width}x}", 0, False, value, reloc.real_size)
            insn = reloc.insn
            if insn is not None and insn.imm_size == 4 and reloc.offset == insn.addr + insn.imm_off:
                literal = self.string_literal(addr)
                if literal is not None:
                    return Target(ms_string_literal_name(literal), 0, False, literal)
        return Target(decorate(f"lbl_{addr:08X}"), 0, False)


IMAGE_SCN_CNT_CODE = 0x00000020
IMAGE_SCN_CNT_INITIALIZED_DATA = 0x00000040
IMAGE_SCN_CNT_UNINITIALIZED_DATA = 0x00000080
IMAGE_SCN_LNK_INFO = 0x00000200
IMAGE_SCN_MEM_EXECUTE = 0x20000000
IMAGE_SCN_MEM_READ = 0x40000000
IMAGE_SCN_MEM_WRITE = 0x80000000
ALIGN_FLAGS = {1: 0x00100000, 2: 0x00200000, 4: 0x00300000, 8: 0x00400000, 16: 0x00500000}
IMAGE_REL_I386_DIR32 = 0x0006
IMAGE_REL_I386_REL32 = 0x0014
IMAGE_SYM_CLASS_EXTERNAL = 2
IMAGE_SYM_CLASS_STATIC = 3
IMAGE_SYM_CLASS_WEAK_EXTERNAL = 105
SELECT_ANY_PREFIXES = (b"??_C@", b"__real@")
SPLIT_NOTE_SECTION = ".note.split"
SPLIT_NOTE_OWNER = b"Split\0"
SPLIT_NOTE_ADDRESSES = b"VIRT"


@dataclass
class CoffSymbol:
    name: str
    value: int
    section: int
    type: int
    storage: int
    aux: bytes = b""
    address: int = 0


@dataclass
class CoffSection:
    name: str
    data: bytes
    characteristics: int
    relocs: List[Tuple[int, Union[str, int], int]] = field(default_factory=list)
    size: int = 0
    selection: int = 0


def split_note(addresses: List[int]) -> bytes:
    header = struct.pack(
        "<III", len(SPLIT_NOTE_OWNER), len(addresses) * 4, int.from_bytes(SPLIT_NOTE_ADDRESSES, "big")
    )
    return header + SPLIT_NOTE_OWNER.ljust(8, b"\0") + struct.pack(f"<{len(addresses)}I", *addresses)


class CoffWriter:
    def __init__(self) -> None:
        self.sections: List[CoffSection] = []
        self.symbols: List[CoffSymbol] = []
        self.index: Dict[str, int] = {}
        self.externs: Dict[str, bool] = {}

    def add_section(self, section: CoffSection) -> int:
        self.sections.append(section)
        number = len(self.sections)
        length = section.size or len(section.data)
        checksum = zlib.crc32(section.data) if section.selection else 0
        aux = struct.pack(
            "<IHHIHB3x", length, len(section.relocs), 0, checksum,
            0, section.selection,
        )
        self.symbols.append(
            CoffSymbol(section.name, 0, number, 0, IMAGE_SYM_CLASS_STATIC, aux)
        )
        return number

    def define(
        self, name: str, value: int, section: int, function: bool, storage: int, address: int
    ) -> None:
        if name in self.index:
            return
        self.index[name] = -1
        kind = 0x20 if function else 0
        self.symbols.append(CoffSymbol(name, value, section, kind, storage, address=address))

    def reference(self, name: str, function: bool) -> None:
        if name not in self.index and name not in self.externs:
            self.externs[name] = function

    def serialize(self) -> bytes:
        for name, function in self.externs.items():
            if name not in self.index:
                self.symbols.append(
                    CoffSymbol(name, 0, 0, 0x20 if function else 0, IMAGE_SYM_CLASS_EXTERNAL)
                )
        table_index: Dict[str, int] = {}
        section_symbol: Dict[int, int] = {}
        position = 0
        addresses: List[int] = []
        for symbol in self.symbols:
            addresses += [symbol.address] + [0] * (len(symbol.aux) // 18)
            if symbol.storage == IMAGE_SYM_CLASS_STATIC and symbol.aux and symbol.value == 0:
                section_symbol.setdefault(symbol.section, position)
            table_index.setdefault(symbol.name, position)
            position += 1 + len(symbol.aux) // 18
        symbol_count = position
        strings = bytearray()
        headers = bytearray()
        bodies = bytearray()
        note = CoffSection(
            SPLIT_NOTE_SECTION, split_note(addresses), IMAGE_SCN_LNK_INFO | ALIGN_FLAGS[4]
        )
        sections = [*self.sections, note]
        offset = 20 + 40 * len(sections)
        for section in sections:
            padding = -offset % 4
            bodies += bytes(padding)
            offset += padding
            raw_size = len(section.data)
            data_ptr = offset if raw_size else 0
            offset += raw_size
            reloc_ptr = offset if section.relocs else 0
            offset += 10 * len(section.relocs)
            headers += self._section_name_field(section.name, strings)
            headers += struct.pack(
                "<IIIIIIHHI",
                0,
                0,
                raw_size or section.size,
                data_ptr,
                reloc_ptr,
                0,
                len(section.relocs),
                0,
                section.characteristics,
            )
            bodies += section.data
            for where, target, kind in section.relocs:
                index = section_symbol[target] if isinstance(target, int) else table_index[target]
                bodies += struct.pack("<IIH", where, index, kind)
        symbol_ptr = offset
        table = bytearray()
        for symbol in self.symbols:
            table += self._name_field(symbol.name, strings)
            table += struct.pack(
                "<IhHBB", symbol.value, symbol.section, symbol.type, symbol.storage,
                len(symbol.aux) // 18,
            )
            table += symbol.aux
        header = struct.pack(
            "<HHIIIHH", 0x14C, len(sections), 0, symbol_ptr, symbol_count, 0, 0
        )
        return bytes(header + headers + bodies + table + struct.pack("<I", 4 + len(strings)) + strings)

    @staticmethod
    def _section_name_field(name: str, strings: bytearray) -> bytes:
        raw = name.encode("latin1")
        if len(raw) <= 8:
            return raw.ljust(8, b"\0")
        offset = 4 + len(strings)
        strings += raw + b"\0"
        return f"/{offset}".encode("ascii").ljust(8, b"\0")

    @staticmethod
    def _name_field(name: str, strings: bytearray) -> bytes:
        raw = name.encode("latin1")
        if len(raw) <= 8:
            return raw.ljust(8, b"\0")
        offset = 4 + len(strings)
        strings += raw + b"\0"
        return struct.pack("<II", 0, offset)


@dataclass
class UnitResult:
    name: str
    functions: List[Dict[str, object]] = field(default_factory=list)
    relocations: int = 0
    literals: int = 0
    externs: int = 0
    warnings: List[str] = field(default_factory=list)


def build_unit(image: Image, namer: Namer, unit: Unit) -> Tuple[bytes, UnitResult]:
    writer = CoffWriter()
    result = UnitResult(unit.name)
    literals: Dict[str, Target] = {}
    for split in unit.sections:
        info = image.infos[split.name]
        if info.kind == "code":
            _add_code_section(image, namer, writer, split, literals, result)
        else:
            _add_data_section(image, namer, writer, split, info, result)
    result.literals = len(literals)
    result.externs = sum(1 for n in writer.externs if n not in writer.index)
    return writer.serialize(), result


def _add_code_section(
    image: Image,
    namer: Namer,
    writer: CoffWriter,
    split: UnitSection,
    literals: Dict[str, Target],
    result: UnitResult,
) -> None:
    number = len(writer.sections) + 1
    data = bytearray()
    relocs: List[Tuple[int, Union[str, int], int]] = []
    placed: List[Tuple[str, int, int]] = []
    for function in _unit_functions(image, split):
        base = len(data)
        name = namer.target(Reloc(0, REL32, function.start)).name
        body = bytearray(image.xbe.read(function.start, function.end - function.start))
        count = 0
        for reloc in image.function_relocs(function):
            where = reloc.offset - function.start
            coff_type = IMAGE_REL_I386_REL32 if reloc.kind == REL32 else IMAGE_REL_I386_DIR32
            count += 1
            if reloc.kind == DIR32 and function.start <= reloc.target < function.end:
                body[where:where + 4] = struct.pack("<i", base + reloc.target - function.start)
                relocs.append((base + where, number, coff_type))
                continue
            target = namer.target(reloc)
            writer.reference(target.name, target.function)
            if target.literal is not None:
                literals[target.name] = target
            body[where:where + 4] = struct.pack("<i", target.addend if reloc.kind == DIR32 else 0)
            relocs.append((base + where, target.name, coff_type))
        data += body
        placed.append((name, base, function.start))
        result.functions.append(
            {
                "name": name,
                "address": f"0x{function.start:08X}",
                "size": function.end - function.start,
                "relocations": count,
                "tables": [f"{t.kind}@0x{t.start:08X}+{t.end - t.start}" for t in function.tables],
                "warnings": function.warnings,
            }
        )
        result.relocations += count
        result.warnings += [f"{name}: {w}" for w in function.warnings]
    section = CoffSection(
        ".text",
        bytes(data),
        IMAGE_SCN_CNT_CODE | ALIGN_FLAGS[16] | IMAGE_SCN_MEM_EXECUTE | IMAGE_SCN_MEM_READ,
        relocs,
    )
    writer.add_section(section)
    for name, offset, address in placed:
        writer.define(name, offset, number, True, IMAGE_SYM_CLASS_EXTERNAL, address)


def _add_data_section(
    image: Image,
    namer: Namer,
    writer: CoffWriter,
    split: UnitSection,
    info: SectionInfo,
    result: UnitResult,
) -> None:
    real = image.xbe.section(split.name)
    raw_end = min(split.end, real.vaddr + real.rsize)
    if info.kind == "bss" or split.start >= raw_end:
        section = CoffSection(
            ".bss", b"",
            IMAGE_SCN_CNT_UNINITIALIZED_DATA | ALIGN_FLAGS[4] | IMAGE_SCN_MEM_READ | IMAGE_SCN_MEM_WRITE,
            size=split.end - split.start,
        )
    else:
        data = bytearray(image.xbe.read(split.start, split.end - split.start))
        relocs: List[Tuple[int, Union[str, int], int]] = []
        for reloc in image.data_relocs(split.start, split.end):
            target = namer.target(reloc)
            writer.reference(target.name, target.function)
            where = reloc.offset - split.start
            data[where:where + 4] = struct.pack("<i", target.addend)
            relocs.append((where, target.name, IMAGE_REL_I386_DIR32))
        flags = IMAGE_SCN_CNT_INITIALIZED_DATA | ALIGN_FLAGS[4] | IMAGE_SCN_MEM_READ
        if info.kind != "rodata":
            flags |= IMAGE_SCN_MEM_WRITE
        section = CoffSection(".rdata" if info.kind == "rodata" else ".data", bytes(data), flags, relocs)
        result.relocations += len(relocs)
    number = writer.add_section(section)
    symbols = sorted(
        (s for s in image.symbols.values() if split.start <= s.address < split.end),
        key=lambda s: s.address,
    )
    if not symbols or symbols[0].address != split.start:
        writer.define(
            decorate(f"lbl_{split.start:08X}"), 0, number, False, IMAGE_SYM_CLASS_EXTERNAL, split.start
        )
    for symbol in symbols:
        writer.define(
            decorate(symbol.name), symbol.address - split.start, number,
            symbol.kind == "function", IMAGE_SYM_CLASS_EXTERNAL, symbol.address,
        )


def _unit_functions(image: Image, split: UnitSection) -> List[Function]:
    starts = sorted(a for a in image.functions if split.start <= a < split.end)
    section = image.code_sections[split.name]
    if not starts or not section.is_padding(split.start, starts[0]):
        raise ValueError(f"{split.name} 0x{split.start:08X}: the range does not start at a function")
    functions = [image.functions[a] for a in starts]
    last = functions[-1]
    if last.end > split.end:
        raise ValueError(
            f"{split.name} 0x{split.end:08X}: the range ends inside the function at "
            f"0x{last.start:08X}-0x{last.end:08X}"
        )
    return functions


def normalize_coff(blob: bytes) -> bytes:
    data = bytearray(blob)
    _, section_count, _, symbol_ptr, symbol_count, optional_size, _ = struct.unpack_from("<HHIIIHH", data, 0)
    strings = symbol_ptr + symbol_count * 18
    headers = 20 + optional_size
    section_names = []
    for index in range(section_count):
        raw = bytes(data[headers + index * 40:headers + index * 40 + 8])
        section_names.append(raw.rstrip(b"\0"))
    section_symbol: Dict[int, int] = {}
    labels: Dict[int, Tuple[int, int]] = {}
    index = 0
    while index < symbol_count:
        offset = symbol_ptr + index * 18
        raw = bytes(data[offset:offset + 8])
        if raw[:4] == b"\0\0\0\0":
            start = strings + struct.unpack_from("<I", raw, 4)[0]
            name = bytes(data[start:data.index(b"\0", start)])
        else:
            name = raw.rstrip(b"\0")
        value, section, kind, storage, aux = struct.unpack_from("<IhHBB", data, offset + 8)
        if storage == IMAGE_SYM_CLASS_STATIC and aux and value == 0 and section > 0:
            if section_names[section - 1] == name:
                section_symbol.setdefault(section, index)
        elif storage in (IMAGE_SYM_CLASS_STATIC, 6) and not aux and section > 0 and kind == 0 and name.startswith(b"$L"):
            labels[index] = (section, value)
        elif storage == IMAGE_SYM_CLASS_EXTERNAL and section > 0 and name.startswith(SELECT_ANY_PREFIXES):
            data[offset + 16] = IMAGE_SYM_CLASS_WEAK_EXTERNAL
        index += 1 + aux
    for number in range(section_count):
        header = headers + number * 40
        raw_ptr, reloc_ptr = struct.unpack_from("<II", data, header + 20)
        reloc_count, = struct.unpack_from("<H", data, header + 32)
        for entry in range(reloc_count):
            where, symbol, kind = struct.unpack_from("<IIH", data, reloc_ptr + entry * 10)
            if symbol not in labels or kind not in (IMAGE_REL_I386_DIR32, IMAGE_REL_I386_REL32):
                continue
            section, value = labels[symbol]
            addend, = struct.unpack_from("<i", data, raw_ptr + where)
            struct.pack_into("<i", data, raw_ptr + where, addend + value)
            struct.pack_into("<I", data, reloc_ptr + entry * 10 + 4, section_symbol[section])
    for symbol in labels:
        struct.pack_into("<h", data, symbol_ptr + symbol * 18 + 12, -1)
    return bytes(data)


def undecorate_cdecl(blob: bytes) -> bytes:
    data = bytearray(blob)
    symbol_ptr, symbol_count = struct.unpack_from("<II", data, 8)
    strings = symbol_ptr + symbol_count * 18
    index = 0
    while index < symbol_count:
        offset = symbol_ptr + index * 18
        long_name = data[offset:offset + 4] == b"\0\0\0\0"
        if long_name:
            position, = struct.unpack_from("<I", data, offset + 4)
            start = strings + position
            name = bytes(data[start:data.index(b"\0", start)])
        else:
            name = bytes(data[offset:offset + 8]).rstrip(b"\0")
        if name.startswith(b"_") and len(name) > 1 and b"@" not in name:
            if long_name:
                struct.pack_into("<I", data, offset + 4, position + 1)
            else:
                data[offset:offset + 8] = name[1:].ljust(8, b"\0")
        index += 1 + data[offset + 17]
    return bytes(data)


def command_normalize(args: argparse.Namespace) -> None:
    for path in args.objects:
        blob = path.read_bytes()
        fixed = normalize_coff(blob)
        if fixed != blob:
            path.write_bytes(fixed)


def kernel_names_from(path: Optional[Path]) -> Dict[int, str]:
    if path is None:
        return {}
    if not path.is_file():
        print(f"Note: {path} not found; kernel imports keep ordinal names", file=sys.stderr)
        return {}
    return read_import_library(path)


def load(args: argparse.Namespace) -> Tuple[Xbe, Dict[str, SectionInfo], List[Unit], List[Symbol]]:
    data = args.xbe.read_bytes()
    if args.sha1 is not None:
        digest = hashlib.sha1(data).hexdigest()
        if digest != args.sha1.lower():
            sys.exit(f"{args.xbe}: SHA-1 {digest} does not match {args.sha1}")
    xbe = Xbe(data)
    infos, units = read_splits(args.splits)
    symbols = read_symbols(args.symbols)
    check_layout(xbe, infos, units, symbols, str(args.splits))
    return xbe, infos, units, symbols


def command_split(args: argparse.Namespace) -> None:
    xbe, infos, units, symbols = load(args)
    if args.auto:
        units = units + auto_units(infos, units, {"code"})
    if args.unit:
        wanted = set(args.unit)
        units = [u for u in units if u.name in wanted or Path(u.name).stem in wanted]
    image = Image(xbe, infos, symbols, kernel_names_from(args.xboxkrnl_lib))
    image.discover()
    namer = Namer(image)
    args.out.mkdir(parents=True, exist_ok=True)
    summary = []
    errors = []
    for unit in units:
        try:
            blob, result = build_unit(image, namer, unit)
        except ValueError as error:
            errors.append(f"{unit.name}: {error}")
            continue
        path = args.out / unit.name
        path.parent.mkdir(parents=True, exist_ok=True)
        if not path.exists() or path.read_bytes() != blob:
            path.write_bytes(blob)
        summary.append(
            {
                "unit": unit.name,
                "auto": unit.auto,
                "functions": result.functions,
                "relocations": result.relocations,
                "literals": result.literals,
                "externs": result.externs,
                "warnings": result.warnings,
            }
        )
    if errors:
        sys.exit("\n".join([f"{args.splits}:"] + errors))
    if args.summary is not None:
        args.summary.write_text(json.dumps(summary, indent=1) + "\n")
    functions = sum(len(s["functions"]) for s in summary)
    warnings = sum(len(s["warnings"]) for s in summary)
    print(
        f"{len(summary)} units, {functions} functions, "
        f"{sum(s['relocations'] for s in summary)} relocations, {warnings} warnings"
    )


def command_info(args: argparse.Namespace) -> None:
    data = args.xbe.read_bytes()
    xbe = Xbe(data)
    cert = xbe.certificate
    names = kernel_names_from(args.xboxkrnl_lib)
    print(f"sha1 {hashlib.sha1(data).hexdigest()}  kind {xbe.kind}  base 0x{xbe.base:08X}")
    print(f"title 0x{cert.title_id:08X} {cert.title_name!r} region 0x{cert.region:X} version 0x{cert.version:X}")
    print(f"entry 0x{xbe.entry:08X}  kernel thunk 0x{xbe.kernel_thunk:08X} ({len(xbe.kernel_imports)} imports)")
    print(f"debug path {xbe.debug_path}")
    for section in xbe.sections:
        print(
            f"  {section.name:<10} 0x{section.vaddr:08X}-0x{section.end:08X} raw 0x{section.raddr:08X}"
            f"+0x{section.rsize:X} flags 0x{section.flags:X}"
        )
    for lib in xbe.libraries:
        print(f"  lib {lib.name:<8} {lib.major}.{lib.minor}.{lib.build} qfe {lib.qfe}{' debug' if lib.debug else ''}")
    if args.imports:
        for addr, ordinal in xbe.kernel_imports:
            print(f"  0x{addr:08X} {ordinal:3} {names.get(ordinal, '')}")


def command_functions(args: argparse.Namespace) -> None:
    xbe, infos, units, symbols = load(args)
    image = Image(xbe, infos, symbols, {})
    image.discover()
    with args.output.open("w") as out:
        for start in sorted(image.functions):
            function = image.functions[start]
            out.write(f"{start:08x}\t{function.end:08x}\t{function.end - start}\t{len(function.tables)}\t{len(function.warnings)}\n")
    print(f"{len(image.functions)} functions")


EPILOG = """\
pipeline (configure.py writes build.ninja and objdiff.json for the Xbox version):
  python3 configure.py --version 4D570019 --msvc <XDK root> [--wrapper <wibo|wine>] [--objdiff <objdiff-cli>]
  ninja                                   split targets into build/4D570019/obj, compile listed sources with cl
  ninja build/4D570019/report.json        objdiff report over all units (auto_* units are target-only)
  python3 configure.py progress --version 4D570019
  <objdiff-cli> diff -p . -u main/<unit> _<function> -o - --format json-pretty

target objects: one .text section per unit as dtk writes them, functions in retail order with
the 0xCC alignment padding dropped (objdiff sizes a COFF symbol up to the next one); REL32 for calls and out-of-function jumps, DIR32 for absolute
operands, jump tables and pointer data; names come
from symbols.txt (C names get the cdecl underscore), else fn_<VA>/lbl_<VA>; kernel imports
are __imp_ names from xboxkrnl.lib; float constants and string literals get the cl names
__real@<hex> and ??_C@_0... (undefined here; `normalize` makes the cl copies weak).
"""


def main(argv: Optional[Iterable[str]] = None) -> None:
    parser = argparse.ArgumentParser(
        description="Split the Xbox default.xbe into per-unit COFF x86 objects for objdiff.",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=EPILOG,
    )
    sub = parser.add_subparsers(dest="command", required=True)

    def common(p: argparse.ArgumentParser, config: bool) -> None:
        p.add_argument("--xbe", type=Path, required=True, help="retail default.xbe")
        p.add_argument("--xboxkrnl-lib", type=Path, help="XDK xboxkrnl.lib, names kernel imports by ordinal")
        if config:
            p.add_argument("--sha1", help="expected SHA-1 of default.xbe")
            p.add_argument("--splits", type=Path, required=True, help="splits.txt")
            p.add_argument("--symbols", type=Path, required=True, help="symbols.txt")

    split = sub.add_parser("split", help="write one COFF object per unit")
    common(split, True)
    split.add_argument("--out", type=Path, required=True, help="output directory for the target objects")
    split.add_argument("--auto", action="store_true", help="also write auto_* units for unclaimed code")
    split.add_argument("--unit", action="append", help="only this unit (repeatable)")
    split.add_argument("--summary", type=Path, help="write a JSON summary of functions and relocations")
    split.set_defaults(func=command_split)

    info = sub.add_parser("info", help="print the XBE header, sections, libraries and kernel imports")
    common(info, False)
    info.add_argument("--imports", action="store_true", help="list kernel imports")
    info.set_defaults(func=command_info)

    normalize = sub.add_parser(
        "normalize",
        help=(
            "normalize cl objects in place for objdiff: $L label relocations become section-relative "
            "(objdiff splits functions at labels) and select-any literals (??_C@, __real@) become weak, "
            "so a target reference matches them by name only"
        ),
    )
    normalize.add_argument("objects", type=Path, nargs="+", help="COFF objects written by cl")
    normalize.set_defaults(func=command_normalize)

    functions = sub.add_parser("functions", help="write the discovered function table (start, end, size)")
    common(functions, True)
    functions.add_argument("--output", type=Path, required=True, help="TSV output")
    functions.set_defaults(func=command_functions)

    args = parser.parse_args(argv)
    args.func(args)


if __name__ == "__main__":
    main()
