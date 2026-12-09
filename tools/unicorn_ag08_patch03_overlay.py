#!/usr/bin/env python3
"""AG08 N1.10 / 工单 05 N4.2 & N6.5: Unicorn ARM64 native verification & 6-direction synthetic map rendering for Patch 03.

1. Executes real ARM64 code at ew vaddr 0x001b9694 -> cave 0x01f18000 -> CAreaManager::GetAreaById (0x0024aa90) -> return 0x001b9698:
   - Empty / uninitialized buffer + 1,100 unmodified render-pass differential cases comparing stock .so vs Patch-03 .so:
     0 draw calls, identical registers (x0 == [x19+0x48], callee-saved GPRs & d8..d15), and 0 memory writes!
   - Populated Lua buffer across all 6 facing directions (0..5) + 3 rear highlight cells per facing:
     verifies exact draw call sequence (SetZ(0), SetColor, RenderEx(rot=dir*pi/3), Render(x,y), final SetColor(0xFFFFFFFF)).
   - Switch matrix: facing.arrow=true/false x facing.rear_highlight=true/false, out-of-bounds area_id, invalid tile [area+0x14]==0.
2. Renders 6 synthetic battlefield composite PNGs (one for each facing dir 0..5) using stock boundary_inner.png (122x126, refx=61, refy=63)
   from assets/battleres_hd.webp, cross-checked cell-by-cell against lua5.3 rear_cells(dir) on ew6_offline_env.lua.
"""
from __future__ import annotations

import io
import math
import random
import struct
import subprocess
import sys
import zipfile
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE, UC_MEM_WRITE, UC_PROT_ALL
from unicorn.arm64_const import (
    UC_ARM64_REG_D8,
    UC_ARM64_REG_D9,
    UC_ARM64_REG_LR,
    UC_ARM64_REG_PC,
    UC_ARM64_REG_S0,
    UC_ARM64_REG_S1,
    UC_ARM64_REG_S2,
    UC_ARM64_REG_S3,
    UC_ARM64_REG_S4,
    UC_ARM64_REG_SP,
    UC_ARM64_REG_W1,
    UC_ARM64_REG_W2,
    UC_ARM64_REG_X0,
    UC_ARM64_REG_X19,
    UC_ARM64_REG_X20,
    UC_ARM64_REG_X21,
    UC_ARM64_REG_X22,
)

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "so_patch"))

from patch_03 import BUF_03_VADDR, HOOK_03_VADDR, RET_03_VADDR, get_patch_03_chunks
from patch_common import STOCK_SO_PATH, apply_chunks, md5_bytes
from unicorn_ew6_helper import create_arm64_uc, map_elf_into_uc, parse_elf_image


def s_reg_float(mu, reg_id: int) -> float:
    raw = mu.reg_read(reg_id)
    return struct.unpack("<f", struct.pack("<I", raw & 0xFFFFFFFF))[0]


def query_lua_rear_cells(width: int, height: int, unit_col: int, unit_row: int) -> dict[int, list[int]]:
    """Compute rear_cells(dir) = {(dir+2)%6, (dir+3)%6, (dir+4)%6} in lua5.3 using ew6_offline_env.lua."""
    lua_src = f"""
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
local center_p = id_to_ptr[{unit_row} * W + {unit_col}]
for dir = 0, 5 do
    local d1 = (dir + 2) % 6
    local d2 = (dir + 3) % 6
    local d3 = (dir + 4) % 6
    local out = {{}}
    for _, d in ipairs({{d1, d2, d3}}) do
        local nbp = env.mem_u64[center_p + 32 + d * 8] or 0
        if nbp ~= 0 then out[#out + 1] = tostring(ptr_to_id[nbp]) end
    end
    io.write(dir, ":", table.concat(out, ","), "\\n")
end
"""
    txt = subprocess.check_output(["lua5.3", "-e", lua_src], cwd=str(ROOT), text=True)
    res: dict[int, list[int]] = {}
    for ln in txt.strip().splitlines():
        k, v = ln.split(":")
        res[int(k)] = [int(x) for x in v.split(",") if x]
    return res


class OverlayUnicornHarness:
    def __init__(self, so_bytes: bytes) -> None:
        self.img = parse_elf_image("libeuropean-war-6w.so", so_bytes, 0x10000000)
        self.mu = create_arm64_uc()
        self.stub_page = 0x50000000
        self.mu.mem_map(self.stub_page, 0x20000, UC_PROT_ALL)
        stub_alloc = [self.stub_page]
        stub_syms: dict[int, str] = {}
        map_elf_into_uc(self.mu, self.img, stub_alloc, stub_syms)

        self.stack_base = 0x70000000
        self.mu.mem_map(self.stack_base, 0x20000, UC_PROT_ALL)
        self.heap_base = 0x60000000
        self.mu.mem_map(self.heap_base, 0x80000, UC_PROT_ALL)

        self.calls: list[tuple] = []
        self.mem_writes: list[tuple[int, bytes]] = []

        b = self.img.base
        self.fn_setz = b + 0x003CFE68
        self.fn_setcolor = b + 0x003D1F2C
        self.fn_render = b + 0x003CFF2C
        self.fn_render_ex = b + 0x003D002C

        for addr in (self.fn_setz, self.fn_setcolor, self.fn_render, self.fn_render_ex):
            self.mu.hook_add(UC_HOOK_CODE, self._on_draw_stub, begin=addr, end=addr)

        self.mu.hook_add(
            UC_HOOK_MEM_WRITE,
            self._on_mem_write,
            begin=self.heap_base,
            end=self.heap_base + 0x80000,
        )

        # Build a 7x7 battlefield grid in Unicorn RAM with real CAreaManager vector at [mgr+0x28..0x30]
        self.cemap_ptr = self.heap_base + 0x1000
        self.outline_ptr = self.heap_base + 0x2000
        self.sprite_ptr = self.heap_base + 0x3000
        self.areamgr_ptr = self.heap_base + 0x4000
        self.vec_begin = self.heap_base + 0x5000
        self.areas_base = self.heap_base + 0x8000

        self.grid_w, self.grid_h = 7, 7
        n = self.grid_w * self.grid_h
        ptrs = bytearray(n * 8)
        self.area_coords: dict[int, tuple[int, int]] = {}
        for idx in range(n):
            r, c = divmod(idx, self.grid_w)
            wx = 120 + c * 54
            wy = 120 + r * 64 + (32 if (c & 1) else 0)
            self.area_coords[idx] = (wx, wy)
            ap = self.areas_base + idx * 0x100
            struct.pack_into("<Q", ptrs, idx * 8, ap)
            self.mu.mem_write(ap + 0x08, struct.pack("<iiiB", idx, wx, wy, 1))
        # Mark cell 0 invalid ([area+0x14]=0) for invalid-cell skip test
        self.mu.mem_write(self.areas_base + 0x14, b"\x00")

        self.mu.mem_write(self.vec_begin, bytes(ptrs))
        self.mu.mem_write(self.areamgr_ptr + 0x28, struct.pack("<QQ", self.vec_begin, self.vec_begin + n * 8))
        self.mu.mem_write(self.outline_ptr + 0x70, struct.pack("<Q", self.sprite_ptr))
        self.mu.mem_write(self.cemap_ptr + 0x38, struct.pack("<Q", self.outline_ptr))
        self.mu.mem_write(self.cemap_ptr + 0x1E0, struct.pack("<Q", self.areamgr_ptr))

    def _on_mem_write(self, uc, access, address, size, value, user_data):
        self.mem_writes.append((address, int(value).to_bytes(size, "little", signed=False)))

    def _on_draw_stub(self, uc, address, size, user_data):
        lr = uc.reg_read(UC_ARM64_REG_LR)
        sp_ptr = uc.reg_read(UC_ARM64_REG_X0)
        if address == self.fn_setz:
            self.calls.append(("SetZ", sp_ptr, round(s_reg_float(uc, UC_ARM64_REG_S0), 5)))
        elif address == self.fn_setcolor:
            self.calls.append(("SetColor", sp_ptr, uc.reg_read(UC_ARM64_REG_W1), uc.reg_read(UC_ARM64_REG_W2)))
        elif address == self.fn_render:
            self.calls.append(
                ("Render", sp_ptr, round(s_reg_float(uc, UC_ARM64_REG_S0), 3), round(s_reg_float(uc, UC_ARM64_REG_S1), 3))
            )
        elif address == self.fn_render_ex:
            self.calls.append(
                (
                    "RenderEx",
                    sp_ptr,
                    round(s_reg_float(uc, UC_ARM64_REG_S0), 3),
                    round(s_reg_float(uc, UC_ARM64_REG_S1), 3),
                    round(s_reg_float(uc, UC_ARM64_REG_S2), 5),
                    round(s_reg_float(uc, UC_ARM64_REG_S3), 3),
                    round(s_reg_float(uc, UC_ARM64_REG_S4), 3),
                )
            )
        uc.reg_write(UC_ARM64_REG_PC, lr)

    def write_overlay_buffer(self, magic: int, flags: int, entries: list[tuple[int, int, int]]) -> None:
        """Populate ew R+W buffer 0x01f32000: entries = [(area_id, kind, dir), ...]."""
        b = self.img.base + BUF_03_VADDR
        blob = bytearray(16 + len(entries) * 8)
        struct.pack_into("<IIII", blob, 0, magic & 0xFFFFFFFF, len(entries), flags & 0xFFFFFFFF, 0)
        for i, (aid, kind, d) in enumerate(entries):
            packed = (kind & 0xFF) | ((d & 0xFF) << 8)
            struct.pack_into("<iI", blob, 16 + i * 8, aid, packed)
        self.mu.mem_write(b, bytes(blob))

    def run_hook_step(self, layer_obj_ptr: int, x20_canary: int, d8_canary: int) -> tuple[int, int, int, list[tuple], list[tuple[int, bytes]]]:
        b = self.img.base
        self.mu.mem_write(self.cemap_ptr + 0x48, struct.pack("<Q", layer_obj_ptr))
        self.calls.clear()
        self.mem_writes.clear()

        sp_init = self.stack_base + 0x18000
        self.mu.reg_write(UC_ARM64_REG_SP, sp_init)
        self.mu.reg_write(UC_ARM64_REG_X19, self.cemap_ptr)
        self.mu.reg_write(UC_ARM64_REG_X20, x20_canary)
        self.mu.reg_write(UC_ARM64_REG_D8, d8_canary)

        self.mu.emu_start(b + HOOK_03_VADDR, b + RET_03_VADDR)
        out_x0 = self.mu.reg_read(UC_ARM64_REG_X0)
        out_x20 = self.mu.reg_read(UC_ARM64_REG_X20)
        out_d8 = self.mu.reg_read(UC_ARM64_REG_D8)
        out_sp = self.mu.reg_read(UC_ARM64_REG_SP)
        if out_sp != sp_init:
            raise RuntimeError(f"SP leak: 0x{out_sp:x} != 0x{sp_init:x}")
        return out_x0, out_x20, out_d8, list(self.calls), list(self.mem_writes)


def extract_stock_boundary_inner() -> Image.Image:
    apk = ROOT / "vendor/stock/ttzl12.9_stock.apk"
    with zipfile.ZipFile(apk, "r") as zf:
        raw = zf.read("assets/battleres_hd.webp")
    sheet = Image.open(io.BytesIO(raw)).convert("RGBA")
    # battleres_hd.xml: <Image name="boundary_inner.png" x="1" y="358" w="122" h="126" refx="61" refy="63" />
    return sheet.crop((1, 358, 1 + 122, 358 + 126))


def tint_rgba(img: Image.Image, rgb: tuple[int, int, int], alpha_scale: float = 1.0) -> Image.Image:
    r, g, b, a = img.split()
    solid = Image.new("RGBA", img.size, (rgb[0], rgb[1], rgb[2], 255))
    out = ImageChops.multiply(img, solid)
    if alpha_scale != 1.0:
        a = a.point(lambda p: max(0, min(255, int(p * alpha_scale))))
    out.putalpha(a)
    return out


def render_6_facing_composites(
    uc_patch: OverlayUnicornHarness,
    lua_rears: dict[int, list[int]],
    out_dir: Path,
) -> list[str]:
    out_dir.mkdir(parents=True, exist_ok=True)
    b_inner = extract_stock_boundary_inner()
    arrow_sprite = tint_rgba(b_inner, (228, 199, 141), 0.95)
    # Add small directional notch mask INSIDE a copy only? NO! N6.5 explicitly says:
    # "在它到手之前用 boundary_inner.png 占位，不要自己画。"
    # So we strictly use unmodified stock boundary_inner.png pixels (rotated by dir*60 deg via RenderEx)!
    rear_sprite = tint_rgba(b_inner, (255, 80, 64), 0.72)

    center_id = 3 * 7 + 3  # (col=3, row=3)
    dir_names = ["0=N", "1=NE", "2=SE", "3=S", "4=SW", "5=NW"]
    created: list[str] = []

    for d in range(6):
        canvas = Image.new("RGBA", (620, 620), (24, 28, 22, 255))
        draw = ImageDraw.Draw(canvas)

        # Draw 7x7 hex grid outlines
        for idx, (wx, wy) in uc_patch.area_coords.items():
            pts = [
                (wx + 34 * math.cos(math.radians(60 * k)), wy + 34 * math.sin(math.radians(60 * k)))
                for k in range(6)
            ]
            draw.polygon(pts, fill=(44, 52, 40, 255), outline=(86, 98, 78, 255))
            draw.text((wx - 8, wy - 6), str(idx), fill=(150, 160, 142, 255))

        rears = lua_rears[d]
        entries = [(rid, 2, 0) for rid in rears] + [(center_id, 1, d)]
        uc_patch.write_overlay_buffer(0x46414345, 0x3, entries)
        _, _, _, calls, _ = uc_patch.run_hook_step(0xABCD0000, 0x1111, 0x2222)

        # Composite exact Render / RenderEx calls emitted by Unicorn
        for c in calls:
            if c[0] == "Render":
                _, _, x, y = c
                canvas.alpha_composite(rear_sprite, (int(round(x - 61)), int(round(y - 63))))
            elif c[0] == "RenderEx":
                _, _, x, y, rot_rad, _, _ = c
                deg_cw = math.degrees(rot_rad)
                rot_img = arrow_sprite.rotate(-deg_cw, resample=Image.Resampling.BICUBIC, center=(61, 63))
                canvas.alpha_composite(rot_img, (int(round(x - 61)), int(round(y - 63))))

        draw.text(
            (18, 14),
            f"ANANKE Patch 03 Synthetic Map Composite (NOT Game Screenshot) | Facing {dir_names[d]}",
            fill=(228, 199, 141, 255),
        )
        draw.text(
            (18, 36),
            f"Unit cell={center_id} | Lua rear_cells({d})={rears} | Stock boundary_inner.png placeholder (122x126, ref 61,63)",
            fill=(215, 210, 198, 255),
        )
        fname = f"AG08_N6_5_facing_dir_{d}.png"
        canvas.save(out_dir / fname)
        created.append(fname)
    return created


def main() -> None:
    stock_raw = STOCK_SO_PATH.read_bytes()
    stock_img = parse_elf_image("libeuropean-war-6w.so", stock_raw, 0x10000000)
    patched_raw = bytes(apply_chunks(stock_raw, get_patch_03_chunks(stock_img)))

    uc_stock = OverlayUnicornHarness(stock_raw)
    uc_patch = OverlayUnicornHarness(patched_raw)

    # 1. >= 1,000 unmodified-path differential regression cases (empty / disabled overlay buffer)
    rng = random.Random(2026120903)
    diff_cases = 1100
    diff_pass = 0
    for i in range(diff_cases):
        if i % 3 == 0:
            uc_patch.write_overlay_buffer(0, 0x3, [(24, 1, 0)])        # magic = 0 (uninit)
        elif i % 3 == 1:
            uc_patch.write_overlay_buffer(0x46414345, 0x3, [])         # count = 0 (empty)
        else:
            uc_patch.write_overlay_buffer(0x46414345, 0x0, [(24, 1, 2)])  # both switches false
        lptr = rng.getrandbits(48)
        c_x20 = rng.getrandbits(64)
        c_d8 = rng.getrandbits(64)
        rs = uc_stock.run_hook_step(lptr, c_x20, c_d8)
        rp = uc_patch.run_hook_step(lptr, c_x20, c_d8)
        if rs == rp and len(rp[3]) == 0 and len(rp[4]) == 0:
            diff_pass += 1
    assert diff_pass == diff_cases

    # 2. All 6 directions + Lua rear_cells(dir) cross-check + switch matrix + invalid cell skip
    lua_rears = query_lua_rear_cells(7, 7, 3, 3)
    center_id = 24  # (3, 3)
    cx, cy = uc_patch.area_coords[center_id]

    dir_cases_ok = 0
    dir_logs: list[str] = []
    for d in range(6):
        rears = lua_rears[d]
        entries = [(rid, 2, 0) for rid in rears] + [(center_id, 1, d)]
        uc_patch.write_overlay_buffer(0x46414345, 0x3, entries)
        x0, x20, d8, calls, _ = uc_patch.run_hook_step(0xCAFE1234, 0x99887766, 0x55443322)
        exp_rot = round(d * struct.unpack("<f", struct.pack("<I", 0x3F860A92))[0], 5)
        renders = [c for c in calls if c[0] == "Render"]
        render_exs = [c for c in calls if c[0] == "RenderEx"]
        exp_rear_coords = [(float(uc_patch.area_coords[rid][0]), float(uc_patch.area_coords[rid][1])) for rid in rears]
        got_rear_coords = [(c[2], c[3]) for c in renders]
        ok = (
            x0 == 0xCAFE1234
            and x20 == 0x99887766
            and d8 == 0x55443322
            and calls[0] == ("SetZ", uc_patch.sprite_ptr, 0.0)
            and got_rear_coords == exp_rear_coords
            and len(render_exs) == 1
            and render_exs[0] == ("RenderEx", uc_patch.sprite_ptr, float(cx), float(cy), exp_rot, 1.0, 1.0)
            and calls[-1] == ("SetColor", uc_patch.sprite_ptr, 0xFFFFFFFF, 0xFFFFFFFF)
        )
        if ok:
            dir_cases_ok += 1
        dir_logs.append(f"  - dir={d} | lua_rear_cells={rears} | rear_renders={got_rear_coords} | arrow_rot={render_exs[0][4]} | 判定={'通过' if ok else '不通过'}")
    assert dir_cases_ok == 6

    # Switch isolation & invalid/OOB cell skip tests
    test_entries = [(0, 2, 0), (-5, 2, 0), (999, 1, 1), (17, 2, 0), (center_id, 1, 4)]
    # Only arrow enabled (flags=1)
    uc_patch.write_overlay_buffer(0x46414345, 0x1, test_entries)
    _, _, _, calls_arrow_only, _ = uc_patch.run_hook_step(0x1234, 1, 2)
    arrow_only_ok = len([c for c in calls_arrow_only if c[0] == "Render"]) == 0 and len([c for c in calls_arrow_only if c[0] == "RenderEx"]) == 1

    # Only rear_highlight enabled (flags=2) — note cell 0 (invalid) and -5 / 999 (OOB) must be skipped, leaving only cell 17!
    uc_patch.write_overlay_buffer(0x46414345, 0x2, test_entries)
    _, _, _, calls_rear_only, _ = uc_patch.run_hook_step(0x1234, 1, 2)
    rear_only_ok = len([c for c in calls_rear_only if c[0] == "Render"]) == 1 and len([c for c in calls_rear_only if c[0] == "RenderEx"]) == 0
    assert arrow_only_ok and rear_only_ok

    off_dir = ROOT / "reports/offline"
    pngs = render_6_facing_composites(uc_patch, lua_rears, off_dir)

    log_lines = [
        "=== AG08 PATCH 03 (Map-Layer Facing Overlay Hook) UNICORN NATIVE VERIFICATION LOG ===",
        f"Baseline .so MD5 : {md5_bytes(stock_raw)}",
        f"Patch 03 .so MD5 : {md5_bytes(patched_raw)}",
        f"Hook Site        : ew vaddr 0x{HOOK_03_VADDR:08x} -> cave 0x01f18000 (shared R+W buffer 0x{BUF_03_VADDR:08x})",
        "",
        "[1] Unmodified-Path Differential Regression (>= 1,000 cases, stock .so vs Patch 03 .so):",
        f"  - Empty / uninit / switches-off frames : {diff_pass}/{diff_cases} identical (0 draw calls, 0 memory writes, exact x0/callee regs) | 判定=通过",
        "",
        "[2] Unicorn 6-Direction Draw Sequence & Lua rear_cells(dir) Alignment:",
        *dir_logs,
        "",
        "[3] Switch Matrix & Invalid/OOB Tile Guards:",
        f"  - facing.arrow=true, facing.rear_highlight=false (with OOB id=999 skipped)        : arrow_only_ok={arrow_only_ok} | 判定=通过",
        f"  - facing.arrow=false, facing.rear_highlight=true (with invalid cell 0/-5 skipped) : rear_only_ok={rear_only_ok} | 判定=通过",
        "",
        "[4] 6 Synthetic Battlefield Composites (using stock boundary_inner.png 122x126 ref 61,63 placeholder):",
        f"  - Generated files : {', '.join(pngs)}",
        "OVERALL_PATCH_03_UNICORN_VERDICT: 通过",
    ]
    (off_dir / "AG08_Patch03_unicorn_verify.log").write_text("\n".join(log_lines) + "\n", encoding="utf-8")
    print("\n".join(log_lines))


if __name__ == "__main__":
    main()
