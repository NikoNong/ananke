#!/usr/bin/env python3
"""ANANKE 前传占位美术生成器：按规范尺寸与安全区生成 12 章封面、48 关背景、42 将头像、20 兵种卡、42 专属技能图标与 14 时代动态主菜单母版。"""
import argparse
import json
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
DATA_DIR = ROOT / 'build' / 'generated' / 'data'
OUT_ASSETS = ROOT / 'build' / 'placeholders' / 'assets'
MANIFEST_OUT = ROOT / 'reports' / 'placeholder_assets_manifest.json'

ERA_COLORS = {
    'epic': ((122, 68, 32), (218, 165, 92)),
    'archaic': ((102, 44, 38), (205, 146, 86)),
    'classical': ((34, 72, 110), (192, 174, 128)),
    'hellenistic': ((72, 44, 108), (216, 178, 96)),
    'republic': ((124, 32, 32), (215, 184, 118)),
    'empire': ((110, 22, 28), (228, 188, 96)),
    'crisis': ((74, 52, 48), (190, 128, 84)),
    'late_roman': ((60, 44, 74), (198, 168, 112)),
    'migration_justinian': ((52, 62, 88), (210, 178, 104)),
    'carolingian_viking': ((38, 62, 74), (178, 196, 206)),
    'norman_crusade': ((88, 34, 34), (212, 192, 142)),
    'mongol_13c': ((86, 62, 34), (216, 182, 110)),
    'hundred_years': ((34, 56, 94), (208, 186, 116)),
    'renaissance_1453': ((78, 32, 54), (224, 176, 98)),
}


def get_font(size: int):
    for candidate in (
        '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',
        '/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf',
    ):
        p = Path(candidate)
        if p.exists():
            return ImageFont.truetype(str(p), size)
    return ImageFont.load_default()


def draw_gradient_bg(w: int, h: int, top_rgb: tuple[int, int, int], bot_rgb: tuple[int, int, int]) -> Image.Image:
    # 先绘制 1px 宽竖条再拉伸，速度极快
    strip = Image.new('RGB', (1, h))
    px = strip.load()
    for y in range(h):
        t = y / max(1, h - 1)
        px[0, y] = (
            int(top_rgb[0] * (1 - t) + bot_rgb[0] * t * 0.45),
            int(top_rgb[1] * (1 - t) + bot_rgb[1] * t * 0.45),
            int(top_rgb[2] * (1 - t) + bot_rgb[2] * t * 0.45),
        )
    return strip.resize((w, h), Image.Resampling.BILINEAR)


def draw_frame(draw: ImageDraw.ImageDraw, w: int, h: int, accent: tuple[int, int, int]):
    draw.rectangle([2, 2, w - 3, h - 3], outline=accent, width=3)
    draw.rectangle([10, 10, w - 11, h - 11], outline=(235, 224, 196), width=1)


def generate_all(dry_run: bool = False) -> dict:
    chapters = json.loads((DATA_DIR / 'ananke_chapters.json').read_text(encoding='utf-8'))
    missions = json.loads((DATA_DIR / 'ananke_missions.json').read_text(encoding='utf-8'))
    generals = json.loads((DATA_DIR / 'ananke_generals.json').read_text(encoding='utf-8'))
    units = json.loads((DATA_DIR / 'ananke_units.json').read_text(encoding='utf-8'))
    sig_skills = json.loads((DATA_DIR / 'ananke_signature_skills.json').read_text(encoding='utf-8'))
    menu_pool = json.loads((DATA_DIR / 'ananke_menu_era_pool.json').read_text(encoding='utf-8'))

    font_lg = get_font(34)
    font_md = get_font(22)
    font_sm = get_font(16)
    records = []

    if not dry_run:
        OUT_ASSETS.mkdir(parents=True, exist_ok=True)

    def save_img(img: Image.Image, rel_path: str, fmt: str, category: str):
        out = OUT_ASSETS.parent / rel_path if rel_path.startswith('assets/') else OUT_ASSETS / rel_path
        if not dry_run:
            out.parent.mkdir(parents=True, exist_ok=True)
            if fmt == 'WEBP':
                img.save(out, 'WEBP', quality=80, method=0)
            else:
                img.save(out, 'PNG')
        records.append({
            'category': category,
            'assetPath': rel_path,
            'size': [img.width, img.height],
            'format': fmt,
        })

    # 1. 12 章封面 (1024x576)
    for ch in chapters:
        bg, fg = ERA_COLORS[ch['eraKey']]
        img = draw_gradient_bg(1024, 576, bg, fg)
        d = ImageDraw.Draw(img)
        draw_frame(d, 1024, 576, fg)
        d.text((48, 48), f"ANANKE CHAPTER {ch['chapterId']}", fill=fg, font=font_lg)
        d.text((48, 108), f"{ch['chapterSlug']} | era={ch['eraKey']}", fill=(245, 240, 228), font=font_md)
        d.text((48, 152), f"PLACEHOLDER COVER (Grok Final Pending) | Missions: {ch['missionIds'][0]}-{ch['missionIds'][-1]}", fill=(215, 210, 198), font=font_sm)
        save_img(img, ch['coverAsset'], 'WEBP', 'chapter_cover')

    # 2. 48 关背景 (1280x720)
    for m in missions:
        bg, fg = ERA_COLORS[m['eraKey']]
        img = draw_gradient_bg(1280, 720, bg, fg)
        d = ImageDraw.Draw(img)
        draw_frame(d, 1280, 720, fg)
        d.text((54, 54), f"ANANKE MISSION {m['missionId']} ({m['missionSlug']})", fill=fg, font=font_lg)
        d.text((54, 116), f"Chapter {m['chapterId']} | era={m['eraKey']} | next={m['unlockNextMissionId']}", fill=(245, 240, 228), font=font_md)
        d.text((54, 162), "PLACEHOLDER STAGE BACKGROUND (Grok Final Pending)", fill=(215, 210, 198), font=font_sm)
        save_img(img, m['backgroundAsset'], 'WEBP', 'mission_background')

    # 3. 42 将领头像 (256x256)
    for g in generals:
        img = draw_gradient_bg(256, 256, (58, 46, 38), (210, 175, 112))
        d = ImageDraw.Draw(img)
        draw_frame(d, 256, 256, (210, 175, 112))
        d.ellipse([58, 34, 198, 174], outline=(235, 212, 160), width=3)
        d.text((22, 188), f"ID {g['generalId']}", fill=(235, 212, 160), font=font_md)
        d.text((22, 218), g['generalSlug'][:20], fill=(240, 236, 226), font=font_sm)
        save_img(img, g['portraitAsset'], 'WEBP', 'general_portrait')

    # 4. 20 古代兵种卡图 (458x150)
    for u in units:
        bg, fg = ERA_COLORS[u['eraKey']]
        img = draw_gradient_bg(458, 150, bg, fg)
        d = ImageDraw.Draw(img)
        draw_frame(d, 458, 150, fg)
        d.text((20, 22), f"UNIT {u['unitId']} | {u['unitSlug']}", fill=fg, font=font_md)
        d.text((20, 66), f"era={u['eraKey']} | BILE={u['bileResourceKey']}", fill=(245, 240, 228), font=font_sm)
        d.text((20, 102), "458x150 PLACEHOLDER CARD", fill=(210, 205, 195), font=font_sm)
        save_img(img, u['cardAsset'], 'WEBP', 'unit_card')

    # 5. 42 专属技能透明底图标 (120x120 RGBA PNG)
    for sk in sig_skills:
        img = Image.new('RGBA', (120, 120), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        d.ellipse([8, 8, 111, 111], fill=(120, 38, 32, 230), outline=(228, 188, 96, 255), width=4)
        d.text((16, 42), f"{sk['skillId']}", fill=(250, 240, 210, 255), font=font_sm)
        d.text((18, 66), f"G{sk['ownerGeneralId']}", fill=(228, 188, 96, 255), font=font_sm)
        save_img(img, sk['iconAsset'], 'PNG', 'signature_skill_icon')

    # 6. 14 套时代动态主菜单母版 (1920x1080 + 4:3 与 21:9 安全区标线)
    for ep in menu_pool:
        bg, fg = ERA_COLORS[ep['eraKey']]
        img = draw_gradient_bg(1920, 1080, bg, fg)
        d = ImageDraw.Draw(img)
        draw_frame(d, 1920, 1080, fg)
        # 4:3 中心安全框 (1440x1080 -> x: 240..1680)
        d.rectangle([240, 20, 1680, 1060], outline=(120, 220, 140), width=3)
        # 21:9 上下安全线 (y: 128..952)
        d.rectangle([20, 128, 1900, 952], outline=(110, 190, 245), width=2)
        d.text((280, 160), f"MENU POOL #{ep['poolIndex']:02d} | {ep['eraKey']} | BGM={ep['bgmKey']}", fill=fg, font=font_lg)
        d.text((280, 220), f"Era Window: {ep['years']} | Group: {ep['group']}", fill=(245, 240, 228), font=font_md)
        d.text((280, 268), "Green=4:3 Safe Zone | Cyan=21:9 Safe Zone | No Baked Title/Version", fill=(205, 230, 215), font=font_sm)
        save_img(img, f"assets/image/ananke/menu/menu_{ep['eraKey']}.webp", 'WEBP', 'menu_era_backdrop')

    manifest = {
        'schema': 1,
        'totalGenerated': len(records),
        'countsByCategory': {
            cat: sum(1 for r in records if r['category'] == cat)
            for cat in ('chapter_cover', 'mission_background', 'general_portrait', 'unit_card', 'signature_skill_icon', 'menu_era_backdrop')
        },
        'records': records,
    }
    MANIFEST_OUT.parent.mkdir(parents=True, exist_ok=True)
    MANIFEST_OUT.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    return manifest


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--dry-run', action='store_true')
    args = ap.parse_args()
    res = generate_all(dry_run=args.dry_run)
    print(json.dumps({'totalGenerated': res['totalGenerated'], 'countsByCategory': res['countsByCategory']}, ensure_ascii=False, indent=2))
