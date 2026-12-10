#!/usr/bin/env python3
"""AG10 N0.4 / N0.6.2 / AG08 N1.4: Non-circular Unicorn proof of Purgatory 12.9 hex direction table
`[area + 32 + dir*8]` (`ew 0x0179c000..0x0179c124`) across ALL maps in `config/def_map.xml` (all 27
stock map IDs plus any newly added maps such as extended world map 92 and custom tactical maps).

Compliance with N0.2 / N0.4 / N0.6.2:
- Zero hooks (`hook_add`) or writes (`mem_write`) inside `ew` mapped segments;
- Logs external `SHN_UNDEF` import stubs via `STUB|ew|...` lines;
- Prints the full parsed `def_map.xml` map `Id` list at the top of the log and reports cell count
  and mismatch count per map;
- Labels simulation verdict `模拟` (never `通过`).
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import struct
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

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
from unicorn_ew6_helper import (
    align_up,
    create_arm64_uc,
    format_n02_line,
    map_elf_into_uc,
    parse_elf_image,
)


def query_lua_offline_env_grid(width: int, height: int) -> list[list[tuple[int, int] | None]]:
    """Invoke actual `lua5.3` + `tests/offline_harness/ew6_offline_env.lua` for a `width x height` grid."""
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


def run_unicorn_179c000(ew_img, width: int, height: int) -> tuple[int, list[str], list[list[tuple[int, int] | None]]]:
    """Execute actual `ew 0x0179c000..0x0179c124` ARM64 machine code in Unicorn with 0 internal hooks."""
    mu = create_arm64_uc()
    STUB_PAGE = 0x50000000
    mu.mem_map(STUB_PAGE, 0x20000, UC_PROT_ALL)
    stub_alloc = [STUB_PAGE]
    stub_syms: dict[int, str] = {}
    map_elf_into_uc(mu, ew_img, stub_alloc, stub_syms)
    stub_lines = [f"STUB|ew|0x{addr:08x}|{sym.split('!', 1)[-1]}" for addr, sym in sorted(stub_syms.items())] or ["STUB|NONE"]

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

    mu.mem_write(x19_addr + 0x178, struct.pack("<II", width, height))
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
    # Unicorn natively stops when PC == `until` (`stop_ok`), requiring zero UC_HOOK_CODE on `ew`!
    mu.emu_start(start_va, stop_ok, count=50_000_000)
    end_pc = mu.reg_read(UC_ARM64_REG_PC) - ew_img.base
    if end_pc != 0x0179C124:
        raise RuntimeError(f"Unicorn 0x0179c000 exited via unexpected PC 0x{end_pc:08x}")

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
    return end_pc, stub_lines, out_grid


def parse_def_map_entries(def_map_xml: Path) -> list[dict]:
    txt = def_map_xml.read_text(encoding="utf-8", errors="replace")
    # Strip XML comments and parse <map .../> attributes cleanly
    txt_clean = re.sub(r"<!--.*?-->", "", txt, flags=re.S)
    root = ET.fromstring(txt_clean)
    entries = []
    for elem in root.findall("map"):
        entries.append(
            {
                "id": int(elem.attrib["id"]),
                "name": elem.attrib.get("name", ""),
                "file": elem.attrib.get("file", ""),
                "px_w": int(elem.attrib.get("w", "0")),
                "px_h": int(elem.attrib.get("h", "0")),
            }
        )
    return entries


def resolve_world_bin(fname: str, search_roots: list[Path]) -> Path | None:
    if not fname:
        return None
    for sr in search_roots:
        for rel in (fname, f"stage/{fname}", f"map/{fname}"):
            cand = sr / rel
            if cand.is_file():
                return cand
    return None


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument(
        "--assets-dir",
        type=Path,
        default=None,
        help="Optional merged ANANKE assets directory (containing updated config/def_map.xml and new worldN.bin files)",
    )
    args = ap.parse_args()

    stock_assets = ROOT / "build/stock_129_unsealed/assets"
    merged_default = ROOT / "build/ag10_new_assets/assets"
    active_assets = args.assets_dir or (merged_default if (merged_default / "config/def_map.xml").is_file() else stock_assets)
    search_roots = [active_assets] if active_assets == stock_assets else [active_assets, stock_assets]

    so_path = ROOT / "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so"
    raw_so = so_path.read_bytes()
    so_md5 = hashlib.md5(raw_so).hexdigest()
    ew = parse_elf_image("libeuropean-war-6w.so", raw_so, 0x10000000)

    ev_dir = ROOT / "reports/ag08_evidence"
    off_dir = ROOT / "reports/offline"
    ev_dir.mkdir(parents=True, exist_ok=True)
    off_dir.mkdir(parents=True, exist_ok=True)

    dis_lines = [
        "=== AG08 N1.4: libeuropean-war-6w.so 0x0179c000 HEX ADJACENCY BUILDER DISASSEMBLY (N0.3 FORMAT) ===",
        f"Binary: so/libeuropean-war-6w.so (md5={so_md5})",
        "",
        "--- Caller Entry at 0x0024a894..0x0024a8bc ---",
    ]
    for va in range(0x0024A894, 0x0024A8C0, 4):
        dis_lines.append("ew " + format_n02_line(ew, va))
    dis_lines.append("")
    dis_lines.append("--- Complete Adjacency Builder 0x0179c000..0x0179c128 ---")
    for va in range(0x0179C000, 0x0179C12C, 4):
        dis_lines.append("ew " + format_n02_line(ew, va))
    (ev_dir / "N1_4_179c000_disasm.txt").write_text("\n".join(dis_lines) + "\n", encoding="utf-8")

    def_map_path = active_assets / "config/def_map.xml"
    map_entries = parse_def_map_entries(def_map_path)
    parsed_ids = [m["id"] for m in map_entries]

    lua_cache: dict[tuple[int, int], list[list[tuple[int, int] | None]]] = {}
    stub_lines_logged = False
    stub_header: list[str] = []
    map_rows_log: list[str] = []

    total_cells_all = 0
    total_dirs_all = 0
    total_mismatches_all = 0

    for m in map_entries:
        mid = m["id"]
        wfile = m["file"]
        wpath = resolve_world_bin(wfile, search_roots)
        if wpath is not None:
            wbytes = wpath.read_bytes()
            wsha = hashlib.sha256(wbytes).hexdigest()
            magic, _wver, width, height = struct.unpack_from("<4s3I", wbytes, 0)
            if magic != b"YSAE":
                raise RuntimeError(f"Unexpected world magic {magic!r} in {wpath}")
            src_desc = f"{wfile} (sha256={wsha})"
        else:
            # stock map id=43 (`manila_opening_43`) has no world43.bin in stock ttzl12.9.apk;
            # derive grid (W, H) from def_map.xml pixel formula w=54*W+18, h=64*H-32
            width = max(1, (m["px_w"] - 18) // 54)
            height = max(1, (m["px_h"] + 32) // 64)
            src_desc = f"{wfile} (absent in stock APK; derived from def_map.xml w={m['px_w']},h={m['px_h']})"

        end_pc, st_lines, uc_grid = run_unicorn_179c000(ew, width, height)
        if not stub_lines_logged:
            stub_header = st_lines
            stub_lines_logged = True

        if (width, height) not in lua_cache:
            lua_cache[(width, height)] = query_lua_offline_env_grid(width, height)
        lua_grid = lua_cache[(width, height)]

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
        map_rows_log.append(
            f"[Map Id={mid:<4d}] name={m['name']:<20s} source={src_desc} | grid={width}x{height} "
            f"| cells={width * height:<6d} | dir_slots={width * height * 6:<6d} "
            f"| exit=0x{end_pc:08x} | inconsistent_cells={cell_mismatches} | inconsistent_dirs={dir_mismatches} | 结论=模拟"
        )

    log_lines = [
        "=== AG10 N0.6.2 / AG08 N1.4: UNICORN EXECUTION OF ew 0x0179c000 vs ew6_offline_env.lua ACROSS ALL def_map.xml MAPS (结论: 模拟) ===",
        f"Parsed def_map.xml ({len(parsed_ids)} maps): {parsed_ids}",
        f"Engine Binary  : so/libeuropean-war-6w.so (md5={so_md5})",
        f"def_map_source : {def_map_path.relative_to(ROOT) if def_map_path.is_relative_to(ROOT) else def_map_path}",
        "Emulated Range : vaddr 0x0179c000 -> exit vaddr 0x0179c124 (0 internal hooks, 0 writes to ew)",
        *stub_header,
        "",
        *map_rows_log,
        "",
        "=== SUMMARY ===",
        f"MapsVerified           : {len(map_entries)} (IDs={parsed_ids})",
        f"TotalComparedCells     : {total_cells_all}",
        f"TotalComparedDirSlots  : {total_dirs_all}",
        f"TotalInconsistentCells : {total_mismatches_all}",
        f"Verdict                : {'模拟' if total_mismatches_all == 0 else '失败'}",
    ]
    (off_dir / "AG08_N1_4_unicorn_hex_dir.log").write_text("\n".join(log_lines) + "\n", encoding="utf-8")
    print(f"[OK] Verified {len(map_entries)} maps ({total_cells_all} cells, {total_mismatches_all} mismatches) -> reports/offline/AG08_N1_4_unicorn_hex_dir.log")
    if total_mismatches_all != 0:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
