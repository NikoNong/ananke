#!/usr/bin/env python3
"""Common ARM64 assembly, byte-level patch/revert, and N0.2 / N1.10 diff table helpers for ANANKE 12.9 .so patches."""
from __future__ import annotations

import hashlib
import struct
import subprocess
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from unicorn_ew6_helper import ElfImage, disasm_n02, parse_elf_image

STOCK_SO_MD5 = "4e44472909398fe43dc3e78858adcd5a"
STOCK_SO_PATH = ROOT / "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so"


@dataclass(frozen=True)
class PatchChunk:
    patch_id: str       # "①", "②", or "③"
    label: str
    vaddr: int
    file_off: int
    before_bytes: bytes
    after_bytes: bytes
    is_cave: bool = False


def assemble_arm64_at(base_vaddr: int, asm_lines: list[str], symbols: dict[str, int] | None = None) -> bytes:
    """Assemble position-exact ARM64 instructions anchored at `base_vaddr` using GNU binutils + --defsym."""
    src = ".text\n.global _start\n_start:\n" + "\n".join(asm_lines) + "\n"
    with tempfile.TemporaryDirectory() as td:
        obj = Path(td) / "chunk.o"
        linked = Path(td) / "chunk.elf"
        raw = Path(td) / "chunk.bin"
        subprocess.run(
            ["aarch64-linux-gnu-as", "-o", str(obj)],
            input=src.encode("utf-8"),
            check=True,
        )
        ld_cmd = [
            "aarch64-linux-gnu-ld",
            "-Ttext",
            f"0x{base_vaddr:x}",
            "--oformat=elf64-littleaarch64",
        ]
        if symbols:
            for sname, sva in symbols.items():
                ld_cmd.append(f"--defsym={sname}=0x{sva:x}")
        ld_cmd.extend(["-o", str(linked), str(obj)])
        subprocess.run(ld_cmd, check=True)
        subprocess.run(
            ["aarch64-linux-gnu-objcopy", "-O", "binary", "-j", ".text", str(linked), str(raw)],
            check=True,
        )
        out = raw.read_bytes()
    if len(out) % 4 != 0:
        raise ValueError(f"Assembled size {len(out)} is not 4-byte aligned")
    return out


def encode_b(from_va: int, to_va: int) -> bytes:
    diff = to_va - from_va
    if diff % 4 != 0 or not (-(1 << 27) <= diff < (1 << 27)):
        raise ValueError(f"Branch out of +/-128MiB range: 0x{from_va:x} -> 0x{to_va:x}")
    imm26 = (diff // 4) & 0x03FFFFFF
    return struct.pack("<I", 0x14000000 | imm26)


def encode_bl(from_va: int, to_va: int) -> bytes:
    diff = to_va - from_va
    if diff % 4 != 0 or not (-(1 << 27) <= diff < (1 << 27)):
        raise ValueError(f"BL out of +/-128MiB range: 0x{from_va:x} -> 0x{to_va:x}")
    imm26 = (diff // 4) & 0x03FFFFFF
    return struct.pack("<I", 0x94000000 | imm26)


def apply_chunks(so_data: bytes | bytearray, chunks: list[PatchChunk]) -> bytearray:
    buf = bytearray(so_data)
    for ch in chunks:
        if len(ch.before_bytes) != len(ch.after_bytes):
            raise ValueError(f"{ch.label}: length mismatch {len(ch.before_bytes)} != {len(ch.after_bytes)}")
        cur = bytes(buf[ch.file_off : ch.file_off + len(ch.before_bytes)])
        if cur != ch.before_bytes:
            raise ValueError(
                f"{ch.label} at vaddr 0x{ch.vaddr:08x} (file_off 0x{ch.file_off:08x}): "
                f"expected before_bytes {ch.before_bytes[:16].hex()}..., got {cur[:16].hex()}..."
            )
        buf[ch.file_off : ch.file_off + len(ch.after_bytes)] = ch.after_bytes
    return buf


def revert_chunks(so_data: bytes | bytearray, chunks: list[PatchChunk]) -> bytearray:
    buf = bytearray(so_data)
    for ch in chunks:
        cur = bytes(buf[ch.file_off : ch.file_off + len(ch.after_bytes)])
        if cur != ch.after_bytes:
            raise ValueError(
                f"Revert {ch.label} at vaddr 0x{ch.vaddr:08x} (file_off 0x{ch.file_off:08x}): "
                f"current bytes {cur[:16].hex()}... do not match patched after_bytes {ch.after_bytes[:16].hex()}..."
            )
        buf[ch.file_off : ch.file_off + len(ch.before_bytes)] = ch.before_bytes
    return buf


def format_chunk_diff_rows(stock_img: ElfImage, chunks: list[PatchChunk]) -> list[tuple[str, str, str, str, str, str, str]]:
    """Return N1.10.1 rows: (vaddr, file_off, before_le, before_dis, after_le, after_dis, patch_id)."""
    rows: list[tuple[str, str, str, str, str, str, str]] = []
    for ch in chunks:
        for off in range(0, len(ch.before_bytes), 4):
            va = ch.vaddr + off
            foff = ch.file_off + off
            b_bef = ch.before_bytes[off : off + 4]
            b_aft = ch.after_bytes[off : off + 4]
            _, _, le_bef, dis_bef = disasm_n02(stock_img, va, override_bytes=b_bef)
            _, _, le_aft, dis_aft = disasm_n02(stock_img, va, override_bytes=b_aft)
            rows.append((f"0x{va:08x}", f"0x{foff:08x}", le_bef, dis_bef, le_aft, dis_aft, ch.patch_id))
    return rows


def md5_bytes(b: bytes | bytearray) -> str:
    return hashlib.md5(b).hexdigest()
