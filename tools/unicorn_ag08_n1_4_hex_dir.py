#!/usr/bin/env python3
"""AG08 N1.4 (N2.3 Rework): Non-circular proof of Purgatory 12.9 hex direction table [area+32+dir*8].

1. Dumps complete N0.2 4-tuple disassembly of ew 0x0179c000..0x0179c128 and caller context.
2. Executes the real ARM64 binary instructions of ew 0x0179c000..0x0179c124 inside Unicorn on 3 real
   Purgatory 12.9 maps (recording filename, byte count, SHA-256, width, height).
3. Runs actual lua5.3 against tests/offline_harness/ew6_offline_env.lua (createArea + linkHexGrid)
   for the exact same (width, height) grids and compares Unicorn's [area+32+dir*8] output cell-by-cell
   and direction-by-direction against ew6_offline_env.lua.
"""
from __future__ import annotations

import hashlib
import json
import struct
import subprocess
import sys
from pathlib import Path
from zipfile import ZipFile

from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
from unicorn import UC_PROT_ALL
from unicorn.arm64_const import (
    UC_ARM64_REG_PC,
    UC_ARM64_REG_SP,
    UC_ARM64_REG_X19,
    UC_ARM64_REG_X24,
    UC_ARM64_REG_X8,
)

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from unicorn_ew6_helper import align_up, create_arm64_uc, format_n02_line, map_elf_into_uc, parse_elf_image
from unseal_ew6grd1 import decrypt_ew6grd1, elf_va

REAL_MAPS = [
    "assets/stage/stage10102.btl",
    "assets/biography/993001.btl",
    "assets/stage/conquest6982.btl",
]


def query_lua_offline_env_grid(width: int, height: int) -> list[list[tuple[int, int] | None]]:
    """Invoke actual lua5.3 + tests/offline_harness/ew6_offline_env.lua for a width x height grid."""
    lua_code = f"""
local Env = dofile("tests/offline_harness/ew6_offline_env.lua")
local env = Env.new()
local W, H = {width}, {height}
local ptr_to_xy = {{}}
local xy_to_ptr = {{}}
for row = 0, H - 1 do
    for col = 0, W - 1 do
        local q = col
        local r = row - (col >> 1)
        local p = env:createArea(q, r)
        ptr_to_xy[p] = {{col, row}}
        xy_to_ptr[row * W + col] = p
    end
end
env:linkHexGrid()
for idx = 0, W * H - 1 do
    local p = xy_to_ptr[idx]
    local a = env.areas[p]
    local parts = {{}}
    for d = 0, 5 do
        local nbp = env.mem_u64[p + 32 + d * 8] or 0
        if nbp == 0 then
            parts[d + 1] = "."
        else
            local xy = ptr_to_xy[nbp]
            parts[d + 1] = xy[1] .. ":" .. xy[2]
        end
    end
    io.write(table.concat(parts, ","), "\\n")
end
"""
    out = subprocess.check_output(["lua5.3", "-e", lua_code], cwd=str(ROOT), text=True)
    lines = out.strip().splitlines()
    if len(lines) != width * height:
        raise RuntimeError(f"Lua grid line count mismatch: {len(lines)} vs {width * height}")
    res: list[list[tuple[int, int] | None]] = []
    for ln in lines:
        row_nbs: list[tuple[int, int] | None] = []
        for tok in ln.split(","):
            if tok == ".":
                row_nbs.append(None)
            else:
                cx, cy = tok.split(":")
                row_nbs.append((int(cx), int(cy)))
        res.append(row_nbs)
    return res


def run_unicorn_179c000(ew_img, width: int, height: int) -> tuple[int, list[list[tuple[int, int] | None]]]:
    """Execute actual ew 0x0179c000..0x0179c124 ARM64 machine code in Unicorn."""
    mu = create_arm64_uc()
    STUB_PAGE = 0x50000000
    mu.mem_map(STUB_PAGE, 0x20000, UC_PROT_ALL)
    stub_alloc = [STUB_PAGE]
    stub_syms: dict[int, str] = {}
    map_elf_into_uc(mu, ew_img, stub_alloc, stub_syms)

    STACK_BASE = 0x70000000
    mu.mem_map(STACK_BASE, 0x20000, UC_PROT_ALL)
    mu.reg_write(UC_ARM64_REG_SP, STACK_BASE + 0x18000)

    n = width * height
    AREA_STRIDE = 0x80
    HEAP_BASE = 0x60000000
    ctx_size = 0x2000
    vec_offset = ctx_size
    vec_bytes = align_up(n * 8, 0x1000)
    areas_offset = vec_offset + vec_bytes
    total_heap = align_up(areas_offset + n * AREA_STRIDE, 0x1000)
    mu.mem_map(HEAP_BASE, total_heap, UC_PROT_ALL)

    x19_addr = HEAP_BASE + 0x100
    x24_addr = HEAP_BASE + 0x800
    vec_begin = HEAP_BASE + vec_offset
    vec_end = vec_begin + n * 8
    areas_base = HEAP_BASE + areas_offset

    # Populate [x19 + 0x178] = width (u32), [x19 + 0x17c] = height (u32)
    mu.mem_write(x19_addr + 0x178, struct.pack("<II", width, height))
    # Populate [x24 + 0x28] = vec_begin (u64), [x24 + 0x30] = vec_end (u64)
    mu.mem_write(x24_addr + 0x28, struct.pack("<QQ", vec_begin, vec_end))

    ptr_to_xy: dict[int, tuple[int, int]] = {}
    ptrs_blob = bytearray(n * 8)
    for idx in range(n):
        row, col = divmod(idx, width)
        aptr = areas_base + idx * AREA_STRIDE
        ptr_to_xy[aptr] = (col, row)
        struct.pack_into("<Q", ptrs_blob, idx * 8, aptr)
    mu.mem_write(vec_begin, bytes(ptrs_blob))

    mu.reg_write(UC_ARM64_REG_X8, n)
    mu.reg_write(UC_ARM64_REG_X19, x19_addr)
    mu.reg_write(UC_ARM64_REG_X24, x24_addr)

    start_va = ew_img.base + 0x0179C000
    stop_ok = ew_img.base + 0x0179C124
    stop_fail = ew_img.base + 0x0179C128

    # Stop immediately upon reaching either branch exit 0x0179c124 or 0x0179c128
    from unicorn import UC_HOOK_CODE

    def stop_on_exit(uc, address, size, user_data):
        if address in (stop_ok, stop_fail):
            uc.emu_stop()

    mu.hook_add(UC_HOOK_CODE, stop_on_exit, begin=stop_ok, end=stop_fail)
    mu.emu_start(start_va, ew_img.base + 0x0179C12C)
    end_pc = mu.reg_read(UC_ARM64_REG_PC) - ew_img.base
    if end_pc != 0x0179C124:
        raise RuntimeError(f"Unicorn 0x0179c000 exited via fallback PC 0x{end_pc:08x}")

    # Read back [area + 0x20 .. + 0x48] written by Unicorn
    areas_dump = mu.mem_read(areas_base, n * AREA_STRIDE)
    out_grid: list[list[tuple[int, int] | None]] = []
    for idx in range(n):
        base_off = idx * AREA_STRIDE + 0x20
        nb_ptrs = struct.unpack_from("<6Q", areas_dump, base_off)
        row_nbs: list[tuple[int, int] | None] = []
        for p in nb_ptrs:
            if p == 0:
                row_nbs.append(None)
            else:
                if p not in ptr_to_xy:
                    raise RuntimeError(f"Unicorn wrote unknown neighbor pointer 0x{p:x}")
                row_nbs.append(ptr_to_xy[p])
        out_grid.append(row_nbs)
    return end_pc, out_grid


def main() -> None:
    so_path = ROOT / "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so"
    apk_path = ROOT / "vendor/stock/ttzl12.9_stock.apk"
    raw_so = so_path.read_bytes()
    so_md5 = hashlib.md5(raw_so).hexdigest()
    ew = parse_elf_image("libeuropean-war-6w.so", raw_so, 0x10000000)

    ev_dir = ROOT / "reports/ag08_evidence"
    off_dir = ROOT / "reports/offline"
    ev_dir.mkdir(parents=True, exist_ok=True)
    off_dir.mkdir(parents=True, exist_ok=True)

    # 1. N0.2 disassembly file
    dis_lines = [
        "=== AG08 N1.4: libeuropean-war-6w.so 0x0179c000 HEX ADJACENCY BUILDER DISASSEMBLY (N0.2 FORMAT) ===",
        f"Binary: so/libeuropean-war-6w.so (md5={so_md5})",
        f"Segment for 0x0179c000: {ew.segment_desc_for_vaddr(0x0179c000)}",
        f"Segment for caller 0x0024a8a4: {ew.segment_desc_for_vaddr(0x0024a8a4)}",
        "",
        "--- Caller Entry at 0x0024a894..0x0024a8bc ---",
    ]
    for va in range(0x0024A894, 0x0024A8C0, 4):
        dis_lines.append(format_n02_line(ew, va))
    dis_lines.append("")
    dis_lines.append("--- Complete Adjacency Builder 0x0179c000..0x0179c128 ---")
    for va in range(0x0179C000, 0x0179C12C, 4):
        dis_lines.append(format_n02_line(ew, va))
    (ev_dir / "N1_4_179c000_disasm.txt").write_text("\n".join(dis_lines) + "\n", encoding="utf-8")

    # 2. Run Unicorn vs Lua offline harness across 3 real 12.9 maps
    apk_sha256 = hashlib.sha256(apk_path.read_bytes()).hexdigest()
    log_lines = [
        "=== AG08 N1.4: UNICORN EXECUTION OF ew 0x0179c000 vs ew6_offline_env.lua DIRECTION TABLE ===",
        f"Engine Binary  : so/libeuropean-war-6w.so (md5={so_md5})",
        f"Stock APK      : ttzl12.9_stock.apk (sha256={apk_sha256})",
        "Emulated Range : vaddr 0x0179c000 -> exit vaddr 0x0179c124",
        "Lua Target     : tests/offline_harness/ew6_offline_env.lua (HEX_DIRS + linkHexGrid via lua5.3)",
        "",
    ]

    total_cells_all = 0
    total_dirs_all = 0
    total_mismatches_all = 0
    map_summaries = []

    with ZipFile(apk_path, "r") as zf:
        guard = zf.read("lib/arm64-v8a/libew6guard.so")
        chacha_key = elf_va(guard, 0x12A0, 16) + elf_va(guard, 0x1310, 16)
        stock_pub = Ed25519PublicKey.from_public_bytes(elf_va(guard, 0x13B0, 32))
        names_set = set(zf.namelist())

        def read_plain_and_raw_sha(entry: str) -> tuple[bytes, str, str]:
            raw = zf.read(entry)
            raw_sha = hashlib.sha256(raw).hexdigest()
            plain = (
                decrypt_ew6grd1(raw, entry[len("assets/") :], chacha_key, stock_pub)
                if raw.startswith(b"EW6GRD1\x00")
                else raw
            )
            plain_sha = hashlib.sha256(plain).hexdigest()
            return plain, raw_sha, plain_sha

        for btl_entry in REAL_MAPS:
            btl_plain, btl_raw_sha, btl_plain_sha = read_plain_and_raw_sha(btl_entry)
            ver, world_id, crop_x, crop_y, crop_w, crop_h = struct.unpack_from("<6I", btl_plain, 0)
            w_entry = f"assets/world{world_id}.bin"
            if w_entry not in names_set:
                w_entry = f"assets/stage/world{world_id}.bin"
            w_plain, w_raw_sha, w_plain_sha = read_plain_and_raw_sha(w_entry)
            magic, w_ver, width, height = struct.unpack_from("<4s3I", w_plain, 0)
            if magic != b"YSAE":
                raise RuntimeError(f"Unexpected world magic {magic!r}")

            end_pc, uc_grid = run_unicorn_179c000(ew, width, height)
            lua_grid = query_lua_offline_env_grid(width, height)

            cell_mismatches = 0
            dir_mismatches = 0
            for idx in range(width * height):
                if uc_grid[idx] != lua_grid[idx]:
                    cell_mismatches += 1
                    for d in range(6):
                        if uc_grid[idx][d] != lua_grid[idx][d]:
                            dir_mismatches += 1

            total_cells_all += width * height
            total_dirs_all += width * height * 6
            total_mismatches_all += cell_mismatches
            map_summaries.append(
                {
                    "btl": btl_entry,
                    "btl_raw_sha256": btl_raw_sha,
                    "btl_unsealed_sha256": btl_plain_sha,
                    "world": w_entry,
                    "world_raw_sha256": w_raw_sha,
                    "world_unsealed_sha256": w_plain_sha,
                    "width": width,
                    "height": height,
                    "cells": width * height,
                    "end_pc": f"0x{end_pc:08x}",
                    "cell_mismatches": cell_mismatches,
                    "dir_mismatches": dir_mismatches,
                }
            )

            log_lines.extend(
                [
                    f"[Map] {btl_entry}",
                    f"  btl_apk_entry_sha256      : {btl_raw_sha}",
                    f"  btl_unsealed_sha256       : {btl_plain_sha}",
                    f"  world_bin_entry           : {w_entry}",
                    f"  world_apk_entry_sha256    : {w_raw_sha}",
                    f"  world_unsealed_sha256     : {w_plain_sha}",
                    f"  dimensions (width*height) : {width} * {height} = {width * height} cells (crop={crop_w}*{crop_h})",
                    f"  unicorn_exit_vaddr        : 0x{end_pc:08x} (expected 0x0179c124)",
                    f"  compared_cells            : {width * height}",
                    f"  compared_direction_slots  : {width * height * 6}",
                    f"  inconsistent_cells        : {cell_mismatches}",
                    f"  inconsistent_dir_slots    : {dir_mismatches}",
                    "  sample_even_col (2,2)     : " + json.dumps(uc_grid[2 * width + 2]),
                    "  sample_odd_col  (3,2)     : " + json.dumps(uc_grid[2 * width + 3]),
                    "",
                ]
            )

    log_lines.extend(
        [
            "=== SUMMARY ===",
            f"MapsVerified           : {len(map_summaries)}",
            f"TotalComparedCells     : {total_cells_all}",
            f"TotalComparedDirSlots  : {total_dirs_all}",
            f"TotalInconsistentCells : {total_mismatches_all}",
            f"Verdict                : {'通过' if total_mismatches_all == 0 else '不通过'}",
        ]
    )
    (off_dir / "AG08_N1_4_unicorn_hex_dir.log").write_text("\n".join(log_lines) + "\n", encoding="utf-8")
    print("\n".join(log_lines))
    if total_mismatches_all != 0:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
