#!/usr/bin/env python3
"""Automated 0-missing-glyph verification gate across all ANANKE texts and all fonts in font_resource.xml."""
from __future__ import annotations

import argparse
import csv
import io
import json
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path
from zipfile import ZipFile

from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
from fontTools.ttLib import TTFont

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools")]
from unseal_ew6grd1 import decrypt_ew6grd1, elf_va

DEFAULT_STOCK = ROOT / "vendor/stock/ttzl12.5_sign.apk.1"
DEFAULT_SEALED = ROOT / "build/sealed_assets_125"
DEFAULT_FONTS_DIR = ROOT / "build/fonts_125/assets/font"
DEFAULT_REPORT = ROOT / "reports/font_glyph_coverage_report.json"

GROK_CRITICAL_23 = "叩啸堤审屋忒拢挚擎斜梯殖浓滩烽甫甬盐砧膀芝雾霆"
IGNORED_CODEPOINTS = {0x09, 0x0A, 0x0D, 0xFEFF, 0x200B, 0x00A0}


def load_font_cmap(path: str, fonts_override_dir: Path, stock_zf: ZipFile) -> tuple[TTFont, set[int], str]:
    override_file = fonts_override_dir / Path(path).name
    if override_file.is_file():
        data = override_file.read_bytes()
        src = f"override:{override_file.relative_to(ROOT)}"
    else:
        data = stock_zf.read(path)
        src = f"stock:{path}"
    tt = TTFont(io.BytesIO(data))
    cmap = set((tt.getBestCmap() or {}).keys())
    return tt, cmap, src


def parse_ini_ananke_values(ini_text: str, marker: str = "rg_app_display_name") -> list[tuple[str, str]]:
    lines = ini_text.splitlines()
    # Collect all ANANKE keys (after marker OR known ANANKE prefixes)
    prefixes = (
        "campaign_major_20", "campaign_name_2", "campaign_chapter_desc_2", "title_victory_campaign_2",
        "scenario_2", "stage_name_28", "stage_intro_28", "dialogue_28", "conquest_10",
        "country_20", "intro_", "equip_261", "equip_info_261", "skill_880", "skill_desc_880",
        "unit_name_400", "unit_desc_400", "rg_", "ananke_", "main_conquest",
    )
    out: list[tuple[str, str]] = []
    seen_marker = False
    for line in lines:
        if "=" not in line or line.lstrip().startswith(("#", ";", "[")):
            continue
        k, v = line.split("=", 1)
        ks = k.strip()
        if ks.startswith(marker):
            seen_marker = True
        if seen_marker or ks.startswith(prefixes):
            out.append((ks, v))
    return out


def verify_fonts(
    stock_apk: Path = DEFAULT_STOCK,
    sealed_dir: Path = DEFAULT_SEALED,
    fonts_dir: Path = DEFAULT_FONTS_DIR,
    report_path: Path = DEFAULT_REPORT,
) -> dict:
    sealed_font_xml = sealed_dir / "assets/font_resource.xml"
    assert sealed_font_xml.is_file(), f"Missing sealed font_resource.xml: {sealed_font_xml}"

    # Load guard template issuer pubkey to verify sealed assets
    guard_tmpl = ROOT / "build/toolchain/guard/original-guard-template.bin"
    issuer_pub = Ed25519PublicKey.from_public_bytes(guard_tmpl.read_bytes()[0x91030:0x91050])

    with ZipFile(stock_apk) as sz:
        guard = sz.read("lib/arm64-v8a/libew6guard.so")
        chacha_key = elf_va(guard, 0x12A0, 16) + elf_va(guard, 0x1310, 16)

        def read_sealed(rel: str) -> bytes:
            pkt = (sealed_dir / rel).read_bytes()
            return decrypt_ew6grd1(pkt, rel.removeprefix("assets/"), chacha_key, issuer_pub)

        font_xml_str = read_sealed("assets/font_resource.xml").decode("utf-8")
        xml_root = ET.fromstring(font_xml_str)

        # Verify font_heading135_* and font_text_4..6 reference font/noto_black
        bold_font_refs = {}
        reg_font_refs = {}
        for fnode in xml_root.findall(".//file"):
            fname = fnode.attrib.get("name", "")
            fpath = fnode.attrib.get("file", "")
            if fname.startswith("font_heading135_") or fname in ("font_text_4", "font_text_4o", "font_text_5", "font_text_6"):
                bold_font_refs.setdefault(fname, set()).add(fpath)
            elif fname in ("font_text_1", "font_text_2", "font_text_3"):
                reg_font_refs.setdefault(fname, set()).add(fpath)
        for fname, vals in bold_font_refs.items():
            assert vals == {"font/noto_black"}, f"{fname} must point to font/noto_black, got {vals}"

        # Resolve all font files referenced in font_resource.xml
        referenced_ttf_otf: set[str] = set()
        for fnode in xml_root.findall(".//file"):
            fpath = fnode.attrib.get("file", "")
            ext = fnode.attrib.get("ext", "")
            lang = fnode.attrib.get("lang", "false").lower() == "true"
            if not fpath or not ext:
                continue
            if lang:
                for suffix in ("_cn", "_tw", "_en", "_ja", "_ko", "_de"):
                    cand = f"assets/{fpath}{suffix}.{ext}"
                    if cand in sz.namelist() or (fonts_dir / Path(cand).name).is_file():
                        referenced_ttf_otf.add(cand)
            else:
                cand = f"assets/{fpath}.{ext}"
                if cand in sz.namelist() or (fonts_dir / Path(cand).name).is_file():
                    referenced_ttf_otf.add(cand)

        # Collect 100% of ANANKE CJK strings & EN strings
        zh_texts: list[tuple[str, str]] = []
        tw_ini = read_sealed("assets/stringtable_tw.ini").decode("utf-8-sig")
        zh_texts.extend(parse_ini_ananke_values(tw_ini))

        for jrel in (
            "assets/json/GeneralSettings.json",
            "assets/json/EquipmentSettings.json",
            "assets/json/SkillSettings.json",
            "assets/json/ArmySettings.json",
            "assets/json/CampaignSettings.json",
            "assets/json/StageSettings.json",
            "assets/json/CountrySettings.json",
        ):
            rows = json.loads(read_sealed(jrel).decode("utf-8"))
            for r in rows:
                rid = int(r.get("Id", 0))
                if (
                    rid >= 59001
                    or 26101 <= rid <= 26199
                    or 880001 <= rid <= 880099
                    or 400001 <= rid <= 400099
                    or 201 <= rid <= 212
                    or 28001 <= rid <= 28048
                    or 2001 <= rid <= 2099
                ):
                    nm = str(r.get("Name", ""))
                    if nm:
                        zh_texts.append((f"{jrel}:{rid}", nm))

        # Also include raw Grok D CSVs + native ZH literals + installer/bridge ZH strings
        for csv_p in sorted((ROOT / "vendor/grok_v2/D_逐章短文本").glob("*.csv")):
            zh_texts.append((str(csv_p.relative_to(ROOT)), csv_p.read_text(encoding="utf-8-sig")))
        for src_p in (
            sorted((ROOT / "build/native_ananke_125/native").glob("*.c"))
            + sorted((ROOT / "build/native_ananke_125/native").glob("*.h"))
            + sorted((ROOT / "build/native_ananke_125/native").glob("*.inc"))
            + sorted((ROOT / "installer/src").rglob("*.java"))
            + (sorted((ROOT / "src/game_bridge").rglob("*.java")) if (ROOT / "src/game_bridge").exists() else [])
        ):
            txt = src_p.read_text(encoding="utf-8", errors="replace")
            # Collect quoted CJK strings from code
            for m in re.finditer(r'"([^"\\]*(?:\\.[^"\\]*)*)"', txt):
                s = m.group(1)
                if any("\u4e00" <= c <= "\u9fff" for c in s):
                    zh_texts.append((str(src_p.relative_to(ROOT)), s))

        en_texts: list[tuple[str, str]] = []
        en_ini = read_sealed("assets/stringtable_en.ini").decode("utf-8-sig")
        en_texts.extend(parse_ini_ananke_values(en_ini, marker="campaign_major_20"))
        for src_p in (
            ROOT / "build/native_ananke_125/native/cw_menu_catalog.h",
            ROOT / "build/native_ananke_125/native/country_dossiers2925.h",
            ROOT / "build/native_ananke_125/native/ananke_save_ui.c",
        ):
            if src_p.exists():
                en_texts.append((str(src_p.relative_to(ROOT)), src_p.read_text(encoding="utf-8")))

        zh_char_set: set[str] = set()
        for _, txt in zh_texts:
            for ch in txt:
                cp = ord(ch)
                if cp not in IGNORED_CODEPOINTS and (cp >= 0x80 or 0x20 <= cp <= 0x7E):
                    zh_char_set.add(ch)

        en_char_set: set[str] = set()
        for _, txt in en_texts:
            for ch in txt:
                cp = ord(ch)
                if cp not in IGNORED_CODEPOINTS and (0x20 <= cp <= 0x024F):
                    en_char_set.add(ch)

        checks: dict[str, dict] = {}
        all_passed = True

        for font_asset, target_chars, label in (
            ("assets/font/noto_cn.otf", zh_char_set, "zh_regular"),
            ("assets/font/noto_tw.otf", zh_char_set, "zh_tw_regular"),
            ("assets/font/noto_black_cn.otf", zh_char_set, "zh_bold"),
            ("assets/font/noto_black_tw.otf", zh_char_set, "zh_tw_bold"),
            ("assets/font/noto_en.otf", en_char_set, "en_regular"),
            ("assets/font/noto_black_en.otf", en_char_set, "en_bold"),
        ):
            tt, cmap, src = load_font_cmap(font_asset, fonts_dir, sz)
            missing = sorted(c for c in target_chars if ord(c) not in cmap)
            crit_missing = [c for c in GROK_CRITICAL_23 if ord(c) not in cmap] if "zh_" in label else []
            if missing or crit_missing:
                all_passed = False
            checks[font_asset] = {
                "role": label,
                "source": src,
                "glyphCount": len(tt.getGlyphOrder()),
                "cmapCount": len(cmap),
                "checkedChars": len(target_chars),
                "missingCount": len(missing),
                "missingChars": "".join(missing[:200]),
                "grok23Missing": crit_missing,
                "passed": (len(missing) == 0 and len(crit_missing) == 0),
            }

    report = {
        "schema": 1,
        "status": "PASS" if all_passed else "FAIL",
        "boldMappingVerified": {k: sorted(v) for k, v in bold_font_refs.items()},
        "referencedVectorFonts": sorted(referenced_ttf_otf),
        "zhUniqueCharsChecked": len(zh_char_set),
        "enUniqueCharsChecked": len(en_char_set),
        "fontChecks": checks,
    }
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, ensure_ascii=False, indent=2))
    if not all_passed:
        raise SystemExit(1)
    return report


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--stock", type=Path, default=DEFAULT_STOCK)
    ap.add_argument("--sealed", type=Path, default=DEFAULT_SEALED)
    ap.add_argument("--fonts-dir", type=Path, default=DEFAULT_FONTS_DIR)
    ap.add_argument("--report", type=Path, default=DEFAULT_REPORT)
    args = ap.parse_args()
    verify_fonts(args.stock, args.sealed, args.fonts_dir, args.report)
