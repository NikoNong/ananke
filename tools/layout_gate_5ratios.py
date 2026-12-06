#!/usr/bin/env python3
"""ANANKE 五比例（16:9 / 20:9 / 4:3 / 3:2 / 16:10）离线布局门禁与真渲染并排对比图生成器。"""
import json
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
SPEC_PATH = ROOT / 'config' / 'ananke_ui_layout_spec.json'
OUT_DIR = ROOT / 'reports' / 'layout_gate_5ratios'

MIN_TOUCH_W = 48
MIN_TOUCH_H = 44


def get_font(size: int):
    for cand in (
        str(ROOT / 'build' / 'fonts_125' / 'assets' / 'font' / 'noto_black_cn.otf'),
        '/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc',
        '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',
        '/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf',
    ):
        p = Path(cand)
        if p.exists():
            if cand.endswith('.ttc'):
                return ImageFont.truetype(cand, size, index=2)
            return ImageFont.truetype(cand, size)
    return ImageFont.load_default()


def rects_overlap(a: tuple[int, int, int, int], b: tuple[int, int, int, int]) -> bool:
    ax1, ay1, aw, ah = a
    bx1, by1, bw, bh = b
    return not (ax1 + aw <= bx1 or bx1 + bw <= ax1 or ay1 + ah <= by1 or by1 + bh <= ay1)


def compute_scene_widgets(scene: str, vw: int, vh: int) -> list[dict]:
    """根据视口宽度 vh=1080 的五种比例，自动计算锚点与自适应宽度，禁止硬编码定死越界坐标。"""
    pad = max(24, int(vw * 0.02))
    center_w = min(vw - pad * 2, 1280)
    cx = (vw - center_w) // 2

    if scene == 'main_menu_14_eras':
        col_w = 270
        col_x = vw - pad - col_w - 16
        return [
            {'id': 'bg_safe_4_3', 'label': '', 'rect': ((vw - min(vw, 1440)) // 2, 16, min(vw, 1440), vh - 32), 'kind': 'safe_box'},
            {'id': 'logo_ananke', 'label': '', 'rect': (pad + 18, pad + 14, 438, 133), 'kind': 'logo_texture'},
            {'id': 'btn_campaign', 'label': '战役', 'rect': (col_x, 210, col_w, 84), 'kind': 'btn_red'},
            {'id': 'btn_conquest', 'label': '王国会战', 'rect': (col_x, 312, col_w, 84), 'kind': 'btn_red'},
            {'id': 'btn_generals', 'label': '名将', 'rect': (col_x, 414, col_w, 84), 'kind': 'btn_blue'},
            {'id': 'btn_codex', 'label': '图鉴', 'rect': (col_x, 516, col_w, 84), 'kind': 'btn_blue'},
            {'id': 'btn_era_theme', 'label': '03 · 罗马与地中海霸权 (14套时代)', 'rect': (pad + 18, vh - pad - 82, 430, 74), 'kind': 'btn_blue'},
            {'id': 'btn_option', 'label': '', 'rect': (vw - pad - 184, vh - pad - 84, 76, 76), 'kind': 'icon_gear'},
            {'id': 'btn_save_local', 'label': '', 'rect': (vw - pad - 92, vh - pad - 84, 76, 76), 'kind': 'icon_scroll'},
        ]
    if scene == 'save_local_modal':
        mw = min(840, vw - pad * 2)
        mh = 580
        mx = (vw - mw) // 2
        my = (vh - mh) // 2
        return [
            {'id': 'ananke_save_panel', 'label': '', 'rect': (mx, my, mw, mh), 'kind': 'panel_parchment'},
            {'id': 'save_modal_title', 'label': '本地存档', 'rect': (mx + (mw - 420) // 2, my + 24, 420, 72), 'kind': 'title_bar'},
            {'id': 'btn_save_close', 'label': '', 'rect': (mx + mw - 88, my + 22, 64, 64), 'kind': 'icon_close'},
            {'id': 'save_summary_card', 'label': '时间：2026-12-06 18:20  |  战役进度：第1章 特洛伊与史诗归途\n资源：金币 9,999,999 · 勋章 99,999 · 秘银 999,999\n已拥有将领：97 名将 · 会战 10 / 手动槽 6 独立完整', 'rect': (mx + 48, my + 124, mw - 96, 260), 'kind': 'card_parchment'},
            {'id': 'btn_save_export', 'label': '提取存档', 'rect': (mx + 72, my + mh - 134, 300, 88), 'kind': 'btn_blue'},
            {'id': 'btn_save_import', 'label': '导入存档', 'rect': (mx + mw - 372, my + mh - 134, 300, 88), 'kind': 'btn_red'},
        ]
    if scene == 'save_backup_prompt':
        mw = min(860, vw - pad * 2)
        mh = 520
        mx = (vw - mw) // 2
        my = (vh - mh) // 2
        return [
            {'id': 'ananke_save_backup_panel', 'label': '', 'rect': (mx, my, mw, mh), 'kind': 'panel_parchment'},
            {'id': 'backup_modal_title', 'label': '导入前备份确认', 'rect': (mx + (mw - 440) // 2, my + 24, 440, 72), 'kind': 'title_bar'},
            {'id': 'btn_backup_close', 'label': '', 'rect': (mx + mw - 88, my + 22, 64, 64), 'kind': 'icon_close'},
            {'id': 'backup_warning_card', 'label': '导入将覆盖当前存档，请先选择路径备份当前存档\n备份完成后自动弹出文件选择器（支持 .zip / .json），异常时自动回滚', 'rect': (mx + 48, my + 126, mw - 96, 210), 'kind': 'card_parchment'},
            {'id': 'btn_backup_and_import', 'label': '选择路径备份并继续', 'rect': (mx + 56, my + mh - 132, 340, 88), 'kind': 'btn_red'},
            {'id': 'btn_skip_backup_import', 'label': '跳过备份直接导入', 'rect': (mx + mw - 396, my + mh - 132, 340, 88), 'kind': 'btn_blue'},
        ]
    if scene == 'conquest_dual_saves':
        card_w = min(220, (center_w - 80) // 3)
        card_gap = 24
        cards_x = (vw - (card_w * 3 + card_gap * 2)) // 2
        return [
            {'id': 'btn_back', 'label': 'Back', 'rect': (pad, pad, 140, 58), 'kind': 'button'},
            {'id': 'banner_conquest', 'label': '王国会战 (时代 101-110 + 1-31)', 'rect': ((vw - 560) // 2, pad, 560, 64), 'kind': 'banner'},
            {'id': 'era_filter', 'label': 'All Eras Dropdown', 'rect': (vw - pad - 240, pad, 240, 58), 'kind': 'button'},
            {'id': 'era_card_1', 'label': 'BC 1185 (101)', 'rect': (cards_x, 150, card_w, 250), 'kind': 'card'},
            {'id': 'era_card_2', 'label': 'BC 550 (102)', 'rect': (cards_x + card_w + card_gap, 150, card_w, 250), 'kind': 'card'},
            {'id': 'era_card_3', 'label': 'AD 452 (1)', 'rect': (cards_x + (card_w + card_gap) * 2, 150, card_w, 250), 'kind': 'card'},
            {'id': 'era_desc_panel', 'label': 'Era Lore & Country Picks', 'rect': (cx, 440, center_w, 340), 'kind': 'panel'},
            {'id': 'btn_load', 'label': 'Era Load (conquest<ID>.sav)', 'rect': (pad, vh - pad - 68, 280, 68), 'kind': 'button'},
            {'id': 'btn_conquest_manual_load', 'label': 'Manual Slots (mcs1-6.sav)', 'rect': (pad + 300, vh - pad - 68, 280, 68), 'kind': 'button'},
            {'id': 'btn_enter_era', 'label': 'Enter Era / Continue', 'rect': ((vw - 300) // 2, 815, 300, 72), 'kind': 'button'},
            {'id': 'btn_functions', 'label': 'Functions', 'rect': (vw - pad - 180, vh - pad - 68, 180, 68), 'kind': 'button'},
        ]
    if scene == 'campaign_stages':
        return [
            {'id': 'btn_back', 'label': 'Back', 'rect': (pad, pad, 140, 58), 'kind': 'button'},
            {'id': 'chapter_cover_crop', 'label': 'Chapter Cover (52+12 Ch)', 'rect': (cx, 110, center_w, 240), 'kind': 'panel'},
            {'id': 'rpt_stages', 'label': 'Stage Cards (437+48)', 'rect': (cx, 380, center_w, 420), 'kind': 'panel'},
            {'id': 'gbox_stageInfo', 'label': 'Stage Info & Lore', 'rect': (cx, 830, center_w, 180), 'kind': 'panel'},
        ]
    if scene == 'general_roster_search':
        return [
            {'id': 'btn_back', 'label': 'Back', 'rect': (pad, pad, 140, 58), 'kind': 'button'},
            {'id': 'banner_roster', 'label': 'Generals (Vertical Scroll + Search)', 'rect': ((vw - 500) // 2, pad, 500, 64), 'kind': 'banner'},
            {'id': 'btn_ananke_search_roster', 'label': 'Search & Filter Entry', 'rect': (vw - pad - 240, pad, 240, 58), 'kind': 'button'},
            {'id': 'roster_scroll_grid', 'label': 'Generals Vertical List (59001+)', 'rect': (cx, 130, int(center_w * 0.58), vh - 210), 'kind': 'panel'},
            {'id': 'general_detail_card', 'label': 'Dynamic Portrait + 8 Skill Slots', 'rect': (cx + int(center_w * 0.60), 130, int(center_w * 0.40), vh - 210), 'kind': 'panel'},
        ]
    if scene == 'settings_protected':
        return [
            {'id': 'btn_back', 'label': 'Back', 'rect': (pad, pad, 140, 58), 'kind': 'button'},
            {'id': 'settings_panel', 'label': 'Settings (Auto Ratio, No Manual Scale)', 'rect': (cx, 140, min(center_w, 920), 680), 'kind': 'panel'},
            {'id': 'btn_sound', 'label': 'Audio & BGM Pair Toggle', 'rect': (cx + 40, 210, 360, 68), 'kind': 'button'},
            {'id': 'btn_showAd_hidden', 'label': 'btn_showAd [visible=false, KEPT]', 'rect': (cx + 40, 310, 360, 68), 'kind': 'hidden_protected'},
            {'id': 'img_ad_switch_hidden', 'label': 'img_ad_switch [visible=false, KEPT]', 'rect': (cx + 420, 310, 140, 68), 'kind': 'hidden_protected'},
        ]
    # battle_hud_decoupled
    return [
        {'id': 'hud_resources', 'label': 'Gold / Iron / Food / Supply', 'rect': (pad, pad, min(560, vw // 2 - 40), 72), 'kind': 'panel'},
        {'id': 'hud_pop_turn', 'label': 'Pop + Turn (F043 Cap)', 'rect': (vw - pad - 340, pad, 340, 72), 'kind': 'panel'},
        {'id': 'btn_diplomacy', 'label': 'Diplomacy', 'rect': (pad, vh - pad - 148, 190, 64), 'kind': 'button'},
        {'id': 'btn_ananke_military_intel', 'label': 'Military Intel (Independent)', 'rect': (pad, vh - pad - 68, 220, 64), 'kind': 'button'},
        {'id': 'btn_ananke_move_undo', 'label': 'Move Undo (F003)', 'rect': (pad + 240, vh - pad - 68, 200, 64), 'kind': 'button'},
        {'id': 'btn_end_turn', 'label': 'End Turn', 'rect': (vw - pad - 150, vh - pad - 88, 150, 88), 'kind': 'button'},
    ]


def validate_scene_ratio(scene: str, vw: int, vh: int) -> dict:
    widgets = compute_scene_widgets(scene, vw, vh)
    oob = []
    small_touch = []
    overlaps = []

    touch_kinds = ('button', 'btn_red', 'btn_blue', 'icon_gear', 'icon_scroll', 'icon_close')
    interactive_kinds = (*touch_kinds, 'card', 'card_parchment', 'banner', 'title_bar', 'logo_texture')
    interactive = []
    for w in widgets:
        x, y, ww, wh = w['rect']
        if x < 0 or y < 0 or x + ww > vw or y + wh > vh:
            oob.append(w['id'])
        if w['kind'] in touch_kinds and (ww < MIN_TOUCH_W or wh < MIN_TOUCH_H):
            small_touch.append(w['id'])
        if w['kind'] in interactive_kinds:
            interactive.append(w)

    for i in range(len(interactive)):
        for j in range(i + 1, len(interactive)):
            if rects_overlap(interactive[i]['rect'], interactive[j]['rect']):
                overlaps.append([interactive[i]['id'], interactive[j]['id']])

    passed = not oob and not small_touch and not overlaps
    return {
        'scene': scene,
        'viewport': [vw, vh],
        'passed': passed,
        'outOfBounds': oob,
        'smallTouchTargets': small_touch,
        'overlaps': overlaps,
        'widgets': widgets,
    }


_TEX_CACHE: dict[str, Image.Image] = {}


def load_grok_tex(rel: str) -> Image.Image | None:
    if rel in _TEX_CACHE:
        return _TEX_CACHE[rel]
    p = ROOT / 'build' / 'grok_runtime_assets' / 'assets' / 'image' / 'ananke' / rel
    if not p.is_file():
        return None
    im = Image.open(p).convert('RGBA')
    _TEX_CACHE[rel] = im
    return im


def draw_centered_text(d: ImageDraw.ImageDraw, rect: tuple[int, int, int, int], text: str, font, fill: tuple[int, int, int, int]) -> None:
    if not text:
        return
    x, y, ww, wh = rect
    bbox = d.multiline_textbbox((0, 0), text, font=font, align='center')
    tw = bbox[2] - bbox[0]
    th = bbox[3] - bbox[1]
    tx = x + (ww - tw) // 2
    ty = y + (wh - th) // 2 - bbox[1]
    d.multiline_text((tx, ty), text, fill=fill, font=font, align='center')


def render_single_viewport(res: dict, palette: dict, font_sm) -> Image.Image:
    vw, vh = res['viewport']
    scene = res['scene']
    font_btn = get_font(20)
    if scene in ('main_menu_14_eras', 'save_local_modal', 'save_backup_prompt'):
        bg = load_grok_tex('themes/t02.png')
        if bg is not None:
            scale = max(vw / bg.width, vh / bg.height)
            rw = int(round(bg.width * scale))
            rh = int(round(bg.height * scale))
            resized = bg.resize((rw, rh), Image.Resampling.LANCZOS)
            lx = (rw - vw) // 2
            ty = (rh - vh) // 2
            img = resized.crop((lx, ty, lx + vw, ty + vh))
        else:
            img = Image.new('RGBA', (vw, vh), tuple(palette['backdropRgba']))
        if scene in ('save_local_modal', 'save_backup_prompt'):
            scrim = Image.new('RGBA', (vw, vh), (14, 11, 9, 168))
            img = Image.alpha_composite(img, scrim)
    else:
        img = Image.new('RGBA', (vw, vh), tuple(palette['backdropRgba']))

    d = ImageDraw.Draw(img)
    cream = tuple(palette['textPrimaryRgba'])
    ink = tuple(palette.get('inkTextRgba', [58, 36, 22, 255]))

    tex_map = {
        'logo_texture': 'logo.png',
        'panel_parchment': 'ui/panel_parchment_9s.png',
        'title_bar': 'ui/title_bar_3s.png',
        'btn_red': 'ui/btn_red_normal.png',
        'btn_blue': 'ui/btn_blue_normal.png',
        'icon_gear': 'ui/icon_gear.png',
        'icon_scroll': 'ui/icon_scroll.png',
        'icon_close': 'ui/icon_close.png',
    }

    for w in res['widgets']:
        x, y, ww, wh = w['rect']
        kind = w['kind']
        if kind in tex_map:
            tex = load_grok_tex(tex_map[kind])
            if tex is not None:
                scaled = tex.resize((ww, wh), Image.Resampling.LANCZOS)
                img.alpha_composite(scaled, (x, y))
            else:
                d.rectangle([x, y, x + ww, y + wh], fill=tuple(palette['crimsonBannerRgba']), outline=tuple(palette['goldBorderRgba']), width=2)
            if w['label']:
                draw_centered_text(d, (x, y, ww, wh), w['label'], font_btn, cream)
        elif kind == 'card_parchment':
            d.rectangle([x, y, x + ww, y + wh], fill=(228, 206, 164, 232), outline=tuple(palette['goldBorderRgba']), width=2)
            draw_centered_text(d, (x + 12, y + 12, ww - 24, wh - 24), w['label'], font_sm, ink)
        elif kind == 'safe_box':
            d.rectangle([x, y, x + ww, y + wh], outline=(214, 172, 92, 110), width=2)
        elif kind == 'panel':
            d.rectangle([x, y, x + ww, y + wh], fill=tuple(palette['panelBgRgba']), outline=tuple(palette['goldBorderRgba']), width=2)
            d.text((x + 10, y + 10), w['label'], fill=cream, font=font_sm)
        elif kind == 'card':
            d.rectangle([x, y, x + ww, y + wh], fill=tuple(palette['parchmentCardRgba']), outline=tuple(palette['goldBorderRgba']), width=3)
            d.text((x + 10, y + 10), w['label'], fill=ink, font=font_sm)
        elif kind == 'banner':
            d.rectangle([x, y, x + ww, y + wh], fill=tuple(palette['crimsonBannerRgba']), outline=tuple(palette['goldBorderRgba']), width=3)
            d.text((x + 10, y + 10), w['label'], fill=cream, font=font_sm)
        elif kind == 'button':
            d.rectangle([x, y, x + ww, y + wh], fill=(64, 48, 34, 245), outline=tuple(palette['goldBorderRgba']), width=2)
            d.text((x + 10, y + 10), w['label'], fill=cream, font=font_sm)
        elif kind == 'hidden_protected':
            d.rectangle([x, y, x + ww, y + wh], outline=(160, 140, 90, 140), width=1)
            d.text((x + 10, y + 10), w['label'], fill=cream, font=font_sm)

    badge_col = (42, 130, 74, 240) if res['passed'] else (175, 42, 42, 240)
    if scene in ('main_menu_14_eras', 'save_local_modal', 'save_backup_prompt'):
        bx1, by1, bx2, by2 = vw - 260, 14, vw - 14, 46
    else:
        bx1, by1, bx2, by2 = vw - 260, vh - 42, vw - 10, vh - 10
    d.rectangle([bx1, by1, bx2, by2], fill=badge_col)
    d.text((bx1 + 12, by1 + 6), f"{vw}x{vh} {'PASS' if res['passed'] else 'FAIL'}", fill=(255, 255, 255, 255), font=font_sm)
    return img


def run_gate() -> dict:
    spec = json.loads(SPEC_PATH.read_text(encoding='utf-8'))
    ratios = spec['targetAspectRatios']
    palette = spec['stylePalette']
    scenes = [
        'main_menu_14_eras',
        'save_local_modal',
        'save_backup_prompt',
        'conquest_dual_saves',
        'campaign_stages',
        'general_roster_search',
        'settings_protected',
        'battle_hud_decoupled',
    ]

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    font_sm = get_font(16)
    font_md = get_font(22)
    results = []
    comparison_sheets = []

    for scene in scenes:
        thumbs = []
        for r in ratios:
            res = validate_scene_ratio(scene, r['width'], r['height'])
            results.append({k: v for k, v in res.items() if k != 'widgets'})
            rendered = render_single_viewport(res, palette, font_sm)
            # 缩放到统一高度 360px 并排拼成五比例真渲染对比图
            tw = int(round(360 * r['width'] / r['height']))
            thumbs.append((r['name'], rendered.resize((tw, 360), Image.Resampling.LANCZOS)))

        gap = 16
        total_w = sum(im.width for _, im in thumbs) + gap * (len(thumbs) + 1)
        sheet = Image.new('RGB', (total_w, 440), (20, 17, 14))
        sd = ImageDraw.Draw(sheet)
        sd.text((gap, 12), f"ANANKE 5-Ratio Layout Gate: {scene} (16:9 | 20:9 | 4:3 | 3:2 | 16:10)", fill=(230, 192, 107), font=font_md)
        cur_x = gap
        for rname, im in thumbs:
            sd.text((cur_x, 46), f"{rname} ({im.width}x{im.height} scaled)", fill=(210, 202, 186), font=font_sm)
            sheet.paste(im.convert('RGB'), (cur_x, 70))
            cur_x += im.width + gap

        sheet_path = OUT_DIR / f'{scene}_5ratios.png'
        sheet.save(sheet_path, 'PNG')
        comparison_sheets.append(str(sheet_path.relative_to(ROOT)))

    all_passed = all(r['passed'] for r in results)
    report = {
        'schema': 1,
        'status': 'PASS' if all_passed else 'FAIL',
        'ratiosChecked': [r['name'] for r in ratios],
        'scenesChecked': scenes,
        'totalChecks': len(results),
        'failedChecks': [r for r in results if not r['passed']],
        'comparisonSheets': comparison_sheets,
    }
    (OUT_DIR / 'gate_report.json').write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    return report


if __name__ == '__main__':
    res = run_gate()
    print(json.dumps({k: v for k, v in res.items() if k != 'failedChecks' or v}, ensure_ascii=False, indent=2))
    if res['status'] != 'PASS':
        raise SystemExit(1)
