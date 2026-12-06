#!/usr/bin/env python3
"""Build complete ANANKE Bold CJK OTF fonts (noto_black_cn.otf & noto_black_tw.otf) from NotoSansCJK-Bold.ttc."""
from __future__ import annotations

import hashlib
import io
import json
import sys
from pathlib import Path
from zipfile import ZipFile

from fontTools import subset
from fontTools.ttLib import TTCollection, TTFont

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools")]
from unseal_ew6grd1 import decrypt_ew6grd1, elf_va

DEFAULT_STOCK = ROOT / "vendor/stock/ttzl12.5_sign.apk.1"
DEFAULT_TTC = Path("/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc")
DEFAULT_OUT_DIR = ROOT / "build/fonts_125/assets/font"
DEFAULT_REPORT = ROOT / "reports/font_build_report.json"

GROK_CRITICAL_23 = "叩啸堤审屋忒拢挚擎斜梯殖浓滩烽甫甬盐砧膀芝雾霆"


def collect_gb2312_chars() -> set[str]:
    chars: set[str] = set()
    for b1 in range(0xA1, 0xF8):
        for b2 in range(0xA1, 0xFF):
            try:
                ch = bytes([b1, b2]).decode("gb2312")
            except UnicodeDecodeError:
                continue
            if len(ch) == 1 and ord(ch) >= 0x20:
                chars.add(ch)
    return chars


def collect_text_chars(paths: list[Path]) -> set[str]:
    chars: set[str] = set()
    for p in paths:
        if not p.is_file():
            continue
        text = p.read_text(encoding="utf-8", errors="replace")
        for ch in text:
            if ord(ch) >= 0x20 and ch not in ("\ufeff", "\u200b"):
                chars.add(ch)
    return chars


def subset_ttc_face(ttc_path: Path, font_number: int, unicodes: set[int], out_path: Path) -> dict:
    # Filter to codepoints actually supported by this face cleanly
    ttc = TTCollection(str(ttc_path))
    face = ttc.fonts[font_number]
    cmap = face.getBestCmap() or {}
    supported_cps = sorted(cp for cp in unicodes if cp in cmap)

    opts = subset.Options()
    opts.font_number = font_number
    opts.layout_features = ["*"]
    opts.notdef_outline = True
    opts.name_IDs = ["*"]
    opts.name_legacy = True
    opts.name_languages = ["*"]
    opts.hinting = True
    opts.desubroutinize = False

    font = subset.load_font(str(ttc_path), opts)
    subsetter = subset.Subsetter(opts)
    subsetter.populate(unicodes=supported_cps)
    subsetter.subset(font)

    out_path.parent.mkdir(parents=True, exist_ok=True)
    subset.save_font(font, str(out_path), opts)

    # Validate output via TTFont reload
    check = TTFont(str(out_path))
    out_cmap = check.getBestCmap() or {}
    assert out_path.stat().st_size < 12 * 1024 * 1024, f"Font too large: {out_path}"
    assert "CFF " in check or "glyf" in check
    for ch in GROK_CRITICAL_23:
        assert ord(ch) in out_cmap, f"Missing critical glyph {ch!r} in {out_path.name}"

    return {
        "path": str(out_path.relative_to(ROOT)),
        "sizeBytes": out_path.stat().st_size,
        "sha256": hashlib.sha256(out_path.read_bytes()).hexdigest(),
        "sfntVersion": repr(check.sfntVersion),
        "outlineTable": "CFF " if "CFF " in check else "glyf",
        "glyphCount": len(check.getGlyphOrder()),
        "cmapCount": len(out_cmap),
    }


def build_fonts(stock_apk: Path = DEFAULT_STOCK, ttc_path: Path = DEFAULT_TTC, out_dir: Path = DEFAULT_OUT_DIR, report_path: Path = DEFAULT_REPORT) -> dict:
    if not ttc_path.exists():
        raise FileNotFoundError(f"Missing NotoSansCJK-Bold.ttc at {ttc_path}")

    codepoints: set[int] = set(range(0x20, 0x7F))
    for ch in collect_gb2312_chars():
        codepoints.add(ord(ch))
    for lo, hi in ((0x2010, 0x203C), (0x3000, 0x3040), (0xFF01, 0xFF5F)):
        for cp in range(lo, hi):
            codepoints.add(cp)
    for ch in "·×—…‹›▸★☆•°±÷×«»“”‘’":
        codepoints.add(ord(ch))

    # 1. Existing stock bold cmaps + stock text assets
    with ZipFile(stock_apk) as zf:
        for fn in ("assets/font/noto_black_cn.otf", "assets/font/noto_black_tw.otf", "assets/font/noto_cn.otf"):
            tt = TTFont(io.BytesIO(zf.read(fn)))
            cmap = tt.getBestCmap() or {}
            # Keep every glyph codepoint already in stock bold cn/tw so zero regressions are possible
            if "black" in fn:
                codepoints.update(cmap.keys())
        guard = zf.read("lib/arm64-v8a/libew6guard.so")
        key = elf_va(guard, 0x12A0, 16) + elf_va(guard, 0x1310, 16)
        pub = elf_va(guard, 0x13B0, 32)
        from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
        epk = Ed25519PublicKey.from_public_bytes(pub)
        for asset in (
            "assets/stringtable_tw.ini",
            "assets/data/stringtable_tw.ini",
            "assets/language/stringtable_tw.ini",
            "assets/stringtable_en.ini",
        ):
            txt = decrypt_ew6grd1(zf.read(asset), asset.removeprefix("assets/"), key, epk).decode("utf-8", errors="replace")
            for ch in txt:
                if ord(ch) >= 0x20 and ch not in ("\ufeff", "\u200b"):
                    codepoints.add(ord(ch))
        for jname in zf.namelist():
            if jname.startswith("assets/json/") and jname.endswith(".json"):
                txt = decrypt_ew6grd1(zf.read(jname), jname.removeprefix("assets/"), key, epk).decode("utf-8", errors="replace")
                for ch in txt:
                    if ord(ch) >= 0x20 and ch not in ("\ufeff", "\u200b"):
                        codepoints.add(ord(ch))

    # 2. All ANANKE generated data, Grok D/B texts, native UI C/H/INC, installer & game bridge sources
    ananke_paths: list[Path] = []
    ananke_paths.extend(sorted((ROOT / "build/generated/data").rglob("*")))
    ananke_paths.extend(sorted((ROOT / "vendor/grok_v2/D_逐章短文本").rglob("*")))
    ananke_paths.extend(sorted((ROOT / "vendor/grok_v2/B_剧情骨架").rglob("*")))
    ananke_paths.extend(sorted((ROOT / "build/native_ananke_125/native").glob("*.c")))
    ananke_paths.extend(sorted((ROOT / "build/native_ananke_125/native").glob("*.h")))
    ananke_paths.extend(sorted((ROOT / "build/native_ananke_125/native").glob("*.inc")))
    ananke_paths.append(ROOT / "tools/build_125_sealed_assets.py")
    ananke_paths.extend(sorted((ROOT / "installer/src").rglob("*.java")))
    if (ROOT / "src/game_bridge").exists():
        ananke_paths.extend(sorted((ROOT / "src/game_bridge").rglob("*.java")))

    ananke_chars = collect_text_chars(ananke_paths)
    codepoints.update(ord(c) for c in ananke_chars)

    cn_info = subset_ttc_face(ttc_path, 2, codepoints, out_dir / "noto_black_cn.otf")
    tw_info = subset_ttc_face(ttc_path, 3, codepoints, out_dir / "noto_black_tw.otf")

    report = {
        "schema": 1,
        "status": "PASS",
        "sourceTtc": str(ttc_path),
        "requestedUnicodes": len(codepoints),
        "critical23Verified": list(GROK_CRITICAL_23),
        "outputs": {
            "noto_black_cn.otf": cn_info,
            "noto_black_tw.otf": tw_info,
        },
    }
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, ensure_ascii=False, indent=2))
    return report


if __name__ == "__main__":
    build_fonts()
