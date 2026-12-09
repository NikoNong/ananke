#!/usr/bin/env python3
"""Shared ARM64 ELF loader, relocation linker, Capstone N0.2 disassembler, and Unicorn
differential memory-write verifier for ANANKE Work Order 08 (Purgatory 12.9 baseline).
"""
from __future__ import annotations

import struct
from dataclasses import dataclass, field
from pathlib import Path
from typing import Callable

from capstone import Cs, CS_ARCH_ARM64, CS_MODE_ARM
from unicorn import (
    Uc,
    UC_ARCH_ARM64,
    UC_HOOK_CODE,
    UC_HOOK_MEM_WRITE,
    UC_MEM_WRITE,
    UC_MODE_ARM,
    UC_PROT_ALL,
)
from unicorn.arm64_const import (
    UC_ARM64_REG_CPACR_EL1,
    UC_ARM64_REG_LR,
    UC_ARM64_REG_PC,
    UC_ARM64_REG_SP,
    UC_ARM64_REG_X0,
)

PAGE_SIZE = 0x1000
RET_INSN = struct.pack("<I", 0xD65F03C0)  # ret


def align_down(v: int, a: int = PAGE_SIZE) -> int:
    return v & ~(a - 1)


def align_up(v: int, a: int = PAGE_SIZE) -> int:
    return (v + a - 1) & ~(a - 1)


@dataclass
class ElfImage:
    name: str
    raw: bytes
    base: int
    loads: list[tuple[int, int, int, int, int]] = field(default_factory=list)  # (vaddr, memsz, offset, filesz, flags)
    exports: dict[str, int] = field(default_factory=dict)  # sym_name -> runtime_addr
    imports: dict[str, list[int]] = field(default_factory=dict)  # sym_name -> [got_runtime_addrs]

    def vaddr_to_file_off(self, vaddr: int) -> int | None:
        # Match against file-backed PT_LOAD segments (check smaller/overlay segments last-or-exact)
        matches: list[tuple[int, int]] = []
        for seg_va, seg_memsz, seg_off, seg_filesz, _ in self.loads:
            if seg_va <= vaddr < seg_va + seg_filesz:
                matches.append((seg_filesz, seg_off + (vaddr - seg_va)))
        if not matches:
            return None
        # Prefer most specific segment if any overlap, else first
        matches.sort(key=lambda x: x[0])
        return matches[0][1]

    def segment_desc_for_vaddr(self, vaddr: int) -> str:
        for seg_va, seg_memsz, seg_off, seg_filesz, flags in self.loads:
            if seg_va <= vaddr < seg_va + seg_memsz:
                perm = (
                    ("R" if (flags & 4) else "")
                    + ("W" if (flags & 2) else "")
                    + ("X" if (flags & 1) else "")
                )
                return (
                    f"LOAD[vaddr 0x{seg_va:08x}..0x{seg_va + seg_memsz:08x}, "
                    f"file_off 0x{seg_off:08x}..0x{seg_off + seg_filesz:08x}, {perm}]"
                )
        return "UNMAPPED"


_CS = Cs(CS_ARCH_ARM64, CS_MODE_ARM)


def disasm_n02(img: ElfImage, vaddr: int, override_bytes: bytes | None = None) -> tuple[int, int, str, str]:
    """Return (vaddr, file_off, raw_4bytes_le_hex, capstone_disasm_str) per AG08 N0.2."""
    foff = img.vaddr_to_file_off(vaddr)
    if foff is None:
        raise ValueError(f"vaddr 0x{vaddr:x} not file-backed in {img.name}")
    b4 = override_bytes if override_bytes is not None else img.raw[foff : foff + 4]
    if len(b4) != 4:
        raise ValueError(f"Short read at vaddr 0x{vaddr:x}")
    raw_le = b4.hex()
    ins = list(_CS.disasm(b4, vaddr))
    if ins:
        txt = f"{ins[0].mnemonic} {ins[0].op_str}".strip()
    else:
        word = struct.unpack("<I", b4)[0]
        txt = f".word 0x{word:08x}"
    return vaddr, foff, raw_le, txt


def format_n02_line(img: ElfImage, vaddr: int) -> str:
    va, foff, raw_le, txt = disasm_n02(img, vaddr)
    return f"vaddr 0x{va:08x} | file_off 0x{foff:08x} | raw_le {raw_le} | {txt}"


def parse_elf_image(name: str, raw: bytes, base: int) -> ElfImage:
    if raw[:4] != b"\x7fELF" or raw[4] != 2:
        raise ValueError(f"{name}: expected 64-bit ELF")
    e_phoff, _, _, _, e_phentsize, e_phnum = struct.unpack_from("<QQIHHH", raw, 32)
    img = ElfImage(name=name, raw=raw, base=base)
    dyn_off = dyn_sz = 0
    for i in range(e_phnum):
        p_type, p_flags, p_offset, p_vaddr, _, p_filesz, p_memsz, _ = struct.unpack_from(
            "<IIQQQQQQ", raw, e_phoff + i * e_phentsize
        )
        if p_type == 1 and p_memsz > 0:
            img.loads.append((p_vaddr, p_memsz, p_offset, p_filesz, p_flags))
        elif p_type == 2:
            dyn_off, dyn_sz = p_offset, p_filesz

    if dyn_off and dyn_sz:
        tags: dict[int, int] = {}
        for off in range(dyn_off, dyn_off + dyn_sz, 16):
            d_tag, d_val = struct.unpack_from("<qQ", raw, off)
            if d_tag == 0:
                break
            tags[d_tag] = d_val

        symtab_va = tags.get(6, 0)  # DT_SYMTAB
        strtab_va = tags.get(5, 0)  # DT_STRTAB
        strsz = tags.get(10, 0)     # DT_STRSZ
        symtab_off = img.vaddr_to_file_off(symtab_va) if symtab_va else None
        strtab_off = img.vaddr_to_file_off(strtab_va) if strtab_va else None

        def read_cstr(st_name: int) -> str:
            if strtab_off is None or st_name <= 0 or st_name >= strsz:
                return ""
            end = raw.find(b"\x00", strtab_off + st_name, strtab_off + strsz)
            if end < 0:
                return ""
            return raw[strtab_off + st_name : end].decode("utf-8", errors="replace")

        def read_sym(sym_idx: int) -> tuple[str, int, int]:
            if symtab_off is None:
                return ("", 0, 0)
            st_name, st_info, _, st_shndx, st_value, _ = struct.unpack_from(
                "<IBBHQQ", raw, symtab_off + sym_idx * 24
            )
            return (read_cstr(st_name), st_shndx, st_value)

        # Harvest dynamic symbol exports via GNU hash / SysV hash count bound or relocation max sym_idx
        # First scan relocations to find max sym_idx and record imports
        rel_blocks = []
        if 7 in tags and 8 in tags:
            rel_blocks.append((tags[7], tags[8]))
        if 23 in tags and 2 in tags:
            rel_blocks.append((tags[23], tags[2]))

        max_sym = 0
        for r_va, r_sz in rel_blocks:
            r_off = img.vaddr_to_file_off(r_va)
            if r_off is None:
                continue
            for pos in range(r_off, r_off + r_sz, 24):
                r_offset, r_info, _ = struct.unpack_from("<QQq", raw, pos)
                sym_idx = r_info >> 32
                if sym_idx > max_sym:
                    max_sym = sym_idx
                r_type = r_info & 0xFFFFFFFF
                if r_type in (257, 1025, 1026) and sym_idx > 0:
                    sname, shndx, sval = read_sym(sym_idx)
                    if sname:
                        img.imports.setdefault(sname, []).append(base + r_offset)
                        if shndx != 0 and sval != 0:
                            img.exports[sname] = base + sval

        # Also scan dynsym up to DT_STRTAB if contiguous, capped safely
        if symtab_off is not None and strtab_off is not None and strtab_off > symtab_off:
            nsyms = min((strtab_off - symtab_off) // 24, 200000)
        else:
            nsyms = max_sym + 1
        if symtab_off is not None:
            for idx in range(1, nsyms):
                if symtab_off + (idx + 1) * 24 > len(raw):
                    break
                sname, shndx, sval = read_sym(idx)
                if sname and shndx != 0 and sval != 0:
                    img.exports[sname] = base + sval

    return img


def create_arm64_uc() -> Uc:
    mu = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
    cpacr = mu.reg_read(UC_ARM64_REG_CPACR_EL1)
    mu.reg_write(UC_ARM64_REG_CPACR_EL1, cpacr | (3 << 20))  # Enable FP/SIMD
    return mu


def map_elf_into_uc(
    mu: Uc,
    img: ElfImage,
    stub_alloc: list[int],
    stub_sym_by_addr: dict[int, str],
    peer_exports: dict[str, int] | None = None,
) -> None:
    """Map all LOAD segments of `img` into `mu` at `img.base`, apply R_AARCH64_RELATIVE,
    and bind imported GOT/PLT slots to `peer_exports` or distinct `ret` stubs in <0.1s.
    """
    intervals: list[list[int]] = []
    for seg_va, seg_memsz, _, _, _ in sorted(img.loads, key=lambda x: x[0]):
        lo = align_down(img.base + seg_va)
        hi = align_up(img.base + seg_va + seg_memsz)
        if intervals and lo <= intervals[-1][1]:
            intervals[-1][1] = max(intervals[-1][1], hi)
        else:
            intervals.append([lo, hi])

    # Build in-memory buffers for each merged interval
    bufs: list[tuple[int, bytearray]] = [(lo, bytearray(hi - lo)) for lo, hi in intervals]

    def write_into_bufs(runtime_addr: int, data: bytes) -> None:
        n = len(data)
        for lo, b in bufs:
            if lo <= runtime_addr and runtime_addr + n <= lo + len(b):
                off = runtime_addr - lo
                b[off : off + n] = data
                return
        raise ValueError(f"Address 0x{runtime_addr:x} (len {n}) outside mapped LOAD intervals of {img.name}")

    for seg_va, _, seg_off, seg_filesz, _ in img.loads:
        if seg_filesz > 0:
            write_into_bufs(img.base + seg_va, img.raw[seg_off : seg_off + seg_filesz])

    # Apply PT_DYNAMIC relocations directly into the interval bytearrays
    e_phoff, _, _, _, e_phentsize, e_phnum = struct.unpack_from("<QQIHHH", img.raw, 32)
    dyn_off = dyn_sz = 0
    for i in range(e_phnum):
        p_type, _, p_offset, _, _, p_filesz, _, _ = struct.unpack_from(
            "<IIQQQQQQ", img.raw, e_phoff + i * e_phentsize
        )
        if p_type == 2:
            dyn_off, dyn_sz = p_offset, p_filesz
            break

    stub_blob = bytearray()
    stub_start = stub_alloc[0]

    if dyn_off and dyn_sz:
        tags: dict[int, int] = {}
        for off in range(dyn_off, dyn_off + dyn_sz, 16):
            d_tag, d_val = struct.unpack_from("<qQ", img.raw, off)
            if d_tag == 0:
                break
            tags[d_tag] = d_val

        symtab_off = img.vaddr_to_file_off(tags[6]) if 6 in tags else None
        strtab_off = img.vaddr_to_file_off(tags[5]) if 5 in tags else None
        strsz = tags.get(10, 0)

        def sym_info(sym_idx: int) -> tuple[str, int, int]:
            if symtab_off is None or sym_idx == 0:
                return ("", 0, 0)
            st_name, _, _, st_shndx, st_value, _ = struct.unpack_from(
                "<IBBHQQ", img.raw, symtab_off + sym_idx * 24
            )
            sname = ""
            if strtab_off is not None and 0 < st_name < strsz:
                end = img.raw.find(b"\x00", strtab_off + st_name, strtab_off + strsz)
                if end > 0:
                    sname = img.raw[strtab_off + st_name : end].decode("utf-8", errors="replace")
            return (sname, st_shndx, st_value)

        rel_blocks = []
        if 7 in tags and 8 in tags:
            rel_blocks.append((tags[7], tags[8]))
        if 23 in tags and 2 in tags:
            rel_blocks.append((tags[23], tags[2]))

        sym_stub_cache: dict[str, int] = {}
        for r_va, r_sz in rel_blocks:
            r_off = img.vaddr_to_file_off(r_va)
            if r_off is None:
                continue
            for pos in range(r_off, r_off + r_sz, 24):
                r_offset, r_info, r_addend = struct.unpack_from("<QQq", img.raw, pos)
                r_type = r_info & 0xFFFFFFFF
                sym_idx = r_info >> 32
                target_slot = img.base + r_offset
                if r_type == 1027:  # R_AARCH64_RELATIVE
                    val = (img.base + r_addend) & 0xFFFFFFFFFFFFFFFF
                    write_into_bufs(target_slot, struct.pack("<Q", val))
                elif r_type in (257, 1025, 1026):
                    sname, shndx, sval = sym_info(sym_idx)
                    resolved = 0
                    if shndx != 0 and sval != 0:
                        resolved = img.base + sval + r_addend
                    elif peer_exports and sname in peer_exports:
                        resolved = peer_exports[sname] + r_addend
                    elif sname in img.exports:
                        resolved = img.exports[sname] + r_addend
                    else:
                        key = sname or f"anon_sym_{sym_idx}"
                        if key not in sym_stub_cache:
                            addr = stub_alloc[0]
                            stub_alloc[0] += 8
                            stub_blob.extend(RET_INSN + RET_INSN)
                            sym_stub_cache[key] = addr
                            stub_sym_by_addr[addr] = f"{img.name}!{key}"
                        resolved = sym_stub_cache[key]
                    write_into_bufs(target_slot, struct.pack("<Q", resolved & 0xFFFFFFFFFFFFFFFF))

    if stub_blob:
        mu.mem_write(stub_start, bytes(stub_blob))
    for lo, b in bufs:
        mu.mem_map(lo, len(b), UC_PROT_ALL)
        mu.mem_write(lo, bytes(b))
