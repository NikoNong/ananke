#!/usr/bin/env python3
"""Integrate Grok v2 formal art, atlas reskinning, ui/ad124, circular portraits, HD covers & active UI manifest."""
from __future__ import annotations

import hashlib
import io
import json
import math
import re
import shutil
from pathlib import Path
from zipfile import ZipFile

from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
from PIL import Image, ImageChops, ImageDraw, ImageEnhance, ImageFont, ImageOps

import sys
ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.build_125_sealed_assets import decrypt_ew6grd1, elf_va

GROK = ROOT / "vendor/grok_v2"
STOCK_APK = ROOT / "vendor/stock/ttzl12.5_sign.apk.1"
OUT_ROOT = ROOT / "build/grok_runtime_assets"
INSTALLER_RES = ROOT / "installer/res"
GEN_DATA_DIR = ROOT / "build/generated/data"
GEN_BAL_PATH = ROOT / "project/data/ananke_generals_balance.json"
UNIT_BAL_PATH = ROOT / "project/data/ananke_units_balance.json"
FONT_CN = ROOT / "build/fonts_125/assets/font/noto_black_cn.otf"
REPORT_OUT = ROOT / "reports/grok_v2_integration_report.json"
ACTIVE_MANIFEST_OUT = ROOT / "reports/active_ui_texture_manifest.json"

THEME_TITLES_ZH_EN = [
    ("特洛伊与史诗归途", "Troy & Epic Return"),
    ("城邦兴起", "Rise of the Polis"),
    ("古典希腊", "Classical Greece"),
    ("马其顿与希腊化", "Macedon & Hellenistic"),
    ("罗马共和国", "Roman Republic"),
    ("罗马帝国盛期", "High Roman Empire"),
    ("帝国危机", "Imperial Crisis"),
    ("帝国晚期", "Late Roman Empire"),
    ("古代晚期", "Late Antiquity"),
    ("中世纪早期", "Early Middle Ages"),
    ("中世纪盛期", "High Middle Ages"),
    ("中世纪晚期", "Late Middle Ages"),
    ("近代早期", "Early Modern Era"),
    ("英雄集结", "Gathering of Heroes"),
]

ERA_TO_THEME_IDX = {
    "epic": 0,
    "archaic": 1,
    "classical": 2,
    "hellenistic": 3,
    "republic": 4,
    "empire": 5,
    "crisis": 6,
    "late_roman": 7,
    "migration_justinian": 8,
    "carolingian_viking": 9,
    "norman_crusade": 10,
    "mongol_13c": 11,
    "hundred_years": 12,
    "renaissance_1453": 13,
}

# Only the 12 UI slices actively referenced by src/native/menu104.c & src/native/ananke_save_ui.c (+ logo.png)
ACTIVE_ANANKE_UI_MAP = {
    "按钮四态/btn_红_主操作_常态_normal.png": ("assets/image/ananke/ui/btn_red_normal.png", (20, 20, 336, 108)),
    "按钮四态/btn_红_主操作_按下_pressed.png": ("assets/image/ananke/ui/btn_red_pressed.png", (20, 20, 336, 108)),
    "按钮四态/btn_蓝_次操作_常态_normal.png": ("assets/image/ananke/ui/btn_blue_normal.png", (20, 20, 336, 108)),
    "按钮四态/btn_蓝_次操作_按下_pressed.png": ("assets/image/ananke/ui/btn_blue_pressed.png", (20, 20, 336, 108)),
    "图标/圆形功能钮/icon_gear_功能_140.png": ("assets/image/ananke/ui/icon_gear.png", None),
    "图标/圆形功能钮/icon_gear_功能_140_按下.png": ("assets/image/ananke/ui/icon_gear_pressed.png", None),
    "图标/圆形功能钮/icon_scroll_读档_140.png": ("assets/image/ananke/ui/icon_scroll.png", None),
    "图标/圆形功能钮/icon_scroll_读档_140_按下.png": ("assets/image/ananke/ui/icon_scroll_pressed.png", None),
    "图标/圆形功能钮/icon_close_关闭_104.png": ("assets/image/ananke/ui/icon_close.png", None),
    "九宫格/panel_羊皮纸面板_9s_256.png": ("assets/image/ananke/ui/panel_parchment_9s.png", None),
    "九宫格/slot_装备技能槽_9s_96.png": ("assets/image/ananke/ui/slot_equip_9s.png", None),
    "九宫格/title_标题条_3s_h90.png": ("assets/image/ananke/ui/title_bar_3s.png", None),
}

CONQUEST_TITLES_ZH = {
    101: ("BC 1185", "青铜落日"),
    102: ("BC 550", "城邦与四强"),
    103: ("BC 480", "希波大战"),
    104: ("BC 334", "马其顿东征"),
    105: ("BC 301", "继业者列国"),
    106: ("BC 218", "地中海争雄"),
    107: ("BC 49", "卢比孔河"),
    108: ("AD 117", "帝国极盛"),
    109: ("AD 270", "三世纪裂变"),
    110: ("AD 395", "东西分治"),
}

QUALITY_RIM = {
    1: (236, 194, 92, 235),   # Gold
    2: (182, 118, 224, 235),  # Purple
    3: (92, 162, 232, 235),   # Blue
    4: (96, 186, 128, 235),   # Green
}


def sha256_file(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()


def copy_file(src: Path, dst: Path) -> None:
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(src, dst)


def save_resized_png(src: Path, dst: Path, size: tuple[int, int], mode: str = "RGBA", optimize: bool = True) -> None:
    dst.parent.mkdir(parents=True, exist_ok=True)
    with Image.open(src) as im:
        conv = im.convert(mode)
        if conv.size != size:
            conv = conv.resize(size, Image.Resampling.LANCZOS)
        conv.save(dst, "PNG", optimize=optimize)


def parse_cw_crops(md_path: Path) -> list[list[int]]:
    txt = md_path.read_text(encoding="utf-8")
    m = re.search(r"\{\{(\d+,\d+,\d+,\d+)\},\{(\d+,\d+,\d+,\d+)\},\{(\d+,\d+,\d+,\d+)\},\{(\d+,\d+,\d+,\d+)\},\{(\d+,\d+,\d+,\d+)\}\}", txt)
    if not m:
        raise ValueError(f"Could not find 5-ratio cw_crops in {md_path}")
    return [[int(x) for x in m.group(i).split(",")] for i in range(1, 6)]


def build_circular_mask(size: int = 512, r_inner: float = 228.0, r_outer: float = 248.0) -> Image.Image:
    mask = Image.new("L", (size, size), 0)
    cx = cy = (size - 1) / 2.0
    px = mask.load()
    span = max(1.0, r_outer - r_inner)
    for y in range(size):
        dy = y - cy
        for x in range(size):
            d = math.hypot(x - cx, dy)
            if d <= r_inner:
                px[x, y] = 255
            elif d >= r_outer:
                px[x, y] = 0
            else:
                t = (r_outer - d) / span
                s = t * t * (3.0 - 2.0 * t)
                px[x, y] = int(round(s * 255))
    return mask


CIRCLE_MASK_512 = build_circular_mask(512, 228.0, 248.0)


def render_9slice(src: Image.Image, target_size: tuple[int, int], border: int | None = None) -> Image.Image:
    tw, th = target_size
    sw, sh = src.size
    if sw <= 4 or sh <= 4 or tw <= 4 or th <= 4:
        return src.resize((tw, th), Image.Resampling.LANCZOS)
    b = border if border is not None else max(4, min(sw // 4, sh // 4))
    bx = min(b, (tw - 2) // 2, (sw - 2) // 2)
    by = min(b, (th - 2) // 2, (sh - 2) // 2)
    if bx <= 1 or by <= 1:
        return src.resize((tw, th), Image.Resampling.LANCZOS)
    out = Image.new("RGBA", (tw, th), (0, 0, 0, 0))
    # Corners
    out.paste(src.crop((0, 0, bx, by)), (0, 0))
    out.paste(src.crop((sw - bx, 0, sw, by)), (tw - bx, 0))
    out.paste(src.crop((0, sh - by, bx, sh)), (0, th - by))
    out.paste(src.crop((sw - bx, sh - by, sw, sh)), (tw - bx, th - by))
    # Top/Bottom edges
    mw, mh = tw - 2 * bx, th - 2 * by
    if mw > 0:
        out.paste(src.crop((bx, 0, sw - bx, by)).resize((mw, by), Image.Resampling.BILINEAR), (bx, 0))
        out.paste(src.crop((bx, sh - by, sw - bx, sh)).resize((mw, by), Image.Resampling.BILINEAR), (bx, th - by))
    # Left/Right edges
    if mh > 0:
        out.paste(src.crop((0, by, bx, sh - by)).resize((bx, mh), Image.Resampling.BILINEAR), (0, by))
        out.paste(src.crop((sw - bx, by, sw, sh - by)).resize((bx, mh), Image.Resampling.BILINEAR), (tw - bx, by))
    # Center
    if mw > 0 and mh > 0:
        out.paste(src.crop((bx, by, sw - bx, sh - by)).resize((mw, mh), Image.Resampling.BILINEAR), (bx, by))
    return out


def tint_image(im: Image.Image, color_rgba: tuple[int, int, int, int], strength: float = 0.28) -> Image.Image:
    base = im.convert("RGBA")
    overlay = Image.new("RGBA", base.size, (*color_rgba[:3], int(255 * strength)))
    comp = Image.alpha_composite(base, overlay)
    r, g, b, _ = comp.split()
    _, _, _, a = base.split()
    return Image.merge("RGBA", (r, g, b, a))


def paste_atlas_sprite(atlas: Image.Image, rect: tuple[int, int, int, int], patch: Image.Image) -> None:
    x, y, w, h = rect
    assert x >= 0 and y >= 0 and x + w <= atlas.width and y + h <= atlas.height, (rect, atlas.size)
    if patch.size != (w, h):
        patch = patch.resize((w, h), Image.Resampling.LANCZOS)
    patch = patch.convert("RGBA")
    clear_box = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    atlas.paste(clear_box, (x, y))
    atlas.paste(patch, (x, y), patch)


def generate_ad124_ui(f_root: Path) -> list[str]:
    ad_dir = OUT_ROOT / "assets/ui/ad124"
    ad_dir.mkdir(parents=True, exist_ok=True)
    panel = Image.open(f_root / "九宫格/panel_羊皮纸面板_9s_256.png").convert("RGBA")
    title = Image.open(f_root / "九宫格/title_标题条_3s_h90.png").convert("RGBA")
    resbar = Image.open(f_root / "HUD/hud_resbar_资源条_深色_9s.png").convert("RGBA")
    btn_blue_full = Image.open(f_root / "按钮四态/btn_蓝_次操作_常态_normal.png").convert("RGBA")
    btn_blue = btn_blue_full.crop((28, 28, 328, 100))
    close_img = Image.open(f_root / "图标/圆形功能钮/icon_close_关闭_104.png").convert("RGBA")

    # Parchment centers for tiled paper surfaces
    paper_tile = panel.crop((48, 48, 208, 208)).resize((256, 256), Image.Resampling.LANCZOS)
    paper_large = Image.new("RGBA", (512, 512))
    for ox in (0, 256):
        for oy in (0, 256):
            paper_large.paste(paper_tile, (ox, oy))
    dark_paper = resbar.crop((96, 18, resbar.width - 96, resbar.height - 18)).resize((256, 256), Image.Resampling.LANCZOS)

    files: dict[str, Image.Image] = {
        "paper_large.png": paper_large,
        "paper.png": paper_tile,
        "dark_paper.png": dark_paper,
        # Frame edges (32px thickness matching panel 9-slice frame)
        "frame_tl.png": panel.crop((0, 0, 32, 32)),
        "frame_tr.png": panel.crop((224, 0, 256, 32)),
        "frame_bl.png": panel.crop((0, 224, 32, 256)),
        "frame_br.png": panel.crop((224, 224, 256, 256)),
        "frame_top.png": panel.crop((48, 0, 208, 32)),
        "frame_bottom.png": panel.crop((48, 224, 208, 256)),
        "frame_left.png": panel.crop((0, 48, 32, 208)),
        "frame_right.png": panel.crop((224, 48, 256, 208)),
        # Title 3-slice (450x90)
        "title_left.png": title.crop((0, 0, 64, 90)),
        "title_middle.png": title.crop((90, 0, 360, 90)),
        "title_right.png": title.crop((386, 0, 450, 90)),
        # Blue button 3-slice (300x72)
        "blue_left.png": btn_blue.crop((0, 0, 40, 72)),
        "blue_middle.png": btn_blue.crop((60, 0, 240, 72)),
        "blue_right.png": btn_blue.crop((260, 0, 300, 72)),
        "close.png": close_img,
    }
    written = []
    for name, img in files.items():
        p = ad_dir / name
        img.save(p, "PNG", optimize=True)
        written.append(f"assets/ui/ad124/{name}")
    return written


def reskin_stock_atlases_and_frame(f_root: Path) -> tuple[list[dict], str]:
    # Decrypt stock UI XMLs & load stock PNGs directly from STOCK_APK
    rects_by_atlas: dict[str, dict[str, tuple[int, int, int, int]]] = {}
    raw_images: dict[str, Image.Image] = {}
    with ZipFile(STOCK_APK, "r") as zf:
        guard = zf.read("lib/arm64-v8a/libew6guard.so")
        chacha_key = elf_va(guard, 0x12A0, 16) + elf_va(guard, 0x1310, 16)
        stock_pub = Ed25519PublicKey.from_public_bytes(elf_va(guard, 0x13B0, 32))

        for name in ("image_ui_hd", "image_ui_hd2", "image_ui_hd3"):
            xml_rel = f"image/{name}.xml"
            png_rel = f"assets/image/{name}.png"
            xml_txt = decrypt_ew6grd1(zf.read("assets/" + xml_rel), xml_rel, chacha_key, stock_pub).decode("utf-8", errors="ignore")
            rects_by_atlas[name] = {
                n: (int(x), int(y), int(w), int(h))
                for n, x, y, w, h in re.findall(r'<Image\s+name="([^"]+)"\s+x="(\d+)"\s+y="(\d+)"\s+w="(\d+)"\s+h="(\d+)"', xml_txt)
            }
            raw_images[name] = Image.open(io.BytesIO(zf.read(png_rel))).convert("RGBA")

        stock_frame = Image.open(io.BytesIO(zf.read("assets/image/frame_general_photo.png"))).convert("RGBA")

    # Load Grok v2 formal slices
    panel = Image.open(f_root / "九宫格/panel_羊皮纸面板_9s_256.png").convert("RGBA")
    slot = Image.open(f_root / "九宫格/slot_装备技能槽_9s_96.png").convert("RGBA")
    pframe = Image.open(f_root / "九宫格/portrait_立绘框_9s_160.png").convert("RGBA")
    title = Image.open(f_root / "九宫格/title_标题条_3s_h90.png").convert("RGBA")
    namebar = Image.open(f_root / "九宫格/name_名牌条_3s_h80.png").convert("RGBA")
    resbar = Image.open(f_root / "HUD/hud_resbar_资源条_深色_9s.png").convert("RGBA")
    btn_red = Image.open(f_root / "按钮四态/btn_红_主操作_常态_normal.png").convert("RGBA").crop((28, 28, 328, 100))
    btn_red_sel = Image.open(f_root / "按钮四态/btn_红_主操作_选中_selected.png").convert("RGBA").crop((28, 28, 328, 100))
    btn_blue = Image.open(f_root / "按钮四态/btn_蓝_次操作_常态_normal.png").convert("RGBA").crop((28, 28, 328, 100))
    btn_blue_sel = Image.open(f_root / "按钮四态/btn_蓝_次操作_选中_selected.png").convert("RGBA").crop((28, 28, 328, 100))
    icon_close = Image.open(f_root / "图标/圆形功能钮/icon_close_关闭_104.png").convert("RGBA")
    icon_back = Image.open(f_root / "图标/圆形功能钮/icon_back_返回_140.png").convert("RGBA")
    icon_scroll = Image.open(f_root / "图标/圆形功能钮/icon_scroll_读档_140.png").convert("RGBA")
    hud_endturn = Image.open(f_root / "HUD/hud_end_turn_结束回合_128.png").convert("RGBA")
    hud_pause = Image.open(f_root / "HUD/hud_pause_暂停_85.png").convert("RGBA")
    lock_img = Image.open(f_root / "控件/lock_章节锁_54x64.png").convert("RGBA")
    lock_crop = lock_img.crop(lock_img.getbbox())
    slider_knob = Image.open(f_root / "控件/slider_滑块_44.png").convert("RGBA")
    slider_crop = slider_knob.crop(slider_knob.getbbox())
    bar_track = Image.open(f_root / "HUD/bar_编制条_底槽_3s_120x14.png").convert("RGBA")
    bar_ally = Image.open(f_root / "HUD/bar_编制条_友军_3s_120x14.png").convert("RGBA")
    load_track = Image.open(f_root / "控件/loading_载入线_底_1000x24.png").convert("RGBA").crop((0, 9, 1000, 17))
    era_stock_sel = Image.open(f_root / "HUD/era_tile_原版_选中_9s_261x131.png").convert("RGBA")
    era_preq_norm = Image.open(f_root / "HUD/era_tile_前传_常态_9s_261x131.png").convert("RGBA")

    # Reskin frame_general_photo.png preserving stock center circular cutout alpha
    reskinned_frame_rgb = render_9slice(pframe, (256, 256), border=36)
    _, _, _, stock_alpha = stock_frame.split()
    r, g, b, _ = reskinned_frame_rgb.split()
    frame_out = Image.merge("RGBA", (r, g, b, stock_alpha))
    frame_dst = OUT_ROOT / "assets/image/frame_general_photo.png"
    frame_dst.parent.mkdir(parents=True, exist_ok=True)
    frame_out.save(frame_dst, "PNG", optimize=True)

    manifest_entries: list[dict] = []

    def apply(atlas_name: str, sprite_name: str, patch_fn, source_desc: str):
        rect = rects_by_atlas[atlas_name].get(sprite_name)
        assert rect is not None, f"Missing sprite {sprite_name} in {atlas_name}.xml"
        _, _, w, h = rect
        patch = patch_fn(w, h)
        paste_atlas_sprite(raw_images[atlas_name], rect, patch)
        manifest_entries.append({
            "atlas": f"assets/image/{atlas_name}.png",
            "sprite": sprite_name,
            "rect": list(rect),
            "grokSource": source_desc,
        })

    # --- Atlas 1: image_ui_hd.png ---
    apply("image_ui_hd", "win_background.png", lambda w, h: render_9slice(panel, (w, h), 36), "panel_羊皮纸面板_9s_256.png")
    apply("image_ui_hd", "frame_operation.png", lambda w, h: render_9slice(resbar, (w, h), 28), "hud_resbar_资源条_深色_9s.png")
    apply("image_ui_hd", "general_select.png", lambda w, h: render_9slice(tint_image(pframe, (240, 198, 92, 255), 0.35), (w, h), 18), "portrait_立绘框_9s_160.png")
    apply("image_ui_hd", "btn_luck_toolbar.png", lambda w, h: render_9slice(btn_red, (w, h), 18), "btn_红_主操作_常态_normal.png")

    name_strip = namebar.crop((180, 0, 187, 80))
    apply("image_ui_hd", "bg_general_name_0.png", lambda w, h: name_strip.resize((w, h), Image.Resampling.BILINEAR), "name_名牌条_3s_h80.png")
    apply("image_ui_hd", "bg_general_name_1.png", lambda w, h: tint_image(name_strip, (230, 186, 76, 255), 0.32).resize((w, h), Image.Resampling.BILINEAR), "name_名牌条_gold")
    apply("image_ui_hd", "bg_general_name_2.png", lambda w, h: tint_image(name_strip, (170, 102, 214, 255), 0.32).resize((w, h), Image.Resampling.BILINEAR), "name_名牌条_purple")
    apply("image_ui_hd", "bg_general_name_3.png", lambda w, h: tint_image(name_strip, (76, 146, 216, 255), 0.32).resize((w, h), Image.Resampling.BILINEAR), "name_名牌条_blue")
    apply("image_ui_hd", "bg_general_name_4.png", lambda w, h: tint_image(name_strip, (86, 174, 118, 255), 0.32).resize((w, h), Image.Resampling.BILINEAR), "name_名牌条_green")

    for sp, col, tag in [
        ("gen_frame0.png", (128, 120, 110, 255), "slot_neutral"),
        ("gen_frame1.png", (236, 192, 86, 255), "slot_gold"),
        ("gen_frame2.png", (176, 110, 222, 255), "slot_purple"),
        ("gen_frame3.png", (86, 154, 224, 255), "slot_blue"),
        ("gen_frame4.png", (90, 182, 122, 255), "slot_green"),
        ("gen_frame_t1.png", (236, 192, 86, 255), "slot_t1"),
        ("gen_frame_t2.png", (176, 110, 222, 255), "slot_t2"),
        ("gen_frame_t3.png", (86, 154, 224, 255), "slot_t3"),
    ]:
        apply("image_ui_hd", sp, lambda w, h, c=col: tint_image(slot, c, 0.38).resize((w, h), Image.Resampling.LANCZOS), f"slot_装备技能槽_9s_96 ({tag})")

    for sp in ("bg_resnum.png", "bg_res_num.png", "bg_res_num2.png", "bg_army_lock.png", "bg_loading_general.png"):
        apply("image_ui_hd", sp, lambda w, h: resbar.crop((40, 10, resbar.width - 40, resbar.height - 10)).resize((w, h), Image.Resampling.BILINEAR), "hud_resbar_资源条_深色_9s.png")

    for sp in ("prog_bar.png", "prog_generalinfo_exp.png"):
        apply("image_ui_hd", sp, lambda w, h: bar_ally.resize((w, h), Image.Resampling.BILINEAR), "bar_编制条_友军_3s_120x14.png")
    apply("image_ui_hd", "prog_bg2.png", lambda w, h: bar_track.resize((w, h), Image.Resampling.BILINEAR), "bar_编制条_底槽_3s_120x14.png")
    apply("image_ui_hd", "slider_thumb.png", lambda w, h: slider_crop.resize((w, h), Image.Resampling.LANCZOS), "slider_滑块_44.png")
    # Ensure block.png stays pure opaque white (255,255,255,255)
    apply("image_ui_hd", "block.png", lambda w, h: Image.new("RGBA", (w, h), (255, 255, 255, 255)), "solid_white_block")

    # --- Atlas 2: image_ui_hd2.png ---
    apply("image_ui_hd2", "genbtn1.png", lambda w, h: render_9slice(btn_red, (w, h), 14), "btn_红_主操作_常态_normal.png")
    apply("image_ui_hd2", "genbtn2.png", lambda w, h: render_9slice(btn_blue, (w, h), 14), "btn_蓝_次操作_常态_normal.png")
    apply("image_ui_hd2", "genbtn3.png", lambda w, h: render_9slice(btn_red_sel, (w, h), 14), "btn_红_主操作_选中_selected.png")
    apply("image_ui_hd2", "btn_back.png", lambda w, h: render_9slice(btn_blue, (w, h), 18), "btn_蓝_次操作_常态_normal.png")
    apply("image_ui_hd2", "btn_close.png", lambda w, h: render_9slice(btn_red, (w, h), 18), "btn_红_主操作_常态_normal.png")
    apply("image_ui_hd2", "btn_equip_shop.png", lambda w, h: render_9slice(btn_blue, (w, h), 18), "btn_蓝_次操作_常态_normal.png")
    apply("image_ui_hd2", "btn_equipments.png", lambda w, h: render_9slice(btn_blue_sel, (w, h), 18), "btn_蓝_次操作_选中_selected.png")
    apply("image_ui_hd2", "btn_endturn.png", lambda w, h: hud_endturn.resize((w, h), Image.Resampling.LANCZOS), "hud_end_turn_结束回合_128.png")
    apply("image_ui_hd2", "btn_pause.png", lambda w, h: hud_pause.resize((w, h), Image.Resampling.LANCZOS), "hud_pause_暂停_85.png")
    apply("image_ui_hd2", "generalshop_tab1.png", lambda w, h: render_9slice(era_preq_norm, (w, h), 14), "era_tile_前传_常态_9s_261x131.png")
    apply("image_ui_hd2", "generalshop_tab2.png", lambda w, h: render_9slice(era_stock_sel, (w, h), 14), "era_tile_原版_选中_9s_261x131.png")
    for sp in ("bg_load.png", "bg_load1.png", "bg_load2.png", "bg_load3.png"):
        apply("image_ui_hd2", sp, lambda w, h: render_9slice(btn_blue, (w, h), 18), "btn_蓝_次操作_常态_normal.png")
    apply("image_ui_hd2", "bg_conquest_top.png", lambda w, h: render_9slice(resbar, (w, h), 18), "hud_resbar_资源条_深色_9s.png")
    apply("image_ui_hd2", "icon_load.png", lambda w, h: icon_scroll.resize((w, h), Image.Resampling.LANCZOS), "icon_scroll_读档_140.png")

    # --- Atlas 3: image_ui_hd3.png ---
    apply("image_ui_hd3", "genbtn4.png", lambda w, h: render_9slice(btn_blue_sel, (w, h), 14), "btn_蓝_次操作_选中_selected.png")
    apply("image_ui_hd3", "bg_tmpform_title.png", lambda w, h: render_9slice(title, (w, h), 24), "title_标题条_3s_h90.png")
    apply("image_ui_hd3", "lock.png", lambda w, h: lock_crop.resize((w, h), Image.Resampling.LANCZOS), "lock_章节锁_54x64.png")
    apply("image_ui_hd3", "equip_lock.png", lambda w, h: lock_crop.resize((w, h), Image.Resampling.LANCZOS), "lock_章节锁_54x64.png")
    apply("image_ui_hd3", "bg_stage_1.png", lambda w, h: render_9slice(btn_blue, (w, h), 18), "btn_蓝_次操作_常态_normal.png")
    apply("image_ui_hd3", "bg_stage_2.png", lambda w, h: render_9slice(btn_red, (w, h), 18), "btn_红_主操作_常态_normal.png")
    apply("image_ui_hd3", "bg_stage_3.png", lambda w, h: render_9slice(title, (w, h), 20), "title_标题条_3s_h90.png")
    apply("image_ui_hd3", "bg_stage_name.png", lambda w, h: render_9slice(namebar, (w, h), 14), "name_名牌条_3s_h80.png")
    apply("image_ui_hd3", "bg_stage_desc.png", lambda w, h: render_9slice(resbar, (w, h), 12), "hud_resbar_资源条_深色_9s.png")
    apply("image_ui_hd3", "bg_loading.png", lambda w, h: load_track.resize((w, h), Image.Resampling.BILINEAR), "loading_载入线_底_1000x24.png")

    for name, img in raw_images.items():
        out_p = OUT_ROOT / f"assets/image/{name}.png"
        out_p.parent.mkdir(parents=True, exist_ok=True)
        img.save(out_p, "PNG", optimize=True)

    return manifest_entries, "assets/image/frame_general_photo.png"


def render_signature_icons(f_root: Path) -> list[str]:
    gens = json.loads(GEN_BAL_PATH.read_text(encoding="utf-8"))
    slot_bg = Image.open(f_root / "九宫格/slot_装备技能槽_9s_96.png").convert("RGBA").resize((120, 120), Image.Resampling.LANCZOS)
    skill_cache: dict[str, Image.Image] = {}
    out_paths: list[str] = []
    for g in gens:
        meta = g["SignatureSkillMeta"]
        sid = int(meta["skillId"])
        icon_name = meta["iconSource"]
        if icon_name not in skill_cache:
            skill_cache[icon_name] = Image.open(f_root / "图标/技能装备" / icon_name).convert("RGBA").resize((94, 94), Image.Resampling.LANCZOS)
        frame = slot_bg.copy()
        rim = QUALITY_RIM.get(int(g["Quality"]), QUALITY_RIM[3])
        d = ImageDraw.Draw(frame, "RGBA")
        d.rounded_rectangle([3, 3, 116, 116], radius=14, outline=rim, width=3)
        frame.alpha_composite(skill_cache[icon_name], (13, 13))
        rel = f"assets/image_ananke/signature_{sid}.png"
        out_p = OUT_ROOT / rel
        out_p.parent.mkdir(parents=True, exist_ok=True)
        frame.save(out_p, "PNG", optimize=True)
        out_paths.append(rel)
    return out_paths


def render_hd_era_covers_and_stages(theme_masters: list[Path]) -> dict:
    chapters = json.loads((GEN_DATA_DIR / "ananke_chapters.json").read_text(encoding="utf-8"))
    conquests = json.loads((GEN_DATA_DIR / "ananke_conquest_scenarios.json").read_text(encoding="utf-8"))
    assert FONT_CN.is_file(), f"Missing merged CN font: {FONT_CN}"
    font_year = ImageFont.truetype(str(FONT_CN), 44)
    font_title = ImageFont.truetype(str(FONT_CN), 64)

    conq_mask = Image.new("L", (774, 801), 0)
    ImageDraw.Draw(conq_mask).rounded_rectangle([14, 14, 759, 786], radius=28, fill=255)

    # Cache loaded 2560x1440 master paintings
    master_cache: dict[int, Image.Image] = {}
    def get_master(idx: int) -> Image.Image:
        if idx not in master_cache:
            master_cache[idx] = Image.open(theme_masters[idx]).convert("RGB")
        return master_cache[idx]

    chapter_crops = [
        (0.50, 0.45),  # 201 epic A
        (0.28, 0.55),  # 202 epic B
        (0.50, 0.48),  # 203 archaic
        (0.52, 0.46),  # 204 classical A
        (0.25, 0.52),  # 205 classical B
        (0.45, 0.46),  # 206 hellenistic A
        (0.70, 0.50),  # 207 hellenistic B
        (0.45, 0.48),  # 208 republic A
        (0.68, 0.46),  # 209 republic B
        (0.50, 0.45),  # 210 empire
        (0.50, 0.46),  # 211 crisis
        (0.50, 0.46),  # 212 late_roman
    ]

    ch_pngs, ch_webps, bg_webps, stage_webps = [], [], [], []
    # Distinct 4 stage crop boxes inside 2560x1440 for each chapter
    stage_boxes = [
        (0, 0, 2560, 1440),          # full panorama
        (0, 80, 1680, 1025),         # left dramatic focus (16:9)
        (880, 100, 2560, 1045),      # right dramatic focus (16:9)
        (360, 220, 2200, 1255),      # central hero focus (16:9)
    ]

    for ch_idx, ch in enumerate(chapters):
        cid = int(ch["chapterId"])
        t_idx = ERA_TO_THEME_IDX[ch["eraKey"]]
        master = get_master(t_idx)
        cx, cy = chapter_crops[ch_idx]

        # 1. chapter_201..212.png (700x478 RGB PNG)
        png_img = ImageOps.fit(master, (700, 478), Image.Resampling.LANCZOS, centering=(cx, cy))
        if ch_idx in (1, 4, 6, 8):
            png_img = ImageEnhance.Color(png_img).enhance(0.90)
        p_png = OUT_ROOT / f"assets/image/campaign_chapters/chapter_{cid}.png"
        p_png.parent.mkdir(parents=True, exist_ok=True)
        png_img.save(p_png, "PNG", optimize=True)
        ch_pngs.append(f"assets/image/campaign_chapters/chapter_{cid}.png")

        # 2. ch_201..212.webp (1024x576 RGB WebP)
        ch_img = ImageOps.fit(master, (1024, 576), Image.Resampling.LANCZOS, centering=(cx, cy))
        p_webp = OUT_ROOT / f"assets/image/ananke/chapters/ch_{cid}.webp"
        p_webp.parent.mkdir(parents=True, exist_ok=True)
        ch_img.save(p_webp, "WEBP", quality=90, method=4)
        ch_webps.append(f"assets/image/ananke/chapters/ch_{cid}.webp")

        # 3. bgs/campaign_201..212.webp (654x187 RGBA WebP)
        band = ImageOps.fit(master.crop((0, 320, 2560, 1120)), (654, 187), Image.Resampling.LANCZOS, centering=(cx, 0.5)).convert("RGBA")
        # Subtle warm dark readability gradient
        grad = Image.new("RGBA", (654, 187), (16, 12, 10, 88))
        band = Image.alpha_composite(band, grad)
        p_bg = OUT_ROOT / f"assets/image/bgs/campaign_{cid}.webp"
        p_bg.parent.mkdir(parents=True, exist_ok=True)
        band.save(p_bg, "WEBP", quality=90, method=4)
        bg_webps.append(f"assets/image/bgs/campaign_{cid}.webp")

        # 4. 4 Stage thumbnails per chapter -> stage_28001..28048.webp (640x360 RGB WebP, 0 text)
        for s_idx, mid in enumerate(ch["missionIds"]):
            crop_box = stage_boxes[s_idx % 4]
            s_img = master.crop(crop_box).resize((640, 360), Image.Resampling.LANCZOS)
            p_stage = OUT_ROOT / f"assets/image/ananke/stages/stage_{mid}.webp"
            p_stage.parent.mkdir(parents=True, exist_ok=True)
            s_img.save(p_stage, "WEBP", quality=88, method=4)
            stage_webps.append(f"assets/image/ananke/stages/stage_{mid}.webp")

    # 5. Conquest cards: assets/image/conquest_101..110.webp (774x801 RGBA PNG bytes saved with .webp filename)
    conq_files = []
    conq_centerings = {
        101: (0.50, 0.45),
        102: (0.50, 0.48),
        103: (0.50, 0.45),
        104: (0.42, 0.45),
        105: (0.68, 0.48),
        106: (0.40, 0.46),
        107: (0.66, 0.48),
        108: (0.50, 0.45),
        109: (0.50, 0.48),
        110: (0.50, 0.46),
    }
    for cq in conquests:
        sid = int(cq["scenarioId"])
        t_idx = ERA_TO_THEME_IDX[cq["eraKey"]]
        master = get_master(t_idx)
        card = ImageOps.fit(master, (774, 801), Image.Resampling.LANCZOS, centering=conq_centerings[sid]).convert("RGBA")
        # Dark bottom gradient band + subtle gilded plaque for legible typography
        grad = Image.new("RGBA", (774, 801), (0, 0, 0, 0))
        gd = ImageDraw.Draw(grad)
        for yy in range(440, 801):
            t = (yy - 440) / 360.0
            a = int(min(225, 225 * (t ** 1.3)))
            gd.line([(0, yy), (773, yy)], fill=(14, 10, 8, a))
        gd.rounded_rectangle([54, 544, 720, 738], radius=16, fill=(44, 14, 16, 205), outline=(218, 182, 102, 220), width=3)
        gd.rounded_rectangle([14, 14, 759, 786], radius=28, outline=(218, 182, 102, 225), width=5)
        gd.rounded_rectangle([24, 24, 749, 776], radius=22, outline=(120, 88, 42, 180), width=2)
        card = Image.alpha_composite(card, grad)

        # Render Chinese era year & title
        year_lbl, title_lbl = CONQUEST_TITLES_ZH[sid]
        td = ImageDraw.Draw(card)
        yb = td.textbbox((0, 0), year_lbl, font=font_year)
        yw = yb[2] - yb[0]
        tb = td.textbbox((0, 0), title_lbl, font=font_title)
        tw = tb[2] - tb[0]
        td.text(((774 - yw) / 2 + 2, 566 + 2), year_lbl, font=font_year, fill=(10, 8, 6, 235))
        td.text(((774 - yw) / 2, 566), year_lbl, font=font_year, fill=(236, 198, 114, 255))
        td.text(((774 - tw) / 2 + 2, 628 + 2), title_lbl, font=font_title, fill=(10, 8, 6, 240))
        td.text(((774 - tw) / 2, 628), title_lbl, font=font_title, fill=(248, 240, 222, 255))

        # Apply clean rounded-rect alpha mask & save PNG format under .webp path (matching stock conquest_1.webp!)
        r, g, b, _ = card.split()
        out_card = Image.merge("RGBA", (r, g, b, conq_mask))
        p_cq = OUT_ROOT / f"assets/image/conquest_{sid}.webp"
        p_cq.parent.mkdir(parents=True, exist_ok=True)
        out_card.save(p_cq, "PNG", optimize=True)
        conq_files.append(f"assets/image/conquest_{sid}.webp")

    return {
        "chapterPngs": ch_pngs,
        "chapterWebps": ch_webps,
        "campaignBgs": bg_webps,
        "conquestCards": conq_files,
        "stageWebps": stage_webps,
    }


def integrate() -> dict:
    if OUT_ROOT.exists():
        shutil.rmtree(OUT_ROOT)
    OUT_ROOT.mkdir(parents=True, exist_ok=True)

    # 1. Pure-English brand logo
    logo_1x = GROK / "E_品牌/logo.png"
    logo_2x = GROK / "E_品牌/ANANKE_logo_1254x380@2x.png"
    assert logo_1x.is_file() and logo_2x.is_file()
    copy_file(logo_1x, OUT_ROOT / "assets/image/ananke/logo.png")
    copy_file(logo_2x, OUT_ROOT / "assets/image/ananke/logo@2x.png")

    # 2. Game APK launcher icons (matching exact stock mipmap dimensions & modes)
    icon_full = GROK / "E_品牌/ANANKE_icon_game_1024_满版.png"
    icon_round = GROK / "E_品牌/ANANKE_icon_game_1024_圆角透明.png"
    inst_icon = GROK / "E_品牌/ANANKE_icon_installer_1024_圆角透明.png"
    assert icon_full.is_file() and icon_round.is_file() and inst_icon.is_file()

    game_mipmaps: list[dict] = []
    with ZipFile(STOCK_APK) as sz:
        for zi in sorted(sz.infolist(), key=lambda x: x.filename):
            if "mipmap" in zi.filename and zi.filename.endswith(".png"):
                bname = Path(zi.filename).name
                if bname.startswith("border_"):
                    continue
                with Image.open(io.BytesIO(sz.read(zi.filename))) as sim:
                    target_sz = sim.size
                    target_mode = "RGB" if sim.mode == "RGB" else "RGBA"
                src_img = icon_full if bname in ("icon.png", "icon_background.png") else icon_round
                out_icon = OUT_ROOT / zi.filename
                save_resized_png(src_img, out_icon, target_sz, mode=target_mode)
                game_mipmaps.append({"path": zi.filename, "size": list(target_sz), "mode": target_mode, "bytes": out_icon.stat().st_size})

    # Installer mipmap launcher icons across mdpi..xxxhdpi
    installer_mipmaps: list[dict] = []
    for density_dir, px in (
        ("mipmap-mdpi", 48),
        ("mipmap-hdpi", 72),
        ("mipmap-xhdpi", 96),
        ("mipmap-xxhdpi", 144),
        ("mipmap-xxxhdpi", 192),
    ):
        dst = INSTALLER_RES / density_dir / "ic_launcher.png"
        save_resized_png(inst_icon, dst, (px, px), mode="RGBA")
        installer_mipmaps.append({"path": str(dst.relative_to(ROOT)), "size": [px, px], "bytes": dst.stat().st_size})

    # 3. 14 Refined Era Dynamic Main Menus
    c2_root = GROK / "C2_主菜单精修"
    theme_dirs = sorted(d for d in c2_root.iterdir() if d.is_dir())
    assert len(theme_dirs) == 14, f"Expected 14 theme dirs, got {len(theme_dirs)}"

    themes_info: list[dict] = []
    theme_masters: list[Path] = []
    for idx, tdir in enumerate(theme_dirs):
        main_pngs = list(tdir.glob("*_合成无字主图_2560x1440.png"))
        assert len(main_pngs) == 1, f"Missing 2560x1440 master in {tdir}"
        theme_masters.append(main_pngs[0])
        crops = parse_cw_crops(tdir / "00_说明.md")

        t_main = OUT_ROOT / f"assets/image/ananke/themes/t{idx:02d}.png"
        save_resized_png(main_pngs[0], t_main, (1920, 1080), mode="RGB")

        layers_dir = tdir / "分层PNG"
        sky_files = sorted(layers_dir.glob("L0_sky*.png"))
        assert len(sky_files) == 1, f"Missing L0_sky in {layers_dir}"
        t_sky = OUT_ROOT / f"assets/image/ananke/themes/t{idx:02d}_sky.png"
        save_resized_png(sky_files[0], t_sky, (1280, 720), mode="RGB")

        mid_files = sorted(layers_dir.glob("L1_mid*.png"))
        fx_files = sorted(layers_dir.glob("L3_fx*.png"))
        fore_files = sorted(layers_dir.glob("L2_fore*.png"))
        fg_canvas = Image.new("RGBA", (2560, 1440), (0, 0, 0, 0))
        for lp in [*mid_files, *fx_files, *fore_files]:
            with Image.open(lp) as lim:
                layer = lim.convert("RGBA")
                if layer.size != (2560, 1440):
                    layer = layer.resize((2560, 1440), Image.Resampling.LANCZOS)
                fg_canvas.alpha_composite(layer)
        fg_resized = fg_canvas.resize((1280, 720), Image.Resampling.LANCZOS)
        t_fg = OUT_ROOT / f"assets/image/ananke/themes/t{idx:02d}_fg.png"
        t_fg.parent.mkdir(parents=True, exist_ok=True)
        fg_resized.save(t_fg, "PNG", optimize=True)

        themes_info.append({
            "index": idx,
            "dir": tdir.name,
            "zh": THEME_TITLES_ZH_EN[idx][0],
            "en": THEME_TITLES_ZH_EN[idx][1],
            "cw_crops": crops,
            "mainPng": str(t_main.relative_to(OUT_ROOT)),
            "mainBytes": t_main.stat().st_size,
            "skyPng": str(t_sky.relative_to(OUT_ROOT)),
            "skyBytes": t_sky.stat().st_size,
            "fgPng": str(t_fg.relative_to(OUT_ROOT)),
            "fgBytes": t_fg.stat().st_size,
        })

    # 4. ONLY the 12 actively referenced UI slices under assets/image/ananke/ui/ (zero dead files!)
    f_root = GROK / "F_UI切图"
    ui_copied: list[str] = []
    for src_rel, (dst_rel, crop_box) in ACTIVE_ANANKE_UI_MAP.items():
        src = f_root / src_rel
        assert src.is_file(), f"Missing Grok UI slice: {src}"
        dst = OUT_ROOT / dst_rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        if crop_box is None:
            copy_file(src, dst)
        else:
            with Image.open(src) as sim:
                sim.convert("RGBA").crop(crop_box).save(dst, "PNG", optimize=True)
        ui_copied.append(dst_rel)

    # 5. Generate ui/ad124/* + Reskin Stock UI Atlases & frame_general_photo.png
    ad124_files = generate_ad124_ui(f_root)
    atlas_entries, frame_path = reskin_stock_atlases_and_frame(f_root)

    # 6. Render 97 Signature Skill Icons -> assets/image_ananke/signature_880001..880097.png
    sig_icons = render_signature_icons(f_root)

    # 7. Formal Ch1 Feathered Circular 512x512 RGBA Portraits (59004, 59044..59048)
    formal_portraits = []
    portrait_ids = [
        (59004, "59004_agamemnon"),
        (59044, "59044_ajax"),
        (59045, "59045_menelaus"),
        (59046, "59046_diomedes"),
        (59047, "59047_nestor"),
        (59048, "59048_protesilaus"),
    ]
    bg_zero = Image.new("RGBA", (512, 512), (0, 0, 0, 0))
    for gid, prefix in portrait_ids:
        sq = f_root / f"人物头像/{prefix}_方形512.png"
        assert sq.is_file(), f"Missing Grok portrait: {sq}"
        out_webp = OUT_ROOT / f"assets/image/generalphoto/ananke_{gid}.webp"
        out_webp.parent.mkdir(parents=True, exist_ok=True)
        with Image.open(sq) as pim:
            src_rgba = pim.convert("RGBA").resize((512, 512), Image.Resampling.LANCZOS)
            circ = Image.composite(src_rgba, bg_zero, CIRCLE_MASK_512)
            circ.save(out_webp, "WEBP", lossless=True, method=4)
        formal_portraits.append({"generalId": gid, "webp": f"assets/image/generalphoto/ananke_{gid}.webp", "size": [512, 512], "mode": "RGBA"})

    # 8. Formal Ch1 Unit Cards (400001..400003) in 458x150 RGB WebP without squashing
    formal_units = []
    unit_specs = [
        (400001, "U_ANC_01_迈锡尼重装矛兵"),
        (400002, "U_ANC_02_青铜双轮战车贵族"),
        (400003, "U_ANC_03_五十桨长船"),
    ]
    for uid, prefix in unit_specs:
        card = f_root / f"兵种/{prefix}_招募卡图_480x400.png"
        assert card.is_file(), f"Missing Grok unit card: {card}"
        out_webp = OUT_ROOT / f"assets/image/units/unit_{uid}.webp"
        out_webp.parent.mkdir(parents=True, exist_ok=True)
        with Image.open(card) as uim:
            # Trim transparent edges if present, composite over dark parchment background, aspect-preserving crop to 458x150
            rgba = uim.convert("RGBA")
            bbox = rgba.getbbox()
            if bbox:
                rgba = rgba.crop(bbox)
            canvas = Image.new("RGBA", rgba.size, (34, 26, 20, 255))
            canvas.alpha_composite(rgba)
            fitted = ImageOps.fit(canvas.convert("RGB"), (458, 150), Image.Resampling.LANCZOS, centering=(0.5, 0.35))
            fitted.save(out_webp, "WEBP", quality=92, method=4)
        formal_units.append({"unitId": uid, "webp": f"assets/image/units/unit_{uid}.webp", "size": [458, 150]})

    # 9. HD Era Covers (chapter_201..212.png, ch_201..212.webp, bgs/campaign_201..212.webp, conquest_101..110.webp) & 48 Stage Covers
    era_art = render_hd_era_covers_and_stages(theme_masters)

    # Check 0 dead UI files under assets/image/ananke/ui/ & assets/ui/ad124/
    actual_ui_files = sorted(str(p.relative_to(OUT_ROOT)) for p in (OUT_ROOT / "assets/image/ananke/ui").rglob("*") if p.is_file())
    expected_ui_files = sorted(ui_copied)
    assert actual_ui_files == expected_ui_files, (actual_ui_files, expected_ui_files)
    assert not (OUT_ROOT / "assets/image/ananke/portraits").exists()
    assert not (OUT_ROOT / "assets/image/ananke/units").exists()

    total_bytes = sum(p.stat().st_size for p in OUT_ROOT.rglob("*") if p.is_file())
    total_files = sum(1 for p in OUT_ROOT.rglob("*") if p.is_file())

    active_manifest = {
        "schema": 1,
        "status": "PASS",
        "deadUiFiles": 0,
        "deadUiCleanupVerified": True,
        "reskinnedAtlases": ["assets/image/image_ui_hd.png", "assets/image/image_ui_hd2.png", "assets/image/image_ui_hd3.png"],
        "atlasSpriteBindingsCount": len(atlas_entries),
        "atlasSpriteBindings": atlas_entries,
        "frameGeneralPhoto": frame_path,
        "ad124UiTextures": sorted(ad124_files),
        "anankeUiActiveTextures": sorted(ui_copied),
        "signatureSkillIconsCount": len(sig_icons),
        "chapterPngCovers": era_art["chapterPngs"],
        "chapterWebpCovers": era_art["chapterWebps"],
        "campaignBgs": era_art["campaignBgs"],
        "conquestCards": era_art["conquestCards"],
        "stageWebpsCount": len(era_art["stageWebps"]),
    }
    ACTIVE_MANIFEST_OUT.parent.mkdir(parents=True, exist_ok=True)
    ACTIVE_MANIFEST_OUT.write_text(json.dumps(active_manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")

    report = {
        "schema": 2,
        "status": "PASS",
        "outRoot": str(OUT_ROOT.relative_to(ROOT)),
        "totalFiles": total_files,
        "totalBytes": total_bytes,
        "brandLogo": {
            "1x": {"path": "assets/image/ananke/logo.png", "bytes": (OUT_ROOT / "assets/image/ananke/logo.png").stat().st_size},
            "2x": {"path": "assets/image/ananke/logo@2x.png", "bytes": (OUT_ROOT / "assets/image/ananke/logo@2x.png").stat().st_size},
        },
        "gameMipmapsReplaced": len(game_mipmaps),
        "installerMipmapsGenerated": installer_mipmaps,
        "themes14": themes_info,
        "uiSlicesActiveCount": len(ui_copied),
        "ad124UiCount": len(ad124_files),
        "atlasSpritesReskinned": len(atlas_entries),
        "signatureSkillIcons": len(sig_icons),
        "formalPortraitsReplaced": formal_portraits,
        "formalUnitsReplaced": formal_units,
        "hdCoversSummary": {
            "chapterPngs": len(era_art["chapterPngs"]),
            "chapterWebps": len(era_art["chapterWebps"]),
            "campaignBgs": len(era_art["campaignBgs"]),
            "conquestCards": len(era_art["conquestCards"]),
            "stageWebps": len(era_art["stageWebps"]),
        },
        "deadUiFiles": 0,
    }
    REPORT_OUT.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"PASS: Integrated Grok v2 runtime & reskinned assets ({total_files} files, {total_bytes / (1024*1024):.2f} MiB, 0 dead UI files) -> {OUT_ROOT}")
    return report


if __name__ == "__main__":
    integrate()
