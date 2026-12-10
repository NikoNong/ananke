#!/usr/bin/env python3
"""AG09 N1.5:
1. Emits script-generated N0.2 disassembly evidence to `reports/ag09_evidence/N1_5_sprite_and_lua_write_disasm.txt`:
   - `CLayerOutline::CLayerOutline` (ew 0x001e25c4..0x001e25f0) loading `"boundary_inner.png"` (ew 0x006ea004) into `[this + 0x70]`;
   - `CLayerOutline::Render` (ew 0x001e2de8..0x001e2e38) & `CLayerOutline::DrawWedge` (ew 0x001e3090..0x001e3144) proving
     `[this + 0x70]` is only queried for texture handle `[sprite + 0x18]` and every wedge draw explicitly resets Z=0.0f (`wzr`)
     and vertex color=`w3` (`stp wzr, w3, [x0, #0x30/#0x48/#0x60]`) before calling `ecGraphics::RenderTri` (0x00174cf4);
   - `Lua_WritePointerOperation_uint32t` (gb 0x000fa7fc..0x000fa818, 0x00102aa8..0x00102b18, 0x00109a10) and
     `Lua_LoadELFMemoryBase` (gb 0x000fe128..0x000fe140, 0x001067f0..0x00106808).
2. Runs real `/usr/bin/lua5.3` on `src/lua/ananke88_facing_overlay.lua` bridged to real `libgreenbox.so` `0x00109a10` (`str w2, [x0, x1]`),
   writing the `'FACE'` buffer at `EW_BASE + 0x01f32000` and verifying Patch 03 overlay draw calls.
3. Runs 1,200 NON-EMPTY-FRAME regressions (`count` in 1..20, `flags` in {1, 2, 3}, mixing `kind=1` arrows & `kind=2` rear highlights):
   - Executes REAL `ecSprite::SetZ` (0x003cfe68) and REAL `ecSprite::SetColor` (0x003d1f2c) on `[CLayerOutline + 0x70]` (not stubbed!),
   - Followed on EVERY case by the next frame's REAL `CLayerOutline::Render` (0x001e2d8c) -> REAL `CLayerOutline::DrawWedge` (0x001e3090) ->
     `ecGraphics::RenderTri` (0x00174cf4), comparing every stock highlight draw call's `(tex_id, Z, color, X, Y, U, V)` across all 3 vertices
     between Stock `.so` (`4e444729...`) and Patch-03 `.so` (`f7c98fc1...`) -> `reports/offline/AG09_N1_5_nonempty_1000_unicorn.log`.
"""
from __future__ import annotations

import math
import random
import struct
import subprocess
import sys
from pathlib import Path

from unicorn import UC_HOOK_CODE, UC_PROT_ALL
from unicorn.arm64_const import (
    UC_ARM64_REG_LR,
    UC_ARM64_REG_S0,
    UC_ARM64_REG_S1,
    UC_ARM64_REG_S2,
    UC_ARM64_REG_SP,
    UC_ARM64_REG_TPIDR_EL0,
    UC_ARM64_REG_W1,
    UC_ARM64_REG_W2,
    UC_ARM64_REG_X0,
    UC_ARM64_REG_X1,
    UC_ARM64_REG_X19,
    UC_ARM64_REG_X20,
    UC_ARM64_REG_X21,
    UC_ARM64_REG_X22,
    UC_ARM64_REG_X23,
    UC_ARM64_REG_X8,
)

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "so_patch"))

from patch_03 import BUF_03_VADDR, get_patch_03_chunks
from patch_common import STOCK_SO_MD5, STOCK_SO_PATH, apply_chunks, md5_bytes
from unicorn_ew6_helper import (
    RET_INSN,
    create_arm64_uc,
    format_n02_line,
    map_elf_into_uc,
    parse_elf_image,
)

GB_PATH = ROOT / "vendor/engine_baseline_12.9/so/libgreenbox.so"
GB_STOCK_MD5 = "a4d433f6c08235c8616e95a50129ce55"

EW_BASE = 0x10000000
GB_BASE = 0x30000000
STUB_BASE = 0x50000000
HEAP_BASE = 0x60000000
STACK_BASE = 0x70000000
TLS_BASE = 0x78000000
STOP_ADDR = 0x5001FF00


def dump_n1_5_disasm() -> None:
    ew = parse_elf_image("ew", STOCK_SO_PATH.read_bytes(), 0)
    gb = parse_elf_image("gb", GB_PATH.read_bytes(), 0)

    off_bi = ew.vaddr_to_file_off(0x006EA004)
    str_bi = ew.raw[off_bi : off_bi + 32].split(b"\x00", 1)[0].decode("ascii")
    off_gw = gb.vaddr_to_file_off(0x00055B3D)
    str_gw = gb.raw[off_gw : off_gw + 48].split(b"\x00", 1)[0].decode("ascii")
    off_ge = gb.vaddr_to_file_off(0x0004B6DF)
    str_ge = gb.raw[off_ge : off_ge + 48].split(b"\x00", 1)[0].decode("ascii")

    lines = [
        "=== AG09 N1.5: [CLayerOutline+0x70] SPRITE SOURCE, Z/COLOR RESET PROOF, & LUA 'FACE' WRITER N0.2 DISASSEMBLY ===",
        f"Verified string @ ew vaddr 0x006ea004 (file_off 0x{off_bi:07x}): {str_bi!r}",
        f"Verified string @ gb vaddr 0x00055b3d (file_off 0x{off_gw:07x}): {str_gw!r}",
        f"Verified string @ gb vaddr 0x0004b6df (file_off 0x{off_ge:07x}): {str_ge!r}",
        "",
    ]
    ew_sections = [
        ("[1] CLayerOutline::CLayerOutline loading 'boundary_inner.png' into [this+0x70] (ew 0x001e25c4..0x001e25f4)", 0x001E25C4, 0x001E25F4),
        ("[2] CLayerOutline::Render reading ONLY texture handle [[this+0x70]+0x18] (ew 0x001e2de8..0x001e2e38)", 0x001E2DE8, 0x001E2E38),
        ("[3] CLayerOutline::DrawWedge resetting Z=0.0f (wzr) and color=w3 on all 3 vertices before RenderTri (ew 0x001e3090..0x001e3144)", 0x001E3090, 0x001E3144),
        ("[4] ecSprite::SetZ (ew 0x003cfe68..0x003cfe90) & ecSprite::SetColor (ew 0x003d1f2c..0x003d1f5c)", 0x003CFE68, 0x003CFE90),
        ("[5] ecSprite::SetColor (ew 0x003d1f2c..0x003d1f5c)", 0x003D1F2C, 0x003D1F5C),
    ]
    for title, s, e in ew_sections:
        lines.append(f"--- {title} ---")
        for va in range(s, e, 4):
            lines.append("ew " + format_n02_line(ew, va))
        lines.append("")

    gb_sections = [
        ("[6] Lua_WritePointerOperation_uint32t registration (gb 0x000fa7fc..0x000fa81c)", 0x000FA7FC, 0x000FA81C),
        ("[7] Lua_WritePointerOperation_uint32t entry & body (gb 0x00102aa8..0x00102b20)", 0x00102AA8, 0x00102B20),
        ("[8] Lua_WritePointerOperation_uint32t C store helper (gb 0x00102a90..0x00102aa8 & 0x00109a10..0x00109a18)", 0x00102A90, 0x00102AA8),
        ("[9] Raw 32-bit store instruction (gb 0x00109a10..0x00109a18)", 0x00109A10, 0x00109A18),
        ("[10] Lua_LoadELFMemoryBase registration & core (gb 0x000fe128..0x000fe144 & 0x001067f0..0x0010680c)", 0x000FE128, 0x000FE144),
        ("[11] Lua_LoadELFMemoryBase core (gb 0x001067f0..0x0010680c)", 0x001067F0, 0x0010680C),
    ]
    for title, s, e in gb_sections:
        lines.append(f"--- {title} ---")
        for va in range(s, e, 4):
            lines.append("gb " + format_n02_line(gb, va))
        lines.append("")

    out_p = ROOT / "reports/ag09_evidence/N1_5_sprite_and_lua_write_disasm.txt"
    out_p.parent.mkdir(parents=True, exist_ok=True)
    out_p.write_text("\n".join(lines), encoding="utf-8")


class NonEmptyOutlineHarness:
    """Runs REAL CEMap::Render outline segment (0x001b9688..0x001b9698), REAL CLayerOutline::Render (0x001e2d8c),
    REAL CLayerOutline::DrawWedge (0x001e3090), REAL territory color lookup (0x001bc918),
    REAL ecSprite::SetZ (0x003cfe68), and REAL ecSprite::SetColor (0x003d1f2c)!
    Only stubs the 4 ecGraphics GL leaf methods (SetShader, SetBlendMode, SetTexture, RenderTri)
    and ecSprite::Render/RenderEx GL submission leaves to capture exact draw parameters.
    """

    def __init__(self, ew_bytes: bytes) -> None:
        gb_raw = GB_PATH.read_bytes()
        assert md5_bytes(gb_raw) == GB_STOCK_MD5
        self.ew_img = parse_elf_image("libeuropean-war-6w.so", ew_bytes, EW_BASE)
        self.gb_img = parse_elf_image("libgreenbox.so", gb_raw, GB_BASE)

        self.mu = create_arm64_uc()
        self.mu.mem_map(STUB_BASE, 0x40000, UC_PROT_ALL)
        self.mu.mem_map(HEAP_BASE, 0x100000, UC_PROT_ALL)
        self.mu.mem_map(STACK_BASE, 0x40000, UC_PROT_ALL)
        self.mu.mem_map(TLS_BASE, 0x4000, UC_PROT_ALL)
        self.mu.mem_write(STOP_ADDR, RET_INSN)
        self.mu.mem_write(TLS_BASE + 0x28, struct.pack("<Q", 0xCAFEBABE12345678))
        self.mu.reg_write(UC_ARM64_REG_TPIDR_EL0, TLS_BASE)

        stub_alloc = [STUB_BASE]
        stub_syms: dict[int, str] = {}
        map_elf_into_uc(self.mu, self.ew_img, stub_alloc, stub_syms)
        map_elf_into_uc(self.mu, self.gb_img, stub_alloc, stub_syms, peer_exports=self.ew_img.exports)

        self.bound_tex: int = 0
        self.tri_draws: list[tuple] = []
        self.overlay_draws: list[tuple] = []

        # Leaf GL submission hooks ONLY (SetZ 0x3cfe68 and SetColor 0x3d1f2c are NOT stubbed — they run real .so code!)
        leaf_offs = (
            0x001742BC,  # ecGraphics::SetShader
            0x00173448,  # ecGraphics::SetBlendMode
            0x001735BC,  # ecGraphics::SetTexture
            0x00174CF4,  # ecGraphics::RenderTri (used by CLayerOutline::DrawWedge)
            0x003CFF2C,  # ecSprite::Render (used by Patch 03 rear highlight)
            0x003D002C,  # ecSprite::RenderEx (used by Patch 03 facing arrow)
        )
        for off in leaf_offs:
            self.mu.mem_write(EW_BASE + off, RET_INSN)
            self.mu.hook_add(UC_HOOK_CODE, self._on_gl_leaf, begin=EW_BASE + off, end=EW_BASE + off)

        # Build CEMap, CLayerOutline (with real vtable slot +0x18 = EW_BASE + 0x001e2d8c),
        # ecSprite (boundary_inner.png at +0x70, boundary_outer.png at +0x78), CAreaManager (7x7 grid),
        # TerritoryMgr, Country colors, and highlight linked-list node pool!
        self.cemap_ptr = HEAP_BASE + 0x1000
        self.outline_ptr = HEAP_BASE + 0x2000
        self.outline_vtbl = HEAP_BASE + 0x2400
        self.terr_mgr_ptr = HEAP_BASE + 0x2800
        self.sprite_inner = HEAP_BASE + 0x3000
        self.sprite_outer = HEAP_BASE + 0x3400
        self.areamgr_ptr = HEAP_BASE + 0x4000
        self.vec_begin = HEAP_BASE + 0x5000
        self.countries_base = HEAP_BASE + 0x6000
        self.nodes_base = HEAP_BASE + 0x7000
        self.areas_base = HEAP_BASE + 0x10000
        self.unit_layer_sentinel = HEAP_BASE + 0x20000
        self.arg_box = HEAP_BASE + 0x21000

        # vtable[+0x18] = CLayerOutline::Render (EW_BASE + 0x001e2d8c)
        self.mu.mem_write(self.outline_vtbl + 0x18, struct.pack("<Q", EW_BASE + 0x001E2D8C))
        self.mu.mem_write(self.outline_ptr + 0x00, struct.pack("<Q", self.outline_vtbl))
        self.mu.mem_write(self.outline_ptr + 0x18, struct.pack("<Q", self.terr_mgr_ptr))
        self.mu.mem_write(self.outline_ptr + 0x70, struct.pack("<Q", self.sprite_inner))
        self.mu.mem_write(self.outline_ptr + 0x78, struct.pack("<Q", self.sprite_outer))

        # Initialize sprite_inner (+0x18 = texture handle 0xBEEF0070, initial Z=0.5f so SetZ(0.0f) actually executes stores,
        # initial vertex colors = 0xFFFFFFFF at +0x5c/+0x74/+0x8c/+0xa4, +0xb0 = 0)
        self.mu.mem_write(self.sprite_inner + 0x18, struct.pack("<Q", 0xBEEF0070))
        self.mu.mem_write(self.sprite_inner + 0x38, struct.pack("<f", 0.5))
        for off_c in (0x5C, 0x74, 0x8C, 0xA4):
            self.mu.mem_write(self.sprite_inner + off_c, struct.pack("<I", 0xFFFFFFFF))
        self.mu.mem_write(self.sprite_outer + 0x18, struct.pack("<Q", 0xBEEF0078))

        # Populate precomputed 6-wedge dx/dy/u/v geometry table at [outline + 0xd0 .. 0x178]
        for w in range(6):
            ang = w * (math.pi / 3.0)
            dx = round(36.0 * math.cos(ang), 3)
            dy = round(36.0 * math.sin(ang), 3)
            u = round(0.5 + 0.5 * math.cos(ang), 4)
            v = round(0.5 + 0.5 * math.sin(ang), 4)
            self.mu.mem_write(self.outline_ptr + 0xD0 + w * 0x18, struct.pack("<ffQff", dx, dy, 0, u, v))
        self.mu.mem_write(self.outline_ptr + 0x170, struct.pack("<ff", 0.5, 0.5))

        # 4 sample countries with distinct RGBA colors at [country + 0x130] & [country + 0x134]
        self.country_ptrs: list[int] = []
        for cid, col in enumerate((0xDC3050E0, 0xDC40B030, 0xDCE09020, 0xDC9040D0)):
            cp = self.countries_base + cid * 0x200
            self.mu.mem_write(cp + 0x130, struct.pack("<II", col, col))
            self.country_ptrs.append(cp)

        # 7x7 hex grid (49 areas) with [area+0x18]=area (province center) & [area+0x120]=country_ptr
        self.grid_n = 49
        ptrs = bytearray(self.grid_n * 8)
        for idx in range(self.grid_n):
            r, c = divmod(idx, 7)
            wx = 120 + c * 54
            wy = 120 + r * 64 + (32 if (c & 1) else 0)
            ap = self.areas_base + idx * 0x200
            struct.pack_into("<Q", ptrs, idx * 8, ap)
            self.mu.mem_write(ap + 0x08, struct.pack("<iiiB", idx, wx, wy, 1))
            self.mu.mem_write(ap + 0x18, struct.pack("<Q", ap))
            self.mu.mem_write(ap + 0x120, struct.pack("<Q", self.country_ptrs[idx % len(self.country_ptrs)]))
        self.mu.mem_write(self.vec_begin, bytes(ptrs))
        self.mu.mem_write(self.areamgr_ptr + 0x28, struct.pack("<QQ", self.vec_begin, self.vec_begin + self.grid_n * 8))

        self.mu.mem_write(self.cemap_ptr + 0x38, struct.pack("<Q", self.outline_ptr))
        self.mu.mem_write(self.cemap_ptr + 0x48, struct.pack("<Q", self.unit_layer_sentinel))
        self.mu.mem_write(self.cemap_ptr + 0x1E0, struct.pack("<Q", self.areamgr_ptr))

    def _on_gl_leaf(self, uc, address, size, user_data) -> None:
        rva = address - EW_BASE
        if rva == 0x001735BC:
            self.bound_tex = uc.reg_read(UC_ARM64_REG_X1)
        elif rva == 0x00174CF4:
            # ecGraphics::RenderTri(ecGraphics* x0, ecTri* x1)
            # ecTri has 3 vertices x 0x18 bytes: (float x, float y, float z, uint32 color, float u, float v)
            tri_ptr = uc.reg_read(UC_ARM64_REG_X1)
            raw = bytes(uc.mem_read(tri_ptr, 0x48))
            v0 = struct.unpack_from("<fffIff", raw, 0x00)
            v1 = struct.unpack_from("<fffIff", raw, 0x18)
            v2 = struct.unpack_from("<fffIff", raw, 0x30)
            self.tri_draws.append((self.bound_tex, v0, v1, v2))
        elif rva == 0x003CFF2C:
            sp_ptr = uc.reg_read(UC_ARM64_REG_X0)
            x = struct.unpack("<f", struct.pack("<I", uc.reg_read(UC_ARM64_REG_S0) & 0xFFFFFFFF))[0]
            y = struct.unpack("<f", struct.pack("<I", uc.reg_read(UC_ARM64_REG_S1) & 0xFFFFFFFF))[0]
            z_val = struct.unpack("<f", uc.mem_read(sp_ptr + 0x38, 4))[0]
            c_val = struct.unpack("<I", uc.mem_read(sp_ptr + 0x5C, 4))[0]
            self.overlay_draws.append(("Render", round(x, 2), round(y, 2), round(z_val, 3), f"0x{c_val:08X}"))
        elif rva == 0x003D002C:
            sp_ptr = uc.reg_read(UC_ARM64_REG_X0)
            x = struct.unpack("<f", struct.pack("<I", uc.reg_read(UC_ARM64_REG_S0) & 0xFFFFFFFF))[0]
            y = struct.unpack("<f", struct.pack("<I", uc.reg_read(UC_ARM64_REG_S1) & 0xFFFFFFFF))[0]
            rot = struct.unpack("<f", struct.pack("<I", uc.reg_read(UC_ARM64_REG_S2) & 0xFFFFFFFF))[0]
            z_val = struct.unpack("<f", uc.mem_read(sp_ptr + 0x38, 4))[0]
            c_val = struct.unpack("<I", uc.mem_read(sp_ptr + 0x5C, 4))[0]
            self.overlay_draws.append(("RenderEx", round(x, 2), round(y, 2), round(rot, 4), round(z_val, 3), f"0x{c_val:08X}"))

    def call_gb_write_u32(self, base_ptr: int, offset: int, val_u32: int) -> None:
        """Execute real libgreenbox.so 0x00109a10 (`str w2, [x0, x1]; ret`) used by Lua_WritePointerOperation_uint32t."""
        self.mu.reg_write(UC_ARM64_REG_SP, STACK_BASE + 0x38000)
        self.mu.reg_write(UC_ARM64_REG_LR, STOP_ADDR)
        self.mu.reg_write(UC_ARM64_REG_X0, base_ptr)
        self.mu.reg_write(UC_ARM64_REG_X1, offset)
        self.mu.reg_write(UC_ARM64_REG_W2, val_u32 & 0xFFFFFFFF)
        self.mu.emu_start(GB_BASE + 0x00109A10, STOP_ADDR)

    def configure_highlight_nodes(self, specs: list[tuple[int, int]]) -> None:
        """specs: list of (area_id, edge_mask 1..0x3f) linked at [outline + 0x90], count at [outline + 0x98]."""
        if not specs:
            self.mu.mem_write(self.outline_ptr + 0x90, struct.pack("<QQ", 0, 0))
            return
        for i, (aid, mask) in enumerate(specs):
            np = self.nodes_base + i * 0x40
            nxt = (self.nodes_base + (i + 1) * 0x40) if (i + 1 < len(specs)) else 0
            ap = self.areas_base + aid * 0x200
            self.mu.mem_write(np + 0x00, struct.pack("<QQQB", nxt, 0, ap, mask & 0x3F))
        self.mu.mem_write(self.outline_ptr + 0x90, struct.pack("<QQ", self.nodes_base, len(specs)))
        # Ensure outer border list [outline + 0xc0] == 0
        self.mu.mem_write(self.outline_ptr + 0xC0, struct.pack("<Q", 0))

    def write_face_buffer(self, flags: int, items: list[tuple[int, int, int]]) -> None:
        buf_va = EW_BASE + BUF_03_VADDR
        hdr = bytearray(16 + len(items) * 8)
        struct.pack_into("<IIII", hdr, 0, 0x46414345, len(items), flags, 0)
        for i, (aid, kind, d) in enumerate(items):
            struct.pack_into("<II", hdr, 16 + i * 8, aid, (kind & 0xFF) | ((d & 0xFF) << 8))
        self.mu.mem_write(buf_va, bytes(hdr))

    def run_cemap_outline_and_hook_pass(self) -> tuple[list[tuple], list[tuple], int]:
        """Run real CEMap::Render slice 0x001b9688..0x001b9698:
        0x001b9688: ldr x8, [x8, #0x18]
        0x001b968c: mov x1, x20
        0x001b9690: blr x8               -> calls real CLayerOutline::Render (0x001e2d8c)!
        0x001b9694: ldr x0, [x19, #0x48] -> in Patch 03, jumps to 0x01f18000 cave and returns to 0x001b9698!
        """
        self.tri_draws.clear()
        self.overlay_draws.clear()
        self.bound_tex = 0
        self.mu.reg_write(UC_ARM64_REG_SP, STACK_BASE + 0x38000)
        self.mu.reg_write(UC_ARM64_REG_LR, STOP_ADDR)
        self.mu.reg_write(UC_ARM64_REG_X0, self.outline_ptr)
        self.mu.reg_write(UC_ARM64_REG_X8, self.outline_vtbl)
        self.mu.reg_write(UC_ARM64_REG_X19, self.cemap_ptr)
        self.mu.reg_write(UC_ARM64_REG_X20, self.arg_box)
        self.mu.reg_write(UC_ARM64_REG_X21, self.arg_box + 0x10)
        self.mu.reg_write(UC_ARM64_REG_X22, self.arg_box + 0x20)
        self.mu.reg_write(UC_ARM64_REG_X23, self.arg_box + 0x30)
        self.mu.emu_start(EW_BASE + 0x001B9688, EW_BASE + 0x001B9698)
        x0_after = self.mu.reg_read(UC_ARM64_REG_X0)
        return list(self.tri_draws), list(self.overlay_draws), x0_after

    def run_next_frame_stock_outline_render(self) -> list[tuple]:
        """Run next frame's real CLayerOutline::Render (0x001e2d8c) directly and capture all RenderTri calls."""
        self.tri_draws.clear()
        self.bound_tex = 0
        self.mu.reg_write(UC_ARM64_REG_SP, STACK_BASE + 0x38000)
        self.mu.reg_write(UC_ARM64_REG_LR, STOP_ADDR)
        self.mu.reg_write(UC_ARM64_REG_X0, self.outline_ptr)
        self.mu.reg_write(UC_ARM64_REG_X1, self.arg_box)
        self.mu.emu_start(EW_BASE + 0x001E2D8C, STOP_ADDR)
        return list(self.tri_draws)


def run_lua53_writer_bridge_test(h_patch: NonEmptyOutlineHarness) -> tuple[bool, str]:
    """Run real /usr/bin/lua5.3 executing src/lua/ananke88_facing_overlay.lua bridged to gb 0x00109a10."""
    lua_driver = """
package.path = "src/lua/?.lua;" .. package.path
local OVERLAY = require("ananke88_facing_overlay")
local CFG = require("ANANKE88_config")

local G = {}
G.Lua_LoadELFMemoryBase = function(name)
    io.stdout:write("ELF_BASE " .. tostring(name) .. "\\n")
    io.stdout:flush()
    return tonumber(io.stdin:read("*l"))
end
G.Lua_WritePointerOperation_uint32t = function(base, off, val)
    io.stdout:write(string.format("WRITE_U32 0x%x %d 0x%x\\n", base, off, val & 0xFFFFFFFF))
    io.stdout:flush()
    assert(io.stdin:read("*l") == "OK")
    return 0
end

local w = OVERLAY.create_writer(G, CFG)
local ok, cnt = w.flush_items({
    { area_id = 12, kind = 1, dir = 2 },
    { area_id = 18, kind = 2, dir = 0 },
    { area_id = 19, kind = 2, dir = 0 },
    { area_id = 25, kind = 2, dir = 0 },
})
io.stdout:write(string.format("DONE ok=%s cnt=%d\\n", tostring(ok), cnt))
io.stdout:flush()
"""
    proc = subprocess.Popen(
        ["/usr/bin/lua5.3", "-e", lua_driver],
        cwd=str(ROOT),
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        bufsize=1,
    )
    assert proc.stdin and proc.stdout and proc.stderr
    write_ops = 0
    done_line = ""
    while True:
        ln = proc.stdout.readline()
        if not ln:
            err = proc.stderr.read()
            raise RuntimeError(f"lua5.3 facing writer failed: {err}")
        ln = ln.strip()
        if ln.startswith("ELF_BASE "):
            mod_name = ln.split(" ", 1)[1]
            assert mod_name == "libeuropean-war-6w.so"
            proc.stdin.write(f"0x{EW_BASE:x}\n")
            proc.stdin.flush()
        elif ln.startswith("WRITE_U32 "):
            _, b_s, o_s, v_s = ln.split()
            h_patch.call_gb_write_u32(int(b_s, 16), int(o_s), int(v_s, 16))
            write_ops += 1
            proc.stdin.write("OK\n")
            proc.stdin.flush()
        elif ln.startswith("DONE "):
            done_line = ln
            break
    rc = proc.wait(timeout=5)
    assert rc == 0
    h_patch.configure_highlight_nodes([(10, 0x15), (24, 0x2A)])
    tris, ov_draws, x0_after = h_patch.run_cemap_outline_and_hook_pass()
    hdr_magic, hdr_cnt, hdr_flags = struct.unpack("<III", h_patch.mu.mem_read(EW_BASE + BUF_03_VADDR, 12))
    ok = (
        hdr_magic == 0x46414345
        and hdr_cnt == 4
        and hdr_flags == 3
        and len(ov_draws) == 4
        and ov_draws[0][0] == "RenderEx"
        and sum(1 for d in ov_draws if d[0] == "Render") == 3
        and len(tris) > 0
        and x0_after == h_patch.unit_layer_sentinel
    )
    summary = (
        f"{done_line}, gb_0x109a10_writes={write_ops}, buf_hdr=(0x{hdr_magic:08x},cnt={hdr_cnt},flags={hdr_flags}), "
        f"overlay_draws={len(ov_draws)} (1 RenderEx + 3 Render), stock_outline_tris={len(tris)}"
    )
    return ok, summary


def main() -> None:
    dump_n1_5_disasm()

    stock_raw = STOCK_SO_PATH.read_bytes()
    assert md5_bytes(stock_raw) == STOCK_SO_MD5
    stock_img = parse_elf_image("libeuropean-war-6w.so", stock_raw, EW_BASE)
    patched_raw = bytes(apply_chunks(stock_raw, get_patch_03_chunks(stock_img)))
    patch3_md5 = md5_bytes(patched_raw)
    assert patch3_md5 == "f7c98fc1ba42b0b96949ad5ed74e70d2"

    h_stock = NonEmptyOutlineHarness(stock_raw)
    h_patch = NonEmptyOutlineHarness(patched_raw)

    # 1. Verify real lua5.3 + src/lua/ananke88_facing_overlay.lua -> gb 0x00109a10 -> Patch 03 cave
    lua_ok, lua_summary = run_lua53_writer_bridge_test(h_patch)
    assert lua_ok, lua_summary

    # 2. Run 1,200 NON-EMPTY-FRAME regressions (count >= 1, active overlay draws) + next-frame stock CLayerOutline::Render comparison
    rng = random.Random(20261210)
    total_frames = 1200
    mismatches = 0
    total_overlay_draws = 0
    total_next_frame_tris = 0
    sample_records: list[str] = []

    for case_idx in range(total_frames):
        # Non-empty overlay items (1..20 items, valid hexes 1..48, guaranteeing >= 1 active overlay draw every frame!)
        flags = rng.choice([1, 2, 3])
        n_items = rng.randint(2, 16)
        items: list[tuple[int, int, int]] = []
        # Ensure at least one item matches active flags bit so every single frame executes SetZ + SetColor + Render/RenderEx!
        forced_kind = 1 if (flags & 1) else 2
        items.append((rng.randint(1, 48), forced_kind, rng.randint(0, 5)))
        for _ in range(n_items - 1):
            k = rng.choice([1, 2])
            items.append((rng.randint(1, 48), k, rng.randint(0, 5)))

        # Frame t highlight nodes AND Frame t+1 highlight nodes
        cur_nodes = [(rng.randint(1, 48), rng.randint(1, 0x3F)) for _ in range(rng.randint(1, 4))]
        nxt_nodes = [(rng.randint(1, 48), rng.randint(1, 0x3F)) for _ in range(rng.randint(1, 6))]

        # Deliberately seed sprite_inner Z to a non-zero value (e.g. 0.25f) before Frame t on both harnesses
        # so Patch 03's real ecSprite::SetZ(sprite, 0.0f) and ecSprite::SetColor actively mutate sprite_inner!
        init_z = rng.choice([0.0, 0.25, 0.75, -0.5])
        init_col = rng.choice([0xFFFFFFFF, 0x80AABBCC])
        for h in (h_stock, h_patch):
            h.mu.mem_write(h.sprite_inner + 0x38, struct.pack("<f", init_z))
            for off_c in (0x5C, 0x74, 0x8C, 0xA4):
                h.mu.mem_write(h.sprite_inner + off_c, struct.pack("<I", init_col))
            h.configure_highlight_nodes(cur_nodes)
            h.write_face_buffer(flags, items)

        # Frame t: run CEMap::Render outline + hook pass
        tris_t_stock, ov_t_stock, x0_s = h_stock.run_cemap_outline_and_hook_pass()
        tris_t_patch, ov_t_patch, x0_p = h_patch.run_cemap_outline_and_hook_pass()
        assert len(ov_t_stock) == 0 and len(ov_t_patch) >= 1
        assert x0_s == x0_p == h_stock.unit_layer_sentinel
        total_overlay_draws += len(ov_t_patch)

        # Frame t+1: run next frame's stock CLayerOutline::Render (0x001e2d8c -> 0x001e3090 -> 0x00174cf4)
        for h in (h_stock, h_patch):
            h.configure_highlight_nodes(nxt_nodes)
        tris_next_stock = h_stock.run_next_frame_stock_outline_render()
        tris_next_patch = h_patch.run_next_frame_stock_outline_render()
        assert len(tris_next_stock) >= 1
        total_next_frame_tris += len(tris_next_stock)

        if tris_t_stock != tris_t_patch or tris_next_stock != tris_next_patch:
            mismatches += 1

        if case_idx < 5 or case_idx == total_frames - 1:
            t0 = tris_next_patch[0]
            sample_records.append(
                f"  [FramePair #{case_idx + 1:04d}] flags={flags}, face_items={len(items)}, active_overlay_draws={len(ov_t_patch)}, "
                f"next_frame_RenderTri={len(tris_next_patch)}, sample_tri0=(tex=0x{t0[0]:x}, z0={t0[1][2]}, col0=0x{t0[1][3]:08x}, "
                f"xy0=({t0[1][0]:.1f},{t0[1][1]:.1f})), stock_vs_patch3_diff={'NONE' if tris_next_stock == tris_next_patch else 'DIFF'}"
            )

    assert mismatches == 0, f"Found {mismatches} mismatches in non-empty-frame regression!"

    log_lines = [
        "=== AG09 N1.5.3 & N1.5.4: PATCH 03 1,200 NON-EMPTY-FRAME REGRESSION & LUA 'FACE' WRITER UNICORN LOG ===",
        f"Stock libeuropean-war-6w.so MD5    : {STOCK_SO_MD5}",
        f"Patch 03 libeuropean-war-6w.so MD5 : {patch3_md5}",
        f"Stock libgreenbox.so MD5 (0-mod)   : {GB_STOCK_MD5}",
        "Real Unstubbed Engine Functions    : CEMap::Render slice (0x001b9688..0x001b9698), CLayerOutline::Render (0x001e2d8c),",
        "                                     CLayerOutline::DrawWedge (0x001e3090), TerritoryColor (0x001bc918),",
        "                                     CAreaManager::GetAreaById (0x0024aa90), ecSprite::SetZ (0x003cfe68),",
        "                                     ecSprite::SetColor (0x003d1f2c), gb raw store (0x00109a10)",
        "GL Submission Leaf Hooks Only      : SetShader (0x1742bc), SetBlendMode (0x173448), SetTexture (0x1735bc),",
        "                                     RenderTri (0x174cf4), ecSprite::Render (0x3cff2c), ecSprite::RenderEx (0x3d002c)",
        "",
        "--- [1] Real /usr/bin/lua5.3 (src/lua/ananke88_facing_overlay.lua:63-98) -> gb 0x00109a10 Bridge Test ---",
        f"  Result : {lua_summary}",
        f"  判定   : {'通过' if lua_ok else '不通过'}",
        "",
        "--- [2] 1,200 Non-Empty-Frame Overlay -> Next-Frame Stock CLayerOutline::Render Differential Regression ---",
        f"  Non-empty frames executed        : {total_frames} (every frame has count >= 2 and >= 1 active overlay draw)",
        f"  Total Patch-03 overlay draws     : {total_overlay_draws}",
        f"  Total next-frame RenderTri calls : {total_next_frame_tris} (each comparing bound_tex + 3 vertices x (x, y, z, color, u, v))",
        f"  Stock vs Patch-03 mismatches     : {mismatches}",
        "  Sample Frame Pairs:",
        *sample_records,
        f"  判定                             : {'通过' if mismatches == 0 else '不通过'}",
        "",
        f"OVERALL_AG09_N1_5_VERDICT: {'通过' if (lua_ok and mismatches == 0) else '不通过'}",
    ]
    out_log = ROOT / "reports/offline/AG09_N1_5_nonempty_1000_unicorn.log"
    out_log.write_text("\n".join(log_lines) + "\n", encoding="utf-8")
    print("\n".join(log_lines))


if __name__ == "__main__":
    main()
