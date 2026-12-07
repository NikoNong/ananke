#!/usr/bin/env python3
"""Alpha 2 5 大防偷懒硬门禁（直接解包真 APK + 解密 EW6GRD1 + 像素级验收）."""
from __future__ import annotations

import argparse
import hashlib
import io
import json
import os
import re
import struct
import subprocess
import sys
import xml.etree.ElementTree as ET
from collections import Counter
from pathlib import Path
from zipfile import ZipFile

from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey
from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT / "tools") not in sys.path:
    sys.path.insert(0, str(ROOT / "tools"))

from unseal_ew6grd1 import decrypt_ew6grd1, elf_va

ANDROID_SDK = Path(os.environ.get("ANDROID_HOME", "/opt/android-sdk"))
BUILD_TOOLS = ANDROID_SDK / "build-tools" / "35.0.0"

DEFAULT_GAME_APK = ROOT / "build/dist/ANANKE-Game-1.0.0-alpha3.apk"
DEFAULT_INSTALLER_APK = ROOT / "build/dist/ANANKE-Installer-1.0.0-alpha3.apk"
DEFAULT_STOCK_APK = ROOT / "vendor/stock/ttzl12.5_sign.apk.1"
DEFAULT_OUT_REPORT = ROOT / "reports/alpha2_gates_verification.json"

ACTIVE_6_UI = {
    "assets/image/ananke/ui/btn_red_normal.png",
    "assets/image/ananke/ui/btn_red_pressed.png",
    "assets/image/ananke/ui/icon_gear.png",
    "assets/image/ananke/ui/icon_gear_pressed.png",
    "assets/image/ananke/ui/icon_scroll.png",
    "assets/image/ananke/ui/icon_scroll_pressed.png",
}

EXPECTED_18_AD124 = {
    "assets/ui/ad124/paper_large.png",
    "assets/ui/ad124/paper.png",
    "assets/ui/ad124/dark_paper.png",
    "assets/ui/ad124/frame_tl.png",
    "assets/ui/ad124/frame_tr.png",
    "assets/ui/ad124/frame_bl.png",
    "assets/ui/ad124/frame_br.png",
    "assets/ui/ad124/frame_top.png",
    "assets/ui/ad124/frame_bottom.png",
    "assets/ui/ad124/frame_left.png",
    "assets/ui/ad124/frame_right.png",
    "assets/ui/ad124/title_left.png",
    "assets/ui/ad124/title_middle.png",
    "assets/ui/ad124/title_right.png",
    "assets/ui/ad124/blue_left.png",
    "assets/ui/ad124/blue_middle.png",
    "assets/ui/ad124/blue_right.png",
    "assets/ui/ad124/close.png",
}

CONQUEST_EXPECTED_ZH = {
    101: "BC 1185 青铜落日",
    102: "BC 550 城邦与四强",
    103: "BC 480 希波大战",
    104: "BC 334 马其顿东征",
    105: "BC 301 继业者列国",
    106: "BC 218 地中海争雄",
    107: "BC 49 卢比孔河",
    108: "AD 117 帝国极盛",
    109: "AD 270 三世纪裂变",
    110: "AD 395 东西分治",
}


def parse_ini_kv(ini_text: str) -> dict[str, str]:
    kv: dict[str, str] = {}
    for line in ini_text.splitlines():
        if "=" not in line or line.lstrip().startswith(("#", ";", "[")):
            continue
        k, v = line.split("=", 1)
        kv[k.strip()] = v
    return kv


def verify_alpha2_gates(
    game_apk: Path = DEFAULT_GAME_APK,
    installer_apk: Path = DEFAULT_INSTALLER_APK,
    stock_apk: Path = DEFAULT_STOCK_APK,
    out_report: Path = DEFAULT_OUT_REPORT,
) -> dict:
    assert game_apk.is_file() and installer_apk.is_file() and stock_apk.is_file()

    # Verify APK signature & 16KB alignment (Gate 5 precondition)
    for apk in (game_apk, installer_apk):
        subprocess.check_call(
            [str(BUILD_TOOLS / "apksigner"), "verify", "--verbose", str(apk)],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
        subprocess.check_call([str(BUILD_TOOLS / "zipalign"), "-c", "-P", "16", "4", str(apk)])

    with ZipFile(game_apk, "r") as gz, ZipFile(stock_apk, "r") as sz:
        game_names = set(gz.namelist())
        stock_names = set(sz.namelist())
        guard_bytes = gz.read("lib/arm64-v8a/libew6guard.so")
        chacha_key = elf_va(guard_bytes, 0x12A0, 16) + elf_va(guard_bytes, 0x1310, 16)
        issuer_pub = Ed25519PublicKey.from_public_bytes(guard_bytes[0x91030:0x91050])

        def unseal(rel_path: str) -> bytes:
            raw = gz.read(rel_path)
            return decrypt_ew6grd1(raw, rel_path.removeprefix("assets/"), chacha_key, issuer_pub)

        # === GATE 1: Untouched Stock UI Atlases, Save Modal 9-Slice Binding, 0 Dead UI, Text Hygiene & Generalshop Clipping ===
        # Stock UI atlases must remain 100% byte-identical to Purgatory 12.5 (reverted global reskin regression)
        atlas_checks = {}
        for atlas in (
            "assets/image/image_ui_hd.png",
            "assets/image/image_ui_hd2.png",
            "assets/image/image_ui_hd3.png",
        ):
            ga_bytes = gz.read(atlas)
            sa_bytes = sz.read(atlas)
            assert ga_bytes == sa_bytes, f"{atlas} was unexpectedly modified from stock 12.5!"
            with Image.open(io.BytesIO(ga_bytes)) as ga:
                atlas_checks[atlas] = {"size": list(ga.size), "identicalToStock125": True}

        # frame_general_photo.png retains bespoke ring frame + transparent center cutout
        fgp = Image.open(io.BytesIO(gz.read("assets/image/frame_general_photo.png"))).convert("RGBA")
        sfgp = Image.open(io.BytesIO(sz.read("assets/image/frame_general_photo.png"))).convert("RGBA")
        assert fgp.size == sfgp.size and ImageChops.difference(fgp.convert("RGB"), sfgp.convert("RGB")).getbbox() is not None
        assert fgp.getchannel("A").getpixel((128, 128)) == 0
        atlas_checks["assets/image/frame_general_photo.png"] = {"size": list(fgp.size), "identicalToStock125": False}

        # 18 ui/ad124 PNGs present & readable
        ad124_present = {n for n in game_names if n.startswith("assets/ui/ad124/")}
        assert ad124_present == EXPECTED_18_AD124, (ad124_present ^ EXPECTED_18_AD124)
        for p in sorted(ad124_present):
            with Image.open(io.BytesIO(gz.read(p))) as im:
                assert im.width > 0 and im.height > 0

        # Exactly 6 active image/ananke/ui/* files, 0 dead UI/portrait/unit/menu dirs
        ananke_ui_present = {n for n in game_names if n.startswith("assets/image/ananke/ui/")}
        assert ananke_ui_present == ACTIVE_6_UI, (ananke_ui_present ^ ACTIVE_6_UI)
        assert not any(n.startswith("assets/image/ananke/portraits/") for n in game_names)
        assert not any(n.startswith("assets/image/ananke/units/") for n in game_names)
        assert not any(n.startswith("assets/image/ananke/menu/") for n in game_names)

        # Save modal C source checks (crisp stock 9-slice, no mode-7 stretch mosaic overrides)
        save_c_src = (ROOT / "src/native/ananke_save_ui.c").read_text(encoding="utf-8")
        save_c_build = (ROOT / "build/native_ananke_125/native/ananke_save_ui.c").read_text(encoding="utf-8")
        assert save_c_src == save_c_build, "ananke_save_ui.c out of sync between src/native and build/native_ananke_125"
        for required_tok in (
            "win_background.png", "gen_frame1.png", "tmp_window_title_line.png",
            "genbtn1.png", "drawmode='extend'", "z='400'", "create_menu_widget", "0x2eb868",
            "color='0,0,0,175'", "color='242,233,214,230'",
        ):
            assert required_tok in save_c_src, f"Missing crisp 9-slice token in ananke_save_ui.c: {required_tok}"
        for forbidden_tok in ("slot_equip_9s.png", "panel_parchment_9s.png", "0x2ea92c", "0x2ea57c", "0x2e19d0", "set_img_tex(", "set_btn_tex("):
            assert forbidden_tok not in save_c_src, f"Forbidden blurry stretch token in ananke_save_ui.c: {forbidden_tok}"

        # INI & layout.xml toolbar + tavern clipping checks
        tw_ini = unseal("assets/stringtable_tw.ini").decode("utf-8-sig")
        en_ini = unseal("assets/stringtable_en.ini").decode("utf-8-sig")
        tw_kv = parse_ini_kv(tw_ini)
        en_kv = parse_ini_kv(en_ini)
        assert tw_kv.get("campaign_luck_toolbar") == "征    召", repr(tw_kv.get("campaign_luck_toolbar"))
        assert en_kv.get("campaign_luck_toolbar") == "Recruit", repr(en_kv.get("campaign_luck_toolbar"))

        layout_txt = unseal("assets/layout.xml").decode("utf-8")
        ET.fromstring(layout_txt.encode("utf-8"))
        gs_idx = layout_txt.find('id="form_generalshop"')
        gs_end = layout_txt.find("</Form>", gs_idx)
        gs_block = layout_txt[gs_idx:gs_end]
        assert '<Label id="lbl_name" color="#FFFFFF" margin="0,5" width="224" height="36" htextalign="center" vtextalign="center" clipped="true" />' in gs_block
        assert 'id="school_picker95" visible="false"' in gs_block

        # === GATE 2: Chronicles Option B Ordering + Conquests Prepended + Zero "ANANKE 前传" / "Prequel" ===
        majors = json.loads(unseal("assets/json/CampaignMajorChapters.json").decode("utf-8"))
        assert [int(r["Id"]) for r in majors[:5]] == [201, 202, 203, 204, 1], [r["Id"] for r in majors[:6]]
        assert all(int(r["Id"]) != 22 for r in majors), "Forbidden Id=22 major chapter still present!"
        assert majors[0]["ChapterId"] == [201, 202, 203, 204, 205, 206]
        assert majors[1]["ChapterId"] == [207, 208, 209]
        assert majors[2]["ChapterId"] == [210]
        assert majors[3]["ChapterId"] == [211, 212]

        camps = json.loads(unseal("assets/json/CampaignSettings.json").decode("utf-8"))
        assert [int(r["Id"]) for r in camps[:13]] == list(range(201, 213)) + [0]
        pres = json.loads(unseal("assets/json/CampaignChapterPresentation.json").decode("utf-8"))
        assert [int(r["Id"]) for r in pres[:13]] == list(range(201, 213)) + [0]

        for cq_rel in ("assets/json/ConquerSettings.json", "assets/diplomacy/ConquerSettings.json"):
            cqs = json.loads(unseal(cq_rel).decode("utf-8"))
            assert [int(r["Id"]) for r in cqs[:11]] == list(range(101, 111)) + [1], cq_rel
            for r in cqs[:10]:
                sid = int(r["Id"])
                assert r["Name"] == CONQUEST_EXPECTED_ZH[sid], (sid, r["Name"])
                assert tw_kv.get(f"conquest_{sid}") == CONQUEST_EXPECTED_ZH[sid]

        for bad in ("ANANKE 前传", "ANANKE Prequel", "Prequel"):
            assert bad not in tw_ini and bad not in en_ini
        for k in (
            *(f"campaign_major_{i}" for i in range(201, 205)),
            *(f"campaign_name_{i}" for i in range(201, 213)),
            *(f"campaign_chapter_desc_{i}" for i in range(201, 213)),
            *(f"conquest_{i}" for i in range(101, 111)),
        ):
            assert k in tw_kv and tw_kv[k].strip() and "前传" not in tw_kv[k], (k, tw_kv.get(k))
        assert tw_kv["campaign_major_201"] == "英雄与城邦"
        assert tw_kv["campaign_major_202"] == "罗马崛起"
        assert tw_kv["campaign_major_203"] == "帝国盛世"
        assert tw_kv["campaign_major_204"] == "帝国黄昏"

        # === GATE 3: Full Chinese Generals/Skills/Units + De-templatization + Stock Quality 1..4 ===
        sk_map_by_json: dict[int, dict] = {}
        for sk_rel in ("assets/json/SkillSettings.json", "assets/data/SkillSettings.json"):
            sks = json.loads(unseal(sk_rel).decode("utf-8"))
            sk_map = {int(r["Id"]): r for r in sks}
            sk_map_by_json = sk_map
            for sid in range(880001, 880098):
                assert sid in sk_map and sk_map[sid]["IsActive"] is False and sk_map[sid]["CD"] == 0

        for gen_rel in ("assets/json/GeneralSettings.json", "assets/data/GeneralSettings.json"):
            gens = json.loads(unseal(gen_rel).decode("utf-8"))
            an_gens = [r for r in gens if 59001 <= int(r["Id"]) <= 59097]
            assert len(an_gens) == 97
            q_counts = Counter()
            combo_counts = Counter()
            for r in an_gens:
                gid = int(r["Id"])
                nm = r["Name"]
                assert nm == r["EName"] and re.search(r"[\u4e00-\u9fff]", nm), (gid, nm, r["EName"])
                assert tw_kv.get(nm) == nm, f"Missing TW INI general mapping: {nm}"
                assert nm in en_kv and en_kv[nm], f"Missing EN INI general mapping: {nm}"
                q = int(r["Quality"])
                assert q in (1, 2, 3, 4), (gid, q)
                q_counts[q] += 1
                assert 400001 <= int(r["FitArmyId"]) <= 400020, (gid, r["FitArmyId"])
                sids = [int(x) for x in r["SkillId"]]
                assert sids[0] == 880000 + (gid - 59000)
                for sid in sids:
                    assert sk_map_by_json[sid]["IsActive"] is False and sk_map_by_json[sid]["CD"] == 0, (gid, sid)
                combo_counts[(int(r["ArmyType"]), tuple(sids[1:]))] += 1
            assert set(q_counts.keys()) == {1, 2, 3, 4}, q_counts
            assert max(combo_counts.values()) <= 2, f"Max passive combo repetition exceeded: {combo_counts.most_common(3)}"
            gen_by_id = {int(r["Id"]): r for r in an_gens}
            for gold_gid in (59001, 59017, 59029, 59040):
                assert int(gen_by_id[gold_gid]["Quality"]) == 1, (gold_gid, gen_by_id[gold_gid]["Quality"])

        for ar_rel in ("assets/json/ArmySettings.json", "assets/data/ArmySettings.json"):
            ars = json.loads(unseal(ar_rel).decode("utf-8"))
            an_ars = [r for r in ars if 400001 <= int(r["Id"]) <= 400020]
            assert len(an_ars) == 20
            models = {int(r["Model"]) for r in an_ars}
            assert len(models) == 20, f"Expected 20 unique Models, got {len(models)}"
            for r in an_ars:
                uid = int(r["Id"])
                m = int(r["Model"])
                assert f"assets/image/units/unit_{m}.webp" in stock_names, (uid, m)
                unm = tw_kv.get(f"unit_name_{uid}", "")
                udsc = tw_kv.get(f"unit_desc_{uid}", "")
                assert unm and udsc
                for bad in ("Purgatory", "严禁", "Diekplous", "Pentekonter", "Hoplite"):
                    assert bad not in unm and bad not in udsc, (uid, unm, udsc)

        # === GATE 4: Zero Crude Text Placeholders, Circular 512x512 RGBA Portraits & Valid HD Art ===
        for gid in range(59001, 59098):
            rel = f"assets/image/generalphoto/ananke_{gid}.webp"
            with Image.open(io.BytesIO(gz.read(rel))) as pim:
                assert pim.mode == "RGBA" and pim.size == (512, 512), (rel, pim.mode, pim.size)
                for corner in ((0, 0), (511, 0), (0, 511), (511, 511)):
                    assert pim.getpixel(corner) == (0, 0, 0, 0), (rel, corner, pim.getpixel(corner))
                assert pim.getchannel("A").getextrema() == (0, 255), (rel, pim.getchannel("A").getextrema())

        for uid in range(400001, 400021):
            rel = f"assets/image/units/unit_{uid}.webp"
            with Image.open(io.BytesIO(gz.read(rel))) as uim:
                assert uim.size == (458, 150) and uim.mode == "RGB", (rel, uim.mode, uim.size)

        for cid in range(201, 213):
            p_png = f"assets/image/campaign_chapters/chapter_{cid}.png"
            with Image.open(io.BytesIO(gz.read(p_png))) as cim:
                assert cim.format == "PNG" and cim.size == (700, 478), (p_png, cim.format, cim.size)
            p_ch = f"assets/image/ananke/chapters/ch_{cid}.webp"
            with Image.open(io.BytesIO(gz.read(p_ch))) as wim:
                assert wim.size == (1024, 576), (p_ch, wim.size)
            p_bg = f"assets/image/bgs/campaign_{cid}.webp"
            with Image.open(io.BytesIO(gz.read(p_bg))) as bim:
                assert bim.size == (654, 187), (p_bg, bim.size)

        for sid in range(101, 111):
            p_cq = f"assets/image/conquest_{sid}.webp"
            with Image.open(io.BytesIO(gz.read(p_cq))) as qim:
                assert qim.format == "PNG" and qim.mode == "RGBA" and qim.size == (774, 801), (p_cq, qim.format, qim.mode, qim.size)
                qa = qim.getchannel("A")
                assert qa.getpixel((0, 0)) == 0 and qa.crop((54, 544, 720, 738)).getextrema() == (255, 255), (p_cq, qa.crop((54, 544, 720, 738)).getextrema())

        for mid in range(28001, 28049):
            p_st = f"assets/image/ananke/stages/stage_{mid}.webp"
            with Image.open(io.BytesIO(gz.read(p_st))) as sim:
                assert sim.size == (640, 360), (p_st, sim.size)

        for sig_id in range(880001, 880098):
            p_sig = f"assets/image_ananke/signature_{sig_id}.png"
            with Image.open(io.BytesIO(gz.read(p_sig))) as skim:
                assert skim.mode == "RGBA" and skim.size == (120, 120), (p_sig, skim.mode, skim.size)

        # === GATE 5: Non-Null Ad Protection, Zero json_e Mutation, Zero Test-Save Leakage ===
        for ad_id in ("btn_showAd", "img_ad_switch"):
            m = re.search(r'<[^>]*\bid\s*=\s*"' + ad_id + r'"[^>]*>', layout_txt)
            assert m and 'visible="false"' in m.group(0), f"Missing or visible {ad_id}"
        assert gz.read("assets/json_e/GeneralSettings.json") == sz.read("assets/json_e/GeneralSettings.json")
        for n in game_names:
            for tok in ("ananke_save_meta.json", "README_全解锁测试档使用说明.txt", "headquarter.sav", "headquarter.bak", "Full-Unlock"):
                assert tok not in n, f"Test save leaked into Game APK: {n}"

        # === GATE 6: Option B Ancient Conquests (Native Hooks, 91 Flags, TacticalMap, Rewritten BTLs, 100% CC Coverage) ===
        engine_bytes = gz.read("lib/arm64-v8a/libeuropean-war-6w.so")
        assert elf_va(engine_bytes, 0x2b3bf0, 4) == bytes.fromhex("610240b9"), "0x2b3bf0 not patched to LDR w1, [x19, #0]"
        for hook_va in (0x19eb24, 0x2b2d54, 0x2b2c88, 0x2b2738, 0x2b4120, 0x2bdba8):
            word = struct.unpack_from("<I", elf_va(engine_bytes, hook_va, 4))[0]
            assert (word >> 26) == 0x05, f"Missing ARM64 B hook at {hex(hook_va)}: {hex(word)}"

        with Image.open(io.BytesIO(gz.read("assets/image/image_flags_ananke.png"))) as flim:
            assert flim.mode == "RGBA" and flim.size == (512, 512), (flim.mode, flim.size)
            alpha_ch = flim.getchannel("A")
            for pid in range(2001, 2092):
                idx = pid - 2001
                fx, fy = 2 + (idx % 10) * 48, 2 + (idx // 10) * 48
                tile_a = alpha_ch.crop((fx, fy, fx + 46, fy + 46))
                assert tile_a.getpixel((0, 0)) == 0 and tile_a.getbbox() is not None, f"Invalid flag tile {pid}"

        flags_xml = unseal("assets/image/image_flags_ananke.xml").decode("utf-8")
        for pid in range(2001, 2092):
            assert f"flag_{pid}.png" in flags_xml, f"Missing flag_{pid}.png in image_flags_ananke.xml"
        ires_xml = unseal("assets/image_resource.xml").decode("utf-8")
        assert "image_flags_ananke.xml" in ires_xml, "image_flags_ananke.xml not registered in image_resource.xml"
        tmap_xml = unseal("assets/config/def_tacticalmap.xml").decode("utf-8")
        for cid in range(101, 111):
            assert f'id="{cid}"' in tmap_xml, f"Missing TacticalMap id={cid}"

        sc_defs = json.loads((ROOT / "build/generated/data/ananke_conquest_scenarios.json").read_text(encoding="utf-8"))
        polities_req = {int(s["scenarioId"]): [int(x) for x in s["polityIds"]] for s in sc_defs}
        countries_by_id = {int(r["Id"]): r for r in json.loads(unseal("assets/json/CountrySettings.json").decode("utf-8"))}
        for pid in range(2072, 2077):
            pnm = countries_by_id[pid]["Name"]
            assert pnm.count("（") == pnm.count("）") == 1, f"Malformed polity name {pid}: {pnm}"
        cc_rows = json.loads(unseal("assets/json/ConquerCountrySettings.json").decode("utf-8"))
        cc_by_pair = {(int(r["ConquestId"]), int(r["CountryId"])): r for r in cc_rows}
        for cid in range(101, 111):
            c_btl = unseal(f"assets/stage/conquest{cid}.btl")
            assert struct.unpack_from("<I", c_btl, 24)[0] == 41, cid
            btl_cids = [struct.unpack_from("<I", c_btl, 136 + i * 276 + 4)[0] for i in range(41)]
            assert len(set(btl_cids)) == 41, (cid, btl_cids)
            for pid in polities_req[cid]:
                assert pid in btl_cids, (cid, pid)
                row = cc_by_pair[(cid, pid)]
                assert row["Camp"] in (1, 2) and 59001 <= int(row["LeaderId"]) <= 59097, (cid, pid, row)
            for any_cid in btl_cids:
                assert (cid, any_cid) in cc_by_pair, f"Missing ConquerCountrySettings row for ({cid}, {any_cid})"

    report = {
        "schema": 1,
        "status": "PASS",
        "state": "host_executed",
        "device_validated": False,
        "gameApk": str(game_apk.resolve().relative_to(ROOT)),
        "installerApk": str(installer_apk.resolve().relative_to(ROOT)),
        "gates": {
            "gate1_untouched_stock_ui_9slice_modal_no_dead_ui": {"status": "PASS", "atlases": atlas_checks, "ad124Count": len(EXPECTED_18_AD124), "activeAnankeUiCount": len(ACTIVE_6_UI)},
            "gate2_chronicles_option_b_and_conquest_order_no_prequel": {"status": "PASS", "majorPrefix": [201, 202, 203, 204, 1], "conquestPrefix": [*range(101, 111), 1]},
            "gate3_zh_names_quality_1_4_and_unique_units": {"status": "PASS", "generalsCount": 97, "unitsCount": 20, "uniqueUnitModels": 20},
            "gate4_circular_rgba_portraits_and_hd_era_art": {"status": "PASS", "portraits512RGBA": 97, "unitCards458x150": 20, "chapterPngs": 12, "conquestCards": 10, "stageWebps": 48, "signatureIcons": 97},
            "gate5_sign_16kb_nonnull_xml_and_zero_leak": {"status": "PASS"},
            "gate6_ancient_conquests_option_b": {"status": "PASS", "nativeHooksVerified": 7, "flagsAtlas": 91, "conquestsBtlRewritten": 10, "conquerCountryCoverage": 410},
        },
    }
    out_report.parent.mkdir(parents=True, exist_ok=True)
    out_report.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, ensure_ascii=False, indent=2))
    return report


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--apk", type=Path, default=DEFAULT_GAME_APK)
    ap.add_argument("--installer-apk", type=Path, default=DEFAULT_INSTALLER_APK)
    ap.add_argument("--stock-apk", type=Path, default=DEFAULT_STOCK_APK)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT_REPORT)
    args = ap.parse_args()
    verify_alpha2_gates(args.apk, args.installer_apk, args.stock_apk, args.out)
