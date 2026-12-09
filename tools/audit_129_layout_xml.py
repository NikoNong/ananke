#!/usr/bin/env python3
"""AG05 N15.1: 从 12.9 原版 APK 重新解封 layout.xml 全部条目并生成逐项对比表。

核查目标：
1. 枚举 ttzl12.9_stock.apk 中所有名为 layout.xml 的 ZIP 条目（assets/layout.xml、assets/assets/layout.xml、assets/ui/layout.xml、assets/cg/layout.xml），
   使用 12.9 libew6guard.so 的 ChaCha20 密钥与 Ed25519 公钥逐一解封验签，输出精确字节数、MD5、SHA-256；
2. 导出真正的 12.9 原版解封文件（5,802,482 B, sha256=7ee9ac3b...）与 APK 根层 `assets/layout.xml`（6,006,798 B, sha256=23aa9790...）的完整元素差异来源说明；
3. 对所有依赖 layout.xml 的结论（form_main 元素表、img_title、form_loading img_title、gbox_modes、bottom_box、btn_save_local、form_ConquestVictory bg_img_stage、campaign_story_screen campaign_story_picture、form_android_login）
   在原版 `7ee9ac3b...` 与 `23aa9790...` 之间逐属性对比，输出到 reports/ag05_evidence/。
"""
from __future__ import annotations

import argparse
import hashlib
import sys
import xml.etree.ElementTree as ET
from collections import Counter
from pathlib import Path
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from unseal_ew6grd1 import decrypt_ew6grd1, elf_va
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey


def elem_sig(el: ET.Element) -> str:
    attrs = " ".join(f'{k}="{v}"' for k, v in el.attrib.items())
    return f"<{el.tag} {attrs}>".strip()


def count_descendants(el: ET.Element) -> int:
    return sum(1 for _ in el.iter())


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--stock", type=Path, default=ROOT / "vendor/stock/ttzl12.9_stock.apk")
    ap.add_argument("--baseline", type=Path, default=ROOT / "vendor/engine_baseline_12.9")
    ap.add_argument("--out-dir", type=Path, default=ROOT / "reports/ag05_evidence")
    args = ap.parse_args()

    args.out_dir.mkdir(parents=True, exist_ok=True)
    stock_sha256 = hashlib.sha256(args.stock.read_bytes()).hexdigest()

    out = [
        "=== AG05 N15.1: STOCK 12.9 APK layout.xml UNSEAL & ELEMENT DIFF AUDIT ===",
        f"Source Stock APK: ttzl12.9_stock.apk (size={args.stock.stat().st_size} B, sha256={stock_sha256})",
        "",
        "--- [1] All '*layout.xml' Entries Inside Stock ttzl12.9_stock.apk ---",
    ]

    unsealed_map: dict[str, bytes] = {}
    with ZipFile(args.stock, "r") as zf:
        guard = zf.read("lib/arm64-v8a/libew6guard.so")
        chacha_key = elf_va(guard, 0x12A0, 16) + elf_va(guard, 0x1310, 16)
        stock_pub = Ed25519PublicKey.from_public_bytes(elf_va(guard, 0x13B0, 32))

        entries = sorted(n for n in zf.namelist() if n.endswith("layout.xml"))
        for ent in entries:
            raw = zf.read(ent)
            rel_after = ent[len("assets/"):] if ent.startswith("assets/") else ent
            is_grd = raw.startswith(b"EW6GRD1\x00")
            if is_grd:
                plain = decrypt_ew6grd1(raw, rel_after, chacha_key, stock_pub)
            else:
                plain = raw
            unsealed_map[ent] = plain
            out.append(
                f"  APK entry: {ent}\n"
                f"    rel_after_assets : {rel_after}\n"
                f"    EW6GRD1 sealed   : {is_grd} (sealed_bytes={len(raw)})\n"
                f"    unsealed_bytes   : {len(plain)}\n"
                f"    unsealed_md5     : {hashlib.md5(plain).hexdigest()}\n"
                f"    unsealed_sha256  : {hashlib.sha256(plain).hexdigest()}"
            )

    base_layout_path = args.baseline / "assets/layout.xml"
    if base_layout_path.exists():
        base_layout = base_layout_path.read_bytes()
        out.append("")
        out.append("--- [2] Baseline Package vendor/engine_baseline_12.9/assets/layout.xml ---")
        out.append(f"  bytes  : {len(base_layout)}")
        out.append(f"  md5    : {hashlib.md5(base_layout).hexdigest()}")
        out.append(f"  sha256 : {hashlib.sha256(base_layout).hexdigest()}")
    else:
        out.append("")
        out.append("--- [2] Baseline Package Check ---")
        out.append("  vendor/engine_baseline_12.9/MD5SUMS.txt covers 46 Lua/JSON/XML combat files and does not include layout.xml; layout.xml is unsealed directly from ttzl12.9_stock.apk.")

    # Export canonical stock 5,802,482 B layout.xml (7ee9ac3b...) and APK root 6,006,798 B layout.xml (23aa9790...)
    xml_7ee9 = unsealed_map["assets/assets/layout.xml"]
    xml_23aa = unsealed_map["assets/layout.xml"]
    assert hashlib.sha256(xml_7ee9).hexdigest().startswith("7ee9ac3b")
    assert hashlib.sha256(xml_23aa).hexdigest().startswith("23aa9790")

    # Save canonical stock form_main & key forms from 7ee9ac3b so reports can cite line numbers inside ag05_evidence!
    root_7ee9 = ET.fromstring(xml_7ee9.decode("utf-8"))
    root_23aa = ET.fromstring(xml_23aa.decode("utf-8"))

    total_7ee9 = count_descendants(root_7ee9)
    total_23aa = count_descendants(root_23aa)
    out.append("")
    out.append(f"--- [3] Total XML Element Count Comparison ---")
    out.append(f"  7ee9ac3b (5,802,482 B): {total_7ee9} elements")
    out.append(f"  23aa9790 (6,006,798 B): {total_23aa} elements (delta = +{total_23aa - total_7ee9})")

    forms_7ee9 = {f.attrib.get("id", f"idx_{i}"): f for i, f in enumerate(root_7ee9)}
    forms_23aa = {f.attrib.get("id", f"idx_{i}"): f for i, f in enumerate(root_23aa)}

    out.append("")
    out.append("--- [4] Per-Form Element Count Differences (7ee9ac3b vs 23aa9790) ---")
    all_fids = list(dict.fromkeys(list(forms_7ee9.keys()) + list(forms_23aa.keys())))
    for fid in all_fids:
        c7 = count_descendants(forms_7ee9[fid]) if fid in forms_7ee9 else 0
        c2 = count_descendants(forms_23aa[fid]) if fid in forms_23aa else 0
        if c7 != c2:
            out.append(f"  Form id={fid!r}: 7ee9ac3b={c7}, 23aa9790={c2} (delta={c2 - c7:+d})")

    # Inspect exact extra elements in form_main
    out.append("")
    out.append("--- [5] Exact Extra / Changed Elements in form_main (7ee9ac3b vs 23aa9790) ---")
    fm7 = forms_7ee9["form_main"]
    fm2 = forms_23aa["form_main"]
    ids7 = {el.attrib.get("id"): elem_sig(el) for el in fm7.iter() if "id" in el.attrib}
    ids2 = {el.attrib.get("id"): elem_sig(el) for el in fm2.iter() if "id" in el.attrib}
    only_in_23aa = [k for k in ids2 if k not in ids7]
    only_in_7ee9 = [k for k in ids7 if k not in ids2]
    changed_in_fm = [k for k in ids7 if k in ids2 and ids7[k] != ids2[k]]
    out.append(f"  IDs only in 23aa9790 ({len(only_in_23aa)}): {only_in_23aa}")
    for k in only_in_23aa:
        out.append(f"    + {ids2[k]}")
    out.append(f"  IDs only in 7ee9ac3b ({len(only_in_7ee9)}): {only_in_7ee9}")
    for k in only_in_7ee9:
        out.append(f"    - {ids7[k]}")
    out.append(f"  IDs with changed attributes ({len(changed_in_fm)}): {changed_in_fm}")
    for k in changed_in_fm:
        out.append(f"    7ee9ac3b: {ids7[k]}")
        out.append(f"    23aa9790: {ids2[k]}")

    # Check all AG04-dependent widgets across both XMLs!
    out.append("")
    out.append("--- [6] Side-by-Side Audit of All AG04-Dependent Layout Nodes ---")
    targets = [
        ("form_main", "img_background"),
        ("form_main", "anim_mainui"),
        ("form_main", "img_title"),
        ("form_main", "gbox_modes"),
        ("form_main", "btn_campaign"),
        ("form_main", "btn_conquest"),
        ("form_main", "btn_history"),
        ("form_main", "btn_domination"),
        ("form_main", "btn_gallery"),
        ("form_main", "bottom_box"),
        ("form_main", "btn_save_local"),
        ("form_loading", "img_title"),
        ("form_android_login", None),
        ("form_ConquestVictory", "bg_img_stage"),
        ("campaign_story_screen", "campaign_story_picture"),
        ("campaign_story_screen", "campaign_story_title"),
        ("campaign_story_screen", "campaign_story_back"),
    ]
    for fid, eid in targets:
        f7 = forms_7ee9.get(fid, root_7ee9)
        f2 = forms_23aa.get(fid, root_23aa)
        if eid is None:
            s7 = [elem_sig(e) for e in f7.iter() if "tex_title" in e.attrib.get("texture", "")]
            s2 = [elem_sig(e) for e in f2.iter() if "tex_title" in e.attrib.get("texture", "")]
            out.append(f"  [{fid} -> tex_title*]")
            out.append(f"    7ee9ac3b: {s7}")
            out.append(f"    23aa9790: {s2}")
            out.append(f"    IDENTICAL: {s7 == s2}")
        else:
            e7 = next((elem_sig(e) for e in f7.iter() if e.attrib.get("id") == eid), "<MISSING>")
            e2 = next((elem_sig(e) for e in f2.iter() if e.attrib.get("id") == eid), "<MISSING>")
            out.append(f"  [{fid} -> id={eid!r}]")
            out.append(f"    7ee9ac3b: {e7}")
            out.append(f"    23aa9790: {e2}")
            out.append(f"    IDENTICAL: {e7 == e2}")

    # Export canonical 7ee9ac3b form_main XML excerpt and key forms excerpt for line-numbered citation!
    fm7_str = ET.tostring(fm7, encoding="unicode")
    (args.out_dir / "N15_1_stock_7ee9ac3b_form_main.xml").write_text(
        f"<!-- Extracted from canonical 12.9 layout.xml (5,802,482 B, sha256={hashlib.sha256(xml_7ee9).hexdigest()}) -->\n"
        + fm7_str + "\n",
        encoding="utf-8",
    )

    key_forms_lines = [
        f"<!-- Key AG04/AG05 Forms & Nodes Extracted from Canonical 12.9 layout.xml (5,802,482 B, sha256={hashlib.sha256(xml_7ee9).hexdigest()}) -->"
    ]
    for kfid in ("form_loading", "form_android_login", "form_ConquestVictory"):
        if kfid in forms_7ee9:
            key_forms_lines.append(ET.tostring(forms_7ee9[kfid], encoding="unicode"))
    css7 = next((e for e in root_7ee9.iter() if e.attrib.get("id") == "campaign_story_screen"), None)
    if css7 is not None:
        key_forms_lines.append(ET.tostring(css7, encoding="unicode"))
    (args.out_dir / "N15_1_stock_7ee9ac3b_key_forms.xml").write_text(
        "\n".join(key_forms_lines) + "\n",
        encoding="utf-8",
    )

    report_path = args.out_dir / "N15_1_layout_diff_report.txt"
    report_path.write_text("\n".join(out) + "\n", encoding="utf-8")
    print("\n".join(out[:120]))
    print(f"... [total {len(out)} lines written to {report_path}]")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
