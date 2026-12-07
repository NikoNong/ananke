#!/usr/bin/env python3
"""Build & EW6GRD1-seal all ANANKE 12.5 runtime assets (JSON, INI, layout.xml, 58 .btl) from Purgatory 12.5."""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import os
import re
import shutil
import struct
import xml.etree.ElementTree as ET
from copy import deepcopy
from pathlib import Path
from zipfile import ZipFile

from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey, Ed25519PublicKey
from cryptography.hazmat.primitives.ciphers.aead import ChaCha20Poly1305
from cryptography.hazmat.primitives.serialization import Encoding, PublicFormat

import sys
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tools")]
from unseal_ew6grd1 import decrypt_ew6grd1, elf_va, hchacha

DEFAULT_STOCK = ROOT / "vendor/stock/ttzl12.5_sign.apk.1"
DEFAULT_LEGACY_ZIP = ROOT / "vendor/legacy/Crownless-2.9.37-Source.zip"
DEFAULT_GUARD_TEMPLATE = ROOT / "build/toolchain/guard/original-guard-template.bin"
GEN_DATA = ROOT / "build/generated/data"
GROK_TEXT_DIR = ROOT / "vendor/grok_v2/D_逐章短文本"
DEFAULT_OUT = ROOT / "build/sealed_assets_125"
DEFAULT_REPORT = ROOT / "reports/sealed_assets_125_report.json"

EW6GRD1_HEADER_CONST = bytes.fromhex("65d00d55de27a719dd49e788d4c9f2db1e25cbe1d1242155")
HANGUL_RE = re.compile(r"[\uac00-\ud7a3]")
FORBIDDEN_BRAND_STRINGS = ("天命之轮", "TMZL", "Crownless", "Ember Chronicle", "薪火史")


def load_issuer_signer_in_memory(legacy_zip: Path, guard_template: Path) -> Ed25519PrivateKey:
    """Read resource_ed25519.seed strictly in memory without writing/printing it."""
    with ZipFile(legacy_zip) as zf:
        proj = json.loads(zf.read("PROJECT.json"))
        seed = None
        for item in proj["files"]:
            rp = item.get("restorePath", "")
            if rp.endswith("resource_ed25519.seed"):
                seed = zf.read("objects/" + item["sha256"])
                break
        if not seed or len(seed) != 32:
            raise RuntimeError("Missing valid 32-byte resource_ed25519.seed inside legacy archive")
    signer = Ed25519PrivateKey.from_private_bytes(seed)
    del seed
    pub_raw = signer.public_key().public_bytes(Encoding.Raw, PublicFormat.Raw)
    tmpl = guard_template.read_bytes()
    tmpl_pub = tmpl[0x91030:0x91050]
    if pub_raw != tmpl_pub:
        raise ValueError("Derived Ed25519 public key does not match original-guard-template.bin[0x91030:0x91050]")
    return signer


def seal_ew6grd1(
    plain: bytes,
    rel_after_assets: str,
    chacha_key: bytes,
    signer: Ed25519PrivateKey,
) -> bytes:
    nonce = os.urandom(24)
    path_digest = hashlib.blake2b(rel_after_assets.encode("utf-8"), digest_size=32).digest()
    header_112 = (
        b"EW6GRD1\x00"
        + struct.pack("<HHIQQ", 1, 128, 0, len(plain), len(plain))
        + EW6GRD1_HEADER_CONST
        + nonce
        + path_digest
    )
    assert len(header_112) == 112
    subkey = hchacha(chacha_key, nonce[:16])
    ct_and_tag = ChaCha20Poly1305(subkey).encrypt(b"\x00" * 4 + nonce[16:], plain, header_112)
    ciphertext, tag16 = ct_and_tag[:-16], ct_and_tag[-16:]
    body = header_112 + tag16 + ciphertext
    sig = signer.sign(body)
    packet = body + sig
    # Immediate cryptographic round-trip verification
    roundtrip = decrypt_ew6grd1(packet, rel_after_assets, chacha_key, signer.public_key())
    if roundtrip != plain:
        raise AssertionError(f"EW6GRD1 roundtrip mismatch for {rel_after_assets}")
    return packet


def parse_year_int(base_year: str) -> int:
    s = base_year.strip().upper()
    m = re.search(r"(\d+)", s)
    if not m:
        return 0
    val = int(m.group(1))
    return -val if s.startswith("BC") else val


def general_army_type(specialty: str) -> int:
    if "海军" in specialty or "战舰" in specialty or "舰队" in specialty:
        return 4
    if "骑兵" in specialty or "战车" in specialty or "战象" in specialty:
        return 2
    if "弓" in specialty or "远程" in specialty:
        return 3
    return 1


def unit_template_type(cat: str) -> int:
    if "海军" in cat:
        return 4
    if "攻城" in cat:
        return 7
    if cat.startswith("远程"):
        return 3
    if "骑兵" in cat:
        return 2
    return 1


def upsert_by_id(base_rows: list[dict], new_rows: list[dict]) -> list[dict]:
    new_ids = {int(r["Id"]) for r in new_rows}
    kept = [r for r in base_rows if int(r["Id"]) not in new_ids]
    return kept + new_rows


def prepend_by_id(base_rows: list[dict], new_rows: list[dict], drop_ids: set[int] | None = None) -> list[dict]:
    drop = {int(r["Id"]) for r in new_rows} | (drop_ids or set())
    kept = [r for r in base_rows if int(r["Id"]) not in drop]
    return list(new_rows) + kept


def patch_ini_text(stock_text: str, extra_kvs: list[tuple[str, str]], main_conquest_value: str) -> str:
    had_bom = stock_text.startswith("\ufeff")
    body = stock_text[1:] if had_bom else stock_text
    eol = "\r\n" if "\r\n" in body[:4096] else "\n"
    lines = body.splitlines()
    kv_map = {k: v for k, v in extra_kvs}
    out_lines: list[str] = []
    seen_keys: set[str] = set()
    replaced_main_conquest = False
    for line in lines:
        if "=" in line and not line.lstrip().startswith(("#", ";", "[")):
            k, _ = line.split("=", 1)
            k_clean = k.strip()
            if k_clean == "main_conquest":
                out_lines.append(f"main_conquest={main_conquest_value}")
                seen_keys.add("main_conquest")
                replaced_main_conquest = True
                continue
            if k_clean in kv_map:
                out_lines.append(f"{k_clean}={kv_map[k_clean]}")
                seen_keys.add(k_clean)
                continue
        out_lines.append(line)
    if not replaced_main_conquest:
        out_lines.append(f"main_conquest={main_conquest_value}")
    for k, v in extra_kvs:
        if k not in seen_keys:
            clean_v = v.replace("\r", " ").replace("\n", " ")
            out_lines.append(f"{k}={clean_v}")
    result = eol.join(out_lines) + eol
    return ("\ufeff" + result) if had_bom else result


def patch_layout_xml(stock_xml: str) -> str:
    def add_hidden(match: re.Match[str], tag_name: str) -> str:
        tag = match.group(0)
        if re.search(r'\bvisible\s*=\s*"[^"]*"', tag):
            return re.sub(r'\bvisible\s*=\s*"[^"]*"', 'visible="false"', tag)
        if tag.endswith("/>"):
            return tag[:-2] + ' visible="false" />'
        return tag[:-1] + ' visible="false">'

    patched = stock_xml
    for node_id in ("btn_showAd", "img_ad_switch"):
        pat = re.compile(r'<[^>]*\bid\s*=\s*"' + node_id + r'"[^>]*>')
        matches = list(pat.finditer(patched))
        if not matches:
            raise ValueError(f"Required native non-null node missing in layout.xml: {node_id}")
        patched = pat.sub(lambda m, n=node_id: add_hidden(m, n), patched)

    # Fix form_generalshop lbl_name width/alignment/clipping to stop overflowing text onto adjacent cards
    gs_idx = patched.find('id="form_generalshop"')
    assert gs_idx != -1, "Missing form_generalshop in layout.xml"
    gs_end = patched.find("</Form>", gs_idx)
    assert gs_end != -1, "Missing </Form> for form_generalshop"
    gs_block = patched[gs_idx:gs_end]
    old_lbl = '<Label id="lbl_name" color="#FFFFFF" margin="0,5" />'
    new_lbl = '<Label id="lbl_name" color="#FFFFFF" margin="0,5" width="224" height="36" htextalign="center" vtextalign="center" clipped="true" />'
    assert gs_block.count(old_lbl) == 1, f"Unexpected lbl_name count in form_generalshop: {gs_block.count(old_lbl)}"
    assert 'id="school_picker95" visible="false"' in gs_block, "school_picker95 must stay visible=false by default"
    gs_block = gs_block.replace(old_lbl, new_lbl, 1)
    patched = patched[:gs_idx] + gs_block + patched[gs_end:]

    # Ensure well-formed XML & nodes still exist with visible="false"
    ET.fromstring(patched.encode("utf-8"))
    for node_id in ("btn_showAd", "img_ad_switch"):
        if node_id not in patched:
            raise AssertionError(f"Node accidentally removed from layout.xml: {node_id}")
    return patched


CH_LEAD_COMMANDERS = {
    201: "59004", 202: "59003", 203: "59050", 204: "59008",
    205: "59013", 206: "59017", 207: "59020", 208: "59025",
    209: "59029", 210: "59034", 211: "59039", 212: "59094",
}


def patch_font_resource_xml(stock_xml: str) -> str:
    """Bind font_heading135_1..3 and font_text_4..6 to complete bold font/noto_black."""
    eol = "\r\n" if "\r\n" in stock_xml else "\n"
    root = ET.fromstring(stock_xml.encode("utf-8"))
    for section_tag, target_tags, sizes in (
        ("PAD", "HD", ("32", "36", "42")),
        ("PAD", "SD", ("16", "18", "21")),
        ("PHONE", "HD", ("16", "18", "21")),
    ):
        sec = root.find(section_tag)
        assert sec is not None, f"Missing <{section_tag}> in font_resource.xml"
        grp = sec.find(target_tags)
        assert grp is not None, f"Missing <{section_tag}><{target_tags}> in font_resource.xml"

        offsety_map = {"HD": ("-1", "-1", "-2"), "SD": ("-1", "-1", "-2")}
        offy = offsety_map[target_tags]
        if section_tag == "PHONE":
            offy = ("-0.5", "-0.5", "-1")

        # Update font_text_4 / 4o / 5 / 6 -> font/noto_black
        existing_names = {el.attrib.get("name", "") for el in grp.findall("file")}
        for fn in grp.findall("file"):
            nm = fn.attrib.get("name", "")
            if nm in ("font_text_4", "font_text_4o", "font_text_5", "font_text_6",
                      "font_heading135_1", "font_heading135_2", "font_heading135_3"):
                fn.set("file", "font/noto_black")

        # Insert font_heading135_1..3 right before font_text_4 if missing
        children = list(grp)
        ins_idx = next((i for i, el in enumerate(children) if el.attrib.get("name") == "font_text_4"), len(children))
        for idx, (hname, sz, oy) in enumerate(zip(("font_heading135_1", "font_heading135_2", "font_heading135_3"), sizes, offy)):
            if hname not in existing_names:
                el = ET.Element("file", {
                    "name": hname,
                    "lang": "true",
                    "size": sz,
                    "file": "font/noto_black",
                    "ext": "otf",
                    "shadow": "false",
                    "shadowoffset": "1,1",
                    "outline": "0",
                    "offsety": oy,
                })
                el.tail = eol + "\t\t\t"
                grp.insert(ins_idx + idx, el)

    out_str = ET.tostring(root, encoding="unicode")
    ET.fromstring(out_str.encode("utf-8"))
    return out_str + eol


def patch_def_dialogues_xml(stock_xml: str, frag_xml_path: Path, dlg_csv_path: Path) -> tuple[str, int]:
    """Append Grok 432 formal prequel dialogues into def_dialogues.xml with non-empty commander IDs."""
    with dlg_csv_path.open("r", encoding="utf-8-sig", newline="") as f:
        speaker_by_id = {int(r["dialogue_id"]): (r.get("说话人") or "").strip() for r in csv.DictReader(f)}

    frag_root = ET.fromstring(frag_xml_path.read_text(encoding="utf-8"))
    stock_root = ET.fromstring(stock_xml.encode("utf-8"))
    existing_ids = {el.attrib.get("id", "") for el in stock_root.findall("dialogue")}

    added = 0
    for d in frag_root.findall("dialogue"):
        did = d.attrib["id"]
        if did in existing_ids:
            continue
        did_int = int(did)
        stage_id = did_int // 100
        ch_id = 201 + (stage_id - 28001) // 4
        cmd = (d.attrib.get("commander") or "").strip()
        if not cmd:
            speaker = speaker_by_id.get(did_int, "")
            cmd = "10342" if speaker == "旁白" else CH_LEAD_COMMANDERS.get(ch_id, "59004")
        new_el = ET.Element("dialogue", {
            "id": did,
            "commander": cmd,
            "textid": d.attrib["textid"],
            "left": d.attrib.get("left", "1"),
        })
        new_el.tail = "\n"
        stock_root.append(new_el)
        added += 1

    out_xml = ET.tostring(stock_root, encoding="unicode") + "\n"
    ET.fromstring(out_xml.encode("utf-8"))
    return out_xml, added


CLEAN_POLITY_NAMES: dict[int, str] = {
    2072: "高卢帝国（高卢）",
    2073: "高卢帝国（不列颠）",
    2074: "高卢帝国（西班牙）",
    2075: "帕尔米拉帝国（叙利亚）",
    2076: "帕尔米拉帝国（埃及与小亚）",
}

# 1-to-1 geographically mapped slot indices (0..40) inside conquest1.btl
ANCIENT_CONQUEST_SLOT_MAP: dict[int, dict[int, int]] = {
    101: {10: 2001, 31: 2002, 36: 2003, 35: 2004, 11: 2005, 13: 2006, 25: 2007, 29: 2008},
    102: {10: 2009, 31: 2010, 36: 2011, 35: 2012, 30: 2013, 24: 2014, 7: 2015, 11: 2016, 13: 2017, 25: 2018, 29: 2019},
    103: {10: 2020, 36: 2021, 30: 2022, 35: 2023, 31: 2024, 25: 2025, 11: 2026, 17: 2027, 24: 2028},
    104: {31: 2029, 10: 2030, 36: 2031, 7: 2032, 11: 2033, 13: 2034, 25: 2035},
    105: {11: 2036, 13: 2037, 29: 2038, 35: 2039, 31: 2040, 36: 2031, 17: 2041, 7: 2042, 24: 2043, 25: 2044},
    106: {7: 2045, 24: 2046, 18: 2047, 37: 2048, 9: 2049, 31: 2050, 10: 2051, 36: 2052, 13: 2053, 29: 2054, 11: 2055},
    107: {6: 2056, 10: 2057, 24: 2058, 29: 2054, 11: 2059, 25: 2060, 34: 2061},
    108: {7: 2062, 10: 2063, 11: 2064, 25: 2065, 13: 2066, 23: 2067, 2: 2068, 34: 2069, 29: 2070},
    109: {7: 2071, 6: 2072, 23: 2073, 3: 2074, 13: 2075, 29: 2076, 25: 2077, 19: 2078, 16: 2079, 34: 2080},
    110: {7: 2081, 10: 2082, 35: 2083, 8: 2084, 16: 2085, 34: 2086, 0: 2087, 38: 2088, 18: 2089, 25: 2090, 14: 2091},
}


def select_country_template_id(name_zh: str) -> int:
    if any(k in name_zh for k in ("埃及", "努米底亚", "阿克苏姆", "毛里")):
        return 76
    if any(k in name_zh for k in ("波斯", "阿契美尼德", "巴比伦", "亚述", "帕提亚", "巴克特里亚", "孔雀", "波鲁斯", "米利都", "吕底亚", "吕基亚", "萨摩斯", "帕加马", "哈利卡纳苏斯", "美索不达米亚", "本都", "帕尔米拉", "赫梯", "萨珊")):
        return 43
    if any(k in name_zh for k in ("哥特", "法兰克", "阿勒曼尼", "汪达尔", "萨尔马提亚", "匈人", "日耳曼", "达契亚")):
        return 57
    if any(k in name_zh for k in ("撒克逊", "皮克特", "喀里多尼亚", "不列颠", "山南高卢")):
        return 1
    if any(k in name_zh for k in ("罗马", "元老院", "高卢帝国", "凯撒")):
        return 62
    return 69


def patch_def_tacticalmap_xml(stock_xml: str) -> str:
    eol = "\r\n" if "\r\n" in stock_xml else "\n"
    bom = "\ufeff" if stock_xml.startswith("\ufeff") else ""
    body = stock_xml.lstrip("\ufeff")
    root = ET.fromstring(body.encode("utf-8"))
    tmpl = root.find("./TacticalMap[@id='1']")
    assert tmpl is not None, "Missing <TacticalMap id='1'> in stock def_tacticalmap.xml"
    existing = {el.attrib.get("id", "") for el in root.findall("TacticalMap")}
    add_lines: list[str] = []
    for sid in range(101, 111):
        if str(sid) in existing:
            continue
        attrs = dict(tmpl.attrib)
        attrs["id"] = str(sid)
        attr_str = " ".join(f'{k}="{v}"' for k, v in attrs.items())
        add_lines.append(f"\t\t<TacticalMap {attr_str}>{eol}\t\t</TacticalMap>")
    if not add_lines:
        return stock_xml
    close_tag = "</TacticalMaps>"
    idx = body.rfind(close_tag)
    assert idx != -1, "Missing </TacticalMaps> in def_tacticalmap.xml"
    inserted = eol + eol.join(add_lines) + eol
    patched = bom + body[:idx] + inserted + body[idx:]
    ET.fromstring(patched.lstrip("\ufeff").encode("utf-8"))
    return patched


def build_image_flags_ananke_xml() -> str:
    lines = ['<Texture name="image_flags_ananke.png" />', "<Images>"]
    for pid in range(2001, 2092):
        idx = pid - 2001
        x = 2 + (idx % 10) * 48
        y = 2 + (idx // 10) * 48
        lines.append(f'<Image name="flag_{pid}.png" x="{x}" y="{y}" w="46" h="46" refx="0" refy="0" />')
    lines.append("</Images>")
    out = "\n".join(lines) + "\n"
    ET.fromstring(f"<Root>{out}</Root>".encode("utf-8"))
    return out


def patch_image_resource_xml(stock_xml: str) -> str:
    if 'name="image_flags_ananke.xml"' in stock_xml:
        return stock_xml
    eol = "\r\n" if "\r\n" in stock_xml else "\n"
    anchor = '<file name="image_flags_hd.xml"/>'
    assert anchor in stock_xml, f"Missing {anchor} in image_resource.xml"
    patched = stock_xml.replace(anchor, f'{anchor}{eol}    <file name="image_flags_ananke.xml"/>', 1)
    ET.fromstring(patched.lstrip("\ufeff").encode("utf-8"))
    return patched


def build_sealed_assets(
    stock_apk: Path,
    legacy_zip: Path,
    guard_template: Path,
    out_dir: Path,
    report_path: Path,
) -> None:
    if out_dir.exists():
        shutil.rmtree(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    an_generals = json.loads((GEN_DATA / "ananke_generals.json").read_text(encoding="utf-8"))
    an_weapons = json.loads((GEN_DATA / "ananke_weapons.json").read_text(encoding="utf-8"))
    an_skills = json.loads((GEN_DATA / "ananke_signature_skills.json").read_text(encoding="utf-8"))
    an_units = json.loads((GEN_DATA / "ananke_units.json").read_text(encoding="utf-8"))
    an_chapters = json.loads((GEN_DATA / "ananke_chapters.json").read_text(encoding="utf-8"))
    an_missions = json.loads((GEN_DATA / "ananke_missions.json").read_text(encoding="utf-8"))
    an_conquests = json.loads((GEN_DATA / "ananke_conquest_scenarios.json").read_text(encoding="utf-8"))
    an_polities = json.loads((GEN_DATA / "ananke_polities.json").read_text(encoding="utf-8"))
    an_raven_zh = json.loads((GEN_DATA / "ananke_raven_zh_cn.json").read_text(encoding="utf-8"))

    # Quick hygiene check on ANANKE text values
    for text_val in an_raven_zh.values():
        if HANGUL_RE.search(text_val):
            raise ValueError(f"Hangul leaked into ananke_raven_zh_cn.json: {text_val[:40]}")
        for bad in FORBIDDEN_BRAND_STRINGS:
            if bad in text_val:
                raise ValueError(f"Forbidden brand string {bad!r} in ANANKE dictionary")

    signer = load_issuer_signer_in_memory(legacy_zip, guard_template)
    issuer_pub = signer.public_key()

    with ZipFile(stock_apk) as zf:
        guard = zf.read("lib/arm64-v8a/libew6guard.so")
        chacha_key = elf_va(guard, 0x12A0, 16) + elf_va(guard, 0x1310, 16)
        stock_pub = Ed25519PublicKey.from_public_bytes(elf_va(guard, 0x13B0, 32))

        def read_plain(apk_rel: str) -> bytes:
            raw = zf.read(apk_rel)
            if raw.startswith(b"EW6GRD1\x00"):
                return decrypt_ew6grd1(raw, apk_rel.removeprefix("assets/"), chacha_key, stock_pub)
            return raw

        def read_json(apk_rel: str) -> list[dict]:
            return json.loads(read_plain(apk_rel).decode("utf-8-sig"))

        # Load stock JSON baselines
        stock_generals = read_json("assets/json/GeneralSettings.json")
        stock_equips = read_json("assets/json/EquipmentSettings.json")
        stock_skills = read_json("assets/json/SkillSettings.json")
        stock_armies = read_json("assets/json/ArmySettings.json")
        stock_majors = read_json("assets/json/CampaignMajorChapters.json")
        stock_campaigns = read_json("assets/json/CampaignSettings.json")
        stock_pres = read_json("assets/json/CampaignChapterPresentation.json")
        stock_stages = read_json("assets/json/StageSettings.json")
        stock_conquers = read_json("assets/json/ConquerSettings.json")
        stock_countries = read_json("assets/json/CountrySettings.json")
        stock_conq_countries = read_json("assets/json/ConquerCountrySettings.json")

        # Load verified balanced tables for 97 generals and 20 ancient units
        bal_generals = json.loads((ROOT / "project/data/ananke_generals_balance.json").read_text(encoding="utf-8"))
        bal_units = json.loads((ROOT / "project/data/ananke_units_balance.json").read_text(encoding="utf-8"))
        bal_gen_by_id = {int(g["generalId"]): g for g in bal_generals}
        bal_unit_by_id = {int(u["unitId"]): u for u in bal_units}

        # 1. Build 97 Generals (59001..59097) with Name = EName = Simplified Chinese & differentiated tiers/skills
        gen_tmpl = deepcopy(next(r for r in stock_generals if int(r["Id"]) == 1001))
        polity_by_name = {p["nameZh"]: p["polityId"] for p in an_polities}
        ananke_gen_rows = []
        for idx, g in enumerate(an_generals):
            gid = int(g["generalId"])
            bg = bal_gen_by_id[gid]
            matched_pol = next((pid for pname, pid in polity_by_name.items() if pname in g["factionZh"]), 2001 + (idx % len(an_polities)))
            row = deepcopy(gen_tmpl)
            row["Id"] = gid
            row["SkinId"] = 0
            row["BaseId"] = 0
            row["Sex"] = 2 if any(fn in bg["nameZh"] for fn in ("布狄卡", "芝诺比娅", "帕拉", "克娄巴特拉", "阿尔特米西亚", "托米丽司", "奥林匹亚丝", "阿格里皮娜", "阿玛拉逊莎", "特乌塔", "卡图维考斯")) else 1
            row["Nation"] = 0
            row["Name"] = bg["nameZh"]
            row["EName"] = bg["nameZh"]
            row["Country"] = [matched_pol]
            row["ArmyType"] = int(bg["ArmyType"])
            row["Quality"] = int(bg["Quality"])
            row["ArenaHonor"] = int(bg["ArenaHonor"])
            row["InitTitleLv"] = int(bg["InitTitleLv"])
            row["MaxTitleLv"] = int(bg["MaxTitleLv"])
            row["InitMilitary"] = int(bg["InitMilitary"])
            row["Leader"] = 1
            row["BattleAbility"] = int(bg["BattleAbility"])
            row["ExtendBattleAbility"] = int(bg["ExtendBattleAbility"])
            row["SkillId"] = [int(x) for x in bg["SkillId"]]
            row["UnlockCampaignId"] = 0
            row["InShop"] = 1
            row["InMuseum"] = 1
            row["CanDismiss"] = 1
            row["MuseumItem"] = []
            row["MuseumPrize"] = []
            row["PrizeSkinId"] = []
            row["MuseumAbility"] = [int(x) for x in bg["MuseumAbility"]]
            row["CostMedals"] = int(bg["CostMedals"])
            row["CostGold"] = int(bg["CostGold"])
            row["Photo"] = f"ananke_{gid}"
            row["EquipmentId1"] = int(g["signatureWeaponId"])
            row["EquipmentId2"] = 2000
            row["ArmyId"] = 0
            row["FitArmyId"] = int(bg["FitArmyId"])
            row["ArmyLv"] = 0
            row["CostMaterial"] = 0
            row["Relationship"] = []
            row["ChangeId"] = 0
            row["ChangeEquipment"] = [0, 0, 0]
            row["RogueRecruitCost"] = int(bg["RogueRecruitCost"])
            ananke_gen_rows.append(row)

        # 2. Build 97 Weapons (26101..26197) aligned with owner quality tier
        equip_tmpl = deepcopy(next(r for r in stock_equips if int(r["Id"]) == 1104))
        ananke_equip_rows = []
        for w in an_weapons:
            owner_gid = int(w["ownerGeneralId"])
            owner_q = int(bal_gen_by_id[owner_gid]["Quality"])
            row = deepcopy(equip_tmpl)
            row["Id"] = int(w["equipmentId"])
            row["Name"] = w["nameZh"]
            row["Quality"] = owner_q
            row["InShop"] = 1
            row["Only"] = 1
            row["CostGold"] = {1: 64000, 2: 48000, 3: 36000, 4: 24000}[owner_q]
            row["BuyBackGold"] = row["CostGold"] // 10
            row["Score"] = 145 - owner_q * 15
            ananke_equip_rows.append(row)

        # 3. Build 97 Passive Signature Skills (880001..880097) cloning verified passive archetypes
        stock_skill_by_id = {int(r["Id"]): r for r in stock_skills}
        gen_by_id = {int(g["generalId"]): g for g in an_generals}
        ananke_skill_rows = []
        for sk in an_skills:
            sid = int(sk["skillId"])
            owner_gid = int(sk["ownerGeneralId"])
            bg = bal_gen_by_id[owner_gid]
            sig_meta = bg["SignatureSkillMeta"]
            tmpl = stock_skill_by_id[int(sig_meta["templateSkillId"])]
            assert tmpl["IsActive"] is False and tmpl["CD"] == 0
            row = deepcopy(tmpl)
            row["Id"] = sid
            row["UpgradeId"] = 0
            row["Name"] = sig_meta["nameZh"]
            row["ArmyType"] = int(bg["ArmyType"])
            row["SkillGroup"] = 88
            row["Lv"] = 1
            row["CostGold"] = 0
            row["Score"] = int(sig_meta["score"])
            row["NeedScenarioId"] = 0
            row["Points"] = 12
            row["SkillLevelMax"] = 5
            row["CanLearn"] = 0
            row["IsActive"] = False
            row["CD"] = 0
            row["Aimtype"] = 0
            row["Aimrange"] = 0
            row["CanReset"] = 0
            ananke_skill_rows.append(row)

        # 4. Build 20 Differentiated Ancient Units (400001..400020)
        army_tmpls = {
            1: deepcopy(next(r for r in stock_armies if int(r["Id"]) == 10001)),
            2: deepcopy(next(r for r in stock_armies if int(r["Type"]) == 2)),
            3: deepcopy(next(r for r in stock_armies if int(r["Type"]) == 3)),
            4: deepcopy(next(r for r in stock_armies if int(r["Type"]) == 4)),
            7: deepcopy(next(r for r in stock_armies if int(r["Type"]) == 7)),
        }
        ananke_army_rows = []
        for bu in bal_units:
            t_code = int(bu["Type"])
            row = deepcopy(army_tmpls[t_code])
            row["Id"] = int(bu["unitId"])
            row["Name"] = bu["nameZh"]
            row["Type"] = t_code
            row["Quality"] = int(bu["Quality"])
            row["Attack"] = int(bu["Attack"])
            row["DamageInterval"] = int(bu["DamageInterval"])
            row["Defense"] = int(bu["Defense"])
            row["HP"] = int(bu["HP"])
            row["Mobility"] = int(bu["Mobility"])
            row["MinRange"] = int(bu["MinRange"])
            row["MaxRange"] = int(bu["MaxRange"])
            row["Population"] = int(bu["Population"])
            row["StageCostMaterial"] = int(bu["StageCostMaterial"])
            row["StageCostIndustry"] = int(bu["StageCostIndustry"])
            row["ConquerCostMaterial"] = int(bu["ConquerCostMaterial"])
            row["ConquerCostIndustry"] = int(bu["ConquerCostIndustry"])
            row["Model"] = int(bu["Model"])
            row["ArmyPic"] = int(bu["ArmyPic"])
            row["AttackMode"] = int(bu["AttackMode"])
            row["DefenseMode"] = int(bu["DefenseMode"])
            row["Feature"] = list(bu["Feature"])
            row["Time"] = 1
            row["CanReplaceArmy"] = 0
            ananke_army_rows.append(row)

        # 5. Build Chronicles Option B 4 Major Groups (201..204) + 12 Chapters (201..212) + Presentations + 48 Stages (28001..28048)
        ananke_major_rows = [
            {"Id": 201, "NameId": 201, "ChapterId": [201, 202, 203, 204, 205, 206]},
            {"Id": 202, "NameId": 202, "ChapterId": [207, 208, 209]},
            {"Id": 203, "NameId": 203, "ChapterId": [210]},
            {"Id": 204, "NameId": 204, "ChapterId": [211, 212]},
        ]
        camp_tmpl = deepcopy(next(r for r in stock_campaigns if int(r["Id"]) == 1))
        ananke_camp_rows = []
        ananke_pres_rows = []
        gens_per_chap = 4
        for i, c in enumerate(an_chapters):
            cid = int(c["chapterId"])
            crow = deepcopy(camp_tmpl)
            crow["Id"] = cid
            crow["Time"] = 1
            crow["Camp"] = 1
            crow["Open"] = 1
            crow["StageId"] = [int(m) for m in c["missionIds"]]
            crow["X"] = 320 + (i % 6) * 90
            crow["Y"] = 420 + (i // 6) * 140
            crow["Difficulty"] = 1 if i < 4 else (2 if i < 8 else 3)
            crow["BeginningTextId"] = cid
            crow["VictoryTextId"] = cid
            crow["BeginningImageId"] = cid
            crow["VictoryImageId"] = cid
            ananke_camp_rows.append(crow)

            start_g = (i * gens_per_chap) % len(an_generals)
            gids = [int(an_generals[(start_g + k) % len(an_generals)]["generalId"]) for k in range(3)]
            ananke_pres_rows.append({"Id": cid, "CoverId": cid, "DescriptionId": cid, "GeneralId": gids})

        stage_tmpl = deepcopy(next(r for r in stock_stages if int(r["Id"]) == 10101))
        ananke_stage_rows = []
        for idx, m in enumerate(an_missions):
            mid = int(m["missionId"])
            srow = deepcopy(stage_tmpl)
            srow["Id"] = mid
            srow["StoryOnly"] = 0
            srow["FollowId"] = [int(m["unlockNextMissionId"])] if m.get("unlockNextMissionId") else []
            srow["Name"] = f"{(idx % 4) + 1:02d} {m['missionNameZh']}"
            srow["ParentId"] = int(m["unlockPrevMissionId"]) if m.get("unlockPrevMissionId") else 0
            srow["X"] = (idx % 4) * 120
            srow["Y"] = (idx // 4) * 80
            ananke_stage_rows.append(srow)

        # 6. Build 10 Conquest scenarios (101..110) PREPENDED before stock + 91 Polities + ConquerCountrySettings
        conquest_labels = {
            101: ("BC 1185 青铜落日", "BC 1185 Bronze Sunset"),
            102: ("BC 550 城邦与四强", "BC 550 City-States & Powers"),
            103: ("BC 480 希波大战", "BC 480 Greco-Persian Wars"),
            104: ("BC 334 马其顿东征", "BC 334 Macedonian Campaign"),
            105: ("BC 301 继业者列国", "BC 301 Wars of the Diadochi"),
            106: ("BC 218 地中海争雄", "BC 218 Struggle for the Mediterranean"),
            107: ("BC 49 卢比孔河", "BC 49 Crossing the Rubicon"),
            108: ("AD 117 帝国极盛", "AD 117 Height of Empire"),
            109: ("AD 270 三世纪裂变", "AD 270 Third Century Crisis"),
            110: ("AD 395 东西分治", "AD 395 Division of Empire"),
        }
        conq_tmpl = deepcopy(next(r for r in stock_conquers if int(r["Id"]) == 1))
        ananke_conq_rows = []
        for s in an_conquests:
            sid = int(s["scenarioId"])
            row = deepcopy(conq_tmpl)
            row["Id"] = sid
            row["Name"] = conquest_labels[sid][0]
            row["ArmyExp"] = 5
            row["UnlockStage"] = []
            row["RoundScore"] = 110
            row["AchievementType"] = 11
            row["PrizePrincessId"] = 0
            row["Time"] = parse_year_int(s["baseYear"])
            row["Month"] = 4
            row["Open"] = 1
            row["Type"] = 0
            row["DiplomacyMode"] = 1
            ananke_conq_rows.append(row)

        country_tmpls = {
            cid: deepcopy(next(r for r in stock_countries if int(r["Id"]) == cid))
            for cid in (1, 43, 57, 62, 69, 76)
        }
        ananke_country_rows = []
        for p in an_polities:
            pid = int(p["polityId"])
            clean_name = CLEAN_POLITY_NAMES.get(pid, p["nameZh"])
            row = deepcopy(country_tmpls[select_country_template_id(clean_name)])
            row["Id"] = pid
            row["Name"] = clean_name
            ananke_country_rows.append(row)

        base_conq_btl = read_plain("assets/stage/conquest1.btl")
        assert struct.unpack_from("<I", base_conq_btl, 24)[0] == 41, "Unexpected conquest1.btl country count"
        orig_slot_cids = [struct.unpack_from("<I", base_conq_btl, 136 + i * 276 + 4)[0] for i in range(41)]
        cc1_by_cid = {int(r["CountryId"]): r for r in stock_conq_countries if int(r["ConquestId"]) == 1}
        cc_tmpl = deepcopy(next(r for r in stock_conq_countries if int(r["ConquestId"]) == 1))
        rewritten_conq_btls: dict[int, bytes] = {}
        ananke_cc_rows = []
        next_cc_id = 2000001
        for s in an_conquests:
            sid = int(s["scenarioId"])
            slot_map = ANCIENT_CONQUEST_SLOT_MAP[sid]
            expected_pids = [int(x) for x in s["polityIds"]]
            assert set(slot_map.values()) == set(expected_pids) and len(slot_map) == len(expected_pids), (sid, slot_map, expected_pids)
            buf = bytearray(base_conq_btl)
            for slot_idx, new_cid in slot_map.items():
                struct.pack_into("<I", buf, 136 + slot_idx * 276 + 4, new_cid)
            final_slot_cids = [struct.unpack_from("<I", buf, 136 + i * 276 + 4)[0] for i in range(41)]
            assert len(set(final_slot_cids)) == 41, (sid, final_slot_cids)
            rewritten_conq_btls[sid] = bytes(buf)

            for slot_idx in range(41):
                orig_cid = orig_slot_cids[slot_idx]
                final_cid = final_slot_cids[slot_idx]
                row = deepcopy(cc1_by_cid.get(orig_cid, cc_tmpl))
                row["Id"] = next_cc_id
                next_cc_id += 1
                row["ConquestId"] = sid
                row["CountryId"] = final_cid
                row["ReplaceCountry"] = []
                row["CoupleId"] = None
                row["Event"] = []
                row["MortalEnemyId"] = []
                if slot_idx in slot_map:
                    seat_idx = expected_pids.index(final_cid)
                    row["Camp"] = 1 if (seat_idx % 2 == 0) else 2
                    row["Star"] = 3 if seat_idx < 2 else 2
                    row["Difficulty"] = 2
                    row["LeaderId"] = 59001 + ((final_cid - 2001) % 97)
                else:
                    row["Camp"] = 0
                ananke_cc_rows.append(row)

        # Merge datasets: PREPEND ANANKE Chronicles groups/chapters/presentations/conquests BEFORE stock Id=1
        merged_generals = upsert_by_id(stock_generals, ananke_gen_rows)
        merged_equips = upsert_by_id(stock_equips, ananke_equip_rows)
        merged_skills = upsert_by_id(stock_skills, ananke_skill_rows)
        merged_armies = upsert_by_id(stock_armies, ananke_army_rows)
        merged_majors = prepend_by_id(stock_majors, ananke_major_rows, drop_ids={22})
        merged_campaigns = prepend_by_id(stock_campaigns, ananke_camp_rows)
        merged_pres = prepend_by_id(stock_pres, ananke_pres_rows)
        merged_stages = prepend_by_id(stock_stages, ananke_stage_rows)
        merged_conquers = prepend_by_id(stock_conquers, ananke_conq_rows)
        merged_countries = upsert_by_id(stock_countries, ananke_country_rows)
        merged_cc = [r for r in stock_conq_countries if int(r["ConquestId"]) not in {int(s["scenarioId"]) for s in an_conquests}] + ananke_cc_rows

        assert len(stock_conquers) == 33 and len(merged_conquers) == 43, (len(stock_conquers), len(merged_conquers))
        assert [int(r["Id"]) for r in merged_majors[:5]] == [201, 202, 203, 204, 1]
        assert [int(r["Id"]) for r in merged_campaigns[:13]] == list(range(201, 213)) + [0]
        assert [int(r["Id"]) for r in merged_conquers[:11]] == list(range(101, 111)) + [1]
        assert len(ananke_gen_rows) == 97 and len(ananke_equip_rows) == 97 and len(ananke_skill_rows) == 97
        assert len(ananke_army_rows) == 20 and len(ananke_camp_rows) == 12 and len(ananke_stage_rows) == 48
        assert len(ananke_country_rows) == 91

        def to_json_bytes(obj: object) -> bytes:
            return (json.dumps(obj, ensure_ascii=False, indent=2) + "\n").encode("utf-8")

        plain_targets: dict[str, bytes] = {}
        gen_b = to_json_bytes(merged_generals)
        eq_b = to_json_bytes(merged_equips)
        sk_b = to_json_bytes(merged_skills)
        ar_b = to_json_bytes(merged_armies)
        cq_b = to_json_bytes(merged_conquers)

        for rel in ("assets/json/GeneralSettings.json", "assets/data/GeneralSettings.json"):
            plain_targets[rel] = gen_b
        for rel in ("assets/json/EquipmentSettings.json", "assets/data/EquipmentSettings.json"):
            plain_targets[rel] = eq_b
        for rel in ("assets/json/SkillSettings.json", "assets/data/SkillSettings.json"):
            plain_targets[rel] = sk_b
        for rel in ("assets/json/ArmySettings.json", "assets/data/ArmySettings.json"):
            plain_targets[rel] = ar_b
        plain_targets["assets/json/CampaignMajorChapters.json"] = to_json_bytes(merged_majors)
        plain_targets["assets/json/CampaignSettings.json"] = to_json_bytes(merged_campaigns)
        plain_targets["assets/json/CampaignChapterPresentation.json"] = to_json_bytes(merged_pres)
        plain_targets["assets/json/StageSettings.json"] = to_json_bytes(merged_stages)
        for rel in ("assets/json/ConquerSettings.json", "assets/diplomacy/ConquerSettings.json"):
            plain_targets[rel] = cq_b
        plain_targets["assets/json/CountrySettings.json"] = to_json_bytes(merged_countries)
        plain_targets["assets/json/ConquerCountrySettings.json"] = to_json_bytes(merged_cc)

        # Build Simplified Chinese INI key/value extensions
        zh_kv_map: dict[str, str] = dict(an_raven_zh)
        zh_kv_map.pop("campaign_major_22", None)
        zh_kv_map.update({
            "campaign_major_201": "英雄与城邦",
            "campaign_major_202": "罗马崛起",
            "campaign_major_203": "帝国盛世",
            "campaign_major_204": "帝国黄昏",
            "campaign_luck_toolbar": "征    召",
        })
        for c in an_chapters:
            cid = int(c["chapterId"])
            first_m = next(m for m in an_missions if int(m["chapterId"]) == cid)
            zh_kv_map[f"campaign_name_{cid}"] = c["nameZh"]
            zh_kv_map[f"campaign_chapter_desc_{cid}"] = f"{first_m['yearAnchor']}：{first_m['playerFactionZh']} 对阵 {first_m['enemyFactionZh']}"
        for idx, m in enumerate(an_missions):
            mid = int(m["missionId"])
            zh_kv_map[f"stage_name_{mid}"] = f"{(idx % 4) + 1:02d} {m['missionNameZh']}"
        for s in an_conquests:
            sid = int(s["scenarioId"])
            zh_lbl = conquest_labels[sid][0]
            zh_kv_map[f"conquest_{sid}"] = zh_lbl
            zh_kv_map[zh_lbl] = zh_lbl
        for p in an_polities:
            zh_kv_map[f"country_{int(p['polityId'])}"] = p["nameZh"]
        for g in an_generals:
            gid = int(g["generalId"])
            bg = bal_gen_by_id[gid]
            zh_kv_map[bg["nameZh"]] = bg["nameZh"]
            zh_kv_map[f"intro_{bg['nameZh']}"] = g["bioZh"]
        for w in an_weapons:
            wid = int(w["equipmentId"])
            owner = gen_by_id[int(w["ownerGeneralId"])]
            zh_kv_map[f"equip_{wid}"] = w["nameZh"]
            zh_kv_map[f"equip_info_{wid}"] = f"{owner['nameZh']}专属兵器，联动专属秘技。"

        # Merge Grok formal short texts (12 chapters, 48 stages, 432 dialogues, 97 bios)
        grok_ini_path = GROK_TEXT_DIR / "ANANKE_stringtable_zh_片段.ini"
        grok_ini_count = 0
        for raw_line in grok_ini_path.read_text(encoding="utf-8-sig").splitlines():
            if "=" not in raw_line or raw_line.lstrip().startswith(("#", ";", "[")):
                continue
            gk, gv = raw_line.split("=", 1)
            gk_s, gv_s = gk.strip(), gv.strip()
            if gk_s == "campaign_major_22":
                continue
            zh_kv_map[gk_s] = gv_s
            grok_ini_count += 1

        with (GROK_TEXT_DIR / "ANANKE_章节文本_zh.csv").open("r", encoding="utf-8-sig", newline="") as f:
            for row in csv.DictReader(f):
                cid = int(row["chapter_id"])
                cname = row["章节名"].strip()
                zh_kv_map[f"campaign_name_{cid}"] = cname
                zh_kv_map[row["字符串键_章节名"].strip()] = cname
                zh_kv_map[row["字符串键_章节简介"].strip()] = row["章节简介"].strip()

        grok_bio_count = 0
        with (GROK_TEXT_DIR / "ANANKE_名将图鉴短传_zh.csv").open("r", encoding="utf-8-sig", newline="") as f:
            for row in csv.DictReader(f):
                gid = int(row["general_id"])
                display_name = row["显示名"].strip()
                intro_key = row["intro_键"].strip()
                bio_text = row["图鉴短传"].strip()
                title_text = row["称号"].strip()
                bg_name = bal_gen_by_id[gid]["nameZh"] if gid in bal_gen_by_id else display_name
                zh_kv_map[bg_name] = bg_name
                zh_kv_map[intro_key] = bio_text
                zh_kv_map[f"intro_{bg_name}"] = bio_text
                zh_kv_map[f"ananke_general_title_{gid}"] = title_text
                grok_bio_count += 1

        # Re-apply authoritative balanced signature skills & clean unit copy so old templates cannot override them
        for gid, bg in bal_gen_by_id.items():
            sig_meta = bg["SignatureSkillMeta"]
            sid = int(sig_meta["skillId"])
            zh_kv_map[f"skill_{sid}"] = sig_meta["nameZh"]
            zh_kv_map[f"skill_desc_{sid}"] = sig_meta["descZh"]
        for uid, bu in bal_unit_by_id.items():
            zh_kv_map[f"unit_name_{uid}"] = bu["nameZh"]
            zh_kv_map[f"unit_desc_{uid}"] = bu["descZh"]

        # Sanitize any legacy "ANANKE 前传"/"前传" strings in ANANKE dictionary
        for k in list(zh_kv_map.keys()):
            v = zh_kv_map[k]
            if "ANANKE 前传" in v or "前传" in v or "Prequel" in v:
                v = v.replace("ANANKE 前传", "古代经典时代").replace("前传", "古典时代").replace("Prequel", "Classical Era")
                zh_kv_map[k] = v

        # Save Management UI localization keys
        zh_kv_map.update({
            "ananke_local_save_title": "本地存档",
            "ananke_local_save_extract": "提取存档",
            "ananke_local_save_import": "导入存档",
            "ananke_backup_prompt": "导入将覆盖当前存档，请先选择路径备份当前存档",
            "ananke_backup_and_continue": "选择路径备份并继续",
            "ananke_skip_backup_import": "跳过备份直接导入",
        })
        zh_kvs = list(zh_kv_map.items())

        # Verify 0 Hangul / 0 forbidden branding / 0 "前传" across all ANANKE INI entries
        for k, v in zh_kvs:
            if HANGUL_RE.search(k) or HANGUL_RE.search(v):
                raise ValueError(f"Hangul leaked into INI entry {k}={v}")
            if "前传" in v or "Prequel" in v or "Purgatory" in v:
                raise ValueError(f"Forbidden label in INI entry {k}={v}")
            for bad in FORBIDDEN_BRAND_STRINGS:
                if bad in v:
                    raise ValueError(f"Forbidden brand string {bad!r} in INI value {k}")

        for ini_path in ("assets/stringtable_tw.ini", "assets/data/stringtable_tw.ini", "assets/language/stringtable_tw.ini"):
            stock_ini = read_plain(ini_path).decode("utf-8-sig")
            plain_targets[ini_path] = patch_ini_text(stock_ini, zh_kvs, "王国会战").encode("utf-8")

        en_kvs: list[tuple[str, str]] = [
            ("campaign_major_201", "Heroes & City-States"),
            ("campaign_major_202", "Rise of Rome"),
            ("campaign_major_203", "Pax Romana"),
            ("campaign_major_204", "Twilight of Empire"),
            ("campaign_luck_toolbar", "Recruit"),
        ]
        for c in an_chapters:
            en_kvs.append((f"campaign_name_{int(c['chapterId'])}", c["chapterSlug"]))
        for s in an_conquests:
            sid = int(s["scenarioId"])
            zh_lbl, en_lbl = conquest_labels[sid]
            en_kvs.append((f"conquest_{sid}", en_lbl))
            en_kvs.append((zh_lbl, en_lbl))
        for g in an_generals:
            gid = int(g["generalId"])
            zh_nm = bal_gen_by_id[gid]["nameZh"]
            en_nm = g["foreignName"].split("/")[0].split("（")[0].strip() or zh_nm
            en_kvs.append((zh_nm, en_nm))
        en_kvs.extend([
            ("ananke_local_save_title", "Local Saves"),
            ("ananke_local_save_extract", "Export Save"),
            ("ananke_local_save_import", "Import Save"),
            ("ananke_backup_prompt", "Importing overwrites current saves. Choose a path to back up first."),
            ("ananke_backup_and_continue", "Backup & Continue"),
            ("ananke_skip_backup_import", "Skip Backup & Import"),
        ])
        for k, v in en_kvs:
            assert "Prequel" not in v and "前传" not in v, (k, v)
        stock_en = read_plain("assets/stringtable_en.ini").decode("utf-8-sig")
        plain_targets["assets/stringtable_en.ini"] = patch_ini_text(stock_en, en_kvs, "Kingdoms at War").encode("utf-8")

        # Patch layout.xml (NEVER delete btn_showAd or img_ad_switch!)
        stock_layout = read_plain("assets/layout.xml").decode("utf-8")
        plain_targets["assets/layout.xml"] = patch_layout_xml(stock_layout).encode("utf-8")

        # Patch font_resource.xml (bind bold heading/large slots -> font/noto_black)
        stock_font_xml = read_plain("assets/font_resource.xml").decode("utf-8")
        plain_targets["assets/font_resource.xml"] = patch_font_resource_xml(stock_font_xml).encode("utf-8")

        # Patch config/def_tacticalmap.xml (add TacticalMap id="101".."110" cloned from id="1")
        stock_tmap_xml = read_plain("assets/config/def_tacticalmap.xml").decode("utf-8")
        plain_targets["assets/config/def_tacticalmap.xml"] = patch_def_tacticalmap_xml(stock_tmap_xml).encode("utf-8")

        # Build image_flags_ananke.xml (flag_2001..2091 -> image_flags_ananke.png) & register in image_resource.xml
        plain_targets["assets/image/image_flags_ananke.xml"] = build_image_flags_ananke_xml().encode("utf-8")
        stock_img_res_xml = read_plain("assets/image_resource.xml").decode("utf-8")
        plain_targets["assets/image_resource.xml"] = patch_image_resource_xml(stock_img_res_xml).encode("utf-8")

        # Patch config/def_dialogues.xml (append 432 formal Grok dialogues)
        stock_dlg_xml = read_plain("assets/config/def_dialogues.xml").decode("utf-8")
        patched_dlg_xml, dialogues_added = patch_def_dialogues_xml(
            stock_dlg_xml,
            GROK_TEXT_DIR / "ANANKE_def_dialogues_片段.xml",
            GROK_TEXT_DIR / "ANANKE_关卡对白_zh.csv",
        )
        plain_targets["assets/config/def_dialogues.xml"] = patched_dlg_xml.encode("utf-8")

        # Clone 48 prequel stages from stage10101.btl and emit 1-to-1 rewritten conquest101..110.btl
        base_stage_btl = read_plain("assets/stage/stage10101.btl")
        for m in an_missions:
            plain_targets[f"assets/stage/stage{int(m['missionId'])}.btl"] = base_stage_btl
        for sid, c_bytes in rewritten_conq_btls.items():
            plain_targets[f"assets/stage/conquest{sid}.btl"] = c_bytes

        # Seal all modified/added assets with EW6GRD1 and round-trip verify 100% of them
        records = []
        for apk_rel in sorted(plain_targets):
            assert not apk_rel.startswith("assets/json_e/"), f"Forbidden json_e mutation: {apk_rel}"
            plain = plain_targets[apk_rel]
            rel_after = apk_rel.removeprefix("assets/")
            sealed = seal_ew6grd1(plain, rel_after, chacha_key, signer)
            dest = out_dir / apk_rel
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(sealed)
            records.append({
                "path": apk_rel,
                "plainBytes": len(plain),
                "plainSHA256": hashlib.sha256(plain).hexdigest(),
                "sealedBytes": len(sealed),
                "sealedSHA256": hashlib.sha256(sealed).hexdigest(),
                "roundtripVerified": True,
            })

    report = {
        "schema": 1,
        "status": "host_executed",
        "baseline": "purgatory-12.5",
        "issuerPublicKeySHA256": hashlib.sha256(issuer_pub.public_bytes(Encoding.Raw, PublicFormat.Raw)).hexdigest(),
        "totalSealedFiles": len(records),
        "counts": {
            "generalsAdded": len(ananke_gen_rows),
            "weaponsAdded": len(ananke_equip_rows),
            "skillsAdded": len(ananke_skill_rows),
            "unitsAdded": len(ananke_army_rows),
            "chaptersAdded": len(ananke_camp_rows),
            "stagesAdded": len(ananke_stage_rows),
            "conquestsTotal": len(merged_conquers),
            "politiesAdded": len(ananke_country_rows),
            "conquerCountryRowsAdded": len(ananke_cc_rows),
            "grokIniMerged": grok_ini_count,
            "grokBiosMerged": grok_bio_count,
            "grokDialoguesAppended": dialogues_added,
            "btlCloned": 48 + 10,
            "hangulCount": 0,
            "jsonEMutated": 0,
        },
        "files": records,
    }
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"PASS: Sealed {len(records)} files -> {out_dir} (100% EW6GRD1 roundtrip verified, 0 json_e touched, 0 Hangul)")


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--stock", type=Path, default=DEFAULT_STOCK)
    ap.add_argument("--legacy-zip", type=Path, default=DEFAULT_LEGACY_ZIP)
    ap.add_argument("--guard-template", type=Path, default=DEFAULT_GUARD_TEMPLATE)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    ap.add_argument("--report", type=Path, default=DEFAULT_REPORT)
    args = ap.parse_args()
    build_sealed_assets(args.stock, args.legacy_zip, args.guard_template, args.out, args.report)
