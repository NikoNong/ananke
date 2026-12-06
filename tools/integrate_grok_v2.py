#!/usr/bin/env python3
"""Integrate Grok v2 formal art, brand logo/icons, 14 era menus, and 23 UI slices into clean build runtime tree."""
from __future__ import annotations

import hashlib
import io
import json
import re
import shutil
from pathlib import Path
from zipfile import ZipFile

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
GROK = ROOT / "vendor/grok_v2"
STOCK_APK = ROOT / "vendor/stock/ttzl12.5_sign.apk.1"
OUT_ROOT = ROOT / "build/grok_runtime_assets"
INSTALLER_RES = ROOT / "installer/res"
REPORT_OUT = ROOT / "reports/grok_v2_integration_report.json"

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

UI_SLICE_MAP = {
    "九宫格/panel_羊皮纸面板_9s_256.png": "assets/image/ananke/ui/panel_parchment_9s.png",
    "九宫格/slot_装备技能槽_9s_96.png": "assets/image/ananke/ui/slot_equip_9s.png",
    "九宫格/portrait_立绘框_9s_160.png": "assets/image/ananke/ui/portrait_frame_9s.png",
    "九宫格/title_标题条_3s_h90.png": "assets/image/ananke/ui/title_bar_3s.png",
    "九宫格/name_名牌条_3s_h80.png": "assets/image/ananke/ui/name_bar_3s.png",
    "按钮四态/btn_红_主操作_常态_normal.png": "assets/image/ananke/ui/btn_red_normal.png",
    "按钮四态/btn_红_主操作_按下_pressed.png": "assets/image/ananke/ui/btn_red_pressed.png",
    "按钮四态/btn_红_主操作_选中_selected.png": "assets/image/ananke/ui/btn_red_selected.png",
    "按钮四态/btn_红_主操作_禁用_disabled.png": "assets/image/ananke/ui/btn_red_disabled.png",
    "按钮四态/btn_蓝_次操作_常态_normal.png": "assets/image/ananke/ui/btn_blue_normal.png",
    "按钮四态/btn_蓝_次操作_按下_pressed.png": "assets/image/ananke/ui/btn_blue_pressed.png",
    "按钮四态/btn_蓝_次操作_选中_selected.png": "assets/image/ananke/ui/btn_blue_selected.png",
    "按钮四态/btn_蓝_次操作_禁用_disabled.png": "assets/image/ananke/ui/btn_blue_disabled.png",
    "图标/圆形功能钮/icon_gear_功能_140.png": "assets/image/ananke/ui/icon_gear.png",
    "图标/圆形功能钮/icon_gear_功能_140_按下.png": "assets/image/ananke/ui/icon_gear_pressed.png",
    "图标/圆形功能钮/icon_scroll_读档_140.png": "assets/image/ananke/ui/icon_scroll.png",
    "图标/圆形功能钮/icon_scroll_读档_140_按下.png": "assets/image/ananke/ui/icon_scroll_pressed.png",
    "图标/圆形功能钮/icon_back_返回_140.png": "assets/image/ananke/ui/icon_back.png",
    "图标/圆形功能钮/icon_back_返回_140_按下.png": "assets/image/ananke/ui/icon_back_pressed.png",
    "图标/圆形功能钮/icon_codex_图鉴_140.png": "assets/image/ananke/ui/icon_codex.png",
    "图标/圆形功能钮/icon_codex_图鉴_140_按下.png": "assets/image/ananke/ui/icon_codex_pressed.png",
    "图标/圆形功能钮/icon_star_推荐_140.png": "assets/image/ananke/ui/icon_star.png",
    "图标/圆形功能钮/icon_star_推荐_140_按下.png": "assets/image/ananke/ui/icon_star_pressed.png",
    "图标/圆形功能钮/icon_close_关闭_104.png": "assets/image/ananke/ui/icon_close.png",
    "HUD/hud_end_turn_结束回合_128.png": "assets/image/ananke/ui/hud_end_turn.png",
    "HUD/hud_pause_暂停_85.png": "assets/image/ananke/ui/hud_pause.png",
    "HUD/hud_resbar_资源条_深色_9s.png": "assets/image/ananke/ui/hud_resbar_9s.png",
    "HUD/bar_编制条_底槽_3s_120x14.png": "assets/image/ananke/ui/bar_unit_track.png",
    "HUD/bar_编制条_友军_3s_120x14.png": "assets/image/ananke/ui/bar_unit_ally.png",
    "HUD/bar_编制条_敌军_3s_120x14.png": "assets/image/ananke/ui/bar_unit_enemy.png",
    "HUD/era_tile_前传_常态_9s_261x131.png": "assets/image/ananke/ui/era_tile_prequel_normal.png",
    "HUD/era_tile_前传_选中_9s_261x131.png": "assets/image/ananke/ui/era_tile_prequel_selected.png",
    "HUD/era_tile_原版_常态_9s_261x131.png": "assets/image/ananke/ui/era_tile_stock_normal.png",
    "HUD/era_tile_原版_选中_9s_261x131.png": "assets/image/ananke/ui/era_tile_stock_selected.png",
    "HUD/era_tile_英雄集结_常态_9s_261x131.png": "assets/image/ananke/ui/era_tile_heroes_normal.png",
    "HUD/era_tile_英雄集结_选中_9s_261x131.png": "assets/image/ananke/ui/era_tile_heroes_selected.png",
    "控件/loading_载入线_底_1000x24.png": "assets/image/ananke/ui/ctrl_loading_track.png",
    "控件/loading_载入线_金_1000x24.png": "assets/image/ananke/ui/ctrl_loading_gold.png",
    "控件/loading_载入线_光点_48.png": "assets/image/ananke/ui/ctrl_loading_spark.png",
    "控件/lock_章节锁_54x64.png": "assets/image/ananke/ui/ctrl_chapter_lock.png",
    "控件/progress_安装进度_底槽_3s_600x36.png": "assets/image/ananke/ui/ctrl_progress_track.png",
    "控件/progress_安装进度_填充_3s_600x36.png": "assets/image/ananke/ui/ctrl_progress_fill.png",
    "控件/slider_滑块_44.png": "assets/image/ananke/ui/ctrl_slider_knob.png",
    "控件/slider_滑条_底槽_3s_400x22.png": "assets/image/ananke/ui/ctrl_slider_track.png",
    "控件/slider_滑条_填充_3s_400x22.png": "assets/image/ananke/ui/ctrl_slider_fill.png",
    "控件/switch_开关_开_146x53.png": "assets/image/ananke/ui/ctrl_switch_on.png",
    "控件/switch_开关_关_146x53.png": "assets/image/ananke/ui/ctrl_switch_off.png",
    "图标/国家徽记/emblem_assyria_亚述_256.png": "assets/image/ananke/ui/emblems/emblem_assyria.png",
    "图标/国家徽记/emblem_egypt_新王国埃及_256.png": "assets/image/ananke/ui/emblems/emblem_egypt.png",
    "图标/国家徽记/emblem_hatti_赫梯_256.png": "assets/image/ananke/ui/emblems/emblem_hatti.png",
    "图标/国家徽记/emblem_ithaca_伊萨卡_256.png": "assets/image/ananke/ui/emblems/emblem_ithaca.png",
    "图标/国家徽记/emblem_lycia_吕基亚_256.png": "assets/image/ananke/ui/emblems/emblem_lycia.png",
    "图标/国家徽记/emblem_mycenae_迈锡尼联军_256.png": "assets/image/ananke/ui/emblems/emblem_mycenae.png",
    "图标/国家徽记/emblem_phthia_弗提亚_256.png": "assets/image/ananke/ui/emblems/emblem_phthia.png",
    "图标/国家徽记/emblem_troy_特洛伊_256.png": "assets/image/ananke/ui/emblems/emblem_troy.png",
    "图标/技能装备/equip_horned_sword_256.png": "assets/image/ananke/ui/skills/equip_horned_sword.png",
    "图标/技能装备/equip_tusk_helmet_256.png": "assets/image/ananke/ui/skills/equip_tusk_helmet.png",
    "图标/技能装备/skill_chariot_charge_256.png": "assets/image/ananke/ui/skills/skill_chariot_charge.png",
    "图标/技能装备/skill_ram_256.png": "assets/image/ananke/ui/skills/skill_ram.png",
    "图标/技能装备/skill_royal_cry_256.png": "assets/image/ananke/ui/skills/skill_royal_cry.png",
    "图标/技能装备/skill_shield_wall_256.png": "assets/image/ananke/ui/skills/skill_shield_wall.png",
    "图标/技能装备/skill_spear_volley_256.png": "assets/image/ananke/ui/skills/skill_spear_volley.png",
    "图标/技能装备/skill_supply_256.png": "assets/image/ananke/ui/skills/skill_supply.png",
    "建筑/building_barracks_兵营_192.png": "assets/image/ananke/ui/buildings/barracks_192.png",
    "建筑/building_barracks_兵营_512.png": "assets/image/ananke/ui/buildings/barracks_512.png",
    "建筑/building_palace_宫殿_192.png": "assets/image/ananke/ui/buildings/palace_192.png",
    "建筑/building_palace_宫殿_512.png": "assets/image/ananke/ui/buildings/palace_512.png",
    "建筑/building_shipyard_船坞_192.png": "assets/image/ananke/ui/buildings/shipyard_192.png",
    "建筑/building_shipyard_船坞_512.png": "assets/image/ananke/ui/buildings/shipyard_512.png",
    "建筑/building_stable_战车厩_192.png": "assets/image/ananke/ui/buildings/stable_192.png",
    "建筑/building_stable_战车厩_512.png": "assets/image/ananke/ui/buildings/stable_512.png",
    "建筑/building_storehouse_粮仓_192.png": "assets/image/ananke/ui/buildings/storehouse_192.png",
    "建筑/building_storehouse_粮仓_512.png": "assets/image/ananke/ui/buildings/storehouse_512.png",
    "建筑/building_walls_狮子门城墙_192.png": "assets/image/ananke/ui/buildings/walls_192.png",
    "建筑/building_walls_狮子门城墙_512.png": "assets/image/ananke/ui/buildings/walls_512.png",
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


def save_resized_webp(src: Path, dst: Path, size: tuple[int, int]) -> None:
    dst.parent.mkdir(parents=True, exist_ok=True)
    with Image.open(src) as im:
        conv = im.convert("RGBA")
        if conv.size != size:
            conv = conv.resize(size, Image.Resampling.LANCZOS)
        conv.save(dst, "WEBP", quality=92, method=6)


def parse_cw_crops(md_path: Path) -> list[list[int]]:
    txt = md_path.read_text(encoding="utf-8")
    m = re.search(r"\{\{(\d+,\d+,\d+,\d+)\},\{(\d+,\d+,\d+,\d+)\},\{(\d+,\d+,\d+,\d+)\},\{(\d+,\d+,\d+,\d+)\},\{(\d+,\d+,\d+,\d+)\}\}", txt)
    if not m:
        raise ValueError(f"Could not find 5-ratio cw_crops in {md_path}")
    return [[int(x) for x in m.group(i).split(",")] for i in range(1, 6)]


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
    for idx, tdir in enumerate(theme_dirs):
        main_pngs = list(tdir.glob("*_合成无字主图_2560x1440.png"))
        assert len(main_pngs) == 1, f"Missing 2560x1440 master in {tdir}"
        crops = parse_cw_crops(tdir / "00_说明.md")

        t_main = OUT_ROOT / f"assets/image/ananke/themes/t{idx:02d}.png"
        save_resized_png(main_pngs[0], t_main, (1920, 1080), mode="RGB")

        layers_dir = tdir / "分层PNG"
        sky_files = sorted(layers_dir.glob("L0_sky*.png"))
        assert len(sky_files) == 1, f"Missing L0_sky in {layers_dir}"
        t_sky = OUT_ROOT / f"assets/image/ananke/themes/t{idx:02d}_sky.png"
        save_resized_png(sky_files[0], t_sky, (1280, 720), mode="RGB")

        # Alpha-composite L1_mid, L3_fx_*, L2_fore -> 1280x720 RGBA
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

    # 4. All UI Slices (9-slice, 3-slice, buttons, circular icons, HUD, controls, emblems, skills, buildings)
    f_root = GROK / "F_UI切图"
    ui_copied: list[str] = []
    for src_rel, dst_rel in UI_SLICE_MAP.items():
        src = f_root / src_rel
        assert src.is_file(), f"Missing Grok UI slice: {src}"
        copy_file(src, OUT_ROOT / dst_rel)
        ui_copied.append(dst_rel)

    # Also store slices metadata for runtime / gate reference
    copy_file(f_root / "slices.json", OUT_ROOT / "assets/image/ananke/ui/slices.json")

    # 5. Formal Ch1 Portraits (superseding build/placeholders/assets/image/generalphoto/ananke_590*.webp)
    #    & Formal Mycenaean Units (superseding build/placeholders/assets/image/units/unit_400001..3.webp)
    formal_portraits = []
    portrait_ids = [
        (59004, "59004_agamemnon"),
        (59044, "59044_ajax"),
        (59045, "59045_menelaus"),
        (59046, "59046_diomedes"),
        (59047, "59047_nestor"),
        (59048, "59048_protesilaus"),
    ]
    for gid, prefix in portrait_ids:
        sq = f_root / f"人物头像/{prefix}_方形512.png"
        circ = f_root / f"人物头像/{prefix}_圆形256.png"
        assert sq.is_file() and circ.is_file()
        # Match placeholder convention size & webp extension cleanly
        ph_webp = ROOT / f"build/placeholders/assets/image/generalphoto/ananke_{gid}.webp"
        target_sz = (256, 256)
        if ph_webp.exists():
            with Image.open(ph_webp) as pim:
                target_sz = pim.size
        out_webp = OUT_ROOT / f"assets/image/generalphoto/ananke_{gid}.webp"
        save_resized_webp(sq, out_webp, target_sz)
        copy_file(sq, OUT_ROOT / f"assets/image/ananke/portraits/{prefix}_512.png")
        copy_file(circ, OUT_ROOT / f"assets/image/ananke/portraits/{prefix}_256_round.png")
        full = f_root / f"人物头像/{prefix}_立绘_1152x2304.png"
        if full.is_file():
            copy_file(full, OUT_ROOT / f"assets/image/ananke/portraits/{prefix}_full.png")
        formal_portraits.append({"generalId": gid, "webp": f"assets/image/generalphoto/ananke_{gid}.webp"})

    formal_units = []
    unit_specs = [
        (400001, "U_ANC_01_迈锡尼重装矛兵"),
        (400002, "U_ANC_02_青铜双轮战车贵族"),
        (400003, "U_ANC_03_五十桨长船"),
    ]
    for uid, prefix in unit_specs:
        card = f_root / f"兵种/{prefix}_招募卡图_480x400.png"
        circ = f_root / f"兵种/{prefix}_圆形256.png"
        full = f_root / f"兵种/{prefix}_立绘_1024.png"
        assert card.is_file() and circ.is_file() and full.is_file()
        ph_webp = ROOT / f"build/placeholders/assets/image/units/unit_{uid}.webp"
        target_sz = (256, 256)
        if ph_webp.exists():
            with Image.open(ph_webp) as pim:
                target_sz = pim.size
        out_webp = OUT_ROOT / f"assets/image/units/unit_{uid}.webp"
        save_resized_webp(card, out_webp, target_sz)
        copy_file(card, OUT_ROOT / f"assets/image/ananke/units/unit_{uid}_card.png")
        copy_file(circ, OUT_ROOT / f"assets/image/ananke/units/unit_{uid}_round.png")
        copy_file(full, OUT_ROOT / f"assets/image/ananke/units/unit_{uid}_full.png")
        formal_units.append({"unitId": uid, "webp": f"assets/image/units/unit_{uid}.webp"})

    total_bytes = sum(p.stat().st_size for p in OUT_ROOT.rglob("*") if p.is_file())
    total_files = sum(1 for p in OUT_ROOT.rglob("*") if p.is_file())

    report = {
        "schema": 1,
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
        "uiSlicesCount": len(ui_copied),
        "formalPortraitsReplaced": formal_portraits,
        "formalUnitsReplaced": formal_units,
    }
    REPORT_OUT.parent.mkdir(parents=True, exist_ok=True)
    REPORT_OUT.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"PASS: Integrated Grok v2 runtime assets ({total_files} files, {total_bytes / (1024*1024):.2f} MiB) -> {OUT_ROOT}")
    return report


if __name__ == "__main__":
    integrate()
