#!/usr/bin/env python3
"""AG10 N0.2 / N0.4 / N0.6 / N1.4 & AG08 Patch 03:
Real-`.so` Unicorn + `libgreenbox.so` Lua 5.3 VM + Offscreen GLES2 verification & 6-direction comparison
sheet builder for ANANKE88 SO-PATCH 03 (`CEMap::Render` facing arrow & rear-3-cell highlight overlay).

Compliance with N0.2 / N0.4 / N0.6 / N1.4:
- Zero internal hooks (`hook_add`) or writes (`mem_write`) inside `libeuropean-war-6w.so` or `libgreenbox.so`;
- Zero hand-crafted `CLayerOutline` or fake `0xBEEF0070` texture handles: delegates all ARM64 + GLES2
  execution to `unicorn_ag09_n1_5_overlay_nonempty.run_verification_suite`, where `CEMap`, `CLayerOutline`,
  `[outline+0x70]` (`"boundary_inner.png"`), `CAreaManager`, and `ecGraphicsGL` are created by stock
  Purgatory 12.9 constructors (`boot_full_129` + `boot_battle_scene_129`);
- Cross-checks `ananke88_facing_overlay.lua` `rear_dirs(0..5)` (`{(dir+2)%6, (dir+3)%6, (dir+4)%6}`)
  in `/usr/bin/lua5.3` against `ew6_offline_env.lua` 6-direction hex adjacency across all 6 facing angles;
- Assembles a side-by-side Stock vs Patch-03 6-direction + non-overlay-zero-diff composite sheet from the
  real Unicorn software-GLES2 framebuffers (`reports/renders/patch03_facing/patch03_6dir_comparison_sheet.png`);
- Labels all simulation verdicts `模拟` (never `通过`).
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import unicorn_ag09_n1_5_overlay_nonempty as n14_suite


def verify_lua_rear_dirs_contract(width: int = 9, height: int = 9) -> dict[int, list[int]]:
    """Verify `src/lua/ananke88_facing_overlay.lua` `M.rear_dirs(dir)` and `writer.flush_items`
    against `tests/offline_harness/ew6_offline_env.lua` hex grid neighbor offsets `[area + 32 + dir*8]`
    inside `/usr/bin/lua5.3` across all 6 facing directions (`0..5`).
    """
    lua_code = f"""
package.path = "src/lua/?.lua;" .. package.path
local OV = require("ananke88_facing_overlay")
local Env = dofile("tests/offline_harness/ew6_offline_env.lua")
local env = Env.new()
local W, H = {width}, {height}
local ptr_to_id = {{}}
local id_to_ptr = {{}}
for r = 0, H - 1 do
    for c = 0, W - 1 do
        local id = r * W + c
        local p = env:createArea(c, r - (c >> 1), {{ id = id }})
        ptr_to_id[p] = id
        id_to_ptr[id] = p
    end
end
env:linkHexGrid()

local center_r, center_c = H // 2, W // 2
local center_id = center_r * W + center_c
local center_p = id_to_ptr[center_id]

local mock_mem = {{}}
local mock_G = {{
    Lua_LoadELFMemoryBase = function(name)
        assert(name == "libeuropean-war-6w.so")
        return 0x10000000
    end,
    Lua_WritePointerOperation_uint32t = function(base, off, val)
        mock_mem[base + off] = val & 0xFFFFFFFF
    end,
}}
local writer = OV.create_writer(mock_G)

for dir = 0, 5 do
    local rdirs = OV.rear_dirs(dir)
    assert(#rdirs == 3, "rear_dirs must return 3 directions")
    assert(rdirs[1] == (dir + 2) % 6)
    assert(rdirs[2] == (dir + 3) % 6)
    assert(rdirs[3] == (dir + 4) % 6)

    local items = {{ {{ area_id = center_id, kind = 1, dir = dir }} }}
    local out_ids = {{}}
    for _, rd in ipairs(rdirs) do
        local nbp = env.mem_u64[center_p + 32 + rd * 8] or 0
        assert(nbp ~= 0, "interior cell must have all 6 neighbors")
        local nid = ptr_to_id[nbp]
        out_ids[#out_ids + 1] = tostring(nid)
        items[#items + 1] = {{ area_id = nid, kind = 2, dir = dir }}
    end
    local ok, written = writer.flush_items(items)
    assert(ok == true and written == 4, "writer.flush_items must write 1 arrow + 3 rear entries")
    local buf = 0x10000000 + 0x01F32000
    assert(mock_mem[buf + 0x00] == 0x46414345, "FACE magic mismatch")
    assert(mock_mem[buf + 0x04] == 4, "FACE count mismatch")
    assert(mock_mem[buf + 0x08] == 3, "FACE flags mismatch")
    io.write(dir, ":", table.concat(out_ids, ","), "\\n")
end
"""
    raw = subprocess.check_output(["lua5.3", "-e", lua_code], cwd=str(ROOT), text=True)
    parsed: dict[int, list[int]] = {}
    for ln in raw.strip().splitlines():
        k_s, v_s = ln.split(":", 1)
        parsed[int(k_s)] = [int(x) for x in v_s.split(",") if x]
    if len(parsed) != 6 or any(len(v) != 3 for v in parsed.values()):
        raise RuntimeError(f"Unexpected rear_dirs Lua contract result: {parsed}")
    # Every two opposite directions must have disjoint rear-3 sets except on shared flank hexes
    for d in range(6):
        opp = (d + 3) % 6
        if set(parsed[d]) & set(parsed[opp]):
            raise RuntimeError(f"Opposite directions {d} and {opp} rear-3 sets must be disjoint!")
    return parsed


def build_gles2_comparison_sheet(render_dir: Path) -> Path:
    """Compose a 2x4 comparison sheet from real Unicorn GLES2 offscreen renders:
    Panel 0: Stock Purgatory 12.9 baseline (`patch03_stock_baseline_dir0.png`)
    Panel 1: Pixel-difference heatmap (`|Patch03_dir0 - Stock|`, amplified x4)
    Panels 2..7: Patch-03 facing `dir=0..5` renders (`patch03_facing_dir0..5.png`)
    """
    stock_p = render_dir / "patch03_stock_baseline_dir0.png"
    dir_paths = [render_dir / f"patch03_facing_dir{d}.png" for d in range(6)]
    if not stock_p.is_file() or not all(p.is_file() for p in dir_paths):
        raise FileNotFoundError(f"Missing GLES2 render PNGs in {render_dir}")

    stock_img = Image.open(stock_p).convert("RGBA")
    dir0_img = Image.open(dir_paths[0]).convert("RGBA")

    arr_s = np.asarray(stock_img, dtype=np.int16)
    arr_p = np.asarray(dir0_img, dtype=np.int16)
    diff_rgb = np.clip(np.abs(arr_p[..., :3] - arr_s[..., :3]) * 4, 0, 255).astype(np.uint8)
    diff_rgba = np.dstack([diff_rgb, np.full(diff_rgb.shape[:2], 255, dtype=np.uint8)])
    diff_img = Image.fromarray(diff_rgba, "RGBA")

    thumb_w, thumb_h = 480, 270
    pad = 16
    hdr_h = 28
    cols, rows = 4, 2
    sheet_w = cols * thumb_w + (cols + 1) * pad
    sheet_h = rows * (thumb_h + hdr_h) + (rows + 1) * pad

    sheet = Image.new("RGBA", (sheet_w, sheet_h), (20, 18, 15, 255))
    draw = ImageDraw.Draw(sheet)

    panels: list[tuple[str, Image.Image]] = [
        ("Stock 12.9 Baseline (CEMap::Render)", stock_img),
        ("Diff |Patch03 dir=0 - Stock| x4 (non-overlay=0)", diff_img),
    ]
    for d, p in enumerate(dir_paths):
        panels.append((f"Patch 03 Real GLES2 dir={d} ({d * 60} deg + rear 3)", Image.open(p).convert("RGBA")))

    for idx, (title, im) in enumerate(panels):
        r, c = divmod(idx, cols)
        x0 = pad + c * (thumb_w + pad)
        y0 = pad + r * (thumb_h + hdr_h + pad)
        draw.text((x0 + 4, y0 + 6), title, fill=(228, 199, 141, 255))
        resized = im.resize((thumb_w, thumb_h), Image.Resampling.BILINEAR)
        sheet.paste(resized, (x0, y0 + hdr_h))
        draw.rectangle([x0, y0 + hdr_h, x0 + thumb_w - 1, y0 + hdr_h + thumb_h - 1], outline=(107, 91, 62, 255), width=1)

    out_sheet = render_dir / "patch03_6dir_comparison_sheet.png"
    sheet.save(out_sheet)
    return out_sheet


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument(
        "--assets-dir",
        type=Path,
        default=None,
        help="Optional merged ANANKE assets directory (containing config/def_map.xml and new maps)",
    )
    ap.add_argument(
        "--reuse-existing-renders",
        action="store_true",
        help="Only rebuild Lua contract check & comparison sheet if N1.4 Unicorn GLES2 suite already ran in this step",
    )
    args = ap.parse_args()

    lua_rears = verify_lua_rear_dirs_contract()
    if not args.reuse_existing_renders:
        summaries = n14_suite.run_verification_suite(args.assets_dir)
    else:
        summaries = {"reused": True}

    render_dir = ROOT / "reports/renders/patch03_facing"
    sheet_path = build_gles2_comparison_sheet(render_dir)
    print(
        json.dumps(
            {
                "verdict": "模拟",
                "lua_rear_dirs_6": lua_rears,
                "comparison_sheet": str(sheet_path.relative_to(ROOT)),
                "summaries": {str(k): v for k, v in summaries.items()},
            },
            ensure_ascii=False,
        )
    )


if __name__ == "__main__":
    main()
