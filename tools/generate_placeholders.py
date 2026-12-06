#!/usr/bin/env python3
"""ANANKE 无粗糙文字卡片的基底肖像与兵种图生成：
1. 91 位待补全将领（59001..59097 排除 Ch1 Grok 已交付 6 将）：生成 512x512 RGBA 透明圆角/羽化圆形古典半身像剪影，按兵种与品质配框，绝不含任何文字/编号/方块色卡；
2. 17 个待补全古代兵种（400004..400020）：直接复用 12.5 原包对应古风兵模卡图（458x150 WebP），绝不使用文字框卡片。
章节封面、关卡缩略图、专属技能与时代主菜单已全部由 tools/integrate_grok_v2.py 从 Grok 高清母版渲染，本脚本不再生成任何章节/关卡/技能/主菜单占位图。
"""
from __future__ import annotations

import argparse
import json
import math
import shutil
from pathlib import Path
from zipfile import ZipFile

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
GEN_BAL_PATH = ROOT / "project" / "data" / "ananke_generals_balance.json"
UNIT_BAL_PATH = ROOT / "project" / "data" / "ananke_units_balance.json"
STOCK_APK = ROOT / "vendor" / "stock" / "ttzl12.5_sign.apk.1"
OUT_ROOT = ROOT / "build" / "placeholders"
OUT_ASSETS = OUT_ROOT / "assets"
MANIFEST_OUT = ROOT / "reports" / "placeholder_assets_manifest.json"

GROK_PORTRAIT_GIDS = {59004, 59044, 59045, 59046, 59047, 59048}
GROK_UNIT_IDS = {400001, 400002, 400003}

# Stock Quality colors: 1=Gold, 2=Purple, 3=Blue, 4=Green-Bronze
QUALITY_PALETTES = {
    1: ((54, 34, 24), (168, 122, 48), (242, 206, 114)),
    2: ((46, 30, 56), (126, 76, 152), (212, 174, 232)),
    3: ((24, 42, 68), (62, 110, 166), (166, 208, 244)),
    4: ((30, 50, 38), (68, 118, 86), (168, 214, 176)),
}


def build_circular_mask(size: int = 512, r_inner: float = 228.0, r_outer: float = 248.0) -> Image.Image:
    mask = Image.new("L", (size, size), 0)
    cx = cy = (size - 1) / 2.0
    px = mask.load()
    span = max(1.0, r_outer - r_inner)
    for y in range(size):
        dy = y - cy
        for x in range(size):
            dx = x - cx
            d = math.hypot(dx, dy)
            if d <= r_inner:
                px[x, y] = 255
            elif d >= r_outer:
                px[x, y] = 0
            else:
                t = (r_outer - d) / span
                # Smoothstep feathering
                s = t * t * (3.0 - 2.0 * t)
                px[x, y] = int(round(s * 255))
    return mask


CIRCLE_MASK_512 = build_circular_mask(512, 228.0, 248.0)


def render_classical_bust(gid: int, army_type: int, quality: int) -> Image.Image:
    bg_dark, mid_tone, rim_hi = QUALITY_PALETTES.get(quality, QUALITY_PALETTES[3])
    # Radial parchment/medallion backdrop inside circle
    img = Image.new("RGBA", (512, 512), (*bg_dark, 255))
    glow = Image.new("RGBA", (512, 512), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse([76, 56, 436, 416], fill=(*mid_tone, 145))
    gd.ellipse([136, 98, 376, 338], fill=(*rim_hi, 85))
    glow = glow.filter(ImageFilter.GaussianBlur(36))
    img = Image.alpha_composite(img, glow)

    d = ImageDraw.Draw(img, "RGBA")
    # Decorative classical inner rings (gold/silver/bronze by quality)
    d.ellipse([26, 26, 486, 486], outline=(*rim_hi, 225), width=7)
    d.ellipse([40, 40, 472, 472], outline=(*mid_tone, 200), width=3)

    # Subtle variation per general without any text
    seed_var = ((gid * 37) % 13) - 6
    bust_fill = (24, 20, 18, 238)
    bust_edge = (*rim_hi, 195)
    cloak_fill = (max(0, bg_dark[0] - 8), max(0, bg_dark[1] - 6), max(0, bg_dark[2] - 4), 240)

    # Shoulders & draped chlamys / cuirass
    d.polygon(
        [
            (72, 512),
            (108, 370 + seed_var // 2),
            (184, 336),
            (256, 344),
            (328, 336),
            (404, 370 - seed_var // 2),
            (440, 512),
        ],
        fill=bust_fill,
        outline=bust_edge,
    )
    # Shoulder cloak clasp & bronze pteruges lines
    d.chord([148, 332, 364, 486], start=15, end=165, fill=cloak_fill, outline=(*mid_tone, 175), width=2)
    d.ellipse([186, 342, 204, 360], fill=(*rim_hi, 230))
    d.ellipse([308, 342, 326, 360], fill=(*rim_hi, 230))

    # Neck & Classical Bust Head
    d.rectangle([226, 286, 286, 356], fill=bust_fill)
    d.ellipse([198, 162, 314, 302], fill=bust_fill, outline=bust_edge, width=2)

    if army_type == 1:
        # Infantry: Crested Corinthian / Attic helmet + upright spear tip
        d.chord([184, 110, 328, 240], start=180, end=360, fill=(38, 32, 26, 245), outline=(*rim_hi, 230), width=3)
        d.polygon([(232, 114), (256, 72), (280, 114)], fill=(*mid_tone, 235), outline=(*rim_hi, 240))
        d.line([(126, 468), (126, 126)], fill=(*rim_hi, 205), width=5)
        d.polygon([(126, 96), (114, 134), (138, 134)], fill=(*rim_hi, 235))
    elif army_type == 2:
        # Cavalry: Swept Boeotian horsehair plume + diagonal lance & star
        d.chord([186, 118, 326, 236], start=185, end=355, fill=(38, 28, 28, 245), outline=(*rim_hi, 230), width=3)
        d.arc([168, 72, 352, 210], start=195, end=345, fill=(*rim_hi, 235), width=14)
        d.line([(396, 126), (168, 480)], fill=(*rim_hi, 195), width=5)
        d.polygon([(404, 112), (382, 136), (398, 146)], fill=(*rim_hi, 235))
    elif army_type == 3:
        # Ranged / Strategist: Phrygian hood/fillet + curved bow silhouette behind shoulder
        d.arc([108, 144, 244, 444], start=110, end=250, fill=(*rim_hi, 210), width=5)
        d.line([(132, 166), (132, 422)], fill=(*mid_tone, 150), width=2)
        d.arc([188, 148, 324, 224], start=190, end=350, fill=(*rim_hi, 235), width=6)
    else:
        # Navy: Maritime laurel crown + trident crest
        d.arc([182, 128, 330, 236], start=190, end=350, fill=(*rim_hi, 235), width=7)
        d.line([(374, 468), (374, 138)], fill=(*rim_hi, 210), width=5)
        d.line([(354, 168), (394, 168)], fill=(*rim_hi, 220), width=4)
        d.line([(354, 168), (354, 132)], fill=(*rim_hi, 220), width=4)
        d.line([(394, 168), (394, 132)], fill=(*rim_hi, 220), width=4)

    # Apply feathered circular alpha mask cleanly with pure (0,0,0,0) outside
    bg_zero = Image.new("RGBA", (512, 512), (0, 0, 0, 0))
    result = Image.composite(img, bg_zero, CIRCLE_MASK_512)
    return result


def generate_all(dry_run: bool = False) -> dict:
    generals = json.loads(GEN_BAL_PATH.read_text(encoding="utf-8"))
    units = json.loads(UNIT_BAL_PATH.read_text(encoding="utf-8"))

    if not dry_run:
        if OUT_ROOT.exists():
            shutil.rmtree(OUT_ROOT)
        OUT_ASSETS.mkdir(parents=True, exist_ok=True)

    records = []

    # 1. 91 classic circular RGBA portrait silhouettes (excluding Grok Ch1 6 generals)
    for g in generals:
        gid = int(g["generalId"])
        if gid in GROK_PORTRAIT_GIDS:
            continue
        rel = f"assets/image/generalphoto/ananke_{gid}.webp"
        out_path = OUT_ROOT / rel
        if not dry_run:
            out_path.parent.mkdir(parents=True, exist_ok=True)
            img = render_classical_bust(gid, int(g["ArmyType"]), int(g["Quality"]))
            img.save(out_path, "WEBP", lossless=True, method=4)
        records.append({"category": "general_portrait_silhouette", "assetPath": rel, "size": [512, 512], "format": "WEBP"})

    # 2. 17 stock-matched unit cards (400004..400020)
    with ZipFile(STOCK_APK, "r") as zf:
        for u in units:
            uid = int(u["unitId"])
            if uid in GROK_UNIT_IDS:
                continue
            model = int(u["Model"])
            stock_entry = f"assets/image/units/unit_{model}.webp"
            if stock_entry not in zf.namelist():
                raise FileNotFoundError(f"Stock unit image missing for model {model}: {stock_entry}")
            raw_bytes = zf.read(stock_entry)
            rel = f"assets/image/units/unit_{uid}.webp"
            out_path = OUT_ROOT / rel
            if not dry_run:
                out_path.parent.mkdir(parents=True, exist_ok=True)
                out_path.write_bytes(raw_bytes)
            records.append({"category": "unit_card_stock_matched", "assetPath": rel, "stockModel": model, "size": [458, 150], "format": "WEBP"})

    manifest = {
        "schema": 2,
        "totalGenerated": len(records),
        "countsByCategory": {
            "general_portrait_silhouette": sum(1 for r in records if r["category"] == "general_portrait_silhouette"),
            "unit_card_stock_matched": sum(1 for r in records if r["category"] == "unit_card_stock_matched"),
        },
        "records": records,
    }
    if not dry_run:
        MANIFEST_OUT.parent.mkdir(parents=True, exist_ok=True)
        MANIFEST_OUT.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    return manifest


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()
    res = generate_all(dry_run=args.dry_run)
    print(json.dumps({"totalGenerated": res["totalGenerated"], "countsByCategory": res["countsByCategory"]}, ensure_ascii=False, indent=2))
