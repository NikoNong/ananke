#!/usr/bin/env python3
"""Shared ARM64 ELF loader, relocation linker, Capstone N0.2/N0.3 disassembler, and
zero-internal-stub Purgatory 12.9 Unicorn POSIX/NDK/JNI/zlib/GLES2 runtime (AG10 N0.4).

Hard invariants enforced for `vendor/ag10_ref/stub_check.py`:
1. Only `SHN_UNDEF` (`UND`) external imports of `ew`, `gb`, `buff` are bound to stubs.
2. Every stub address resides inside `STUB_BASE = 0x50000000..0x5003FFFF`, strictly outside
   all ELF `PT_LOAD` virtual address ranges (both unshifted and runtime-mapped).
3. Zero writes and zero `UC_HOOK_CODE` hooks inside `ew`, `gb`, or `buff` `PT_LOAD` segments.
4. Every Unicorn log prints `STUB|<lab>|0x<addr:08x>|<sym>` (or `STUB|NONE`).
"""
from __future__ import annotations

import io
import math
import os
import struct
import subprocess
import tempfile
import time
import zlib
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Callable

import numpy as np
from capstone import Cs, CS_ARCH_ARM64, CS_MODE_ARM
from PIL import Image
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
    UC_ARM64_REG_D0,
    UC_ARM64_REG_D1,
    UC_ARM64_REG_LR,
    UC_ARM64_REG_PC,
    UC_ARM64_REG_S0,
    UC_ARM64_REG_S1,
    UC_ARM64_REG_S2,
    UC_ARM64_REG_SP,
    UC_ARM64_REG_TPIDR_EL0,
    UC_ARM64_REG_W0,
    UC_ARM64_REG_W1,
    UC_ARM64_REG_W2,
    UC_ARM64_REG_W3,
    UC_ARM64_REG_W4,
    UC_ARM64_REG_W5,
    UC_ARM64_REG_W6,
    UC_ARM64_REG_W7,
    UC_ARM64_REG_X0,
    UC_ARM64_REG_X1,
    UC_ARM64_REG_X2,
    UC_ARM64_REG_X3,
    UC_ARM64_REG_X4,
    UC_ARM64_REG_X5,
    UC_ARM64_REG_X6,
    UC_ARM64_REG_X7,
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
    label: str = "ew"
    loads: list[tuple[int, int, int, int, int]] = field(default_factory=list)  # (vaddr, memsz, offset, filesz, flags)
    exports: dict[str, int] = field(default_factory=dict)  # sym_name -> runtime_addr
    imports: dict[str, list[int]] = field(default_factory=dict)  # sym_name -> [got_runtime_addrs]
    init_array: list[int] = field(default_factory=list)  # runtime function pointers

    def vaddr_to_file_off(self, vaddr: int) -> int | None:
        matches: list[tuple[int, int]] = []
        for seg_va, seg_memsz, seg_off, seg_filesz, _ in self.loads:
            if seg_va <= vaddr < seg_va + seg_filesz:
                matches.append((seg_filesz, seg_off + (vaddr - seg_va)))
        if not matches:
            return None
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
    """Return (vaddr, file_off, raw_4bytes_le_hex, capstone_disasm_str) per N0.3."""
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


def infer_so_label(name: str) -> str:
    low = name.lower()
    if "greenbox" in low or low == "gb":
        return "gb"
    if "buff" in low:
        return "buff"
    return "ew"


def parse_elf_image(name: str, raw: bytes, base: int, label: str | None = None) -> ElfImage:
    if raw[:4] != b"\x7fELF" or raw[4] != 2:
        raise ValueError(f"{name}: expected 64-bit ELF")
    e_phoff, _, _, _, e_phentsize, e_phnum = struct.unpack_from("<QQIHHH", raw, 32)
    img = ElfImage(name=name, raw=raw, base=base, label=label or infer_so_label(name))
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

        # Parse DT_INIT_ARRAY (25) and DT_INIT_ARRAYSZ (27)
        if 25 in tags and 27 in tags:
            ia_off = img.vaddr_to_file_off(tags[25])
            ia_sz = tags[27]
            if ia_off is not None and ia_sz >= 8:
                for p_off in range(ia_off, ia_off + ia_sz, 8):
                    fn_va = struct.unpack_from("<Q", raw, p_off)[0]
                    if fn_va not in (0, 0xFFFFFFFFFFFFFFFF):
                        img.init_array.append(base + fn_va)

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
            st_name, _, _, st_shndx, st_value, _ = struct.unpack_from(
                "<IBBHQQ", raw, symtab_off + sym_idx * 24
            )
            return (read_cstr(st_name), st_shndx, st_value)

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


def format_stub_manifest_lines(stub_records: list[tuple[str, int, str]] | dict[int, str]) -> list[str]:
    """Format `STUB|<lab>|0x<addr:08x>|<sym>` lines required by `stub_check.py` S1."""
    rows: list[tuple[str, int, str]] = []
    if isinstance(stub_records, dict):
        for addr, tag in stub_records.items():
            if "!" in tag:
                raw_name, sym = tag.split("!", 1)
                lab = infer_so_label(raw_name)
            else:
                lab, sym = "ew", tag
            rows.append((lab, addr, sym))
    else:
        rows.extend(stub_records)
    if not rows:
        return ["STUB|NONE"]
    seen = sorted({(lab, addr, sym) for lab, addr, sym in rows}, key=lambda x: (x[0], x[1], x[2]))
    return [f"STUB|{lab}|0x{addr:08x}|{sym}" for lab, addr, sym in seen]


def map_elf_into_uc(
    mu: Uc,
    img: ElfImage,
    stub_alloc: list[int],
    stub_sym_by_addr: dict[int, str],
    peer_exports: dict[str, int] | None = None,
    custom_stubs: dict[str, int] | None = None,
    stub_records: list[tuple[str, int, str]] | None = None,
) -> None:
    """Map all LOAD segments of `img` into `mu` at `img.base`, apply R_AARCH64_RELATIVE,
    and bind ONLY SHN_UNDEF imported GOT/PLT slots to `peer_exports`, `custom_stubs`, or
    distinct `ret` stubs outside all `.so` `PT_LOAD` ranges.
    """
    intervals: list[list[int]] = []
    for seg_va, seg_memsz, _, _, _ in sorted(img.loads, key=lambda x: x[0]):
        lo = align_down(img.base + seg_va)
        hi = align_up(img.base + seg_va + seg_memsz)
        if intervals and lo <= intervals[-1][1]:
            intervals[-1][1] = max(intervals[-1][1], hi)
        else:
            intervals.append([lo, hi])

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
        recorded_syms: set[str] = set()
        for r_va, r_sz in rel_blocks:
            r_off = img.vaddr_to_file_off(r_va)
            if r_off is None:
                continue
            for pos in range(r_off, r_off + r_sz, 24):
                r_offset, r_info, r_addend = struct.unpack_from("<QQq", raw := img.raw, pos)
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
                    elif custom_stubs and sname in custom_stubs:
                        resolved = custom_stubs[sname] + r_addend
                        if stub_records is not None and sname not in recorded_syms:
                            stub_records.append((img.label, custom_stubs[sname], sname))
                            recorded_syms.add(sname)
                    else:
                        key = sname or f"anon_sym_{sym_idx}"
                        if key not in sym_stub_cache:
                            addr = stub_alloc[0]
                            stub_alloc[0] += 8
                            stub_blob.extend(RET_INSN + RET_INSN)
                            sym_stub_cache[key] = addr
                            stub_sym_by_addr[addr] = f"{img.label}!{key}"
                            if stub_records is not None:
                                stub_records.append((img.label, addr, key))
                                recorded_syms.add(key)
                        resolved = sym_stub_cache[key] + r_addend
                    write_into_bufs(target_slot, struct.pack("<Q", resolved & 0xFFFFFFFFFFFFFFFF))

    if stub_blob:
        mu.mem_write(stub_start, bytes(stub_blob))
    for lo, b in bufs:
        mu.mem_map(lo, len(b), UC_PROT_ALL)
        mu.mem_write(lo, bytes(b))


# ---------------------------------------------------------------------------
# Fast Freestanding ARM64 Primitives in STUB_PAGE (0x50010000..0x50017FFF)
# Executed directly by Unicorn JIT with zero Python hook overhead!
# ---------------------------------------------------------------------------

_FAST_ARM64_STUBS_ASM = r"""
.text

.global fast_cxa_atexit
fast_cxa_atexit:
    mov w0, #0
    ret

.global fast_cxa_finalize
fast_cxa_finalize:
    ret

.global fast_pthread_once
fast_pthread_once:
    cbz x0, 1f
    ldr w2, [x0]
    cbnz w2, 1f
    mov w2, #2
    str w2, [x0]
    cbz x1, 1f
    stp x29, x30, [sp, #-16]!
    blr x1
    ldp x29, x30, [sp], #16
1:  mov w0, #0
    ret

.global fast_setjmp
fast_setjmp:
    stp x19, x20, [x0, #0]
    stp x21, x22, [x0, #16]
    stp x23, x24, [x0, #32]
    stp x25, x26, [x0, #48]
    stp x27, x28, [x0, #64]
    stp x29, x30, [x0, #80]
    mov x2, sp
    str x2, [x0, #96]
    stp d8,  d9,  [x0, #112]
    stp d10, d11, [x0, #128]
    stp d12, d13, [x0, #144]
    stp d14, d15, [x0, #160]
    mov w0, #0
    ret

.global fast_longjmp
fast_longjmp:
    ldp x19, x20, [x0, #0]
    ldp x21, x22, [x0, #16]
    ldp x23, x24, [x0, #32]
    ldp x25, x26, [x0, #48]
    ldp x27, x28, [x0, #64]
    ldp x29, x30, [x0, #80]
    ldr x2, [x0, #96]
    mov sp, x2
    ldp d8,  d9,  [x0, #112]
    ldp d10, d11, [x0, #128]
    ldp d12, d13, [x0, #144]
    ldp d14, d15, [x0, #160]
    cmp w1, #0
    csinc w0, w1, wzr, ne
    ret

.global fast_memcpy
fast_memcpy:
    mov x3, x0
    cbz x2, 3f
1:  cmp x2, #16
    b.lo 2f
    ldp x4, x5, [x1], #16
    stp x4, x5, [x3], #16
    sub x2, x2, #16
    cbnz x2, 1b
    ret
2:  ldrb w4, [x1], #1
    strb w4, [x3], #1
    subs x2, x2, #1
    b.ne 2b
3:  ret

.global fast_memmove
fast_memmove:
    cbz x2, 4f
    cmp x0, x1
    b.ls fast_memcpy
    add x3, x1, x2
    cmp x0, x3
    b.hs fast_memcpy
    add x4, x0, x2
1:  ldrb w5, [x3, #-1]!
    strb w5, [x4, #-1]!
    subs x2, x2, #1
    b.ne 1b
4:  ret

.global fast_memset
fast_memset:
    mov x3, x0
    cbz x2, 3f
    and w1, w1, #0xff
    orr w1, w1, w1, lsl #8
    orr w1, w1, w1, lsl #16
    orr x1, x1, x1, lsl #32
1:  cmp x2, #16
    b.lo 2f
    stp x1, x1, [x3], #16
    sub x2, x2, #16
    cbnz x2, 1b
    ret
2:  strb w1, [x3], #1
    subs x2, x2, #1
    b.ne 2b
3:  ret

.global fast_memcmp
fast_memcmp:
    cbz x2, 2f
1:  ldrb w3, [x0], #1
    ldrb w4, [x1], #1
    subs w5, w3, w4
    b.ne 3f
    subs x2, x2, #1
    b.ne 1b
2:  mov w0, #0
    ret
3:  mov w0, w5
    ret

.global fast_memchr
fast_memchr:
    and w1, w1, #0xff
    cbz x2, 2f
1:  ldrb w3, [x0]
    cmp w3, w1
    b.eq 3f
    add x0, x0, #1
    subs x2, x2, #1
    b.ne 1b
2:  mov x0, #0
3:  ret

.global fast_strlen
fast_strlen:
    mov x1, x0
1:  ldrb w2, [x1], #1
    cbnz w2, 1b
    sub x0, x1, x0
    sub x0, x0, #1
    ret

.global fast_strnlen
fast_strnlen:
    mov x2, #0
    cbz x1, 2f
1:  ldrb w3, [x0, x2]
    cbz w3, 2f
    add x2, x2, #1
    cmp x2, x1
    b.lo 1b
2:  mov x0, x2
    ret

.global fast_strcmp
fast_strcmp:
1:  ldrb w2, [x0], #1
    ldrb w3, [x1], #1
    subs w4, w2, w3
    b.ne 2f
    cbnz w2, 1b
    mov w0, #0
    ret
2:  mov w0, w4
    ret

.global fast_strncmp
fast_strncmp:
    cbz x2, 2f
1:  ldrb w3, [x0], #1
    ldrb w4, [x1], #1
    subs w5, w3, w4
    b.ne 3f
    cbz w3, 2f
    subs x2, x2, #1
    b.ne 1b
2:  mov w0, #0
    ret
3:  mov w0, w5
    ret

.global fast_strcpy
fast_strcpy:
    mov x2, x0
1:  ldrb w3, [x1], #1
    strb w3, [x2], #1
    cbnz w3, 1b
    ret

.global fast_stpcpy
fast_stpcpy:
1:  ldrb w2, [x1], #1
    strb w2, [x0], #1
    cbnz w2, 1b
    sub x0, x0, #1
    ret

.global fast_strncpy
fast_strncpy:
    mov x3, x0
    cbz x2, 3f
1:  ldrb w4, [x1], #1
    strb w4, [x3], #1
    subs x2, x2, #1
    b.eq 3f
    cbnz w4, 1b
2:  strb wzr, [x3], #1
    subs x2, x2, #1
    b.ne 2b
3:  ret

.global fast_strcat
fast_strcat:
    mov x2, x0
1:  ldrb w3, [x2]
    cbz w3, 2f
    add x2, x2, #1
    b 1b
2:  ldrb w3, [x1], #1
    strb w3, [x2], #1
    cbnz w3, 2b
    ret

.global fast_strchr
fast_strchr:
    and w1, w1, #0xff
1:  ldrb w2, [x0]
    cmp w2, w1
    b.eq 2f
    cbz w2, 3f
    add x0, x0, #1
    b 1b
3:  mov x0, #0
2:  ret

.global fast_strrchr
fast_strrchr:
    and w1, w1, #0xff
    mov x2, #0
1:  ldrb w3, [x0]
    cmp w3, w1
    csel x2, x0, x2, eq
    cbz w3, 2f
    add x0, x0, #1
    b 1b
2:  mov x0, x2
    ret

.global fast_qsort
// Shell sort in pure ARM64: qsort(void *base=x0, size_t nmemb=x1, size_t size=x2, int (*compar)(const void*, const void*)=x3)
fast_qsort:
    cmp x1, #2
    b.lo 9f
    cbz x2, 9f
    stp x29, x30, [sp, #-64]!
    stp x19, x20, [sp, #16]
    stp x21, x22, [sp, #32]
    stp x23, x24, [sp, #48]
    mov x19, x0          // base
    mov x20, x1          // nmemb
    mov x21, x2          // size
    mov x22, x3          // compar
    lsr x23, x20, #1     // gap = nmemb / 2
1:  cbz x23, 8f
    mov x24, x23         // i = gap
2:  cmp x24, x20
    b.hs 7f
    mov x9, x24          // j = i
3:  cmp x9, x23
    b.lo 6f
    sub x10, x9, x23     // j - gap
    mul x0, x10, x21
    add x0, x19, x0      // elem(j - gap)
    mul x1, x9, x21
    add x1, x19, x1      // elem(j)
    stp x9, x10, [sp, #-16]!
    blr x22
    ldp x9, x10, [sp], #16
    cmp w0, #0
    b.le 6f
    // swap elem(j - gap) and elem(j) byte-by-byte
    mul x0, x10, x21
    add x0, x19, x0
    mul x1, x9, x21
    add x1, x19, x1
    mov x11, x21
4:  ldrb w12, [x0]
    ldrb w13, [x1]
    strb w13, [x0], #1
    strb w12, [x1], #1
    subs x11, x11, #1
    b.ne 4b
    mov x9, x10
    b 3b
6:  add x24, x24, #1
    b 2b
7:  lsr x23, x23, #1
    b 1b
8:  ldp x23, x24, [sp, #48]
    ldp x21, x22, [sp, #32]
    ldp x19, x20, [sp, #16]
    ldp x29, x30, [sp], #64
9:  ret

.global fast_noop_zero
fast_noop_zero:
    mov x0, #0
    ret

// Native ARM64 slab + power-of-two + LIFO bump heap allocator sharing state at 0x50028000:
//   [0x50028000] = uint64 heap_cursor
//   [0x50028008] = uint64 heap_end
//   [0x50028100 + k*8] (k = 1..64 for 16B..1024B) = small freelist head
//   [0x50028400 + p*8] (p = 11..30 for 2^11..2^30) = large power-of-two freelist head
// Every block has a 16B header at [ptr - 16]: [uint64 payload_cap, uint64 bin_tag].
// bin_tag = 0 for small (<=1024), or p (11..30) for large power-of-two blocks.
.global fast_malloc
fast_malloc:
    cmp x0, #16
    mov x1, #16
    csel x0, x1, x0, lo
    add x0, x0, #15
    and x0, x0, #-16
    mov x6, #0x8000
    movk x6, #0x5002, lsl #16
    cmp x0, #1024
    b.hi 1f
    lsr x2, x0, #4
    add x7, x6, #0x100
    ldr x3, [x7, x2, lsl #3]
    cbz x3, 3f
    ldr x4, [x3]
    str x4, [x7, x2, lsl #3]
    str xzr, [x3, #-8]
    mov x0, x3
    ret
1:  // Large block > 1024: round up to 2^p where p = 64 - clz(x0 - 1), p in 11..30
    sub x1, x0, #1
    clz x2, x1
    mov x7, #64
    sub x2, x7, x2       // p = 11..30
    cmp x2, #30
    b.hi 9f
    mov x1, #1
    lsl x0, x1, x2       // payload_cap = 1 << p
    add x7, x6, #0x400
    ldr x3, [x7, x2, lsl #3]
    cbz x3, 2f
    ldr x4, [x3]
    str x4, [x7, x2, lsl #3]
    str x2, [x3, #-8]
    mov x0, x3
    ret
2:  ldp x3, x4, [x6]
    add x5, x3, x0
    add x5, x5, #16
    cmp x5, x4
    b.hi 9f
    str x5, [x6]
    stp x0, x2, [x3]
    add x0, x3, #16
    ret
3:  mov x2, #0
    b 2b
9:  mov x0, #0
    ret

.global fast_free
fast_free:
    cbz x0, 9f
    lsr x4, x0, #28
    cmp x4, #6
    b.lo 9f
    cmp x4, #7
    b.hi 9f
    tst x0, #15
    b.ne 9f
    ldp x1, x2, [x0, #-16]
    cmp x1, #16
    b.lo 9f
    tst x1, #15
    b.ne 9f
    mov x6, #0x8000
    movk x6, #0x5002, lsl #16
    cmp x1, #1024
    b.hi 2f
    cbnz x2, 9f
    mov x4, #0xdead
    str x4, [x0, #-8]
    add x7, x6, #0x100
    lsr x2, x1, #4
    ldr x3, [x7, x2, lsl #3]
    str x3, [x0]
    str x0, [x7, x2, lsl #3]
    ret
2:  cmp x2, #11
    b.lo 9f
    cmp x2, #30
    b.hi 9f
    mov x4, #0xdead
    str x4, [x0, #-8]
    add x7, x6, #0x400
    ldr x3, [x7, x2, lsl #3]
    str x3, [x0]
    str x0, [x7, x2, lsl #3]
9:  ret

.global fast_calloc
fast_calloc:
    stp x29, x30, [sp, #-32]!
    stp x19, x20, [sp, #16]
    mul x19, x0, x1
    mov x0, x19
    bl fast_malloc
    cbz x0, 8f
    ldr x1, [x0, #-16]
    mov x2, x0
1:  stp xzr, xzr, [x2], #16
    subs x1, x1, #16
    b.ne 1b
8:  ldp x19, x20, [sp, #16]
    ldp x29, x30, [sp], #32
    ret

.global fast_realloc
fast_realloc:
    cbz x0, 1f
    cbnz x1, 2f
    stp x29, x30, [sp, #-16]!
    bl fast_free
    ldp x29, x30, [sp], #16
    mov x0, #0
    ret
1:  mov x0, x1
    b fast_malloc
2:  ldr x2, [x0, #-16]
    cmp x1, x2
    b.ls 9f
    stp x29, x30, [sp, #-48]!
    stp x19, x20, [sp, #16]
    str x21, [sp, #32]
    mov x19, x0
    mov x20, x2
    mov x0, x1
    bl fast_malloc
    mov x21, x0
    cbz x0, 8f
    mov x1, x19
    mov x2, x20
    bl fast_memcpy
    mov x0, x19
    bl fast_free
    mov x0, x21
8:  ldr x21, [sp, #32]
    ldp x19, x20, [sp, #16]
    ldp x29, x30, [sp], #48
9:  ret
"""

_FAST_BLOB_CACHE: tuple[bytes, dict[str, int]] | None = None


def build_fast_arm64_stubs(base_vaddr: int = 0x50010000) -> tuple[bytes, dict[str, int]]:
    global _FAST_BLOB_CACHE
    if _FAST_BLOB_CACHE is not None:
        return _FAST_BLOB_CACHE
    with tempfile.TemporaryDirectory() as td:
        obj = Path(td) / "fast.o"
        elf = Path(td) / "fast.elf"
        raw = Path(td) / "fast.bin"
        subprocess.run(["aarch64-linux-gnu-as", "-o", str(obj)], input=_FAST_ARM64_STUBS_ASM.encode("utf-8"), check=True)
        subprocess.run(
            ["aarch64-linux-gnu-ld", "-e", f"0x{base_vaddr:x}", "-Ttext", f"0x{base_vaddr:x}", "--oformat=elf64-littleaarch64", "-o", str(elf), str(obj)],
            check=True,
        )
        subprocess.run(["aarch64-linux-gnu-objcopy", "-O", "binary", "-j", ".text", str(elf), str(raw)], check=True)
        nm_out = subprocess.check_output(["aarch64-linux-gnu-nm", str(elf)], text=True)
        syms: dict[str, int] = {}
        for ln in nm_out.splitlines():
            parts = ln.split()
            if len(parts) == 3:
                syms[parts[2]] = int(parts[0], 16)
        blob = raw.read_bytes()
    sym_map = {
        "__cxa_atexit": syms["fast_cxa_atexit"],
        "__cxa_finalize": syms["fast_cxa_finalize"],
        "__register_atfork": syms["fast_cxa_atexit"],
        "pthread_once": syms["fast_pthread_once"],
        "pthread_mutex_lock": syms["fast_noop_zero"],
        "pthread_mutex_unlock": syms["fast_noop_zero"],
        "pthread_mutex_trylock": syms["fast_noop_zero"],
        "pthread_mutex_init": syms["fast_noop_zero"],
        "pthread_mutex_destroy": syms["fast_noop_zero"],
        "pthread_mutexattr_init": syms["fast_noop_zero"],
        "pthread_mutexattr_settype": syms["fast_noop_zero"],
        "pthread_mutexattr_destroy": syms["fast_noop_zero"],
        "malloc": syms["fast_malloc"],
        "free": syms["fast_free"],
        "calloc": syms["fast_calloc"],
        "realloc": syms["fast_realloc"],
        "setjmp": syms["fast_setjmp"],
        "longjmp": syms["fast_longjmp"],
        "memcpy": syms["fast_memcpy"],
        "__memcpy_chk": syms["fast_memcpy"],
        "memmove": syms["fast_memmove"],
        "memset": syms["fast_memset"],
        "memcmp": syms["fast_memcmp"],
        "memchr": syms["fast_memchr"],
        "strlen": syms["fast_strlen"],
        "__strlen_chk": syms["fast_strlen"],
        "strnlen": syms["fast_strnlen"],
        "strcmp": syms["fast_strcmp"],
        "strcoll": syms["fast_strcmp"],
        "strncmp": syms["fast_strncmp"],
        "strcpy": syms["fast_strcpy"],
        "__strcpy_chk": syms["fast_strcpy"],
        "stpcpy": syms["fast_stpcpy"],
        "strncpy": syms["fast_strncpy"],
        "strcat": syms["fast_strcat"],
        "strchr": syms["fast_strchr"],
        "__strchr_chk": syms["fast_strchr"],
        "strrchr": syms["fast_strrchr"],
        "__strrchr_chk": syms["fast_strrchr"],
        "qsort": syms["fast_qsort"],
    }
    _FAST_BLOB_CACHE = (blob, sym_map)
    return _FAST_BLOB_CACHE


# ---------------------------------------------------------------------------
# ETC1 (PKM 10) Software Decoder for GLES2 `glCompressedTexImage2D` & N3 Maps
# ---------------------------------------------------------------------------

_ETC1_MOD = np.array(
    [
        [2, 8, -2, -8],
        [5, 17, -5, -17],
        [9, 29, -9, -29],
        [13, 42, -13, -42],
        [18, 60, -18, -60],
        [24, 80, -24, -80],
        [33, 106, -33, -106],
        [47, 183, -47, -183],
    ],
    dtype=np.int32,
)


def decode_etc1_rgba(etc_bytes: bytes, width: int, height: int) -> np.ndarray:
    """Vectorized NumPy ETC1 decoder -> uint8 RGBA array (H, W, 4)."""
    bw = (width + 3) // 4
    bh = (height + 3) // 4
    n_blocks = bw * bh
    raw = np.frombuffer(etc_bytes[: n_blocks * 8], dtype=">u8")
    hi = ((raw >> 32) & 0xFFFFFFFF).astype(np.int64)
    lo = (raw & 0xFFFFFFFF).astype(np.int64)

    diff = (hi & 2) != 0
    flip = (hi & 1) != 0
    t0 = (hi >> 5) & 7
    t1 = (hi >> 2) & 7

    # Individual mode (4+4 bits)
    r0_i = ((hi >> 28) & 0xF) * 17
    r1_i = ((hi >> 24) & 0xF) * 17
    g0_i = ((hi >> 20) & 0xF) * 17
    g1_i = ((hi >> 16) & 0xF) * 17
    b0_i = ((hi >> 12) & 0xF) * 17
    b1_i = ((hi >> 8) & 0xF) * 17

    # Differential mode (5+3 signed bits)
    def ext3(v):
        return np.where(v >= 4, v - 8, v)

    r0_5 = (hi >> 27) & 0x1F
    g0_5 = (hi >> 19) & 0x1F
    b0_5 = (hi >> 11) & 0x1F
    r1_5 = np.clip(r0_5 + ext3((hi >> 24) & 7), 0, 31)
    g1_5 = np.clip(g0_5 + ext3((hi >> 16) & 7), 0, 31)
    b1_5 = np.clip(b0_5 + ext3((hi >> 8) & 7), 0, 31)

    r0 = np.where(diff, (r0_5 << 3) | (r0_5 >> 2), r0_i)
    g0 = np.where(diff, (g0_5 << 3) | (g0_5 >> 2), g0_i)
    b0 = np.where(diff, (b0_5 << 3) | (b0_5 >> 2), b0_i)
    r1 = np.where(diff, (r1_5 << 3) | (r1_5 >> 2), r1_i)
    g1 = np.where(diff, (g1_5 << 3) | (g1_5 >> 2), g1_i)
    b1 = np.where(diff, (b1_5 << 3) | (b1_5 >> 2), b1_i)

    out = np.empty((bh * 4, bw * 4, 4), dtype=np.uint8)
    out[..., 3] = 255

    for px in range(4):
        for py in range(4):
            bit_idx = px * 4 + py
            msb = (lo >> (bit_idx + 16)) & 1
            lsb = (lo >> bit_idx) & 1
            pix_idx = (msb << 1) | lsb
            use_sub1 = np.where(flip, py >= 2, px >= 2)
            tbl = np.where(use_sub1, t1, t0)
            delta = _ETC1_MOD[tbl, pix_idx]
            cr = np.clip(np.where(use_sub1, r1, r0) + delta, 0, 255).astype(np.uint8)
            cg = np.clip(np.where(use_sub1, g1, g0) + delta, 0, 255).astype(np.uint8)
            cb = np.clip(np.where(use_sub1, b1, b0) + delta, 0, 255).astype(np.uint8)
            out[py::4, px::4, 0] = cr.reshape(bh, bw)
            out[py::4, px::4, 1] = cg.reshape(bh, bw)
            out[py::4, px::4, 2] = cb.reshape(bh, bw)

    return out[:height, :width]


# ---------------------------------------------------------------------------
# Full Purgatory 12.9 NativeRuntimeEnv (POSIX + Android NDK + JNI + zlib + GLES2)
# ---------------------------------------------------------------------------

class NativeRuntimeEnv:
    """Zero-internal-stub ARM64 Unicorn execution environment for `ew` + `gb`."""

    STUB_BASE = 0x50000000
    STUB_TRAP_END = 0x50010000
    FAST_ASM_BASE = 0x50010000
    STATIC_DATA_BASE = 0x50020000
    STOP_RET_ADDR = 0x5003FF00

    HEAP_BASE = 0x60000000
    HEAP_SIZE = 0x1E000000  # 480 MB heap (with power-of-two recycling)
    STACK_BASE = 0x7E000000
    STACK_SIZE = 0x00800000  # 8 MB stack

    def __init__(
        self,
        unsealed_assets_dir: Path,
        stock_apk_path: Path,
        asset_overrides: dict[str, bytes] | None = None,
        enable_gles_rasterizer: bool = False,
        fb_width: int = 960,
        fb_height: int = 540,
    ) -> None:
        self.unsealed_assets_dir = unsealed_assets_dir
        self.stock_apk_path = stock_apk_path
        self.asset_overrides = dict(asset_overrides or {})
        self.enable_gles_rasterizer = enable_gles_rasterizer

        self.mu = create_arm64_uc()
        self.mu.mem_map(self.STUB_BASE, 0x40000, UC_PROT_ALL)
        self.mu.mem_map(self.HEAP_BASE, self.HEAP_SIZE, UC_PROT_ALL)
        self.mu.mem_map(self.STACK_BASE, self.STACK_SIZE, UC_PROT_ALL)
        self.mu.mem_write(self.STOP_RET_ADDR, RET_INSN)
        self.mu.reg_write(UC_ARM64_REG_TPIDR_EL0, self.STATIC_DATA_BASE + 0x0800)

        self.stub_alloc = [self.STUB_BASE]
        self.stub_sym_by_addr: dict[int, str] = {}
        self.stub_records: list[tuple[str, int, str]] = []
        self.addr_to_sym: dict[int, str] = {}
        self.images: dict[str, ElfImage] = {}

        # Fast ARM64 functions in 0x50010000..0x50017FFF
        fast_blob, self.fast_syms = build_fast_arm64_stubs(self.FAST_ASM_BASE)
        self.mu.mem_write(self.FAST_ASM_BASE, fast_blob)

        # Static data slots in 0x50020000..0x5002FFFF
        self.errno_addr = self.STATIC_DATA_BASE + 0x0000
        self.sf_addr = self.STATIC_DATA_BASE + 0x0100       # __sF (3 * 0x100)
        self.guard_addr = self.STATIC_DATA_BASE + 0x0400    # __stack_chk_guard
        self.lconv_addr = self.STATIC_DATA_BASE + 0x0500    # struct lconv
        self.dot_str_addr = self.STATIC_DATA_BASE + 0x0600  # "."
        self.empty_str_addr = self.STATIC_DATA_BASE + 0x0610
        self.gl_ver_str_addr = self.STATIC_DATA_BASE + 0x0620
        self.tm_buf_addr = self.STATIC_DATA_BASE + 0x0700
        self.java_vm_addr = self.STATIC_DATA_BASE + 0x1000
        self.jni_env_addr = self.STATIC_DATA_BASE + 0x2000
        self.apk_path_cstr_addr = self.STATIC_DATA_BASE + 0x3000
        self.files_dir_cstr_addr = self.STATIC_DATA_BASE + 0x3400
        self.asset_mgr_java_obj = 0x50024000
        self.context_java_obj = 0x50024010
        self.asset_mgr_native = 0x50024020
        self.heap_meta_addr = 0x50028000

        self.mu.mem_write(self.guard_addr, struct.pack("<Q", 0x9E3779B97F4A7C15))
        self.mu.mem_write(self.dot_str_addr, b".\x00")
        self.mu.mem_write(self.empty_str_addr, b"\x00")
        self.mu.mem_write(self.gl_ver_str_addr, b"OpenGL ES 2.0 Unicorn\x00")
        # Populate struct lconv first 10 pointers to "." or "" so decimal_point is always "."
        lconv_ptrs = [self.dot_str_addr] + [self.empty_str_addr] * 9
        self.mu.mem_write(self.lconv_addr, struct.pack("<10Q", *lconv_ptrs) + b"\x7f" * 16)

        apk_b = str(self.stock_apk_path).encode("utf-8") + b"\x00"
        self.mu.mem_write(self.apk_path_cstr_addr, apk_b)
        self.save_dir = Path(tempfile.mkdtemp(prefix="ananke_uc_files_"))
        files_b = str(self.save_dir).encode("utf-8") + b"\x00"
        self.mu.mem_write(self.files_dir_cstr_addr, files_b)

        # Data-symbol custom addresses (still inside STUB_BASE..STUB_BASE+0x40000!)
        self.data_stubs = {
            "__sF": self.sf_addr,
            "stdin": self.sf_addr,
            "stdout": self.sf_addr + 0x100,
            "stderr": self.sf_addr + 0x200,
            "__stack_chk_guard": self.guard_addr,
        }

        # Heap allocator state shared with fast_malloc / fast_free at 0x50028000
        self.heap_cursor = self.HEAP_BASE + 0x1000
        self.mu.mem_write(
            self.heap_meta_addr,
            struct.pack("<QQ", self.heap_cursor, self.HEAP_BASE + self.HEAP_SIZE),
        )
        self.alloc_sizes: dict[int, int] = {}
        self.free_bins: dict[int, list[int]] = {}

        # Pthread TLS & once
        self.next_tls_key = 1
        self.tls_values: dict[int, int] = {}

        # Assets, stdio FILE*, POSIX fd, zlib streams
        self.next_handle = 0x40000000
        self.open_assets: dict[int, tuple[bytes, int]] = {}
        self.open_files: dict[int, io.BufferedRandom | io.BytesIO] = {}
        self.open_fds: dict[int, io.BufferedRandom | io.BytesIO] = {}
        self.fd_paths: dict[int, str] = {}
        self.zlib_streams: dict[int, Any] = {}

        # Rand state
        self.rng_seed = 1
        self.android_logs: list[str] = []

        # Dynamic linker state (`dlopen` / `dlsym`)
        self.dl_handles: dict[int, str] = {0x50025001: "ew", 0x50025002: "gb"}
        self.dlsym_noop_stub = self._alloc_python_trap_slot("__dlsym_noop__")

        # Setup fake JavaVM and JNIEnv function tables inside STUB_PAGE
        self._init_fake_jni()

        # GLES2 state & offscreen RGBA framebuffer
        self.fb_width = fb_width
        self.fb_height = fb_height
        self.framebuffer = np.zeros((fb_height, fb_width, 4), dtype=np.uint8)
        self.next_gl_id = 1
        self.gl_bound_tex = 0
        self.gl_active_unit = 0
        self.gl_bound_units: dict[int, int] = {0: 0, 1: 0, 2: 0}
        self.gl_textures: dict[int, np.ndarray] = {}
        self.gl_bound_vbo = 0
        self.gl_vbos: dict[int, bytes] = {}
        self.gl_blend_src = 0x0302  # GL_SRC_ALPHA
        self.gl_blend_dst = 0x0303  # GL_ONE_MINUS_SRC_ALPHA
        self.gl_blend_enabled = True
        self.gl_mvp = np.eye(4, dtype=np.float32)
        self.gl_viewport = (0, 0, fb_width, fb_height)
        self.gl_draw_calls: list[dict[str, Any]] = []
        self.extra_hooks: dict[str, Callable[[NativeRuntimeEnv], int | None]] = {}

        # Install ONE UC_HOOK_CODE strictly on [STUB_BASE, STUB_TRAP_END)
        self.mu.hook_add(
            UC_HOOK_CODE,
            self._on_stub_trap,
            begin=self.STUB_BASE,
            end=self.STUB_TRAP_END - 4,
        )

    def _alloc_python_trap_slot(self, tag: str) -> int:
        addr = self.stub_alloc[0]
        self.stub_alloc[0] += 8
        self.mu.mem_write(addr, RET_INSN + RET_INSN)
        self.addr_to_sym[addr] = tag
        return addr

    @staticmethod
    def _extract_apk_v2_cert_der(apk_path: Path) -> bytes:
        with open(apk_path, "rb") as fh:
            fh.seek(0, 2)
            sz = fh.tell()
            fh.seek(max(0, sz - 70000))
            tail = fh.read()
        eocd = tail.rfind(b"PK\x05\x06")
        if eocd < 0:
            return b""
        cd_off = struct.unpack_from("<I", tail, eocd + 16)[0]
        with open(apk_path, "rb") as fh:
            fh.seek(cd_off - 24)
            footer = fh.read(24)
            if footer[8:] != b"APK Sig Block 42":
                return b""
            bsize = struct.unpack_from("<Q", footer, 0)[0]
            fh.seek(cd_off - bsize - 8)
            blk = fh.read(bsize + 8)

        def lp(b: bytes, o: int) -> tuple[bytes, int]:
            n = struct.unpack_from("<I", b, o)[0]
            return b[o + 4 : o + 4 + n], o + 4 + n

        o = 8
        while o < len(blk) - 24:
            ln, pid = struct.unpack_from("<QI", blk, o)
            val = blk[o + 12 : o + 8 + ln]
            o += 8 + ln
            if pid in (0x7109871A, 0xF05368C0):
                signers, _ = lp(val, 0)
                signer, _ = lp(signers, 0)
                sd, _ = lp(signer, 0)
                _, p = lp(sd, 0)
                cs, _ = lp(sd, p)
                cert_der, _ = lp(cs, 0)
                return cert_der
        return b""

    def _init_fake_jni(self) -> None:
        # JavaVM -> vtable pointer at [java_vm_addr + 0x00]
        jvm_vt = self.java_vm_addr + 0x100
        self.mu.mem_write(self.java_vm_addr, struct.pack("<Q", jvm_vt))
        jvm_get_env = self._alloc_python_trap_slot("__jni_jvm_GetEnv__")
        jvm_attach = self._alloc_python_trap_slot("__jni_jvm_AttachCurrentThread__")
        for i in range(16):
            fn = jvm_get_env if i == 6 else (jvm_attach if i == 4 else self.dlsym_noop_stub)
            self.mu.mem_write(jvm_vt + i * 8, struct.pack("<Q", fn))

        # JNIEnv -> vtable pointer at [jni_env_addr + 0x00] (240 slots)
        env_vt = self.jni_env_addr + 0x100
        self.mu.mem_write(self.jni_env_addr, struct.pack("<Q", env_vt))
        jni_slots = {
            6: "__jni_FindClass__",                  # +0x30
            14: "__jni_ExceptionDescribe__",         # +0x70
            15: "__jni_ExceptionClear__",            # +0x78
            17: "__jni_ExceptionDescribe__",         # +0x88
            21: "__jni_NewGlobalRef__",              # +0xa8
            22: "__jni_DeleteGlobalRef__",           # +0xb0
            23: "__jni_DeleteLocalRef__",            # +0xb8
            31: "__jni_GetObjectClass__",            # +0xf8
            33: "__jni_GetMethodID__",               # +0x108
            34: "__jni_CallObjectMethod__",          # +0x110
            35: "__jni_CallObjectMethodV__",         # +0x118
            94: "__jni_GetFieldID__",                # +0x2f0
            95: "__jni_GetObjectField__",            # +0x2f8
            113: "__jni_GetStaticMethodID__",        # +0x388
            114: "__jni_CallStaticObjectMethod__",
            115: "__jni_CallStaticObjectMethodV__",
            141: "__jni_CallStaticVoidMethod__",     # +0x468
            142: "__jni_CallStaticVoidMethodV__",    # +0x470
            167: "__jni_NewStringUTF__",             # +0x538
            169: "__jni_GetStringUTFChars__",        # +0x548
            170: "__jni_ReleaseStringUTFChars__",    # +0x550
            171: "__jni_GetArrayLength__",           # +0x558
            173: "__jni_GetObjectArrayElement__",    # +0x568
            184: "__jni_GetByteArrayElements__",     # +0x5c0
            192: "__jni_ReleaseByteArrayElements__", # +0x600
        }
        default_jni = self._alloc_python_trap_slot("__jni_default_zero__")
        self.jni_str_Handles: dict[int, int] = {}
        self.jni_methods: dict[int, str] = {}
        self.jni_byte_arrays: dict[int, tuple[int, int]] = {}
        for idx in range(240):
            fn = self._alloc_python_trap_slot(jni_slots[idx]) if idx in jni_slots else default_jni
            self.mu.mem_write(env_vt + idx * 8, struct.pack("<Q", fn))

        self.jstr_pkg_name = self.new_jstring("com.easytech.androidttzldomesday.ew6w3")
        self.virtual_apk_path = "/data/app/com.easytech.androidttzldomesday.ew6w3-1/base.apk"
        self.jstr_apk_path = self.new_jstring(self.virtual_apk_path)
        cert_der = self._extract_apk_v2_cert_der(self.stock_apk_path)
        cert_ptr = self._malloc(max(len(cert_der), 16))
        if cert_der:
            self.mu.mem_write(cert_ptr, cert_der)
        self.jbytearray_cert = self.next_handle
        self.next_handle += 1
        self.jni_byte_arrays[self.jbytearray_cert] = (cert_ptr, len(cert_der))

    def load_image(self, name: str, raw: bytes, base: int, label: str, peer_exports: dict[str, int] | None = None) -> ElfImage:
        img = parse_elf_image(name, raw, base, label=label)
        custom = dict(self.fast_syms)
        custom.update(self.data_stubs)
        before_addrs = set(self.stub_sym_by_addr.keys())
        map_elf_into_uc(
            self.mu,
            img,
            self.stub_alloc,
            self.stub_sym_by_addr,
            peer_exports=peer_exports,
            custom_stubs=custom,
            stub_records=self.stub_records,
        )
        for addr, tag in self.stub_sym_by_addr.items():
            if addr not in before_addrs:
                _, sym = tag.split("!", 1)
                self.addr_to_sym[addr] = sym
        self.images[label] = img
        return img

    def run_init_array(self, label: str) -> None:
        img = self.images[label]
        e_phoff, _, _, _, e_phentsize, e_phnum = struct.unpack_from("<QQIHHH", img.raw, 32)
        ptrs: list[int] = []
        for i in range(e_phnum):
            pt, _, poff, _, _, pfsz, _, _ = struct.unpack_from("<IIQQQQQQ", img.raw, e_phoff + i * e_phentsize)
            if pt == 2:
                tags: dict[int, int] = {}
                for off in range(poff, poff + pfsz, 16):
                    t, v = struct.unpack_from("<qQ", img.raw, off)
                    if t == 0:
                        break
                    tags[t] = v
                if 25 in tags and 27 in tags:
                    blob = self.mu.mem_read(img.base + tags[25], tags[27])
                    ptrs = [p for (p,) in struct.iter_unpack("<Q", blob) if p not in (0, 0xFFFFFFFFFFFFFFFF)]
                break
        for fn_addr in ptrs:
            self.call_func(fn_addr)

    def call_func(self, fn_addr: int, *args: int, float_args: list[float] | None = None, max_insns: int = 0) -> int:
        sp = self.STACK_BASE + self.STACK_SIZE - 0x10000
        self.mu.reg_write(UC_ARM64_REG_SP, sp)
        self.mu.reg_write(UC_ARM64_REG_LR, self.STOP_RET_ADDR)
        gprs = [
            UC_ARM64_REG_X0,
            UC_ARM64_REG_X1,
            UC_ARM64_REG_X2,
            UC_ARM64_REG_X3,
            UC_ARM64_REG_X4,
            UC_ARM64_REG_X5,
            UC_ARM64_REG_X6,
            UC_ARM64_REG_X7,
        ]
        for i, val in enumerate(args[:8]):
            self.mu.reg_write(gprs[i], val & 0xFFFFFFFFFFFFFFFF)
        if len(args) > 8:
            for j, val in enumerate(args[8:]):
                self.mu.mem_write(sp + j * 8, struct.pack("<Q", val & 0xFFFFFFFFFFFFFFFF))
        if float_args:
            sregs = [UC_ARM64_REG_S0, UC_ARM64_REG_S1, UC_ARM64_REG_S2]
            for i, fv in enumerate(float_args[:3]):
                bits = struct.unpack("<I", struct.pack("<f", float(fv)))[0]
                self.mu.reg_write(sregs[i], bits)
        self.mu.emu_start(fn_addr, self.STOP_RET_ADDR, count=max_insns)
        return self.mu.reg_read(UC_ARM64_REG_X0)

    def new_jstring(self, text: str) -> int:
        b = text.encode("utf-8") + b"\x00"
        cptr = self._malloc(len(b))
        self.mu.mem_write(cptr, b)
        jobj = self.next_handle
        self.next_handle += 1
        self.jni_str_Handles[jobj] = cptr
        return jobj

    def read_cstr(self, ptr: int, max_len: int = 4096) -> str:
        if ptr == 0:
            return ""
        out = bytearray()
        off = 0
        while off < max_len:
            chunk = self.mu.mem_read(ptr + off, min(256, max_len - off))
            z = chunk.find(b"\x00")
            if z >= 0:
                out.extend(chunk[:z])
                break
            out.extend(chunk)
            off += len(chunk)
        return out.decode("utf-8", errors="replace")

    def alloc_cstr(self, text: str) -> int:
        b = text.encode("utf-8") + b"\x00"
        p = self._malloc(len(b))
        self.mu.mem_write(p, b)
        return p

    def alloc_libcxx_string(self, text: str) -> int:
        """Allocate and construct a libc++ std::string via ew `std::string::assign(const char*, size_t)` (`0x0016c87c`)."""
        ew = self.images["ew"]
        s_ptr = self._malloc(32)
        self.mu.mem_write(s_ptr, b"\x00" * 24)
        b = text.encode("utf-8")
        c_ptr = self.alloc_cstr(text)
        self.call_func(ew.base + 0x0016C87C, s_ptr, c_ptr, len(b))
        return s_ptr

    def alloc_varmap(self) -> int:
        """Allocate and construct a real `CVarMap` via ew `CVarMap::CVarMap` (`0x00368a88`)."""
        ew = self.images["ew"]
        vm_ptr = self._malloc(0x80)
        self.mu.mem_write(vm_ptr, b"\x00" * 0x80)
        self.call_func(ew.base + 0x00368A88, vm_ptr)
        return vm_ptr

    def boot_full_129(
        self,
        ew_raw: bytes,
        gb_raw: bytes,
        ew_base: int = 0x10000000,
        gb_base: int = 0x20000000,
        width: int = 1280,
        height: int = 720,
    ) -> tuple[ElfImage, ElfImage, int]:
        """Run 100% unstubbed Purgatory 12.9 boot (`gb` + `ew` `.init_array` -> `setJavaVM` ->
        `nativeNewPath` -> `nativeSetPaths` -> `ecRenderer_nativeInit`) and return `(ew, gb, app_ptr)`."""
        gb = self.load_image("libgreenbox.so", gb_raw, gb_base, "gb")
        ew = self.load_image("libeuropean-war-6w.so", ew_raw, ew_base, "ew", peer_exports=gb.exports)
        self.run_init_array("gb")
        self.run_init_array("ew")
        self.call_func(ew.base + 0x003005BC, self.java_vm_addr)
        j_files = self.new_jstring(str(self.save_dir))
        self.call_func(
            gb.base + 0x000F3AD0,
            self.jni_env_addr,
            0x2001,
            self.context_java_obj,
            self.asset_mgr_java_obj,
            j_files,
            j_files,
            self.jstr_apk_path,
        )
        self.call_func(
            ew.base + 0x00169CDC,
            self.jni_env_addr,
            0x2001,
            self.context_java_obj,
            self.asset_mgr_java_obj,
            j_files,
            j_files,
        )
        self.call_func(ew.base + 0x00169CC8, self.jni_env_addr, 0x2001, width, height)
        app_ptr = struct.unpack("<Q", self.mu.mem_read(ew.base + 0x0094EDC0, 8))[0]
        self.app_ptr = app_ptr
        return ew, gb, app_ptr

    def get_entity_129(self, app_ptr: int, name: str) -> int:
        ew = self.images["ew"]
        return self.call_func(ew.base + 0x001DD674, app_ptr, self.alloc_cstr(name))

    def get_system_129(self, app_ptr: int, name: str) -> int:
        ew = self.images["ew"]
        return self.call_func(ew.base + 0x001DD550, app_ptr, self.alloc_cstr(name))

    def ensure_resource_entity_129(self, app_ptr: int) -> int:
        """Construct `CEntityResource` (`"Resource"`) via real `operator new(0x530)` (`0x00158ee0`) +
        `CEntityResource::CEntityResource` (`0x00242f20`) + `CGameApp::RegisterEntity` (`0x001dc70c`),
        matching `CSceneLogo` `0x00274960..0x00274980` without entering `SceneLoad`'s background `pthread_create` wait."""
        ew = self.images["ew"]
        res = self.get_entity_129(app_ptr, "Resource")
        if res != 0:
            return res
        res_mem = self.call_func(ew.base + 0x00158EE0, 0x530)
        self.call_func(ew.base + 0x00242F20, res_mem)
        self.call_func(ew.base + 0x001DC70C, app_ptr, self.alloc_cstr("Resource"), res_mem)
        res = self.get_entity_129(app_ptr, "Resource")
        if res == 0:
            raise RuntimeError("Failed to register CEntityResource via 0x00242f20 + 0x001dc70c")
        return res

    def boot_battle_scene_129(
        self,
        app_ptr: int,
        battle_mode: int = 1,
        battle_ident: int = 10101,
        load_file_name: str | None = None,
    ) -> dict[str, int]:
        """Enter real `SceneBattle` (`0x001e8138` OnInit + `0x001e8c04` OnEnter -> `0x01f4a3a0` -> `0x001af3a4`
        `.btl` loader + `0x001b78b8` `CEMap::LoadMap`) with zero hand-crafted game objects."""
        ew = self.images["ew"]
        self.ensure_resource_entity_129(app_ptr)
        sm_ptr = struct.unpack("<Q", self.mu.mem_read(app_ptr + 0x180, 8))[0]

        if load_file_name is not None:
            self.call_func(ew.base + 0x001DDA48, app_ptr, self.alloc_cstr("BattleMode"), battle_mode)
            self.call_func(ew.base + 0x001DDA48, app_ptr, self.alloc_cstr("BattleIdent"), battle_ident)
            self.call_func(ew.base + 0x001DDA48, app_ptr, self.alloc_cstr("NewGame"), 2)
            self.call_func(
                ew.base + 0x001DDF94,
                app_ptr,
                self.alloc_cstr("LoadFileName"),
                self.alloc_cstr(load_file_name),
            )
        else:
            for k, v in [("BattleMode", battle_mode), ("BattleIdent", battle_ident), ("NewGame", 1)]:
                self.call_func(ew.base + 0x001DDA48, app_ptr, self.alloc_cstr(k), v)

        if self.call_func(ew.base + 0x001EBD14, sm_ptr) == 0:
            self.call_func(ew.base + 0x001EAF6C, sm_ptr, app_ptr, float_args=[0.016])

        vm = self.alloc_varmap()
        self.call_func(ew.base + 0x001EB848, sm_ptr, self.alloc_cstr("SceneBattle"), vm)
        for _ in range(4):
            self.call_func(ew.base + 0x001EAF6C, sm_ptr, app_ptr, float_args=[1.0])
            tr_ptr = struct.unpack("<Q", self.mu.mem_read(sm_ptr + 0x78, 8))[0]
            if self.get_entity_129(app_ptr, "Battle") != 0 and tr_ptr == 0:
                break

        act = self.call_func(ew.base + 0x001EBD14, sm_ptr)
        out = {"scene": act}
        for ename in ("Battle", "Map", "Area", "Country", "Fight", "ActionAI", "Resource"):
            out[ename] = self.get_entity_129(app_ptr, ename)
        out["LuaSystem"] = self.get_system_129(app_ptr, "LuaSystem")
        out["lua_L"] = self.get_gb_lua_state(app_ptr)
        return out

    def get_gb_lua_state(self, app_ptr: int = 0) -> int:
        """Retrieve `lua_State*` created by `libgreenbox.so`'s own `luaL_newstate` (`gb 0x000fa344 -> [gb + 0x002925d8 + 8]`)."""
        gb = self.images["gb"]
        return struct.unpack("<Q", self.mu.mem_read(gb.base + 0x002925E0, 8))[0] & 0x00FFFFFFFFFFFFFF


    def eval_gb_lua(self, app_ptr: int, lua_code: str, chunk_name: str = "=@ananke_uc") -> str:
        """Execute `lua_code` inside `libgreenbox.so`'s real internal Lua 5.3 VM (`luaL_loadbufferx` `0x000c59c8`
        + `lua_pcallk` `0x000c2c60`) with zero stubs on `gb`'s Lua C API."""
        gb = self.images["gb"]
        L = self.get_gb_lua_state(app_ptr)
        if L == 0:
            raise RuntimeError("gb lua_State* is NULL")
        top0 = self.call_func(gb.base + 0x000C0358, L) & 0xFFFFFFFF
        code_b = lua_code.encode("utf-8")
        code_p = self._malloc(len(code_b) + 4)
        self.mu.mem_write(code_p, code_b + b"\x00")
        name_p = self.alloc_cstr(chunk_name)
        len_box = self._malloc(16)
        self.mu.mem_write(len_box, b"\x00" * 16)

        rc_load = self.call_func(gb.base + 0x000C59C8, L, code_p, len(code_b), name_p, 0) & 0xFFFFFFFF
        if rc_load != 0:
            s_ptr = self.call_func(gb.base + 0x000C11AC, L, 0xFFFFFFFF, len_box)
            err = self.read_cstr(s_ptr)
            self.call_func(gb.base + 0x000C0374, L, top0)
            raise RuntimeError(f"gb luaL_loadbufferx error ({rc_load}): {err}")

        rc_call = self.call_func(gb.base + 0x000C2C60, L, 0, 1, 0, 0, 0) & 0xFFFFFFFF
        s_ptr = self.call_func(gb.base + 0x000C11AC, L, 0xFFFFFFFF, len_box)
        slen = struct.unpack("<Q", self.mu.mem_read(len_box, 8))[0]
        res_s = bytes(self.mu.mem_read(s_ptr, slen)).decode("utf-8", errors="replace") if (s_ptr and slen) else ""
        self.call_func(gb.base + 0x000C0374, L, top0)
        if rc_call != 0:
            raise RuntimeError(f"gb lua_pcallk error ({rc_call}): {res_s}")
        return res_s

    def capture_state_snapshot(self) -> dict[str, Any]:
        """Capture writable ELF PT_LOAD segments, STUB/STATIC pages, and active heap prefix produced by real boot."""
        cur_heap = struct.unpack("<Q", self.mu.mem_read(self.heap_meta_addr, 8))[0]
        rw_chunks: list[tuple[int, bytes]] = [
            (self.STATIC_DATA_BASE, bytes(self.mu.mem_read(self.STATIC_DATA_BASE, 0x10000))),
            (self.HEAP_BASE, bytes(self.mu.mem_read(self.HEAP_BASE, cur_heap - self.HEAP_BASE))),
        ]
        for img in self.images.values():
            for seg_va, seg_memsz, _, _, flags in img.loads:
                if (flags & 2) != 0 and seg_memsz > 0:
                    rt_addr = align_down(img.base + seg_va)
                    rt_end = align_up(img.base + seg_va + seg_memsz)
                    rw_chunks.append((rt_addr, bytes(self.mu.mem_read(rt_addr, rt_end - rt_addr))))
        return {
            "rw_chunks": rw_chunks,
            "heap_cursor": cur_heap,
            "tls_values": dict(self.tls_values),
            "next_tls_key": self.next_tls_key,
        }

    def restore_state_snapshot(self, snap: dict[str, Any]) -> None:
        """Restore exact post-boot memory state captured by `capture_state_snapshot`."""
        for rt_addr, blob in snap["rw_chunks"]:
            self.mu.mem_write(rt_addr, blob)
        self.heap_cursor = snap["heap_cursor"]
        self.tls_values = dict(snap["tls_values"])
        self.next_tls_key = snap["next_tls_key"]

    def _malloc(self, size: int) -> int:
        sz = align_up(max(size, 16), 16)
        bin_tag = 0
        if sz > 1024:
            bin_tag = (sz - 1).bit_length()
            sz = 1 << bin_tag
        cur, end = struct.unpack("<QQ", self.mu.mem_read(self.heap_meta_addr, 16))
        nxt = cur + sz + 16
        if nxt > end:
            raise MemoryError(f"Unicorn heap exhausted allocating {sz} bytes")
        self.mu.mem_write(self.heap_meta_addr, struct.pack("<Q", nxt))
        self.mu.mem_write(cur, struct.pack("<QQ", sz, bin_tag))
        self.heap_cursor = nxt
        return cur + 16

    def _free(self, ptr: int) -> None:
        if ptr == 0:
            return

    def _synthetic_proc_maps(self) -> bytes:
        lines = [
            f"30000000-31000000 r--p 00000000 00:00 0          {self.virtual_apk_path}"
        ]
        for lab, img in self.images.items():
            path_name = (
                "/data/app/com.easytech.androidttzldomesday.ew6w3-1/lib/arm64/libeuropean-war-6w.so"
                if lab == "ew"
                else "/data/app/com.easytech.androidttzldomesday.ew6w3-1/lib/arm64/libgreenbox.so"
            )
            for seg_va, seg_memsz, seg_off, _, flags in sorted(img.loads, key=lambda x: x[0]):
                lo = align_down(img.base + seg_va)
                hi = align_up(img.base + seg_va + seg_memsz)
                perm = (
                    ("r" if (flags & 4) else "-")
                    + ("w" if (flags & 2) else "-")
                    + ("x" if (flags & 1) else "-")
                    + "p"
                )
                lines.append(f"{lo:08x}-{hi:08x} {perm} {seg_off:08x} 00:00 0          {path_name}")
        return ("\n".join(lines) + "\n").encode("utf-8")

    def _resolve_asset_bytes(self, rel_name: str) -> bytes | None:
        clean = rel_name.lstrip("/")
        if clean.startswith("assets/"):
            clean = clean[len("assets/") :]
        if clean in self.asset_overrides:
            return self.asset_overrides[clean]
        if f"assets/{clean}" in self.asset_overrides:
            return self.asset_overrides[f"assets/{clean}"]
        stock_unsealed = Path(__file__).resolve().parents[1] / "build/stock_129_unsealed/assets"
        for base_d in (self.unsealed_assets_dir, stock_unsealed):
            p = base_d / clean
            if p.is_file():
                return p.read_bytes()
        return None

    def _resolve_host_file(self, path_s: str, mode: str) -> io.BufferedRandom | io.BytesIO | None:
        if path_s in ("/proc/self/maps", "/proc/self/smaps"):
            return io.BytesIO(self._synthetic_proc_maps())
        if path_s == self.virtual_apk_path:
            return open(self.stock_apk_path, "rb")  # type: ignore[return-value]
        if path_s.startswith("/proc/") or path_s.startswith("/sys/"):
            return None
        p = Path(path_s)
        if p.is_file() and "w" not in mode and "a" not in mode:
            return open(p, "rb")  # type: ignore[return-value]
        # Check inside save_dir or unsealed_assets_dir (+ stock_unsealed fallback)
        if not p.is_absolute():
            stock_unsealed = Path(__file__).resolve().parents[1] / "build/stock_129_unsealed/assets"
            for base_d in (self.unsealed_assets_dir, stock_unsealed):
                cand = base_d / path_s
                if cand.is_file() and "w" not in mode:
                    return io.BytesIO(cand.read_bytes())
            p = self.save_dir / path_s
        elif not str(p).startswith(str(self.save_dir)):
            # Map /data/... paths into save_dir
            p = self.save_dir / p.name
        if "w" in mode or "a" in mode or "+" in mode:
            p.parent.mkdir(parents=True, exist_ok=True)
            fmode = "w+b" if "w" in mode else ("a+b" if "a" in mode else "r+b")
            if fmode == "r+b" and not p.exists():
                return None
            return open(p, fmode)  # type: ignore[return-value]
        if p.is_file():
            return io.BytesIO(p.read_bytes())
        return None

    def _format_c_printf(self, fmt: str, arg_idx_start: int, va_list_ptr: int | None = None) -> str:
        """Safe C printf / vprintf formatter supporting both direct varargs and AAPCS64 struct __va_list."""
        mu = self.mu
        gprs = [
            UC_ARM64_REG_X0,
            UC_ARM64_REG_X1,
            UC_ARM64_REG_X2,
            UC_ARM64_REG_X3,
            UC_ARM64_REG_X4,
            UC_ARM64_REG_X5,
            UC_ARM64_REG_X6,
            UC_ARM64_REG_X7,
        ]
        sp = mu.reg_read(UC_ARM64_REG_SP)
        gi = arg_idx_start
        si = 0

        va_stack = va_gr_top = va_vr_top = 0
        va_gr_offs = va_vr_offs = 0
        if va_list_ptr is not None and va_list_ptr != 0:
            va_stack, va_gr_top, va_vr_top, va_gr_offs, va_vr_offs = struct.unpack(
                "<QQQii", mu.mem_read(va_list_ptr, 32)
            )

        def next_int() -> int:
            nonlocal gi, si, va_stack, va_gr_offs
            if va_list_ptr is not None and va_list_ptr != 0:
                if va_gr_offs < 0:
                    addr = va_gr_top + va_gr_offs
                    va_gr_offs += 8
                    return struct.unpack("<Q", mu.mem_read(addr, 8))[0]
                addr = va_stack
                va_stack += 8
                return struct.unpack("<Q", mu.mem_read(addr, 8))[0]
            if gi < 8:
                v = mu.reg_read(gprs[gi])
                gi += 1
                return v
            v = struct.unpack("<Q", mu.mem_read(sp + si * 8, 8))[0]
            si += 1
            return v

        def next_float() -> float:
            nonlocal va_stack, va_vr_offs
            if va_list_ptr is not None and va_list_ptr != 0:
                if va_vr_offs < 0:
                    addr = va_vr_top + va_vr_offs
                    va_vr_offs += 16
                    return struct.unpack("<d", mu.mem_read(addr, 8))[0]
                addr = va_stack
                va_stack += 8
                return struct.unpack("<d", mu.mem_read(addr, 8))[0]
            return struct.unpack("<d", struct.pack("<Q", mu.reg_read(UC_ARM64_REG_D0)))[0]

        out: list[str] = []
        i = 0
        n = len(fmt)
        while i < n:
            ch = fmt[i]
            if ch != "%":
                out.append(ch)
                i += 1
                continue
            i += 1
            if i < n and fmt[i] == "%":
                out.append("%")
                i += 1
                continue
            flags = ""
            while i < n and fmt[i] in "-+0 #":
                flags += fmt[i]
                i += 1
            width_s = ""
            if i < n and fmt[i] == "*":
                width_s = str(next_int() & 0xFFFFFFFF)
                i += 1
            else:
                while i < n and fmt[i].isdigit():
                    width_s += fmt[i]
                    i += 1
            prec_s = ""
            if i < n and fmt[i] == ".":
                i += 1
                if i < n and fmt[i] == "*":
                    prec_s = "." + str(next_int() & 0xFFFFFFFF)
                    i += 1
                else:
                    pdigits = ""
                    while i < n and fmt[i].isdigit():
                        pdigits += fmt[i]
                        i += 1
                    prec_s = "." + (pdigits or "0")
            is_long = 0
            while i < n and fmt[i] in "hljzZtL":
                if fmt[i] in "lzZ":
                    is_long += 1
                i += 1
            if i >= n:
                break
            spec = fmt[i]
            i += 1
            py_spec = "%" + flags + width_s + prec_s
            try:
                if spec == "s":
                    s_val = self.read_cstr(next_int())
                    out.append((py_spec + "s") % s_val)
                elif spec in "di":
                    raw = next_int()
                    if is_long >= 1:
                        val = raw - (1 << 64) if (raw & (1 << 63)) else raw
                    else:
                        raw &= 0xFFFFFFFF
                        val = raw - (1 << 32) if (raw & (1 << 31)) else raw
                    out.append((py_spec + "d") % val)
                elif spec in "uxXop":
                    raw = next_int()
                    if spec != "p" and is_long == 0:
                        raw &= 0xFFFFFFFF
                    if spec == "p":
                        out.append(f"0x{raw:x}")
                    else:
                        out.append((py_spec + spec) % raw)
                elif spec == "c":
                    out.append(chr(next_int() & 0xFF))
                elif spec in "fFeEgG":
                    dval = next_float()
                    out.append((py_spec + spec) % dval)
                else:
                    out.append(spec)
            except Exception:
                out.append("")
        return "".join(out)

    # -----------------------------------------------------------------------
    # Software GLES2 Rasterizer (for N1.4 pixel-accurate offscreen verification)
    # -----------------------------------------------------------------------
    def clear_framebuffer(self, rgba: tuple[int, int, int, int] = (0, 0, 0, 0)) -> None:
        self.framebuffer[:] = np.array(rgba, dtype=np.uint8)
        self.gl_draw_calls.clear()

    def _rasterize_gl_triangles(self, first: int, count: int) -> None:
        vbo = self.gl_vbos.get(self.gl_bound_vbo, b"")
        # Each ecVertex is 24 bytes: float x, y, z; uint32 color (RGBA bytes); float u, v
        needed = (first + count) * 24
        if len(vbo) < needed or count < 3:
            return
        tex = self.gl_textures.get(self.gl_bound_units.get(0, self.gl_bound_tex))
        verts = []
        for idx in range(first, first + count):
            x, y, z, col, u, v = struct.unpack_from("<3fI2f", vbo, idx * 24)
            verts.append((x, y, z, col, u, v))
        self.gl_draw_calls.append(
            {
                "first": first,
                "count": count,
                "tex_id": self.gl_bound_units.get(0, self.gl_bound_tex),
                "blend": (self.gl_blend_src, self.gl_blend_dst),
                "verts": verts,
            }
        )
        if not self.enable_gles_rasterizer:
            return

        mvp = self.gl_mvp
        vp_x, vp_y, vp_w, vp_h = self.gl_viewport
        fb = self.framebuffer
        H, W, _ = fb.shape

        def proj_vtx(vx: float, vy: float, vz: float) -> tuple[float, float]:
            vec = np.array([vx, vy, vz, 1.0], dtype=np.float32)
            clip = mvp @ vec
            cw = float(clip[3]) if abs(float(clip[3])) > 1e-7 else 1.0
            ndc_x = float(clip[0]) / cw
            ndc_y = float(clip[1]) / cw
            sx = vp_x + (ndc_x * 0.5 + 0.5) * vp_w
            sy = vp_y + (0.5 - ndc_y * 0.5) * vp_h
            return sx, sy

        for t in range(0, count - 2, 3):
            v0, v1, v2 = verts[t], verts[t + 1], verts[t + 2]
            x0, y0 = proj_vtx(v0[0], v0[1], v0[2])
            x1, y1 = proj_vtx(v1[0], v1[1], v1[2])
            x2, y2 = proj_vtx(v2[0], v2[1], v2[2])

            min_x = max(0, int(math.floor(min(x0, x1, x2))))
            max_x = min(W - 1, int(math.ceil(max(x0, x1, x2))))
            min_y = max(0, int(math.floor(min(y0, y1, y2))))
            max_y = min(H - 1, int(math.ceil(max(y0, y1, y2))))
            if min_x > max_x or min_y > max_y:
                continue
            denom = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2)
            if abs(denom) < 1e-6:
                continue

            xs = np.arange(min_x, max_x + 1, dtype=np.float32) + 0.5
            ys = np.arange(min_y, max_y + 1, dtype=np.float32) + 0.5
            gx, gy = np.meshgrid(xs, ys)
            w0 = ((y1 - y2) * (gx - x2) + (x2 - x1) * (gy - y2)) / denom
            w1 = ((y2 - y0) * (gx - x2) + (x0 - x2) * (gy - y2)) / denom
            w2 = 1.0 - w0 - w1
            mask = (w0 >= -1e-5) & (w1 >= -1e-5) & (w2 >= -1e-5)
            if not np.any(mask):
                continue

            # Unpack RGBA vertex colors (little-endian bytes [R, G, B, A])
            def c4(c_u32: int) -> np.ndarray:
                return np.array(
                    [c_u32 & 0xFF, (c_u32 >> 8) & 0xFF, (c_u32 >> 16) & 0xFF, (c_u32 >> 24) & 0xFF],
                    dtype=np.float32,
                ) / 255.0

            vc0, vc1, vc2 = c4(v0[3]), c4(v1[3]), c4(v2[3])
            wm0, wm1, wm2 = w0[mask][:, None], w1[mask][:, None], w2[mask][:, None]
            frag = wm0 * vc0 + wm1 * vc1 + wm2 * vc2

            if tex is not None and tex.size > 0:
                th, tw = tex.shape[:2]
                tu = wm0[:, 0] * v0[4] + wm1[:, 0] * v1[4] + wm2[:, 0] * v2[4]
                tv = wm0[:, 0] * v0[5] + wm1[:, 0] * v1[5] + wm2[:, 0] * v2[5]
                tx = np.clip((tu * tw).astype(np.int32), 0, tw - 1)
                ty = np.clip((tv * th).astype(np.int32), 0, th - 1)
                tsamp = tex[ty, tx].astype(np.float32) / 255.0
                frag = frag * tsamp

            dst_patch = fb[min_y : max_y + 1, min_x : max_x + 1]
            dst = dst_patch[mask].astype(np.float32) / 255.0
            sa = frag[:, 3:4]
            if self.gl_blend_src == 1:  # GL_ONE (premultiplied alpha)
                out_rgb = np.clip(frag[:, :3] + dst[:, :3] * (1.0 - sa), 0.0, 1.0)
            else:  # GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA
                out_rgb = np.clip(frag[:, :3] * sa + dst[:, :3] * (1.0 - sa), 0.0, 1.0)
            out_a = np.clip(sa[:, 0] + dst[:, 3] * (1.0 - sa[:, 0]), 0.0, 1.0)
            merged = np.empty_like(dst)
            merged[:, :3] = out_rgb
            merged[:, 3] = out_a
            dst_patch[mask] = (merged * 255.0 + 0.5).astype(np.uint8)

    # -----------------------------------------------------------------------
    # Master Python Trap Handler for External `SHN_UNDEF` Imports
    # -----------------------------------------------------------------------
    def _on_stub_trap(self, uc: Uc, address: int, size: int, user_data: Any) -> None:
        sym = self.addr_to_sym.get(address)
        if sym is None:
            return
        if sym in self.extra_hooks:
            rv = self.extra_hooks[sym](self)
            if rv is not None:
                uc.reg_write(UC_ARM64_REG_X0, rv & 0xFFFFFFFFFFFFFFFF)
            return

        x0 = uc.reg_read(UC_ARM64_REG_X0)
        x1 = uc.reg_read(UC_ARM64_REG_X1)
        x2 = uc.reg_read(UC_ARM64_REG_X2)
        x3 = uc.reg_read(UC_ARM64_REG_X3)

        def ret_u64(v: int) -> None:
            uc.reg_write(UC_ARM64_REG_X0, v & 0xFFFFFFFFFFFFFFFF)

        def read_s0() -> float:
            return struct.unpack("<f", struct.pack("<I", uc.reg_read(UC_ARM64_REG_S0) & 0xFFFFFFFF))[0]

        def read_s1() -> float:
            return struct.unpack("<f", struct.pack("<I", uc.reg_read(UC_ARM64_REG_S1) & 0xFFFFFFFF))[0]

        def write_s0(fv: float) -> None:
            bits = struct.unpack("<I", struct.pack("<f", float(fv)))[0]
            uc.reg_write(UC_ARM64_REG_S0, bits)

        def read_d0() -> float:
            return struct.unpack("<d", struct.pack("<Q", uc.reg_read(UC_ARM64_REG_D0)))[0]

        def read_d1() -> float:
            return struct.unpack("<d", struct.pack("<Q", uc.reg_read(UC_ARM64_REG_D1)))[0]

        def write_d0(dv: float) -> None:
            bits = struct.unpack("<Q", struct.pack("<d", float(dv)))[0]
            uc.reg_write(UC_ARM64_REG_D0, bits)

        # 1. Heap
        if sym == "malloc":
            ret_u64(self._malloc(x0))
        elif sym == "calloc":
            tot = x0 * x1
            p = self._malloc(tot)
            if tot > 0:
                uc.mem_write(p, b"\x00" * tot)
            ret_u64(p)
        elif sym == "realloc":
            if x0 == 0:
                ret_u64(self._malloc(x1))
            elif x1 == 0:
                self._free(x0)
                ret_u64(0)
            else:
                old_sz = struct.unpack("<Q", uc.mem_read(x0 - 16, 8))[0] if (self.HEAP_BASE + 16 <= x0 < self.HEAP_BASE + self.HEAP_SIZE) else self.alloc_sizes.get(x0, 0)
                if x1 <= old_sz:
                    ret_u64(x0)
                else:
                    np_ptr = self._malloc(x1)
                    if old_sz > 0:
                        uc.mem_write(np_ptr, bytes(uc.mem_read(x0, old_sz)))
                    self._free(x0)
                    ret_u64(np_ptr)
        elif sym in ("posix_memalign", "memalign", "aligned_alloc"):
            if sym == "posix_memalign":
                align = max(int(x1), 16)
                req_sz = max(int(x2), 16)
            else:
                align = max(int(x0), 16)
                req_sz = max(int(x1), 16)
            cur, end = struct.unpack("<QQ", uc.mem_read(self.heap_meta_addr, 16))
            p = align_up(cur + 16, align)
            sz = align_up(req_sz, 16)
            nxt = p + sz
            if nxt > end:
                ret_u64(12 if sym == "posix_memalign" else 0)
            else:
                uc.mem_write(self.heap_meta_addr, struct.pack("<Q", nxt))
                uc.mem_write(p - 16, struct.pack("<QQ", sz, 0xFFFFFFFF))
                self.heap_cursor = nxt
                self.alloc_sizes[p] = sz
                if sym == "posix_memalign":
                    uc.mem_write(x0, struct.pack("<Q", p))
                    ret_u64(0)
                else:
                    ret_u64(p)
        elif sym == "free":
            self._free(x0)
        elif sym == "mmap":
            sz = align_up(max(int(x1), 4096), 4096)
            p = self._malloc(sz)
            ret_u64(p)
        elif sym in ("munmap", "mprotect", "madvise", "mlock"):
            ret_u64(0)

        # 2. Strings / conversions / ctype / locale
        elif sym == "strdup":
            s = self.read_cstr(x0)
            ret_u64(self.alloc_cstr(s))
        elif sym == "strstr":
            h = self.read_cstr(x0, 65536)
            n = self.read_cstr(x1, 4096)
            pos = h.find(n)
            ret_u64(0 if pos < 0 else x0 + len(h[:pos].encode("utf-8")))
        elif sym in ("strcasecmp", "strncasecmp"):
            a_s = self.read_cstr(x0)
            b_s = self.read_cstr(x1)
            if sym == "strncasecmp":
                a_s, b_s = a_s[:x2], b_s[:x2]
            al, bl = a_s.lower(), b_s.lower()
            ret_u64(0 if al == bl else (-1 if al < bl else 1))
        elif sym == "strncat":
            d = self.read_cstr(x0)
            s = self.read_cstr(x1)[:x2]
            uc.mem_write(x0 + len(d.encode("utf-8")), s.encode("utf-8") + b"\x00")
            ret_u64(x0)
        elif sym == "strspn":
            s = self.read_cstr(x0)
            acc = set(self.read_cstr(x1))
            k = 0
            while k < len(s) and s[k] in acc:
                k += 1
            ret_u64(k)
        elif sym == "strcspn":
            s = self.read_cstr(x0)
            rej = set(self.read_cstr(x1))
            k = 0
            while k < len(s) and s[k] not in rej:
                k += 1
            ret_u64(k)
        elif sym == "strpbrk":
            s = self.read_cstr(x0)
            acc = set(self.read_cstr(x1))
            hit = next((i for i, c in enumerate(s) if c in acc), -1)
            ret_u64(0 if hit < 0 else x0 + len(s[:hit].encode("utf-8")))
        elif sym in ("strtok", "strtok_r"):
            delim_b = set(self.read_cstr(x1).encode("utf-8"))
            if sym == "strtok_r":
                cur_p = x0 if x0 != 0 else (struct.unpack("<Q", uc.mem_read(x2, 8))[0] if x2 != 0 else 0)
            else:
                cur_p = x0 if x0 != 0 else getattr(self, "_strtok_save", 0)
            if cur_p == 0:
                ret_u64(0)
            else:
                # Scan bytes directly in guest memory up to NUL
                raw_buf = bytearray()
                scan_off = 0
                while scan_off < 65536:
                    ch_b = bytes(uc.mem_read(cur_p + scan_off, min(256, 65536 - scan_off)))
                    z_i = ch_b.find(b"\x00")
                    if z_i >= 0:
                        raw_buf.extend(ch_b[:z_i])
                        break
                    raw_buf.extend(ch_b)
                    scan_off += len(ch_b)
                n_b = len(raw_buf)
                si = 0
                while si < n_b and raw_buf[si] in delim_b:
                    si += 1
                if si >= n_b:
                    new_save = 0
                    tok_ptr = 0
                else:
                    tok_ptr = cur_p + si
                    ei = si
                    while ei < n_b and raw_buf[ei] not in delim_b:
                        ei += 1
                    if ei >= n_b:
                        new_save = 0
                    else:
                        uc.mem_write(cur_p + ei, b"\x00")
                        new_save = cur_p + ei + 1
                if sym == "strtok_r":
                    if x2 != 0:
                        uc.mem_write(x2, struct.pack("<Q", new_save))
                else:
                    self._strtok_save = new_save
                ret_u64(tok_ptr)
        elif sym == "memrchr":
            if x0 == 0 or x2 == 0:
                ret_u64(0)
            else:
                chunk = bytes(uc.mem_read(x0, x2))
                pos = chunk.rfind(bytes([x1 & 0xFF]))
                ret_u64(0 if pos < 0 else x0 + pos)
        elif sym == "basename":
            if x0 == 0:
                ret_u64(self.dot_str_addr)
            else:
                s = self.read_cstr(x0)
                ret_u64(self.alloc_cstr(os.path.basename(s.rstrip("/")) or "/"))
        elif sym == "strerror":
            ret_u64(self.empty_str_addr)
        elif sym in ("atoi", "atol"):
            s = self.read_cstr(x0).strip()
            m_num = 0
            try:
                tok = ""
                for idx_c, ch in enumerate(s):
                    if ch in "+-" and idx_c == 0:
                        tok += ch
                    elif ch.isdigit():
                        tok += ch
                    else:
                        break
                m_num = int(tok) if tok and tok not in "+-" else 0
            except Exception:
                m_num = 0
            ret_u64(m_num)
        elif sym == "atof":
            s = self.read_cstr(x0).strip()
            try:
                write_d0(float(s.split()[0]))
            except Exception:
                write_d0(0.0)
        elif sym in ("strtol", "strtoll", "strtoul", "strtoull", "strtoll_l", "strtoull_l"):
            raw_b = bytes(uc.mem_read(x0, 128))
            z = raw_b.find(b"\x00")
            txt = (raw_b[:z] if z >= 0 else raw_b).decode("latin1")
            base = x2 & 0xFFFFFFFF
            i = 0
            while i < len(txt) and txt[i].isspace():
                i += 1
            sign = 1
            start_i = i
            if i < len(txt) and txt[i] in "+-":
                if txt[i] == "-":
                    sign = -1
                i += 1
            if base == 0:
                if txt[i : i + 2].lower() == "0x":
                    base = 16
                    i += 2
                elif txt[i : i + 1] == "0":
                    base = 8
                else:
                    base = 10
            elif base == 16 and txt[i : i + 2].lower() == "0x":
                i += 2
            digits = "0123456789abcdefghijklmnopqrstuvwxyz"[: max(2, min(base, 36))]
            j = i
            while j < len(txt) and txt[j].lower() in digits:
                j += 1
            if j == i:
                if x1 != 0:
                    uc.mem_write(x1, struct.pack("<Q", x0))
                ret_u64(0)
            else:
                val = sign * int(txt[i:j], base)
                if x1 != 0:
                    uc.mem_write(x1, struct.pack("<Q", x0 + j))
                ret_u64(val)
        elif sym in ("strtod", "strtof", "strtold", "strtold_l"):
            raw_b = bytes(uc.mem_read(x0, 128))
            z = raw_b.find(b"\x00")
            txt = (raw_b[:z] if z >= 0 else raw_b).decode("latin1")
            import re as _re
            m = _re.match(r"\s*([+-]?(?:0[xX][0-9a-fA-F.]+(?:[pP][+-]?\d+)?|(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?))", txt)
            if not m:
                if x1 != 0:
                    uc.mem_write(x1, struct.pack("<Q", x0))
                if sym == "strtof":
                    write_s0(0.0)
                else:
                    write_d0(0.0)
            else:
                end_pos = m.end()
                tok = m.group(1)
                val_f = float.fromhex(tok) if ("x" in tok.lower()) else float(tok)
                if x1 != 0:
                    uc.mem_write(x1, struct.pack("<Q", x0 + end_pos))
                if sym == "strtof":
                    write_s0(val_f)
                else:
                    write_d0(val_f)
        elif sym == "sscanf":
            src_s = self.read_cstr(x0)
            fmt_s = self.read_cstr(x1)
            import re as _re
            gprs_s = [
                x2,
                x3,
                uc.reg_read(UC_ARM64_REG_X4),
                uc.reg_read(UC_ARM64_REG_X5),
                uc.reg_read(UC_ARM64_REG_X6),
                uc.reg_read(UC_ARM64_REG_X7),
            ]
            sp_s = uc.reg_read(UC_ARM64_REG_SP)
            for si_k in range(8):
                gprs_s.append(struct.unpack("<Q", uc.mem_read(sp_s + si_k * 8, 8))[0])
            pos = 0
            fi = 0
            arg_k = 0
            assigned = 0
            while fi < len(fmt_s) and pos <= len(src_s):
                fc = fmt_s[fi]
                if fc.isspace():
                    while fi < len(fmt_s) and fmt_s[fi].isspace():
                        fi += 1
                    while pos < len(src_s) and src_s[pos].isspace():
                        pos += 1
                    continue
                if fc != "%":
                    if pos < len(src_s) and src_s[pos] == fc:
                        pos += 1
                        fi += 1
                        continue
                    break
                fi += 1
                if fi < len(fmt_s) and fmt_s[fi] == "%":
                    if pos < len(src_s) and src_s[pos] == "%":
                        pos += 1
                        fi += 1
                        continue
                    break
                suppress = False
                if fi < len(fmt_s) and fmt_s[fi] == "*":
                    suppress = True
                    fi += 1
                width_str = ""
                while fi < len(fmt_s) and fmt_s[fi].isdigit():
                    width_str += fmt_s[fi]
                    fi += 1
                max_w = int(width_str) if width_str else 0
                len_mod = ""
                while fi < len(fmt_s) and fmt_s[fi] in "hljzZtL":
                    len_mod += fmt_s[fi]
                    fi += 1
                if fi >= len(fmt_s):
                    break
                sp_ch = fmt_s[fi]
                fi += 1
                if sp_ch == "[":
                    end_br = fmt_s.find("]", fi + (1 if fi < len(fmt_s) and fmt_s[fi] in "^]" else 0))
                    if end_br < 0:
                        break
                    cset = fmt_s[fi:end_br]
                    fi = end_br + 1
                    m = _re.match(f"[{cset}]" + (f"{{1,{max_w}}}" if max_w else "+"), src_s[pos:])
                    if not m:
                        break
                    val_s = m.group(0)
                    pos += len(val_s)
                    if not suppress and arg_k < len(gprs_s) and gprs_s[arg_k] != 0:
                        uc.mem_write(gprs_s[arg_k], val_s.encode("utf-8") + b"\x00")
                        assigned += 1
                    if not suppress:
                        arg_k += 1
                    continue
                if sp_ch != "c":
                    while pos < len(src_s) and src_s[pos].isspace():
                        pos += 1
                sub = src_s[pos : (pos + max_w if max_w else len(src_s))]
                is64 = ("l" in len_mod) or ("z" in len_mod) or ("t" in len_mod) or ("j" in len_mod)
                if sp_ch in "xXp":
                    m = _re.match(r"[+-]?(?:0[xX])?[0-9a-fA-F]+", sub)
                    if not m:
                        break
                    pos += len(m.group(0))
                    if not suppress and arg_k < len(gprs_s) and gprs_s[arg_k] != 0:
                        v_int = int(m.group(0), 16)
                        if is64 or sp_ch == "p":
                            uc.mem_write(gprs_s[arg_k], struct.pack("<Q", v_int & 0xFFFFFFFFFFFFFFFF))
                        elif "hh" in len_mod:
                            uc.mem_write(gprs_s[arg_k], struct.pack("<B", v_int & 0xFF))
                        elif "h" in len_mod:
                            uc.mem_write(gprs_s[arg_k], struct.pack("<H", v_int & 0xFFFF))
                        else:
                            uc.mem_write(gprs_s[arg_k], struct.pack("<I", v_int & 0xFFFFFFFF))
                        assigned += 1
                elif sp_ch in "diu":
                    m = _re.match(r"[+-]?(?:0[xX][0-9a-fA-F]+|\d+)" if sp_ch == "i" else r"[+-]?\d+", sub)
                    if not m:
                        break
                    pos += len(m.group(0))
                    if not suppress and arg_k < len(gprs_s) and gprs_s[arg_k] != 0:
                        v_int = int(m.group(0), 0 if sp_ch == "i" else 10)
                        if is64:
                            uc.mem_write(gprs_s[arg_k], struct.pack("<Q", v_int & 0xFFFFFFFFFFFFFFFF))
                        elif "hh" in len_mod:
                            uc.mem_write(gprs_s[arg_k], struct.pack("<B", v_int & 0xFF))
                        elif "h" in len_mod:
                            uc.mem_write(gprs_s[arg_k], struct.pack("<H", v_int & 0xFFFF))
                        else:
                            uc.mem_write(gprs_s[arg_k], struct.pack("<I", v_int & 0xFFFFFFFF))
                        assigned += 1
                elif sp_ch in "fFeEgG":
                    m = _re.match(r"[+-]?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?", sub)
                    if not m:
                        break
                    pos += len(m.group(0))
                    if not suppress and arg_k < len(gprs_s) and gprs_s[arg_k] != 0:
                        vf = float(m.group(0))
                        uc.mem_write(gprs_s[arg_k], struct.pack("<d" if is64 else "<f", vf))
                        assigned += 1
                elif sp_ch == "s":
                    m = _re.match(r"\S+", sub)
                    if not m:
                        break
                    pos += len(m.group(0))
                    if not suppress and arg_k < len(gprs_s) and gprs_s[arg_k] != 0:
                        uc.mem_write(gprs_s[arg_k], m.group(0).encode("utf-8") + b"\x00")
                        assigned += 1
                elif sp_ch == "c":
                    take = max_w or 1
                    if len(sub) < take:
                        break
                    pos += take
                    if not suppress and arg_k < len(gprs_s) and gprs_s[arg_k] != 0:
                        uc.mem_write(gprs_s[arg_k], sub[:take].encode("utf-8"))
                        assigned += 1
                else:
                    break
                if not suppress:
                    arg_k += 1
            ret_u64(assigned)
        elif sym == "sprintf":
            fmt_s = self.read_cstr(x1)
            res = self._format_c_printf(fmt_s, 2).encode("utf-8")
            uc.mem_write(x0, res + b"\x00")
            ret_u64(len(res))
        elif sym == "vsprintf":
            fmt_s = self.read_cstr(x1)
            res = self._format_c_printf(fmt_s, 0, va_list_ptr=x2).encode("utf-8")
            uc.mem_write(x0, res + b"\x00")
            ret_u64(len(res))
        elif sym == "__vsprintf_chk":
            # (buf=x0, flag=w1, slen=x2, fmt=x3, ap=x4)
            fmt_s = self.read_cstr(x3)
            ap_ptr = uc.reg_read(UC_ARM64_REG_X4)
            res = self._format_c_printf(fmt_s, 0, va_list_ptr=ap_ptr).encode("utf-8")
            uc.mem_write(x0, res + b"\x00")
            ret_u64(len(res))
        elif sym == "snprintf":
            fmt_s = self.read_cstr(x2)
            res = self._format_c_printf(fmt_s, 3).encode("utf-8")
            if x1 > 0 and x0 != 0:
                cap = min(len(res), x1 - 1)
                uc.mem_write(x0, res[:cap] + b"\x00")
            ret_u64(len(res))
        elif sym == "vsnprintf":
            fmt_s = self.read_cstr(x2)
            res = self._format_c_printf(fmt_s, 0, va_list_ptr=x3).encode("utf-8")
            if x1 > 0 and x0 != 0:
                cap = min(len(res), x1 - 1)
                uc.mem_write(x0, res[:cap] + b"\x00")
            ret_u64(len(res))
        elif sym == "__vsnprintf_chk":
            # (buf=x0, maxlen=x1, flag=w2, slen=x3, fmt=x4, ap=x5)
            fmt_s = self.read_cstr(uc.reg_read(UC_ARM64_REG_X4))
            ap_ptr = uc.reg_read(UC_ARM64_REG_X5)
            res = self._format_c_printf(fmt_s, 0, va_list_ptr=ap_ptr).encode("utf-8")
            if x1 > 0 and x0 != 0:
                cap = min(len(res), x1 - 1)
                uc.mem_write(x0, res[:cap] + b"\x00")
            ret_u64(len(res))
        elif sym == "vasprintf":
            # (strp=x0, fmt=x1, ap=x2)
            fmt_s = self.read_cstr(x1)
            res = self._format_c_printf(fmt_s, 0, va_list_ptr=x2).encode("utf-8")
            buf_p = self._malloc(len(res) + 1)
            uc.mem_write(buf_p, res + b"\x00")
            if x0 != 0:
                uc.mem_write(x0, struct.pack("<Q", buf_p))
            ret_u64(len(res))
        elif sym == "localeconv":
            ret_u64(self.lconv_addr)
        elif sym in ("setlocale", "newlocale", "uselocale"):
            ret_u64(self.dot_str_addr)
        elif sym == "freelocale":
            ret_u64(0)
        elif sym == "__ctype_get_mb_cur_max":
            ret_u64(4)
        elif sym == "__errno":
            ret_u64(self.errno_addr)
        elif sym in ("tolower", "towlower"):
            ch = x0 & 0xFF
            ret_u64(ch + 32 if 65 <= ch <= 90 else ch)
        elif sym in ("toupper", "towupper"):
            ch = x0 & 0xFF
            ret_u64(ch - 32 if 97 <= ch <= 122 else ch)
        elif sym in ("isspace", "iswspace", "iswblank"):
            ret_u64(1 if chr(x0 & 0xFF).isspace() else 0)
        elif sym in ("isalpha", "iswalpha"):
            ret_u64(1 if chr(x0 & 0xFF).isalpha() else 0)
        elif sym in ("isalnum",):
            ret_u64(1 if chr(x0 & 0xFF).isalnum() else 0)
        elif sym in ("iswdigit",):
            ret_u64(1 if chr(x0 & 0xFF).isdigit() else 0)
        elif sym in ("isxdigit", "iswxdigit"):
            ret_u64(1 if chr(x0 & 0xFF) in "0123456789abcdefABCDEF" else 0)
        elif sym in ("islower", "iswlower", "iswlower_l"):
            ret_u64(1 if 97 <= (x0 & 0xFF) <= 122 else 0)
        elif sym in ("isupper", "iswupper"):
            ret_u64(1 if 65 <= (x0 & 0xFF) <= 90 else 0)
        elif sym in ("iscntrl", "iswcntrl"):
            ret_u64(1 if (x0 & 0xFF) < 32 or (x0 & 0xFF) == 127 else 0)
        elif sym in ("isprint", "iswprint", "isgraph"):
            ret_u64(1 if 32 <= (x0 & 0xFF) < 127 else 0)
        elif sym in ("ispunct", "iswpunct"):
            ch_s = chr(x0 & 0xFF)
            ret_u64(1 if (33 <= (x0 & 0xFF) < 127 and not ch_s.isalnum()) else 0)

        # 3. Math
        elif sym == "cosf":
            write_s0(math.cos(read_s0()))
        elif sym == "sinf":
            write_s0(math.sin(read_s0()))
        elif sym == "tanf":
            write_s0(math.tan(read_s0()))
        elif sym == "acosf":
            write_s0(math.acos(max(-1.0, min(1.0, read_s0()))))
        elif sym == "asinf":
            write_s0(math.asin(max(-1.0, min(1.0, read_s0()))))
        elif sym == "atan2f":
            write_s0(math.atan2(read_s0(), read_s1()))
        elif sym == "sqrtf":
            write_s0(math.sqrt(max(0.0, read_s0())))
        elif sym == "powf":
            write_s0(math.pow(read_s0(), read_s1()))
        elif sym == "fmodf":
            b_f = read_s1()
            write_s0(math.fmod(read_s0(), b_f) if b_f != 0.0 else 0.0)
        elif sym == "exp2f":
            write_s0(math.pow(2.0, read_s0()))
        elif sym == "cos":
            write_d0(math.cos(read_d0()))
        elif sym == "sin":
            write_d0(math.sin(read_d0()))
        elif sym == "tan":
            write_d0(math.tan(read_d0()))
        elif sym == "acos":
            write_d0(math.acos(max(-1.0, min(1.0, read_d0()))))
        elif sym == "asin":
            write_d0(math.asin(max(-1.0, min(1.0, read_d0()))))
        elif sym == "atan2":
            write_d0(math.atan2(read_d0(), read_d1()))
        elif sym == "sqrt":
            write_d0(math.sqrt(max(0.0, read_d0())))
        elif sym == "pow":
            write_d0(math.pow(read_d0(), read_d1()))
        elif sym == "exp":
            write_d0(math.exp(min(700.0, read_d0())))
        elif sym == "log":
            v = read_d0()
            write_d0(math.log(v) if v > 0 else -1e30)
        elif sym == "log10":
            v = read_d0()
            write_d0(math.log10(v) if v > 0 else -1e30)
        elif sym == "log2":
            v = read_d0()
            write_d0(math.log2(v) if v > 0 else -1e30)
        elif sym == "fmod":
            b_d = read_d1()
            write_d0(math.fmod(read_d0(), b_d) if b_d != 0.0 else 0.0)
        elif sym == "frexp":
            m, e = math.frexp(read_d0())
            if x0 != 0:
                uc.mem_write(x0, struct.pack("<i", e))
            write_d0(m)
        elif sym == "ldexp":
            exp_i = struct.unpack("<i", struct.pack("<I", x0 & 0xFFFFFFFF))[0]
            try:
                write_d0(math.ldexp(read_d0(), exp_i))
            except OverflowError:
                write_d0(math.copysign(float("inf"), read_d0()))
        elif sym == "difftime":
            write_d0(float(int(x0) - int(x1)))

        # 4. Time & RNG
        elif sym == "time":
            ts = 1796860800  # deterministic 2026-12-10 UTC
            if x0 != 0:
                uc.mem_write(x0, struct.pack("<q", ts))
            ret_u64(ts)
        elif sym == "clock":
            ret_u64(100000)
        elif sym == "gettimeofday":
            if x0 != 0:
                uc.mem_write(x0, struct.pack("<qq", 1796860800, 123456))
            ret_u64(0)
        elif sym == "clock_gettime":
            if x1 != 0:
                uc.mem_write(x1, struct.pack("<qq", 1796860800, 123456000))
            ret_u64(0)
        elif sym in ("localtime", "gmtime", "localtime_r", "gmtime_r"):
            # struct tm (56 bytes on LP64) for 2026-12-10 00:00:00
            tm_blob = struct.pack("<9i4xqq", 0, 0, 12, 10, 11, 126, 4, 343, 0, 0, self.empty_str_addr)
            dst = x1 if sym.endswith("_r") and x1 != 0 else self.tm_buf_addr
            uc.mem_write(dst, tm_blob)
            ret_u64(dst)
        elif sym == "mktime":
            ret_u64(1796860800)
        elif sym == "srand":
            self.rng_seed = (x0 & 0xFFFFFFFF) or 1
        elif sym == "rand":
            self.rng_seed = (self.rng_seed * 1103515245 + 12345) & 0x7FFFFFFF
            ret_u64(self.rng_seed)

        # 5. Pthread / TLS / Process / Android Properties
        elif sym == "pthread_key_create":
            k = self.next_tls_key
            self.next_tls_key += 1
            if x0 != 0:
                uc.mem_write(x0, struct.pack("<I", k))
            ret_u64(0)
        elif sym == "pthread_key_delete":
            self.tls_values.pop(x0 & 0xFFFFFFFF, None)
            ret_u64(0)
        elif sym == "pthread_setspecific":
            self.tls_values[x0 & 0xFFFFFFFF] = x1
            ret_u64(0)
        elif sym == "pthread_getspecific":
            ret_u64(self.tls_values.get(x0 & 0xFFFFFFFF, 0))
        elif sym == "pthread_self":
            ret_u64(0x70001)
        elif sym == "pthread_equal":
            ret_u64(1 if x0 == x1 else 0)
        elif sym in (
            "pthread_create",
            "pthread_join",
            "pthread_detach",
            "pthread_mutex_init",
            "pthread_mutex_destroy",
            "pthread_mutex_lock",
            "pthread_mutex_trylock",
            "pthread_mutex_unlock",
            "pthread_rwlock_init",
            "pthread_rwlock_destroy",
            "pthread_rwlock_rdlock",
            "pthread_rwlock_wrlock",
            "pthread_rwlock_unlock",
            "pthread_cond_init",
            "pthread_cond_destroy",
            "pthread_cond_signal",
            "pthread_cond_broadcast",
            "pthread_cond_wait",
            "pthread_cond_timedwait",
            "pthread_once",
        ):
            # Note: pthread_create deliberately returns 0 without spawning background anti-debug loops!
            ret_u64(0)
        elif sym in ("getpid", "gettid", "getuid", "geteuid", "getgid", "getegid"):
            ret_u64(1000)
        elif sym == "getenv":
            ret_u64(0)
        elif sym == "__system_property_get":
            if x1 != 0:
                uc.mem_write(x1, b"\x00")
            ret_u64(0)
        elif sym == "__android_log_print":
            tag = self.read_cstr(x1)
            fmt_s = self.read_cstr(x2)
            self.android_logs.append(f"[{tag}] {self._format_c_printf(fmt_s, 3)}")
            ret_u64(0)

        # 6. Dynamic Linker (`dlopen` / `dlsym` / `dlclose` / `dladdr`)
        elif sym == "dlopen":
            soname = self.read_cstr(x0)
            if "greenbox" in soname and "gb" in self.images:
                ret_u64(0x50025002)
            else:
                ret_u64(0x50025001)
        elif sym == "dlsym":
            sname = self.read_cstr(x1)
            resolved = 0
            if x0 == 0x50025002 and "gb" in self.images:
                resolved = self.images["gb"].exports.get(sname, 0)
            if not resolved and "ew" in self.images:
                resolved = self.images["ew"].exports.get(sname, 0)
            if not resolved and "gb" in self.images:
                resolved = self.images["gb"].exports.get(sname, 0)
            if not resolved and sname.startswith("UCIA"):
                # When gb is not loaded (e.g. N1.1 standalone ew), return valid STUB_PAGE ret
                resolved = self.dlsym_noop_stub
            ret_u64(resolved)
        elif sym in ("dlclose", "dlerror", "dl_iterate_phdr"):
            ret_u64(0)
        elif sym == "dladdr":
            ret_u64(0)

        # 7. Android NDK AssetManager
        elif sym == "AAssetManager_fromJava":
            ret_u64(self.asset_mgr_native)
        elif sym == "AAssetManager_open":
            fname = self.read_cstr(x1)
            blob = self._resolve_asset_bytes(fname)
            if blob is None:
                ret_u64(0)
            else:
                h = self.next_handle
                self.next_handle += 1
                self.open_assets[h] = (blob, 0)
                ret_u64(h)
        elif sym == "AAsset_getLength":
            item = self.open_assets.get(x0)
            ret_u64(len(item[0]) if item else 0)
        elif sym == "AAsset_getRemainingLength":
            item = self.open_assets.get(x0)
            ret_u64(max(0, len(item[0]) - item[1]) if item else 0)
        elif sym == "AAsset_read":
            item = self.open_assets.get(x0)
            if not item:
                ret_u64(-1)
            else:
                blob, pos = item
                chunk = blob[pos : pos + x2]
                if chunk:
                    uc.mem_write(x1, chunk)
                self.open_assets[x0] = (blob, pos + len(chunk))
                ret_u64(len(chunk))
        elif sym == "AAsset_seek":
            item = self.open_assets.get(x0)
            if not item:
                ret_u64(-1)
            else:
                blob, pos = item
                off = x1 - (1 << 64) if (x1 & (1 << 63)) else (x1 - (1 << 32) if (x1 & 0x80000000 and x1 < 0x100000000) else x1)
                whence = x2 & 0xFFFFFFFF
                new_pos = off if whence == 0 else (pos + off if whence == 1 else len(blob) + off)
                new_pos = max(0, min(len(blob), new_pos))
                self.open_assets[x0] = (blob, new_pos)
                ret_u64(new_pos)
        elif sym == "AAsset_close":
            self.open_assets.pop(x0, None)
            ret_u64(0)

        # 8. Host stdio (`fopen`, `fread`, `fwrite`, `fseek`, `ftell`, `fgets`, `fclose`) & POSIX fds
        elif sym in ("fopen", "fopen64"):
            path_s = self.read_cstr(x0)
            mode_s = self.read_cstr(x1)
            fh = self._resolve_host_file(path_s, mode_s)
            if fh is None:
                ret_u64(0)
            else:
                h = self.next_handle
                self.next_handle += 1
                self.open_files[h] = fh
                ret_u64(h)
        elif sym == "fread":
            fh = self.open_files.get(x3)
            tot = x1 * x2
            if fh is None or tot == 0:
                ret_u64(0)
            else:
                data = fh.read(tot)
                if data:
                    uc.mem_write(x0, data)
                ret_u64(len(data) // x1 if x1 else 0)
        elif sym in ("fwrite", "__fwrite_chk"):
            fh = self.open_files.get(x3)
            tot = x1 * x2
            if fh is not None and tot > 0:
                fh.write(bytes(uc.mem_read(x0, tot)))
                ret_u64(x2)
            else:
                ret_u64(x2)
        elif sym in ("fseek", "fseeko", "fseeko64"):
            fh = self.open_files.get(x0)
            if fh is None:
                ret_u64(-1)
            else:
                off = x1 - (1 << 64) if (x1 & (1 << 63)) else x1
                fh.seek(off, x2 & 0xFFFFFFFF)
                ret_u64(0)
        elif sym in ("ftell", "ftello", "ftello64"):
            fh = self.open_files.get(x0)
            ret_u64(fh.tell() if fh is not None else -1)
        elif sym == "fgets":
            fh = self.open_files.get(x2)
            if fh is None or x1 <= 0:
                ret_u64(0)
            else:
                ln = fh.readline(max(1, (x1 & 0xFFFFFFFF) - 1))
                if not ln:
                    ret_u64(0)
                else:
                    uc.mem_write(x0, ln + b"\x00")
                    ret_u64(x0)
        elif sym == "feof":
            fh = self.open_files.get(x0)
            if fh is None:
                ret_u64(1)
            else:
                cur = fh.tell()
                nxt = fh.read(1)
                if nxt:
                    fh.seek(cur)
                    ret_u64(0)
                else:
                    ret_u64(1)
        elif sym in ("ferror", "fflush", "clearerr"):
            ret_u64(0)
        elif sym == "fclose":
            fh = self.open_files.pop(x0, None)
            if fh is not None:
                fh.close()
            ret_u64(0)
        elif sym in ("open", "__open_2", "__openat_2"):
            if sym == "__openat_2":
                path_s = self.read_cstr(x1)
                flags = x2 & 0xFFFFFFFF
            else:
                path_s = self.read_cstr(x0)
                flags = x1 & 0xFFFFFFFF
            mode_s = "wb" if (flags & 0x241) else "rb"
            fh = self._resolve_host_file(path_s, mode_s)
            if fh is None:
                ret_u64(-1)
            else:
                fd = len(self.open_fds) + 100
                self.open_fds[fd] = fh
                self.fd_paths[fd] = path_s
                ret_u64(fd)
        elif sym == "readlinkat":
            # readlinkat(dirfd=w0, pathname=x1, buf=x2, bufsiz=x3)
            link_s = self.read_cstr(x1)
            target_s = ""
            if link_s.startswith("/proc/self/fd/"):
                try:
                    fd_num = int(link_s.rsplit("/", 1)[1])
                    target_s = self.fd_paths.get(fd_num, "")
                except Exception:
                    target_s = ""
            if not target_s:
                ret_u64(-1)
            else:
                tb = target_s.encode("utf-8")[: max(0, int(x3))]
                if tb and x2 != 0:
                    uc.mem_write(x2, tb)
                ret_u64(len(tb))
        elif sym == "read":
            fh = self.open_fds.get(x0 & 0xFFFFFFFF)
            if fh is None:
                ret_u64(-1)
            else:
                data = fh.read(x2)
                if data:
                    uc.mem_write(x1, data)
                ret_u64(len(data))
        elif sym in ("write", "__write_chk"):
            fh = self.open_fds.get(x0 & 0xFFFFFFFF)
            if fh is not None and x2 > 0:
                fh.write(bytes(uc.mem_read(x1, x2)))
            ret_u64(x2)
        elif sym == "lseek":
            fh = self.open_fds.get(x0 & 0xFFFFFFFF)
            if fh is None:
                ret_u64(-1)
            else:
                off = x1 - (1 << 64) if (x1 & (1 << 63)) else x1
                ret_u64(fh.seek(off, x2 & 0xFFFFFFFF))
        elif sym == "close":
            fh = self.open_fds.pop(x0 & 0xFFFFFFFF, None)
            if fh is not None:
                fh.close()
            ret_u64(0)
        elif sym in ("access", "stat", "fstat"):
            if sym == "fstat":
                fh = self.open_fds.get(x0 & 0xFFFFFFFF)
                if fh is None:
                    ret_u64(-1)
                else:
                    cur = fh.tell()
                    fh.seek(0, 2)
                    sz = fh.tell()
                    fh.seek(cur)
                    st = bytearray(128)
                    struct.pack_into("<I", st, 16, 0o100644)
                    struct.pack_into("<q", st, 48, sz)
                    uc.mem_write(x1, bytes(st))
                    ret_u64(0)
            else:
                path_s = self.read_cstr(x0)
                fh = self._resolve_host_file(path_s, "rb")
                if fh is None:
                    ret_u64(-1)
                else:
                    fh.seek(0, 2)
                    sz = fh.tell()
                    fh.close()
                    if sym == "stat" and x1 != 0:
                        st = bytearray(128)
                        struct.pack_into("<I", st, 16, 0o100644)
                        struct.pack_into("<q", st, 48, sz)
                        uc.mem_write(x1, bytes(st))
                    ret_u64(0)
        elif sym == "mkdir":
            ret_u64(0)

        # 9. zlib (`crc32`, `inflateInit2_`, `inflateInit_`, `inflate`, `inflateEnd`)
        elif sym == "crc32":
            if x1 == 0:
                ret_u64(0)
            else:
                data = bytes(uc.mem_read(x1, x2))
                ret_u64(zlib.crc32(data, x0 & 0xFFFFFFFF) & 0xFFFFFFFF)
        elif sym in ("inflateInit2_", "inflateInit_"):
            wbits = struct.unpack("<i", struct.pack("<I", x1 & 0xFFFFFFFF))[0] if sym == "inflateInit2_" else 15
            self.zlib_streams[x0] = zlib.decompressobj(wbits)
            ret_u64(0)  # Z_OK
        elif sym == "inflate":
            # LP64 z_stream: +0x00 next_in(u64), +0x08 avail_in(u32), +0x10 total_in(u64),
            # +0x18 next_out(u64), +0x20 avail_out(u32), +0x28 total_out(u64)
            dobj = self.zlib_streams.get(x0)
            if dobj is None:
                ret_u64(-2)
            else:
                next_in, avail_in = struct.unpack("<QI", uc.mem_read(x0, 12))
                total_in = struct.unpack("<Q", uc.mem_read(x0 + 0x10, 8))[0]
                next_out, avail_out = struct.unpack("<QI", uc.mem_read(x0 + 0x18, 12))
                total_out = struct.unpack("<Q", uc.mem_read(x0 + 0x28, 8))[0]
                in_bytes = bytes(uc.mem_read(next_in, avail_in)) if avail_in > 0 else b""
                out_bytes = dobj.decompress(in_bytes, avail_out)
                consumed = len(in_bytes) - len(dobj.unused_data) - len(dobj.unconsumed_tail)
                if out_bytes:
                    uc.mem_write(next_out, out_bytes)
                uc.mem_write(x0 + 0x00, struct.pack("<QI", next_in + consumed, avail_in - consumed))
                uc.mem_write(x0 + 0x10, struct.pack("<Q", total_in + consumed))
                uc.mem_write(x0 + 0x18, struct.pack("<QI", next_out + len(out_bytes), avail_out - len(out_bytes)))
                uc.mem_write(x0 + 0x28, struct.pack("<Q", total_out + len(out_bytes)))
                ret_u64(1 if dobj.eof else 0)  # Z_STREAM_END=1 or Z_OK=0
        elif sym == "inflateEnd":
            self.zlib_streams.pop(x0, None)
            ret_u64(0)

        # 10. Fake JavaVM & JNIEnv callbacks
        elif sym in ("__jni_jvm_GetEnv__", "__jni_jvm_AttachCurrentThread__"):
            if x1 != 0:
                uc.mem_write(x1, struct.pack("<Q", self.jni_env_addr))
            ret_u64(0)
        elif sym in ("__jni_FindClass__", "__jni_GetObjectClass__", "__jni_GetFieldID__"):
            h = self.next_handle
            self.next_handle += 1
            ret_u64(h)
        elif sym == "__jni_GetMethodID__":
            mname = self.read_cstr(x2)
            h = self.next_handle
            self.next_handle += 1
            self.jni_methods[h] = mname
            ret_u64(h)
        elif sym in ("__jni_CallObjectMethod__", "__jni_CallObjectMethodV__"):
            mname = self.jni_methods.get(x2, "")
            if mname == "getPackageName":
                ret_u64(self.jstr_pkg_name)
            elif mname in ("getPackageCodePath", "getPackageResourcePath"):
                ret_u64(self.jstr_apk_path)
            elif mname == "toByteArray":
                ret_u64(self.jbytearray_cert)
            else:
                h = self.next_handle
                self.next_handle += 1
                ret_u64(h)
        elif sym in ("__jni_GetObjectField__", "__jni_GetObjectArrayElement__"):
            h = self.next_handle
            self.next_handle += 1
            ret_u64(h)
        elif sym == "__jni_NewGlobalRef__":
            ret_u64(x1 if x1 else self.next_handle)
            self.next_handle += 1
        elif sym == "__jni_GetArrayLength__":
            arr = self.jni_byte_arrays.get(x1)
            ret_u64(arr[1] if arr else 1)
        elif sym == "__jni_GetByteArrayElements__":
            arr = self.jni_byte_arrays.get(x1)
            if x2 != 0:
                uc.mem_write(x2, b"\x00")
            ret_u64(arr[0] if arr else self.empty_str_addr)
        elif sym == "__jni_ReleaseByteArrayElements__":
            ret_u64(0)
        elif sym == "__jni_GetStaticMethodID__":
            # Return 0 so optional Java helpers (CountryCode/Ads/Analytics) skip cleanly via ExceptionClear
            ret_u64(0)
        elif sym in ("__jni_ExceptionClear__", "__jni_ExceptionDescribe__", "__jni_DeleteLocalRef__", "__jni_DeleteGlobalRef__"):
            ret_u64(0)
        elif sym == "__jni_NewStringUTF__":
            ret_u64(self.new_jstring(self.read_cstr(x1)))
        elif sym == "__jni_GetStringUTFChars__":
            cptr = self.jni_str_Handles.get(x1, self.empty_str_addr)
            if x2 != 0:
                uc.mem_write(x2, b"\x01")
            ret_u64(cptr)
        elif sym == "__jni_ReleaseStringUTFChars__":
            ret_u64(0)
        elif sym == "__jni_default_zero__":
            ret_u64(0)

        # 11. OpenGL ES 2.0
        elif sym == "glGetString":
            ret_u64(self.gl_ver_str_addr)
        elif sym == "glGetError":
            ret_u64(0)
        elif sym == "glGetIntegerv":
            if x1 != 0:
                val = 4096 if (x0 & 0xFFFFFFFF) == 0x0D33 else 1  # GL_MAX_TEXTURE_SIZE
                uc.mem_write(x1, struct.pack("<i", val))
        elif sym in ("glCreateShader", "glCreateProgram", "glGetUniformLocation"):
            gid = self.next_gl_id
            self.next_gl_id += 1
            ret_u64(gid)
        elif sym == "glGetShaderiv":
            if x2 != 0:
                uc.mem_write(x2, struct.pack("<i", 1))
        elif sym == "glCheckFramebufferStatus":
            ret_u64(0x8CD5)  # GL_FRAMEBUFFER_COMPLETE
        elif sym in ("glGenBuffers", "glGenTextures", "glGenFramebuffers"):
            cnt = x0 & 0xFFFFFFFF
            for i in range(cnt):
                gid = self.next_gl_id
                self.next_gl_id += 1
                uc.mem_write(x1 + i * 4, struct.pack("<I", gid))
        elif sym == "glActiveTexture":
            self.gl_active_unit = max(0, (x0 & 0xFFFFFFFF) - 0x84C0)
        elif sym == "glBindTexture":
            tid = x1 & 0xFFFFFFFF
            self.gl_bound_tex = tid
            self.gl_bound_units[self.gl_active_unit] = tid
        elif sym == "glTexImage2D":
            # glTexImage2D(target=w0, level=w1, internalfmt=w2, width=w3, height=w4, border=w5, fmt=w6, type=w7, pixels=[sp])
            level = x1 & 0xFFFFFFFF
            w = uc.reg_read(UC_ARM64_REG_W3)
            h = uc.reg_read(UC_ARM64_REG_W4)
            fmt = uc.reg_read(UC_ARM64_REG_W6)
            ptype = uc.reg_read(UC_ARM64_REG_W7)
            sp = uc.reg_read(UC_ARM64_REG_SP)
            pix_ptr = struct.unpack("<Q", uc.mem_read(sp, 8))[0]
            if level == 0 and w > 0 and h > 0 and self.gl_bound_tex > 0:
                if pix_ptr == 0:
                    self.gl_textures[self.gl_bound_tex] = np.zeros((h, w, 4), dtype=np.uint8)
                elif fmt == 0x1908 and ptype == 0x1401:  # GL_RGBA, GL_UNSIGNED_BYTE
                    raw = bytes(uc.mem_read(pix_ptr, w * h * 4))
                    self.gl_textures[self.gl_bound_tex] = np.frombuffer(raw, dtype=np.uint8).reshape((h, w, 4)).copy()
                elif fmt == 0x1907 and ptype == 0x1401:  # GL_RGB, GL_UNSIGNED_BYTE
                    raw = bytes(uc.mem_read(pix_ptr, w * h * 3))
                    rgb = np.frombuffer(raw, dtype=np.uint8).reshape((h, w, 3))
                    rgba = np.full((h, w, 4), 255, dtype=np.uint8)
                    rgba[..., :3] = rgb
                    self.gl_textures[self.gl_bound_tex] = rgba
                elif fmt in (0x1906, 0x1909) and ptype == 0x1401:  # GL_ALPHA / GL_LUMINANCE
                    raw = np.frombuffer(bytes(uc.mem_read(pix_ptr, w * h)), dtype=np.uint8).reshape((h, w))
                    rgba = np.full((h, w, 4), 255, dtype=np.uint8)
                    rgba[..., 3] = raw
                    self.gl_textures[self.gl_bound_tex] = rgba
                elif ptype == 0x8033:  # GL_UNSIGNED_SHORT_4_4_4_4
                    raw = np.frombuffer(bytes(uc.mem_read(pix_ptr, w * h * 2)), dtype="<u2").reshape((h, w))
                    rgba = np.empty((h, w, 4), dtype=np.uint8)
                    rgba[..., 0] = ((raw >> 12) & 0xF) * 17
                    rgba[..., 1] = ((raw >> 8) & 0xF) * 17
                    rgba[..., 2] = ((raw >> 4) & 0xF) * 17
                    rgba[..., 3] = (raw & 0xF) * 17
                    self.gl_textures[self.gl_bound_tex] = rgba
                elif ptype == 0x8363:  # GL_UNSIGNED_SHORT_5_6_5
                    raw = np.frombuffer(bytes(uc.mem_read(pix_ptr, w * h * 2)), dtype="<u2").reshape((h, w))
                    rgba = np.full((h, w, 4), 255, dtype=np.uint8)
                    rgba[..., 0] = ((raw >> 11) & 0x1F) * 255 // 31
                    rgba[..., 1] = ((raw >> 5) & 0x3F) * 255 // 63
                    rgba[..., 2] = (raw & 0x1F) * 255 // 31
                    self.gl_textures[self.gl_bound_tex] = rgba
        elif sym == "glTexSubImage2D":
            # glTexSubImage2D(target=w0, level=w1, xoff=w2, yoff=w3, width=w4, height=w5, fmt=w6, type=w7, pixels=[sp])
            level = x1 & 0xFFFFFFFF
            xo = x2 & 0xFFFFFFFF
            yo = x3 & 0xFFFFFFFF
            w = uc.reg_read(UC_ARM64_REG_W4)
            h = uc.reg_read(UC_ARM64_REG_W5)
            fmt = uc.reg_read(UC_ARM64_REG_W6)
            ptype = uc.reg_read(UC_ARM64_REG_W7)
            sp = uc.reg_read(UC_ARM64_REG_SP)
            pix_ptr = struct.unpack("<Q", uc.mem_read(sp, 8))[0]
            dst_tex = self.gl_textures.get(self.gl_bound_tex)
            if level == 0 and w > 0 and h > 0 and pix_ptr != 0 and dst_tex is not None:
                th, tw = dst_tex.shape[:2]
                cw, ch = min(w, max(0, tw - xo)), min(h, max(0, th - yo))
                if cw > 0 and ch > 0:
                    if fmt == 0x1908 and ptype == 0x1401:
                        sub = np.frombuffer(bytes(uc.mem_read(pix_ptr, w * h * 4)), dtype=np.uint8).reshape((h, w, 4))
                        dst_tex[yo : yo + ch, xo : xo + cw] = sub[:ch, :cw]
                    elif fmt == 0x1907 and ptype == 0x1401:
                        sub = np.frombuffer(bytes(uc.mem_read(pix_ptr, w * h * 3)), dtype=np.uint8).reshape((h, w, 3))
                        dst_tex[yo : yo + ch, xo : xo + cw, :3] = sub[:ch, :cw]
                        dst_tex[yo : yo + ch, xo : xo + cw, 3] = 255
                    elif fmt in (0x1906, 0x1909) and ptype == 0x1401:
                        sub = np.frombuffer(bytes(uc.mem_read(pix_ptr, w * h)), dtype=np.uint8).reshape((h, w))
                        dst_tex[yo : yo + ch, xo : xo + cw, :3] = 255
                        dst_tex[yo : yo + ch, xo : xo + cw, 3] = sub[:ch, :cw]
        elif sym in ("glEnable", "glDisable"):
            if (x0 & 0xFFFFFFFF) == 0x0BE2:  # GL_BLEND
                self.gl_blend_enabled = (sym == "glEnable")
        elif sym in ("glClear", "glClearColor"):
            ret_u64(0)
        elif sym == "glCompressedTexImage2D":
            level = x1 & 0xFFFFFFFF
            ifmt = x2 & 0xFFFFFFFF
            w = uc.reg_read(UC_ARM64_REG_W3)
            h = uc.reg_read(UC_ARM64_REG_W4)
            img_sz = uc.reg_read(UC_ARM64_REG_W6)
            data_ptr = uc.reg_read(UC_ARM64_REG_X7)
            if level == 0 and ifmt == 0x8D64 and w > 0 and h > 0 and data_ptr != 0 and self.gl_bound_tex > 0:
                etc = bytes(uc.mem_read(data_ptr, img_sz))
                self.gl_textures[self.gl_bound_tex] = decode_etc1_rgba(etc, w, h)
        elif sym == "glBindBuffer":
            if (x0 & 0xFFFFFFFF) == 0x8892:
                self.gl_bound_vbo = x1 & 0xFFFFFFFF
        elif sym == "glBufferData":
            if (x0 & 0xFFFFFFFF) == 0x8892 and x1 > 0 and x2 != 0:
                self.gl_vbos[self.gl_bound_vbo] = bytes(uc.mem_read(x2, x1))
        elif sym == "glBlendFunc":
            self.gl_blend_src = x0 & 0xFFFFFFFF
            self.gl_blend_dst = x1 & 0xFFFFFFFF
        elif sym == "glViewport":
            self.gl_viewport = (
                x0 & 0xFFFFFFFF,
                x1 & 0xFFFFFFFF,
                x2 & 0xFFFFFFFF,
                x3 & 0xFFFFFFFF,
            )
        elif sym == "glUniformMatrix4fv":
            # glUniformMatrix4fv(loc=w0, count=w1, transpose=w2, value=x3)
            if (x1 & 0xFFFFFFFF) >= 1 and x3 != 0:
                mat = np.frombuffer(bytes(uc.mem_read(x3, 64)), dtype="<f4").reshape((4, 4))
                # OpenGL column-major: clip = mat.T @ vec
                self.gl_mvp = mat if (x2 & 0xFFFFFFFF) else mat.T.copy()
        elif sym == "glDrawArrays":
            mode = x0 & 0xFFFFFFFF
            first = x1 & 0xFFFFFFFF
            cnt = x2 & 0xFFFFFFFF
            if mode == 4:  # GL_TRIANGLES
                self._rasterize_gl_triangles(first, cnt)
        else:
            ret_u64(0)
