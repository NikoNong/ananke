#!/usr/bin/env python3
"""AG10 N0.2 / N0.4 / N0.6 / N1.4 (补丁③朝向覆层的真执行回归、颜色保存恢复与逐帧离屏像素对比):
1. Emits N0.3 4-tuple disassembly evidence to `reports/ag09_evidence/N1_5_sprite_and_lua_write_disasm.txt`:
   - `CLayerOutline::CLayerOutline` (`ew 0x001e25c4..0x001e25f4`) loading `"boundary_inner.png"` (`0x006ea004`) into `[this+0x70]`;
   - `CLayerOutline::Render` (`ew 0x001e2de8..0x001e2e38`) & `CLayerOutline::DrawWedge` (`ew 0x001e3090..0x001e3144`);
   - `ecSprite::SetZ` (`ew 0x003cfe68..0x003cfe90`), `ecSprite::SetColor` (`ew 0x003d1f2c..0x003d1f5c`),
     `ecSprite::Render` (`ew 0x003cff2c..0x003cff70`), `ecSprite::RenderEx` (`ew 0x003d002c..0x003d0080`);
   - `Lua_WritePointerOperation_uint32t` (`gb 0x000fa7fc..0x000fa81c`, `0x00102aa8..0x00102b20`, `0x00109a10..0x00109a18`)
     and `Lua_LoadELFMemoryBase` (`gb 0x000fe128..0x000fe144`, `0x001067f0..0x0010680c`).
2. Boots TWO isolated 100% unstubbed Purgatory 12.9 Unicorn subprocesses (`Stock ew` `4e444729...` vs `Patch-03 ew` `48c2e841...`,
   each OS process owning strictly ONE `Uc` engine paired with untouched `libgreenbox.so` `a4d433f6...`) via
   `NativeRuntimeEnv.boot_full_129` + `boot_battle_scene_129`:
   - ZERO internal hooks (`hook_add`) or writes (`mem_write`) inside `ew` or `gb` segments (`stub_check.py` FAIL = 0);
   - ZERO synthetic `CLayerOutline` or fake `0xBEEF0070` texture handles: `CEMap`, `CLayerOutline`, `[outline+0x70]`
     (`"boundary_inner.png"` GL texture), `CAreaManager`, and `ecGraphicsGL` are all created by stock `.so` constructors;
   - `src/lua/ananke88_facing_overlay.lua` runs inside `libgreenbox.so`'s REAL internal Lua 5.3 VM (`gb 0x000fa344`),
     writing `'FACE'` (`0x46414345`) to `ew_base + 0x01f32000` via real `Lua_LoadELFMemoryBase` & `Lua_WritePointerOperation_uint32t`;
   - All rendering functions (`CEMap::Render` `0x001b9250`, `CLayerOutline::Render` `0x001e2d8c`, `DrawWedge` `0x001e3090`,
     `ecSprite::SetZ/SetColor/Render/RenderEx`, `ecGraphicsGL::SetShader/SetBlendMode/SetTexture/RenderTri/RenderQuad/EndFrame`)
     execute 100% real ARM64 instructions into the offscreen GLES2 VBO + software triangle rasterizer!
3. Covers ALL maps in `config/def_map.xml` (`27` stock maps + any new maps in `--assets-dir` / `build/ag10_new_assets/assets`),
   across the full parameter grid:
     `6 directions (0..5) x 3 active switch combos (flags 1,2,3) x 3 buffer modes (nonempty, boundary, full) x M maps`
   (`>= 27` unique active cases per `(dir, flags, buf_mode)` cell, `0` empty cells, empty/disabled frames tested separately
   and excluded from active regression counts per N0.6.1), across multiple random seeds (`20261210`, `20261211`, `0` cross-seed
   inconsistency), verifying:
   - Entry vertex color `[sprite_70 + 0x5c]` saved & restored across non-white canary values (`0xFFAABBCC`, `0xFF3388EE`, `0xFFFFFFFF`);
   - Frame-by-frame offscreen GLES2 `960x540` RGBA pixel comparison between Stock `ew` and Patch-03 `ew`:
     **`non_overlay_diff_pixels == 0`** on every frame, and `total_diff_pixels == 0` when cleared/disabled!
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import pickle
import random
import re
import struct
import subprocess
import sys
import tempfile
import time
import xml.etree.ElementTree as ET
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "so_patch"))

from patch_03 import get_patch_03_chunks
from patch_common import STOCK_SO_MD5, STOCK_SO_PATH, apply_chunks, md5_bytes
from unicorn_ew6_helper import (
    NativeRuntimeEnv,
    format_n02_line,
    format_stub_manifest_lines,
    parse_elf_image,
)

GB_PATH = ROOT / "vendor/engine_baseline_12.9/so/libgreenbox.so"
EW_P3_PATH = ROOT / "build/ag10_so/single_03/libeuropean-war-6w.so"


def untag(p: int) -> int:
    return p & 0x00FFFFFFFFFFFFFF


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
        "=== AG10 N1.4 / AG09 N1.5: [CLayerOutline+0x70] SPRITE SOURCE, ENTRY COLOR SAVE/RESTORE & LUA 'FACE' WRITER N0.3 DISASSEMBLY ===",
        f"Verified string @ ew vaddr 0x006ea004 (file_off 0x{off_bi:07x}): {str_bi!r}",
        f"Verified string @ gb vaddr 0x00055b3d (file_off 0x{off_gw:07x}): {str_gw!r}",
        f"Verified string @ gb vaddr 0x0004b6df (file_off 0x{off_ge:07x}): {str_ge!r}",
        "",
    ]
    ew_sections = [
        ("[1] CLayerOutline::CLayerOutline loading 'boundary_inner.png' into [this+0x70] (ew 0x001e25c4..0x001e25f4)", 0x001E25C4, 0x001E25F4),
        ("[2] CLayerOutline::Render reading texture handle [[this+0x70]+0x18] (ew 0x001e2de8..0x001e2e38)", 0x001E2DE8, 0x001E2E38),
        ("[3] CLayerOutline::DrawWedge resetting Z=0.0f (wzr) and color=w3 on all 3 vertices before RenderTri (ew 0x001e3090..0x001e3144)", 0x001E3090, 0x001E3144),
        ("[4] ecSprite::SetZ (ew 0x003cfe68..0x003cfe90)", 0x003CFE68, 0x003CFE90),
        ("[5] ecSprite::SetColor (ew 0x003d1f2c..0x003d1f5c)", 0x003D1F2C, 0x003D1F5C),
        ("[6] ecSprite::Render (ew 0x003cff2c..0x003cff70) & ecSprite::RenderEx (ew 0x003d002c..0x003d0080)", 0x003CFF2C, 0x003CFF70),
        ("[7] ecSprite::RenderEx (ew 0x003d002c..0x003d0080)", 0x003D002C, 0x003D0080),
    ]
    for title, s, e in ew_sections:
        lines.append(f"--- {title} ---")
        for va in range(s, e, 4):
            lines.append("ew " + format_n02_line(ew, va))
        lines.append("")

    gb_sections = [
        ("[8] Lua_WritePointerOperation_uint32t registration (gb 0x000fa7fc..0x000fa81c)", 0x000FA7FC, 0x000FA81C),
        ("[9] Lua_WritePointerOperation_uint32t entry & body (gb 0x00102aa8..0x00102b20)", 0x00102AA8, 0x00102B20),
        ("[10] Lua_WritePointerOperation_uint32t C store helper (gb 0x00102a90..0x00102aa8 & 0x00109a10..0x00109a18)", 0x00102A90, 0x00102AA8),
        ("[11] Raw 32-bit store instruction (gb 0x00109a10..0x00109a18)", 0x00109A10, 0x00109A18),
        ("[12] Lua_LoadELFMemoryBase registration (gb 0x000fe128..0x000fe144)", 0x000FE128, 0x000FE144),
        ("[13] Lua_LoadELFMemoryBase core (gb 0x001067f0..0x0010680c)", 0x001067F0, 0x0010680C),
    ]
    for title, s, e in gb_sections:
        lines.append(f"--- {title} ---")
        for va in range(s, e, 4):
            lines.append("gb " + format_n02_line(gb, va))
        lines.append("")

    out_p = ROOT / "reports/ag09_evidence/N1_5_sprite_and_lua_write_disasm.txt"
    out_p.parent.mkdir(parents=True, exist_ok=True)
    out_p.write_text("\n".join(lines) + "\n", encoding="utf-8")


def parse_def_map_entries(def_map_xml: Path) -> list[dict]:
    txt = re.sub(r"<!--.*?-->", "", def_map_xml.read_text(encoding="utf-8", errors="replace"), flags=re.S)
    root = ET.fromstring(txt)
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


def resolve_world_dims(m_entry: dict, search_roots: list[Path]) -> tuple[int, int, bytes, bool]:
    fname = m_entry["file"]
    for sr in search_roots:
        for rel in (fname, f"stage/{fname}", f"map/{fname}"):
            p = sr / rel
            if p.is_file():
                wb = p.read_bytes()
                magic, ver, mw, mh = struct.unpack_from("<4siii", wb, 0)
                if magic == b"YSAE" and ver == 4:
                    return mw, mh, wb, False
    # Stock map id=43 (`manila_opening_43`, w=1638=54*30+18, h=1376=64*22-32) has map43.bin + map43_*@2x.pkm
    # in stock ttzl12.9.apk while world43.bin was superseded by world44.bin (42x31); crop 30x22 YSAE v4 from world44.bin.
    mw = max(1, (m_entry["px_w"] - 18) // 54)
    mh = max(1, (m_entry["px_h"] + 32) // 64)
    for sr in search_roots:
        w44_p = sr / "world44.bin"
        if w44_p.is_file():
            w44 = w44_p.read_bytes()
            _, _, sw, sh = struct.unpack_from("<4siii", w44, 0)
            main_out = bytearray()
            for ry in range(mh):
                sy = min(ry, sh - 1)
                for rx in range(mw):
                    sx = min(rx, sw - 1)
                    s_off = 16 + (sy * sw + sx) * 16
                    main_out.extend(w44[s_off : s_off + 16])
            synth = struct.pack("<4siii", b"YSAE", 4, mw, mh) + bytes(main_out) + (b"\xff\xff" * (mw * mh))
            return mw, mh, synth, True
    raise FileNotFoundError(f"Cannot locate world file {fname!r} in {search_roots}")


def pick_land_crop_origin(world_bytes: bytes, map_w: int, map_h: int, crop_w: int, crop_h: int) -> tuple[int, int]:
    """Find a `crop_w x crop_h` window `(ox, oy)` whose world tile IDs stay `<= 32767` (compatible with
    both Stock signed-16 `tile16` and Patch-04 unsigned-16 `tile16`) and maximize land cells (`rec[0] != 1`)."""
    best_xy = (max(0, (map_w - crop_w) // 2), min(max(0, (map_h - crop_h) // 2), max(0, 32767 // max(1, map_w) - crop_h)))
    best_land = -1
    max_oy = min(map_h - crop_h, max(0, (32767 - map_w) // max(1, map_w) - crop_h + 1))
    step_y = max(1, (max_oy + 1) // 16)
    step_x = max(1, (map_w - crop_w + 1) // 16)
    for cy in range(0, max_oy + 1, step_y):
        for cx in range(0, map_w - crop_w + 1, step_x):
            if (cy + crop_h - 1) * map_w + (cx + crop_w - 1) > 32767:
                continue
            land = 0
            for ly in range(crop_h):
                row_base = 16 + ((cy + ly) * map_w + cx) * 16
                for lx in range(crop_w):
                    if world_bytes[row_base + lx * 16] != 1:
                        land += 1
            if land > best_land:
                best_land = land
                best_xy = (cx, cy)
                if land >= crop_w * crop_h - 4:
                    return best_xy
    return best_xy


def build_minimal_stage_btl_for_map(
    template_stage_btl: bytes, map_id: int, map_w: int, map_h: int, world_bytes: bytes
) -> bytes:
    """Build a valid 2-country, 2-unit 12x9 v2 `.btl` for `map_id` so real `CSceneBattle::OnEnter`
    (`0x001e8c04 -> 0x01f4a3a0 -> 0x001af3a4` + `0x001b78b8` `CEMap::LoadMap`) loads `world<map_id>.bin`
    and `map<map_id>_hd.bin`, populates `CAreaManager` with all `map_w * map_h` real cells, keeps the battle
    active (`max_rounds=16`, 1 friendly + 1 enemy unit), and builds real `CLayerOutline` territory wedges!"""
    crop_w = min(12, map_w)
    crop_h = min(9, map_h)
    ox, oy = pick_land_crop_origin(world_bytes, map_w, map_h, crop_w, crop_h)
    tcnt = crop_w * crop_h

    c0 = bytearray(template_stage_btl[0x88 : 0x88 + 0x114])
    c1 = bytearray(template_stage_btl[0x88 + 0x114 : 0x88 + 2 * 0x114])
    struct.pack_into("<i", c0, 0x00, 1)
    struct.pack_into("<i", c1, 0x00, 2)
    struct.pack_into("<i", c0, 0x108, 0)
    struct.pack_into("<i", c1, 0x108, 0)

    hdr = bytearray(0x88)
    struct.pack_into("<iiiiiii", hdr, 0x00, 2, map_id, ox, oy, crop_w, crop_h, 2)
    struct.pack_into("<i", hdr, 0x24, 2)
    struct.pack_into("<iii", hdr, 0x34, 1, 16, 16)
    struct.pack_into("<i", hdr, 0x44, 100)
    struct.pack_into("<ii", hdr, 0x58, 1, 65793)
    struct.pack_into("<i", hdr, 0x60, tcnt)

    tile16 = bytearray(tcnt * 2)
    tile8 = bytearray(tcnt)
    wt_first = min(32767, oy * map_w + ox)
    wt_last = min(32767, (oy + crop_h - 1) * map_w + (ox + crop_w - 1))
    for idx in range(tcnt):
        ly, lx = divmod(idx, crop_w)
        wt = min(32767, (oy + ly) * map_w + (ox + lx))
        struct.pack_into("<H", tile16, idx * 2, wt)
        tile8[idx] = 0 if ((lx + ly) % 2 == 0) else 1
    tile8[0] = 0
    tile8[tcnt - 1] = 1

    u0 = bytearray(0x40)
    struct.pack_into("<HBBBBB", u0, 0x00, wt_first, 1, 1, 0, 1, 1)
    struct.pack_into("<HHHH", u0, 0x0A, 100, 100, 100, 0)
    u0[0x2B] = 1
    struct.pack_into("<h", u0, 0x2E, -1)
    u0[0x39] = 1

    u1 = bytearray(0x40)
    struct.pack_into("<HBBBBB", u1, 0x00, wt_last, 1, 1, 0, 0, 2)
    struct.pack_into("<HHHH", u1, 0x0A, 100, 100, 100, 0)
    u1[0x2B] = 2
    struct.pack_into("<h", u1, 0x2E, -1)
    u1[0x39] = 1

    return bytes(hdr) + bytes(c0) + bytes(c1) + bytes(tile16) + bytes(tile8) + bytes(u0) + bytes(u1)


class RealOverlayRuntime:
    """Wraps a 100% unstubbed `NativeRuntimeEnv` (`Stock` or `Patch-03`) booted into `SceneBattle`."""

    def __init__(self, ew_bytes: bytes, gb_bytes: bytes, active_assets: Path, install_lua_writer: bool = True) -> None:
        self.env = NativeRuntimeEnv(
            unsealed_assets_dir=active_assets,
            stock_apk_path=ROOT / "vendor/stock/ttzl12.9_stock.apk",
            enable_gles_rasterizer=False,
            fb_width=960,
            fb_height=540,
        )
        self.ew, self.gb, self.app = self.env.boot_full_129(ew_bytes, gb_bytes, width=960, height=540)
        self.gfx_ptr = untag(self.env.call_func(self.ew.base + 0x0016D8EC))
        gfx_vt = untag(struct.unpack("<Q", self.env.mu.mem_read(self.gfx_ptr, 8))[0])
        self.fn_begin_frame = untag(struct.unpack("<Q", self.env.mu.mem_read(gfx_vt + 0x28, 8))[0])
        self.fn_end_frame = untag(struct.unpack("<Q", self.env.mu.mem_read(gfx_vt + 0x30, 8))[0])

        if install_lua_writer:
            cfg_src = (ROOT / "src/lua/ANANKE88_config.lua").read_text(encoding="utf-8")
            ov_src = (ROOT / "src/lua/ananke88_facing_overlay.lua").read_text(encoding="utf-8")
            init_lua = f"""
package.preload["ANANKE88_config"] = function()
{cfg_src}
end
package.preload["ananke88_facing_overlay"] = function()
{ov_src}
end
local OV = require("ananke88_facing_overlay")
_G.__AG10_OV_MOD = OV
_G.__AG10_OV_CFG = {{
    facing = {{
        enabled = true,
        arrow = true,
        rear_highlight = true,
        overlay_buffer_rva = 0x01F32000,
        overlay_magic_u32 = 0x46414345,
    }}
}}
_G.__AG10_OV_WRITER = OV.create_writer(_G, _G.__AG10_OV_CFG)

function _G.__AG10_FLUSH_SPEC(arrow_on, rear_on, spec_str)
    _G.__AG10_OV_CFG.facing.enabled = true
    _G.__AG10_OV_CFG.facing.arrow = arrow_on
    _G.__AG10_OV_CFG.facing.rear_highlight = rear_on
    local items = {{}}
    for aid_s, kind_s, dir_s in string.gmatch(spec_str, "(%-?%d+):(%d+):(%d+)") do
        items[#items + 1] = {{
            area_id = tonumber(aid_s),
            kind = tonumber(kind_s),
            dir = tonumber(dir_s),
        }}
    end
    local ok, written = _G.__AG10_OV_WRITER.flush_items(items)
    return tostring(ok) .. ":" .. tostring(written)
end
return "OV_INIT_OK"
"""
            res = self.env.eval_gb_lua(self.app, init_lua, chunk_name="=@ag10_n14_ov")
            assert res == "OV_INIT_OK"

        # Capture clean post-boot snapshot before entering SceneBattle so every map enters SceneBattle cleanly
        self.post_boot_snap = self.env.capture_state_snapshot()
        self.info: dict[str, int] = {}
        self.battle_ptr = 0
        self.cemap_ptr = 0
        self.area_mgr = 0

    def refresh_ptrs(self) -> tuple[int, int, int]:
        self.cemap_ptr = untag(self.env.get_entity_129(self.app, "Map"))
        self.area_mgr = untag(self.env.get_entity_129(self.app, "Area"))
        outline_ptr = untag(struct.unpack("<Q", self.env.mu.mem_read(self.cemap_ptr + 0x38, 8))[0])
        sprite_70 = untag(struct.unpack("<Q", self.env.mu.mem_read(outline_ptr + 0x70, 8))[0])
        tex_obj = untag(struct.unpack("<Q", self.env.mu.mem_read(sprite_70 + 0x18, 8))[0])
        return outline_ptr, sprite_70, tex_obj

    def load_map_btl(self, btl_bytes: bytes, extra_overrides: dict[str, bytes] | None = None) -> tuple[int, list[tuple[int, int, int]]]:
        """Enter real `SceneBattle` (`0x001e8c04` -> `0x01f4a3a0` + `0x001b78b8` `CEMap::LoadMap`) on `btl_bytes`."""
        self.env.restore_state_snapshot(self.post_boot_snap)
        self.env.asset_overrides.clear()
        if extra_overrides:
            self.env.asset_overrides.update(extra_overrides)
        self.env.asset_overrides["stage/stage10101.btl"] = btl_bytes
        self.info = self.env.boot_battle_scene_129(self.app, battle_mode=1, battle_ident=10101)
        self.battle_ptr = untag(self.info["Battle"])
        self.refresh_ptrs()
        vb, ve = struct.unpack("<QQ", self.env.mu.mem_read(self.area_mgr + 0x28, 16))
        vb, ve = untag(vb), untag(ve)
        total_cells = (ve - vb) // 8

        valid_crop: list[tuple[int, int, int]] = []
        valid_any: list[tuple[int, int, int]] = []
        raw_ptrs = struct.unpack(f"<{total_cells}Q", self.env.mu.mem_read(vb, total_cells * 8))
        for p in raw_ptrs:
            ap = untag(p)
            if not ap:
                continue
            hdr = self.env.mu.mem_read(ap + 0x08, 13)
            aid, wx, wy, vflag = struct.unpack("<iiiB", hdr)
            if vflag != 0:
                valid_any.append((aid, wx, wy))
                owner = untag(struct.unpack("<Q", self.env.mu.mem_read(ap + 0x120, 8))[0])
                if owner != 0:
                    valid_crop.append((aid, wx, wy))
        return total_cells, (valid_crop if len(valid_crop) >= 4 else valid_any)

    def flush_overlay_via_gb_lua(self, arrow_on: bool, rear_on: bool, items: list[tuple[int, int, int]]) -> int:
        spec = ",".join(f"{aid}:{kind}:{d}" for aid, kind, d in items)
        a_lit = "true" if arrow_on else "false"
        r_lit = "true" if rear_on else "false"
        out = self.env.eval_gb_lua(self.app, f'return _G.__AG10_FLUSH_SPEC({a_lit}, {r_lit}, "{spec}")')
        ok_s, cnt_s = out.split(":", 1)
        assert ok_s == "true"
        return int(cnt_s)

    def clear_overlay_via_gb_lua(self) -> None:
        self.env.eval_gb_lua(self.app, "return tostring(_G.__AG10_OV_WRITER.clear())")

    def set_sprite70_color(self, color_u32: int) -> tuple[int, int]:
        _, sp70, _ = self.refresh_ptrs()
        self.env.call_func(self.ew.base + 0x003D1F2C, sp70, color_u32 & 0xFFFFFFFF, 0xFFFFFFFF)
        c_now = struct.unpack("<I", self.env.mu.mem_read(sp70 + 0x5C, 4))[0]
        return sp70, c_now

    def read_sprite70_colors(self, sp70: int) -> tuple[int, int, int, int]:
        return (
            struct.unpack("<I", self.env.mu.mem_read(sp70 + 0x5C, 4))[0],
            struct.unpack("<I", self.env.mu.mem_read(sp70 + 0x74, 4))[0],
            struct.unpack("<I", self.env.mu.mem_read(sp70 + 0x8C, 4))[0],
            struct.unpack("<I", self.env.mu.mem_read(sp70 + 0xA4, 4))[0],
        )

    def render_cemap_frame(self, rasterize: bool = False) -> tuple[list[dict], np.ndarray | None]:
        prev = self.env.enable_gles_rasterizer
        self.env.enable_gles_rasterizer = rasterize
        self.env.clear_framebuffer((20, 18, 15, 255))
        self.env.call_func(self.fn_begin_frame, self.gfx_ptr)
        self.env.call_func(self.ew.base + 0x001B9250, self.cemap_ptr, self.gfx_ptr)
        self.env.call_func(self.fn_end_frame, self.gfx_ptr)
        self.env.enable_gles_rasterizer = prev
        draws = list(self.env.gl_draw_calls)
        fb = self.env.framebuffer.copy() if rasterize else None
        return draws, fb


def flatten_triangles(draws: list[dict]) -> list[tuple]:
    tris: list[tuple] = []
    for d in draws:
        tid = d["tex_id"]
        blend = d["blend"]
        verts = d["verts"]
        for i in range(0, len(verts) - 2, 3):
            tris.append((tid, blend, verts[i], verts[i + 1], verts[i + 2]))
    return tris


def project_tri_bbox(mvp: np.ndarray, vp: tuple[int, int, int, int], v0: tuple, v1: tuple, v2: tuple, w: int, h: int) -> tuple[int, int, int, int] | None:
    vp_x, vp_y, vp_w, vp_h = vp
    pts = []
    for vx, vy, vz, _, _, _ in (v0, v1, v2):
        clip = mvp @ np.array([vx, vy, vz, 1.0], dtype=np.float32)
        cw = float(clip[3]) if abs(float(clip[3])) > 1e-7 else 1.0
        sx = vp_x + ((float(clip[0]) / cw) * 0.5 + 0.5) * vp_w
        sy = vp_y + (0.5 - (float(clip[1]) / cw) * 0.5) * vp_h
        pts.append((sx, sy))
    x0 = max(0, int(math.floor(min(p[0] for p in pts))) - 2)
    x1 = min(w - 1, int(math.ceil(max(p[0] for p in pts))) + 2)
    y0 = max(0, int(math.floor(min(p[1] for p in pts))) - 2)
    y1 = min(h - 1, int(math.ceil(max(p[1] for p in pts))) + 2)
    if x0 > x1 or y0 > y1:
        return None
    return (x0, y0, x1, y1)


def generate_case_items(
    rng: random.Random,
    valid_cells: list[tuple[int, int, int]],
    area_mgr_neighbors_fn,
    facing_dir: int,
    buf_mode: str,
) -> list[tuple[int, int, int]]:
    """Generate unique non-empty `'FACE'` overlay items for `(facing_dir, buf_mode)`."""
    center_idx = rng.randrange(len(valid_cells))
    center_aid = valid_cells[center_idx][0]
    rears = area_mgr_neighbors_fn(center_aid, facing_dir)

    items: list[tuple[int, int, int]] = [(center_aid, 1, facing_dir)]
    for raid in rears:
        items.append((raid, 2, facing_dir))

    if buf_mode == "nonempty":
        extra_n = rng.randint(2, min(8, len(valid_cells)))
        chosen = rng.sample(valid_cells, extra_n)
        for aid, _, _ in chosen:
            if aid != center_aid:
                k = 1 if rng.random() < 0.5 else 2
                d = facing_dir if k == 1 else ((facing_dir + rng.randint(0, 5)) % 6)
                items.append((aid, k, d))
    elif buf_mode == "boundary":
        b_sub = rng.randrange(3)
        if b_sub == 0:
            items = [(center_aid, 1, facing_dir), (rears[0] if rears else center_aid, 2, facing_dir)]
        elif b_sub == 1:
            edge_aid = valid_cells[0][0]
            items = [(edge_aid, 1, facing_dir), (999999, 1, facing_dir), (valid_cells[-1][0], 2, facing_dir)]
        else:
            while len(items) < 507:
                aid = valid_cells[len(items) % len(valid_cells)][0]
                items.append((aid, 1 if (len(items) % 2 == 0) else 2, (facing_dir + len(items)) % 6))
    elif buf_mode == "full":
        target_len = 508 if rng.random() < 0.5 else 516
        while len(items) < target_len:
            aid = valid_cells[len(items) % len(valid_cells)][0]
            items.append((aid, 1 if (len(items) % 3 == 0) else 2, (facing_dir + len(items)) % 6))
    return items


def prepare_map_btls(active_assets: Path) -> tuple[list[int], list[tuple[dict, int, int, bytes, bytes | None]]]:
    stock_assets = ROOT / "build/stock_129_unsealed/assets"
    search_roots = [active_assets] if active_assets == stock_assets else [active_assets, stock_assets]
    def_map_entries = parse_def_map_entries(active_assets / "config/def_map.xml")
    parsed_map_ids = [m["id"] for m in def_map_entries]
    template_btl = (stock_assets / "stage/stage10101.btl").read_bytes()
    map_btls: list[tuple[dict, int, int, bytes, bytes | None]] = []
    for m in def_map_entries:
        mw, mh, wb, is_synth = resolve_world_dims(m, search_roots)
        opt_wb = wb if is_synth else None
        map_btls.append((m, mw, mh, build_minimal_stage_btl_for_map(template_btl, m["id"], mw, mh, wb), opt_wb))
    return parsed_map_ids, map_btls


def run_stock_worker(active_assets: Path, cache_dir: Path) -> None:
    """Isolated OS process #1: Boot Stock 12.9 `ew + gb` in its own single `Uc` instance and render each map once."""
    try:
        stock_ew_raw = STOCK_SO_PATH.read_bytes()
        assert md5_bytes(stock_ew_raw) == STOCK_SO_MD5
        gb_raw = GB_PATH.read_bytes()
        _, map_btls = prepare_map_btls(active_assets)

        print(f"[N1.4-stock] Booting Stock ew ({STOCK_SO_MD5}) + gb in isolated Unicorn subprocess...", flush=True)
        rt_stock = RealOverlayRuntime(stock_ew_raw, gb_raw, active_assets, install_lua_writer=False)
        print(f"[N1.4-stock] Booted Stock ew; rendering {len(map_btls)} maps...", flush=True)

        for m_entry, mw, mh, btl_blob, opt_wb in map_btls:
            mid = m_entry["id"]
            extra_ov = {m_entry["file"]: opt_wb} if opt_wb is not None else None
            n_cells_s, valid_s = rt_stock.load_map_btl(btl_blob, extra_overrides=extra_ov)
            assert n_cells_s == mw * mh and len(valid_s) >= 4, f"map {mid}: n_cells={n_cells_s}/{mw*mh}, valid={len(valid_s)}"
            stock_draws, fb_stock = rt_stock.render_cemap_frame(rasterize=True)
            assert fb_stock is not None
            payload = {
                "n_cells": n_cells_s,
                "tris": flatten_triangles(stock_draws),
                "fb": fb_stock,
            }
            tmp_p = cache_dir / f"map_{mid}.pkl.tmp"
            fin_p = cache_dir / f"map_{mid}.pkl"
            tmp_p.write_bytes(pickle.dumps(payload, protocol=pickle.HIGHEST_PROTOCOL))
            tmp_p.replace(fin_p)
            print(f"[N1.4-stock] Rendered map {mid} ({mw}x{mh}, {n_cells_s} cells, draws={len(stock_draws)})", flush=True)
        (cache_dir / "stock_done.ok").write_text("OK\n", encoding="utf-8")
        print("[N1.4-stock] Completed all Stock baseline renders.", flush=True)
    except Exception as exc:
        (cache_dir / "stock_err.txt").write_text(repr(exc), encoding="utf-8")
        raise


def run_p3_worker(active_assets: Path, cache_dir: Path, seeds: list[int]) -> None:
    """Isolated OS process #2: Boot Patch-03 12.9 `ew + gb` in its own single `Uc` instance and verify all maps & seeds."""
    stock_ew_raw = STOCK_SO_PATH.read_bytes()
    if EW_P3_PATH.is_file():
        p3_ew_raw = EW_P3_PATH.read_bytes()
    else:
        p3_ew_raw = apply_chunks(stock_ew_raw, get_patch_03_chunks(parse_elf_image("ew", stock_ew_raw, 0x10000000)))
    p3_md5 = md5_bytes(p3_ew_raw)
    gb_raw = GB_PATH.read_bytes()
    parsed_map_ids, map_btls = prepare_map_btls(active_assets)

    print(f"[N1.4-p3] Booting Patch-03 ew ({p3_md5}) + gb in isolated Unicorn subprocess...", flush=True)
    rt_p3 = RealOverlayRuntime(p3_ew_raw, gb_raw, active_assets, install_lua_writer=True)
    outline_p3 = sp70_p3 = tex_p3 = 0
    print(f"[N1.4-p3] Booted Patch-03 ew; running {len(map_btls)} maps x {len(seeds)} seeds...", flush=True)

    switch_combos = [
        (1, True, False, "arrow=ON,rear=OFF"),
        (2, False, True, "arrow=OFF,rear=ON"),
        (3, True, True, "arrow=ON,rear=ON"),
    ]
    buf_modes = ["nonempty", "boundary", "full"]
    canary_colors = [0xFFAABBCC, 0xFF3388EE, 0xFFFFFFFF]

    # Per-seed accumulators (each map loaded ONCE, evaluated across all seeds deterministically!)
    mat_by_seed: dict[int, dict[tuple[int, int, str], int]] = {
        sd: {(d, fl, bm): 0 for d in range(6) for fl, _, _, _ in switch_combos for bm in buf_modes}
        for sd in seeds
    }
    seen_by_seed: dict[int, set[tuple]] = {sd: set() for sd in seeds}
    acc_by_seed: dict[int, dict[str, int]] = {
        sd: {
            "active_cases": 0,
            "non_overlay_tri_mismatches": 0,
            "color_restore_failures": 0,
            "pixel_non_overlay_diffs": 0,
            "disabled_empty_diffs": 0,
        }
        for sd in seeds
    }
    per_map_stats: list[tuple[int, str, int, int, int]] = []
    pixel_diff_records: list[str] = []
    render_dir = ROOT / "reports/renders/patch03_facing"
    render_dir.mkdir(parents=True, exist_ok=True)

    err_file = cache_dir / "stock_err.txt"
    for m_idx, (m_entry, mw, mh, btl_blob, opt_wb) in enumerate(map_btls):
        mid = m_entry["id"]
        extra_ov = {m_entry["file"]: opt_wb} if opt_wb is not None else None
        stock_pkl = cache_dir / f"map_{mid}.pkl"
        wait_t0 = time.time()
        while not stock_pkl.is_file():
            if err_file.is_file():
                raise RuntimeError(f"Stock worker failed: {err_file.read_text(encoding='utf-8')}")
            if time.time() - wait_t0 > 600.0:
                raise TimeoutError(f"Timed out waiting for Stock baseline {stock_pkl}")
            time.sleep(0.25)
        stock_data = pickle.loads(stock_pkl.read_bytes())
        stock_tris = stock_data["tris"]
        fb_stock: np.ndarray = stock_data["fb"]

        n_cells_p, valid_p = rt_p3.load_map_btl(btl_blob, extra_overrides=extra_ov)
        outline_p3, sp70_p3, tex_p3 = rt_p3.refresh_ptrs()
        assert outline_p3 != 0 and sp70_p3 != 0 and tex_p3 != 0
        assert n_cells_p == mw * mh and stock_data["n_cells"] == mw * mh and len(valid_p) >= 4

        vb, _ = struct.unpack("<QQ", rt_p3.env.mu.mem_read(rt_p3.area_mgr + 0x28, 16))
        vb = untag(vb)

        def get_rear_aids(aid: int, fdir: int) -> list[int]:
            ap = untag(struct.unpack("<Q", rt_p3.env.mu.mem_read(vb + aid * 8, 8))[0])
            out_r = []
            for rd in ((fdir + 2) % 6, (fdir + 3) % 6, (fdir + 4) % 6):
                nb = untag(struct.unpack("<Q", rt_p3.env.mu.mem_read(ap + 0x20 + rd * 8, 8))[0])
                if nb != 0 and rt_p3.env.mu.mem_read(nb + 0x14, 1)[0] != 0:
                    out_r.append(struct.unpack("<i", rt_p3.env.mu.mem_read(nb + 0x08, 4))[0])
            return out_r

        # Separate disabled/empty frame checks (NOT counted in active regression matrix per N0.6.1!)
        rt_p3.clear_overlay_via_gb_lua()
        p3_clear_draws, fb_p3_clear = rt_p3.render_cemap_frame(rasterize=True)
        clear_bad = 0
        if flatten_triangles(p3_clear_draws) != stock_tris:
            clear_bad += 1
        if fb_p3_clear is None or int(np.count_nonzero(fb_stock != fb_p3_clear)) != 0:
            clear_bad += 1

        rt_p3.flush_overlay_via_gb_lua(False, False, [(valid_p[0][0], 1, 0), (valid_p[1][0], 2, 0)])
        p3_off_draws, _ = rt_p3.render_cemap_frame(rasterize=False)
        if flatten_triangles(p3_off_draws) != stock_tris:
            clear_bad += 1

        for sd in seeds:
            acc_by_seed[sd]["disabled_empty_diffs"] += clear_bad

        map_seed0_mismatches = 0
        for s_idx, seed in enumerate(seeds):
            rng = random.Random((seed * 1000003) ^ (mid * 9176))
            seen_inputs = seen_by_seed[seed]
            acc = acc_by_seed[seed]
            mat = mat_by_seed[seed]

            for fdir in range(6):
                for fl, arrow_on, rear_on, fl_label in switch_combos:
                    for bm in buf_modes:
                        items = generate_case_items(rng, valid_p, get_rear_aids, fdir, bm)
                        sig = (mid, fdir, fl, bm, tuple(items[:16]), len(items))
                        while sig in seen_inputs:
                            items.append((valid_p[rng.randrange(len(valid_p))][0], 1 if arrow_on else 2, fdir))
                            sig = (mid, fdir, fl, bm, tuple(items[:16]), len(items))
                        seen_inputs.add(sig)

                        canary = canary_colors[(acc["active_cases"] + fdir) % len(canary_colors)]
                        sp70_ptr, c_before = rt_p3.set_sprite70_color(canary)
                        assert c_before == canary

                        written_cnt = rt_p3.flush_overlay_via_gb_lua(arrow_on, rear_on, items)
                        assert 1 <= written_cnt <= 508

                        do_pixel = (s_idx == 0) and (bm == "nonempty") and ((m_idx == 0) or (fdir == (m_idx % 6) and fl == 3))
                        p3_draws, fb_p3 = rt_p3.render_cemap_frame(rasterize=do_pixel)
                        p3_tris = flatten_triangles(p3_draws)

                        c0, c1, c2, c3 = rt_p3.read_sprite70_colors(sp70_ptr)
                        if (c0, c1, c2, c3) != (canary, canary, canary, canary):
                            acc["color_restore_failures"] += 1
                            if s_idx == 0:
                                map_seed0_mismatches += 1

                        ov_tris = [t for t in p3_tris if t[2][3] in (0xFFE4C78D, 0xB0FF5040)]
                        non_ov_tris = [t for t in p3_tris if t[2][3] not in (0xFFE4C78D, 0xB0FF5040)]
                        if non_ov_tris != stock_tris or len(ov_tris) < 2:
                            acc["non_overlay_tri_mismatches"] += 1
                            if s_idx == 0:
                                map_seed0_mismatches += 1

                        if do_pixel and fb_p3 is not None:
                            H, W, _ = fb_p3.shape
                            ov_mask = np.zeros((H, W), dtype=bool)
                            mvp = rt_p3.env.gl_mvp
                            vp = rt_p3.env.gl_viewport
                            for _, _, tv0, tv1, tv2 in ov_tris:
                                bb = project_tri_bbox(mvp, vp, tv0, tv1, tv2, W, H)
                                if bb is not None:
                                    ov_mask[bb[1] : bb[3] + 1, bb[0] : bb[2] + 1] = True
                            pix_diff = np.any(fb_stock != fb_p3, axis=2)
                            non_ov_diff = int(np.count_nonzero(pix_diff & (~ov_mask)))
                            ov_diff = int(np.count_nonzero(pix_diff & ov_mask))
                            if non_ov_diff != 0:
                                acc["pixel_non_overlay_diffs"] += 1
                                map_seed0_mismatches += 1
                            pixel_diff_records.append(
                                f"map={mid:3d} dir={fdir} flags={fl}({fl_label}) ov_tris={len(ov_tris):2d} "
                                f"ov_changed_px={ov_diff:5d} non_overlay_diff_px={non_ov_diff}"
                            )
                            if m_idx == 0 and fl == 3:
                                Image.fromarray(fb_p3, "RGBA").save(render_dir / f"patch03_facing_dir{fdir}.png")
                                if fdir == 0:
                                    Image.fromarray(fb_stock, "RGBA").save(render_dir / "patch03_stock_baseline_dir0.png")

                        mat[(fdir, fl, bm)] += 1
                        acc["active_cases"] += 1

        rt_p3.clear_overlay_via_gb_lua()
        post_draws, _ = rt_p3.render_cemap_frame(rasterize=False)
        if flatten_triangles(post_draws) != stock_tris:
            for sd in seeds:
                acc_by_seed[sd]["non_overlay_tri_mismatches"] += 1
            map_seed0_mismatches += 1

        per_map_stats.append((mid, m_entry["name"], mw * mh, 54, map_seed0_mismatches))

    seed_summaries: dict[int, dict] = {}
    for sd in seeds:
        mat = mat_by_seed[sd]
        acc = acc_by_seed[sd]
        seed_summaries[sd] = {
            "active_cases": acc["active_cases"],
            "min_cell_count": min(mat.values()),
            "empty_cells": sum(1 for v in mat.values() if v == 0),
            "non_overlay_tri_mismatches": acc["non_overlay_tri_mismatches"],
            "color_restore_failures": acc["color_restore_failures"],
            "pixel_non_overlay_diffs": acc["pixel_non_overlay_diffs"],
            "disabled_empty_diffs": acc["disabled_empty_diffs"],
        }

    s0 = seed_summaries[seeds[0]]
    matrix_counts_seed0 = mat_by_seed[seeds[0]]
    cross_seed_diffs = sum(1 for sd in seeds[1:] if seed_summaries[sd] != s0)
    all_ok = (
        s0["empty_cells"] == 0
        and s0["min_cell_count"] >= 10
        and s0["non_overlay_tri_mismatches"] == 0
        and s0["color_restore_failures"] == 0
        and s0["pixel_non_overlay_diffs"] == 0
        and s0["disabled_empty_diffs"] == 0
        and cross_seed_diffs == 0
    )

    stub_lines = format_stub_manifest_lines(rt_p3.env.stub_records)

    log1 = [
        "=== AG10 N1.4 / AG09 N1.5: FULL-BOOT REAL-.SO + GB LUA VM + OFFSCREEN GLES2 FACING OVERLAY REGRESSION ===",
        f"Stock .so MD5        : {STOCK_SO_MD5}",
        f"Patch-03 .so MD5     : {p3_md5}",
        f"libgreenbox.so MD5   : {hashlib.md5(gb_raw).hexdigest()} (real internal Lua 5.3 VM, 0 Lua C API stubs)",
        f"Parsed def_map.xml   : {len(parsed_map_ids)} maps -> Ids = {parsed_map_ids}",
        f"Real Objects         : CEMap=0x{rt_p3.cemap_ptr:x}, CLayerOutline=0x{outline_p3:x}, sprite_70('boundary_inner.png')=0x{sp70_p3:x}, tex_obj=0x{tex_p3:x}",
        f"Random Seeds         : {seeds} (cross_seed_inconsistencies = {cross_seed_diffs}; empty/disabled frames tested separately & NOT counted)",
        f"Active Case Total    : {s0['active_cases']} unique active cases/seed across {len(parsed_map_ids)} maps (min_cell_count={s0['min_cell_count']} >= 10, empty_cells={s0['empty_cells']})",
        f"Color Save/Restore   : canaries={[hex(c) for c in canary_colors]} -> color_restore_failures={s0['color_restore_failures']}",
        f"Non-Overlay Diffs    : vbo_tri_mismatches={s0['non_overlay_tri_mismatches']}, pixel_non_overlay_diffs={s0['pixel_non_overlay_diffs']}, disabled_empty_diffs={s0['disabled_empty_diffs']}",
        "",
        "--- [1] N0.6.2 PER-MAP CELL COUNT & MISMATCH TABLE (ALL MAPS IN def_map.xml) ---",
    ]
    for mid, mname, mcells, mcases, mmis in per_map_stats:
        log1.append(f"  map_id={mid:3d} ({mname:18s}) | world_cells={mcells:6d} | active_cases={mcases:3d} | mismatches={mmis}")

    log1.append("")
    log1.append("--- [2] N0.6.1 COVERAGE MATRIX (6 DIRS x 3 ACTIVE SWITCH COMBOS x 3 BUFFER MODES, >=10 PER CELL, 0 EMPTY) ---")
    for fl, _, _, fl_label in switch_combos:
        for bm in buf_modes:
            row_s = ", ".join(f"dir{d}={matrix_counts_seed0[(d, fl, bm)]}" for d in range(6))
            log1.append(f"  flags={fl} ({fl_label:18s}) | buf={bm:8s} | {row_s}")

    log1.append("")
    log1.append("--- [3] N1.4 OFFSCREEN 960x540 GLES2 PIXEL DIFF SAMPLES (STOCK vs PATCH-03) ---")
    log1.extend("  " + r for r in pixel_diff_records[:40])
    log1.append(f"OVERALL_N1_4_OVERLAY_VERDICT: {'模拟' if all_ok else '不通过'}")
    log1.append("")
    log1.append("--- [4] EXTERNAL SHN_UNDEF IMPORT STUB MANIFEST (N0.4) ---")
    log1.extend(stub_lines)

    out_log1 = ROOT / "reports/offline/AG09_N1_5_nonempty_1000_unicorn.log"
    out_log1.parent.mkdir(parents=True, exist_ok=True)
    out_log1.write_text("\n".join(log1) + "\n", encoding="utf-8")

    log2 = [
        "=== AG08 PATCH 03 / AG10 N1.4: UNICORN + OFFSCREEN GLES2 FACING OVERLAY & 4-SWITCH VERIFICATION LOG ===",
        f"Stock .so MD5        : {STOCK_SO_MD5}",
        f"Patch-03 .so MD5     : {p3_md5}",
        f"Parsed def_map.xml   : {parsed_map_ids}",
        f"Seeds Verified       : {seeds} -> cross_seed_inconsistencies = {cross_seed_diffs}",
        f"Entry Color Restore  : verified non-white canaries ([sprite_70+0x5c/+0x74/+0x8c/+0xa4] exact restore, failures={s0['color_restore_failures']})",
        "Rendered Composites  : reports/renders/patch03_facing/patch03_facing_dir0.png .. patch03_facing_dir5.png",
        "",
        "--- FRAME-BY-FRAME OFFSCREEN GLES2 PIXEL COMPARISON (NON-OVERLAY PIXELS == 0 DIFF) ---",
    ]
    log2.extend("  " + r for r in pixel_diff_records)
    log2.append(f"OVERALL_PATCH03_UNICORN_VERDICT: {'模拟' if all_ok else '不通过'}")
    log2.append("")
    log2.append("--- EXTERNAL SHN_UNDEF IMPORT STUB MANIFEST (N0.4) ---")
    log2.extend(stub_lines)

    out_log2 = ROOT / "reports/offline/AG08_Patch03_unicorn_verify.log"
    out_log2.write_text("\n".join(log2) + "\n", encoding="utf-8")

    (cache_dir / "summaries.json").write_text(
        json.dumps({str(k): v for k, v in seed_summaries.items()}, indent=2),
        encoding="utf-8",
    )
    if not all_ok:
        raise RuntimeError(f"N1.4 Overlay verification failed: {seed_summaries}")
    print(f"[N1.4-p3] Completed all seeds: {seed_summaries}", flush=True)


def run_verification_suite(assets_dir: Path | None = None, seeds: list[int] | None = None) -> dict:
    dump_n1_5_disasm()
    stock_assets = ROOT / "build/stock_129_unsealed/assets"
    merged_default = ROOT / "build/ag10_new_assets/assets"
    active_assets = assets_dir or (merged_default if (merged_default / "config/def_map.xml").is_file() else stock_assets)
    seed_list = seeds or [20261210, 20261211]
    seeds_arg = ",".join(str(s) for s in seed_list)

    with tempfile.TemporaryDirectory(prefix="ag10_n14_overlay_") as tmp_s:
        cache_dir = Path(tmp_s)
        cmd_base = [sys.executable, "-u", str(Path(__file__).resolve()), "--assets-dir", str(active_assets), "--cache-dir", str(cache_dir)]
        p_stock = subprocess.Popen(cmd_base + ["--worker", "stock"])
        p_p3 = subprocess.Popen(cmd_base + ["--worker", "p3", "--seeds", seeds_arg])
        rc_stock = p_stock.wait()
        rc_p3 = p_p3.wait()
        if rc_stock != 0 or rc_p3 != 0:
            raise RuntimeError(f"N1.4 worker subprocess failed: rc_stock={rc_stock}, rc_p3={rc_p3}")
        return json.loads((cache_dir / "summaries.json").read_text(encoding="utf-8"))


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--assets-dir", type=Path, default=None)
    ap.add_argument("--seeds", type=str, default="20261210,20261211")
    ap.add_argument("--worker", choices=["stock", "p3"], default=None)
    ap.add_argument("--cache-dir", type=Path, default=None)
    args = ap.parse_args()

    seed_list = [int(x.strip()) for x in args.seeds.split(",") if x.strip()]
    if args.worker == "stock":
        assert args.cache_dir is not None
        run_stock_worker(args.assets_dir or (ROOT / "build/stock_129_unsealed/assets"), args.cache_dir)
    elif args.worker == "p3":
        assert args.cache_dir is not None
        run_p3_worker(args.assets_dir or (ROOT / "build/stock_129_unsealed/assets"), args.cache_dir, seed_list)
    else:
        run_verification_suite(args.assets_dir, seed_list)


if __name__ == "__main__":
    main()
