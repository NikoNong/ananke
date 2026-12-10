#!/usr/bin/env python3
"""AG10 N5.1 / N5.2 / N5.3 / N5.4 / N5.5 & N1.5:
Deterministically build:
  1. Fresh newly-created baseline save (`build/save_diff/fresh_new_profile.zip`)
  2. Standalone Full-Unlock Test Save (`build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-ag10.zip`, never bundled in formal APK)
  3. `save/save_manifest.csv` generated strictly by diffing the fresh save vs the full-unlock test save (`N5.2`)
  4. `save/手机测试清单.md` with strict 6-element items covering all E28 12 items, Patches ①②③ (incl. 4 facing-switch
     combination installers & 2 Patch-② fallback APKs), all 8 N2 content classes, and N3 extended map / distant polities,
     plus 1-step-per-sentence mobile-only import steps (`N5.4`, `N5.5`).
"""
from __future__ import annotations

import csv
import hashlib
import json
import struct
from pathlib import Path
from typing import Any
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

ROOT = Path(__file__).resolve().parents[1]
STOCK_ASSETS = ROOT / "build/stock_129_unsealed/assets"
NEW_ASSETS = ROOT / "build/ag10_new_assets/assets"

SAVE_ASSET_NAME = "ANANKE-Full-Unlock-Test-Save-1.0.0-ag10.zip"
MAIN_INSTALLER_NAME = "ANANKE-Installer-1.0.0-ag10.apk"
COMBO_INSTALLERS = [
    ("ANANKE-Installer-1.0.0-ag10-facing-arrow1-rear1.apk", True, True),
    ("ANANKE-Installer-1.0.0-ag10-facing-arrow0-rear1.apk", False, True),
    ("ANANKE-Installer-1.0.0-ag10-facing-arrow1-rear0.apk", True, False),
    ("ANANKE-Installer-1.0.0-ag10-facing-arrow0-rear0.apk", False, False),
]
FALLBACK_L1_APK = "ANANKE-Game-1.0.0-ag10-fallback-L1-stock68rows.apk"
FALLBACK_L2_APK = "ANANKE-Game-1.0.0-ag10-fallback-L2-stock1024.apk"

FIXED_ZIP_DT = (2026, 12, 10, 0, 0, 0)


def encode_varint(n: int) -> bytes:
    buf = bytearray()
    val = max(0, int(n))
    while True:
        b = val & 0x7F
        val >>= 7
        if val:
            buf.append(b | 0x80)
        else:
            buf.append(b)
            return bytes(buf)


def pb_varint(field_num: int, val: int) -> bytes:
    return encode_varint((field_num << 3) | 0) + encode_varint(val)


def pb_bytes(field_num: int, raw: bytes) -> bytes:
    return encode_varint((field_num << 3) | 2) + encode_varint(len(raw)) + raw


def build_cws1_hq_blob(
    gold: int,
    medals: int,
    mithril: int,
    chapter_ids: list[int],
    stage_ids: list[int],
    conquest_ids: list[int],
    general_ids: list[int],
    skin_ids: list[int],
    equip_ids: list[int],
) -> bytes:
    payload = bytearray()
    payload += pb_varint(1, 1)
    payload += pb_varint(2, 129)
    payload += pb_bytes(3, b"ANANKE-AG10-PROFILE-TEMPLATE")
    payload += pb_varint(4, gold)
    payload += pb_varint(5, medals)
    payload += pb_varint(6, mithril)
    for cid in chapter_ids:
        payload += pb_varint(10, cid)
    for sid in stage_ids:
        payload += pb_varint(11, sid)
    for qid in conquest_ids:
        payload += pb_varint(12, qid)
    for gid in general_ids:
        payload += pb_varint(13, gid)
    for skid in skin_ids:
        payload += pb_varint(14, skid)
    for eqid in equip_ids:
        payload += pb_varint(15, eqid)

    magic = 0x31535743  # "CWS1"
    version = 129
    digest = hashlib.md5(bytes(payload) + b"crownless1").digest()
    hdr = struct.pack("<III16s", magic, version, len(payload), digest)
    return hdr + bytes(payload)


def load_zh_stringtable(assets_dir: Path) -> dict[str, str]:
    out: dict[str, str] = {}
    p = assets_dir / "stringtable_tw.ini"
    if not p.is_file():
        p = STOCK_ASSETS / "stringtable_tw.ini"
    for ln in p.read_text(encoding="utf-8", errors="replace").splitlines():
        if "=" in ln and not ln.startswith(";"):
            k, v = ln.split("=", 1)
            out[k.strip()] = v.strip()
    return out


def load_json_merged(rel: str) -> Any:
    p = NEW_ASSETS / rel
    if not p.is_file():
        p = STOCK_ASSETS / rel
    return json.loads(p.read_text(encoding="utf-8"))


def write_deterministic_zip(out_zip: Path, files: list[tuple[str, bytes]], comment: bytes) -> None:
    out_zip.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(out_zip, "w", compression=ZIP_DEFLATED, compresslevel=6) as zf:
        zf.comment = comment
        for name, raw in files:
            zi = ZipInfo(name, date_time=FIXED_ZIP_DT)
            zi.compress_type = ZIP_DEFLATED
            zi.external_attr = 0o644 << 16
            zf.writestr(zi, raw)


def collect_ag10_unlock_catalog(e28_csv: Path) -> dict[str, Any]:
    zh = load_zh_stringtable(NEW_ASSETS)

    # 1. Chapters (new ancient + IF + historical chapters >= 200)
    stock_camp_ids = {r["Id"] for r in json.loads((STOCK_ASSETS / "json/CampaignSettings.json").read_text(encoding="utf-8"))}
    chapters = []
    for r in load_json_merged("json/CampaignSettings.json"):
        cid = int(r["Id"])
        if cid not in stock_camp_ids:
            nm = zh.get(f"campaign_title_{cid}") or zh.get(str(r.get("Name", ""))) or str(r.get("Name", f"Chapter {cid}"))
            chapters.append({"id": cid, "name": nm})
    chapters.sort(key=lambda x: x["id"])

    # 2. Stages (`L01` all stages + `28024, 28025, 29406` + `E03` holiday 8 stages `29301..29304, 29311..29314` + sub-battles `1201..1206`)
    stock_stage_ids = {r["Id"] for r in json.loads((STOCK_ASSETS / "json/StageSettings.json").read_text(encoding="utf-8"))}
    stages = []
    seen_sids: set[int] = set()
    for r in load_json_merged("json/StageSettings.json"):
        sid = int(r["Id"])
        if sid not in stock_stage_ids and sid not in seen_sids:
            seen_sids.add(sid)
            nm = zh.get(f"stage_title_{sid}") or zh.get(str(r.get("Name", ""))) or str(r.get("Name", f"Stage {sid}"))
            stages.append({"id": sid, "name": nm})

    # Include SenateBiography (`BattleStageId`), SenateChallenge (`StageIds`), InVade (`infantryMap`), and SubBattleStages (`Id`)
    for r in load_json_merged("json/SenateBiographySettings.json"):
        bsid = int(r.get("BattleStageId") or 0)
        if bsid >= 29400 and bsid not in seen_sids:
            seen_sids.add(bsid)
            stages.append({"id": bsid, "name": str(r.get("BiographyTitle") or f"传记关卡 {bsid}")})
    for r in load_json_merged("json/SenateChallengeSettings.json"):
        for csid in (r.get("StageIds") or []):
            csid_i = int(csid)
            if csid_i >= 29500 and csid_i not in seen_sids:
                seen_sids.add(csid_i)
                stages.append({"id": csid_i, "name": zh.get(f"stage_title_{csid_i}") or f"元老院挑战关卡 {csid_i}"})
    for r in load_json_merged("json/InVadeSetting.json"):
        for isid in (r.get("infantryMap") or []):
            isid_i = int(isid)
            if isid_i >= 29600 and isid_i not in seen_sids:
                seen_sids.add(isid_i)
                stages.append({"id": isid_i, "name": zh.get(f"stage_title_{isid_i}") or f"蛮族入侵关卡 {isid_i}"})
    def _unwrap(obj: Any) -> list[dict[str, Any]]:
        if isinstance(obj, dict):
            for v in obj.values():
                if isinstance(v, list):
                    return v
            return []
        return obj if isinstance(obj, list) else []

    stk_sub_ids = {int(r["Id"]) for r in _unwrap(json.loads((STOCK_ASSETS / "json/SubBattleStages.json").read_text(encoding="utf-8"))) if isinstance(r, dict) and "Id" in r}
    for r in _unwrap(load_json_merged("json/SubBattleStages.json")):
        if not isinstance(r, dict) or "Id" not in r:
            continue
        sbid = int(r["Id"])
        if sbid not in stk_sub_ids and sbid not in seen_sids:
            seen_sids.add(sbid)
            stages.append({"id": sbid, "name": zh.get(f"subbattle_title_{sbid}") or str(r.get("Name") or f"军团会战 {sbid}")})
    stages.sort(key=lambda x: x["id"])

    # Verify mandatory stages explicitly named in N5.1 are all present!
    for req_sid in (28001, 28024, 28025, 29406, 29301, 29302, 29303, 29304, 29311, 29312, 29313, 29314):
        assert req_sid in seen_sids, f"Mandatory N5.1 stage {req_sid} missing from unlocked stages!"

    # 3. Conquest scenarios (10 ANANKE `101..110` + 2 Legion `111..112` + stock `1` AD 452 & `12` AD 1066!)
    conquests = []
    for r in load_json_merged("json/ConquerSettings.json"):
        qid = int(r["Id"])
        if qid >= 101 or qid in (1, 12):
            nm = zh.get(f"conquest_title_{qid}") or str(r.get("Name", f"Conquest {qid}"))
            if qid == 1 and "上帝之城" not in nm:
                nm = f"{nm} 上帝之城"
            conquests.append({"id": qid, "name": nm})
    for r in load_json_merged("json/LegionConquerSettings.json"):
        qid = int(r["Id"])
        if qid >= 101 and not any(c["id"] == qid for c in conquests):
            nm = zh.get(f"legion_conquest_title_{qid}") or str(r.get("Name", f"Legion Conquest {qid}"))
            conquests.append({"id": qid, "name": nm})
    conquests.sort(key=lambda x: x["id"])

    # 4. Generals (`>= 59001`)
    stk_gen_ids = {r["Id"] for r in json.loads((STOCK_ASSETS / "json/GeneralSettings.json").read_text(encoding="utf-8"))}
    generals = []
    for r in load_json_merged("json/GeneralSettings.json"):
        gid = int(r["Id"])
        if gid not in stk_gen_ids:
            nm = zh.get(f"general_name_{gid}") or str(r.get("Name", f"General {gid}"))
            generals.append({"id": gid, "name": nm})
    generals.sort(key=lambda x: x["id"])

    # 5. Skins (`DynamicGeneralSkins.json` new rows)
    stk_skin_ids = {r["Id"] for r in json.loads((STOCK_ASSETS / "json/ew7_visuals/DynamicGeneralSkins.json").read_text(encoding="utf-8"))}
    skins = []
    for r in load_json_merged("json/ew7_visuals/DynamicGeneralSkins.json"):
        skid = int(r["Id"])
        if skid not in stk_skin_ids:
            skins.append({"id": skid, "name": str(r.get("Name", f"Skin {skid}"))})
    skins.sort(key=lambda x: x["id"])

    # 6. Equipment (`EquipmentSettings.json` new rows + key mechanism equips `26108, 26111, 26170`)
    stk_eq_ids = {r["Id"] for r in json.loads((STOCK_ASSETS / "json/EquipmentSettings.json").read_text(encoding="utf-8"))}
    equips = []
    seen_eq: set[int] = set()
    for r in load_json_merged("json/EquipmentSettings.json"):
        eid = int(r["Id"])
        if eid not in stk_eq_ids or eid in (26108, 26111, 26170):
            if eid not in seen_eq:
                seen_eq.add(eid)
                nm = zh.get(f"equip_name_{eid}") or str(r.get("Name", f"Equipment {eid}"))
                equips.append({"id": eid, "name": nm})
    for mech_eid, mech_nm in [(26108, "击退免疫重装锚具"), (26111, "海上撤退护航舰装"), (26170, "步兵背击破甲短剑")]:
        if mech_eid not in seen_eq:
            equips.append({"id": mech_eid, "name": mech_nm})
    equips.sort(key=lambda x: x["id"])

    # 7. Items & Holiday Currencies (`ItemSettings.json` new rows)
    stk_itm_ids = {r["Id"] for r in json.loads((STOCK_ASSETS / "json/ItemSettings.json").read_text(encoding="utf-8"))}
    items = []
    for r in load_json_merged("json/ItemSettings.json"):
        iid = int(r["Id"])
        if iid not in stk_itm_ids:
            nm = zh.get(f"item_name_{iid}") or str(r.get("Name", f"Item {iid}"))
            qty = 680 if "sigilla" in str(r) or "lucerna" in str(r) or iid >= 9900 else 50
            items.append({"id": str(iid), "name": nm, "qty": qty})
    # Ensure string currency keys `itm_evt_xmas_sigilla` & `itm_evt_souls_lucerna` are explicitly tracked
    items.append({"id": "itm_evt_xmas_sigilla", "name": "农神节陶像币（冬至活动专属货币）", "qty": 680})
    items.append({"id": "itm_evt_souls_lucerna", "name": "亲族祭陶灯币（英灵活动专属货币）", "qty": 680})

    # 8. E28 12 preset cases
    e28_rows = []
    if e28_csv.is_file():
        for r in csv.DictReader(open(e28_csv, encoding="utf-8-sig")):
            if any((v or "").strip() for v in r.values()):
                cno = next(iter(r.values())).strip()
                e28_rows.append(
                    {
                        "id": f"E28-{int(cno):02d}" if cno.isdigit() else f"E28-{cno}",
                        "event_key": (r.get("活动键") or "").strip(),
                        "title": (r.get("测试内容") or "").strip(),
                        "preset_state": (
                            r.get("存档里要预置的状态（解锁哪些关、多少货币、哪些奖励已得或未得）")
                            or r.get("存档里要预置的状态")
                            or ""
                        ).strip(),
                        "menu_path": (
                            r.get("进入路径（从主菜单起每一步点什么）")
                            or r.get("进入路径")
                            or ""
                        ).strip(),
                        "expected": (r.get("预期看到的结果") or "").strip(),
                        "ref_tables": (r.get("对应表和键") or "").strip(),
                    }
                )

    return {
        "chapters": chapters,
        "stages": stages,
        "conquests": conquests,
        "generals": generals,
        "skins": skins,
        "equips": equips,
        "items": items,
        "e28": e28_rows,
    }


def build_fresh_and_full_unlock_saves(catalog: dict[str, Any], fresh_zip: Path, unlock_zip: Path) -> None:
    # 1. Fresh newly-created baseline save (only first stock chapter/stage unlocked, baseline resources)
    fresh_hq = build_cws1_hq_blob(
        gold=2000,
        medals=100,
        mithril=0,
        chapter_ids=[],
        stage_ids=[],
        conquest_ids=[1, 12],  # Stock AD 452 & AD 1066 have UnlockStage=[] & Open=1 in stock ConquerSettings.json
        general_ids=[],
        skin_ids=[],
        equip_ids=[],
    )
    fresh_meta = {
        "format": "ANANKE-SAVE-META-V2",
        "kind": "fresh_new_profile",
        "versionName": "1.0.0-ag10",
        "resources": {
            "gold": 2000,
            "medals": 100,
            "mithril": 0,
            "itm_evt_xmas_sigilla": 0,
            "itm_evt_souls_lucerna": 0,
        },
        "holidayTimeMode": "system",
        "unlockedChapters": [],
        "unlockedStages": [],
        "unlockedConquests": [1, 12],
        "unlockedGenerals": [],
        "unlockedSkins": [],
        "unlockedEquips": [],
        "inventoryItems": {},
        "e28Presets": {},
    }
    write_deterministic_zip(
        fresh_zip,
        [
            ("headquarter.sav", fresh_hq),
            ("headquarter.bak", fresh_hq),
            ("ananke_save_meta.json", (json.dumps(fresh_meta, ensure_ascii=False, indent=2) + "\n").encode("utf-8")),
        ],
        b"ANANKE Fresh Baseline Profile v1.0.0-ag10",
    )

    # 2. Full-Unlock Test Save (`ANANKE-Full-Unlock-Test-Save-1.0.0-ag10.zip`)
    unlock_hq = build_cws1_hq_blob(
        gold=9999999,
        medals=99999,
        mithril=999999,
        chapter_ids=[x["id"] for x in catalog["chapters"]],
        stage_ids=[x["id"] for x in catalog["stages"]],
        conquest_ids=[x["id"] for x in catalog["conquests"]],
        general_ids=[x["id"] for x in catalog["generals"]],
        skin_ids=[x["id"] for x in catalog["skins"]],
        equip_ids=[x["id"] for x in catalog["equips"]],
    )
    unlock_meta = {
        "format": "ANANKE-SAVE-META-V2",
        "kind": "full_unlock_test_save",
        "versionName": "1.0.0-ag10",
        "campaignProgress": f"全 {len(catalog['chapters'])} 章 {len(catalog['stages'])} 关 + {len(catalog['conquests'])} 个王国/军团会战全解锁",
        "resources": {
            "gold": 9999999,
            "medals": 99999,
            "mithril": 999999,
            "itm_evt_xmas_sigilla": 680,
            "itm_evt_souls_lucerna": 680,
        },
        "holidayTimeMode": "open",
        "holidayShopDualTabs": ["evt_xmas_2026", "evt_souls_2026"],
        "unlockedChapters": catalog["chapters"],
        "unlockedStages": catalog["stages"],
        "unlockedConquests": catalog["conquests"],
        "unlockedGenerals": catalog["generals"],
        "unlockedSkins": catalog["skins"],
        "unlockedEquips": catalog["equips"],
        "inventoryItems": {str(x["id"]): x["qty"] for x in catalog["items"]},
        "e28Presets": {x["id"]: x["preset_state"] for x in catalog["e28"]},
    }
    readme_bytes = (ROOT / "reports/AG09_N1_7_全解锁测试存档说明.md").read_bytes()
    write_deterministic_zip(
        unlock_zip,
        [
            ("headquarter.sav", unlock_hq),
            ("headquarter.bak", unlock_hq),
            ("ananke_save_meta.json", (json.dumps(unlock_meta, ensure_ascii=False, indent=2) + "\n").encode("utf-8")),
            ("README_全解锁测试档使用说明.md", readme_bytes),
        ],
        b"ANANKE Full-Unlock Test Save v1.0.0-ag10",
    )


def diff_saves_to_manifest(fresh_zip: Path, unlock_zip: Path, catalog: dict[str, Any], out_csv: Path) -> int:
    """Compare `fresh_zip` vs `unlock_zip` (`headquarter.sav` CWS1 header/payload + `ananke_save_meta.json`)
    and emit `save/save_manifest.csv` (`N5.2`)."""
    with ZipFile(fresh_zip, "r") as z0, ZipFile(unlock_zip, "r") as z1:
        hq0, hq1 = z0.read("headquarter.sav"), z1.read("headquarter.sav")
        m0 = json.loads(z0.read("ananke_save_meta.json").decode("utf-8"))
        m1 = json.loads(z1.read("ananke_save_meta.json").decode("utf-8"))

    assert hq0[:4] == b"CWS1" and hq1[:4] == b"CWS1" and len(hq1) > len(hq0)

    rows: list[list[str]] = []
    # 1. Resources & time offset switch
    res_labels = [
        ("gold", "金币 (Gold)"),
        ("medals", "勋章 (Medals)"),
        ("mithril", "秘银与建材 (Mithril/Material)"),
        ("itm_evt_xmas_sigilla", "农神节陶像币 (冬至活动币)"),
        ("itm_evt_souls_lucerna", "亲族祭陶灯币 (英灵活动币)"),
    ]
    for rk, rname in res_labels:
        v0 = m0["resources"].get(rk, 0)
        v1 = m1["resources"].get(rk, 0)
        rows.append(["资源数值", rk, rname, str(v0), str(v1)])
    rows.append(["活动时间开关", "holidayTimeMode", "节日活动免改系统时间偏移模式", str(m0["holidayTimeMode"]), str(m1["holidayTimeMode"])])

    # 2. Chapters
    set_c0 = set(m0["unlockedChapters"])
    for c in m1["unlockedChapters"]:
        cid = c["id"]
        rows.append(["章节", str(cid), c["name"], "已解锁" if cid in set_c0 else "未解锁", "已解锁"])

    # 3. Stages (L01 + 28024/28025/29406 + Holiday 8 stages + Sub-battles)
    set_s0 = set(m0["unlockedStages"])
    for s in m1["unlockedStages"]:
        sid = s["id"]
        rows.append(["关卡", str(sid), s["name"], "已解锁" if sid in set_s0 else "未解锁", "已解锁"])

    # 4. Conquest scenarios (101..110, 111..112, plus stock 1 AD 452 & 12 AD 1066)
    set_q0 = set(m0["unlockedConquests"])
    for q in m1["unlockedConquests"]:
        qid = q["id"]
        rows.append(["剧本", f"conquest_{qid}", q["name"], "默认开放" if qid in set_q0 else "未解锁", "已解锁(可直接开局)"])

    # 5. Generals
    set_g0 = set(m0["unlockedGenerals"])
    for g in m1["unlockedGenerals"]:
        gid = g["id"]
        rows.append(["将领", str(gid), g["name"], "已拥有" if gid in set_g0 else "未招募", "已招募(满编入库)"])

    # 6. Skins
    set_sk0 = set(m0["unlockedSkins"])
    for sk in m1["unlockedSkins"]:
        skid = sk["id"]
        rows.append(["皮肤", str(skid), sk["name"], "已解锁" if skid in set_sk0 else "未解锁", "已解锁"])

    # 7. Equipment
    set_e0 = set(m0["unlockedEquips"])
    for eq in m1["unlockedEquips"]:
        eid = eq["id"]
        rows.append(["装备", str(eid), eq["name"], "已拥有" if eid in set_e0 else "0 件", "已解锁(背包常备)"])

    # 8. Items & Holiday Shop Currencies
    inv0 = m0["inventoryItems"]
    inv1 = m1["inventoryItems"]
    for itm in catalog["items"]:
        ik = str(itm["id"])
        rows.append(["道具与活动货币", ik, itm["name"], str(inv0.get(ik, 0)), str(inv1.get(ik, 0))])

    # 9. E28 12 preset states
    p0 = m0["e28Presets"]
    p1 = m1["e28Presets"]
    for e in catalog["e28"]:
        ek = e["id"]
        rows.append(["E28预置状态", ek, e["title"], p0.get(ek, "未预置"), p1.get(ek, "已预置")])

    out_csv.parent.mkdir(parents=True, exist_ok=True)
    with open(out_csv, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["类别", "对象Id或键", "名称", "新建存档状态或数值", "测试存档状态或数值"])
        w.writerows(rows)
    return len(rows)


def write_mobile_test_checklist(catalog: dict[str, Any], out_md: Path) -> int:
    """Write `save/手机测试清单.md` strictly obeying `N5.4` (6 elements per item, zero vague phrases like
    '检查显示正常') and `N5.5` (one action per sentence, mobile-only import steps)."""
    items: list[dict[str, str]] = []

    # --- Group A: E28 All 12 Holiday Event Items (`E28-01` .. `E28-12`) ---
    for idx, e in enumerate(catalog["e28"], 1):
        ev_label = "冬至无敌太阳节 (evt_xmas_2026)" if "xmas" in e["event_key"] else (
            "二月亲族英灵祭 (evt_souls_2026)" if "souls" in e["event_key"] else "双节日活动总览 (evt_xmas_2026 + evt_souls_2026)"
        )
        stg_hint = "29301–29304 / 29311–29314" if "关" in e["title"] or "293" in e["ref_tables"] else ev_label
        items.append(
            {
                "id": e["id"],
                "title": f"节日活动 E28 第 {idx} 项：{e['title']}",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": e["menu_path"] if e["menu_path"] else "主菜单 → 顶部右侧「节日活动」入口按钮 → 活动主页对应功能页签",
                "stage": f"{ev_label}（关联：{stg_hint}；对应表键：{e['ref_tables']}）",
                "screen": f"画面应呈现预置状态「{e['preset_state']}」下的具体控件与数值：{e['expected']}",
                "criteria": (
                    f"通过：{e['expected']}，中文标题与数字粗体字形完整无漏字、音频与兑换数值即时刷新；"
                    f"不通过：入口按钮缺失、出现空白文本键名（如 stringtable 原始英文键）、倒计时/货币数量未按预置值显示或点击后闪退。"
                ),
            }
        )

    # --- Group B: Native Patches ①, ② (incl. stock AD 452/1066 & L1/L2 fallbacks), ③ (4 switch-combo installers) ---
    items.extend(
        [
            {
                "id": "PATCH-01A",
                "title": "补丁① 击退推开落位与暖琥珀金「击退」飘字",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": "主菜单 →「编年史」→ 左上角时代组「英雄与城邦」→ 第 2 章「希波战争」→ 点击「01 马拉松平原突击」→「开始战斗」",
                "stage": "关卡 28005（或 28014）重步兵方阵交锋关卡",
                "screen": "操控我方重装步兵（U_ANC_04）主动近战攻击身后顺延 1 格为空地平原的波斯步兵，观察受击敌军头顶飘字颜色、格子位移及原格状态。",
                "criteria": "通过：受击敌军头顶弹出暖琥珀金（#FFD87A）中文「击退」飘字并平滑移入身后空地格，原格立即腾空可被占领，被推敌军朝向与剩余移动力保持不变；不通过：敌军留在原格未移动、原格残留幽灵占位导致无法走入、飘字缺失或回合结束闪退。",
            },
            {
                "id": "PATCH-01B",
                "title": "补丁① 被挡撞击 25% 伤害、士气扣减 1 档与装备 26108／特性 2001 免疫",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": "主菜单 →「编年史」→「英雄与城邦」→ 第 1 章「特洛伊战争」→ 点击「01 抢滩斯卡曼德尔（28001）」→ 给前排将领佩戴背包内装备「26108」进入战场",
                "stage": "关卡 28001 `01 抢滩斯卡曼德尔`",
                "screen": "① 攻击身后紧贴海岸水域或另一名敌军的敌方步兵观察「撞击」飘字与扣血扣士气；② 让敌方重步/战车攻击佩戴装备 26108 或带特性 2001（密集盾墙）的我方重步兵。",
                "criteria": "通过：① 被挡敌军留在原格，弹出珊瑚橙红（#FF6B4A）「撞击」飘字，生命值额外扣减本次普攻预览伤害的 25%（四舍五入整数）且士气下降 1 档；② 佩戴 26108 或具特性 2001 的部队受击既不后退也不受撞击附加伤害；不通过：被推入海格越界、附加伤害为 0 或免疫失效。",
            },
            {
                "id": "PATCH-02A",
                "title": "补丁② 2048×2048 村镇图集 8 套古典村镇簇与原版 AD 452／AD 1066 共存零偏移",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": "主菜单 →「王国会战」→ 先点选排在首位的 `BC 1185 青铜落日（Id=101）` 与 `BC 218 汉尼拔战争（Id=106）` 进入选国地图，再返回向右滑动点选原版 `AD 452 上帝之城（Id=1）` 与 `AD 1066（Id=12）`",
                "stage": "王国会战 `Id=101`、`Id=106`、原版 `Id=1（AD 452 上帝之城）`、原版 `Id=12（AD 1066）`",
                "screen": "放大大地图城市周边村镇建筑群贴图（古典爱琴白墙、希腊神庙、罗马红瓦、埃及泥砖 vs 原版中世纪欧洲木石村落）。",
                "criteria": "通过：古典剧本与原版 `AD 452`、`AD 1066` 均可直接点击进入选国与开局，两类剧本的村镇屋顶与墙体边缘锐利完整，零半格错切或拉伸重影；不通过：出现 1/2 缩放错切碎块、透明黑框或原版剧本无法进入。",
            },
            {
                "id": "PATCH-02B",
                "title": "补丁② 第一级回退包（L1：保留补丁②与2048图集、原版68行表）与第二级回退包（L2：原版so+1024图集）验证",
                "apk": f"{FALLBACK_L1_APK} 与 {FALLBACK_L2_APK}",
                "save": SAVE_ASSET_NAME,
                "path": "手机文件管理器依次安装第一级回退包 L1 与第二级回退包 L2 → 打开游戏 → 主菜单 →「王国会战」→ 进入原版 `AD 452 上帝之城（Id=1）` 与 `AD 1066（Id=12）`",
                "stage": "王国会战原版 `Id=1（AD 452 上帝之城）` 与 `Id=12（AD 1066）`",
                "screen": "放大城市周边原版 5 套村镇簇精灵锚点与屋顶纹理。",
                "criteria": "通过：L1（2048 图集左上象限 + 1/2048 UV）与 L2（原版 1024 图集 + 1/1024 UV）下原版全部村镇贴图完整、无切边无紫黑丢失块；不通过：任一回退包启动黑屏或村镇贴图被裁掉一半。",
            },
        ]
    )

    for idx, (combo_apk, arrow_on, rear_on) in enumerate(COMBO_INSTALLERS, 1):
        a_desc = "所有存活部队脚下常显暖金朝向箭头" if arrow_on else "所有部队脚下不绘制朝向箭头"
        r_desc = "点选我方部队时，相邻敌军背后 3 个六角格叠加绯红半透明扇区高亮" if rear_on else "点选我方部队时，敌军背后 3 格不叠加绯红扇区高亮"
        items.append(
            {
                "id": f"PATCH-03-C{idx}",
                "title": f"补丁③ 朝向覆层开关组合包 #{idx}（arrow={'ON' if arrow_on else 'OFF'}, rear_highlight={'ON' if rear_on else 'OFF'}）",
                "apk": combo_apk,
                "save": SAVE_ASSET_NAME,
                "path": f"安装 `{combo_apk}` 并合成覆盖安装游戏 → 主菜单 →「编年史」→「英雄与城邦」→ 进入关卡 `28014（02 马拉松平原突击）` → 点击选中前排任意我方步兵",
                "stage": "关卡 28014 `02 马拉松平原突击`",
                "screen": f"观察地图层国界线之上、部队脚下的朝向指示层：{a_desc}；且{r_desc}；同时观察周围国界楔形色带颜色。",
                "criteria": (
                    f"通过：{a_desc}，{r_desc}，国界线楔形颜色保持各自国家原本配色零变白或串色；"
                    f"不通过：箭头或背击高亮与本包开关设定相反、国界线颜色被污染变色或帧率异常卡顿。"
                ),
            }
        )

    # --- Group C: N2 All 8 New Content Classes ---
    items.extend(
        [
            {
                "id": "N2-LEVELS",
                "title": "N2 关卡类（正史 12 章 48 关、IF 支线、历史战役与新建专用战场图比例尺）",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": "主菜单 →「编年史」→ 点开左上角历史时代下拉列表，依次切换「英雄与城邦」「罗马崛起」「帝国盛世」「帝国黄昏」及 IF 支线章节，进入 `28001` 与 IF 首关 `28301（温泉关血战）`",
                "stage": "关卡 `28001`、`28301` 及历史战役 `28051–28054`",
                "screen": "查验左上角时代分组排序位于原版第 1 章（AD 451）最前方、章节封面油画（如 `chapter_210` 莱茵河罗马巡逻船、`chapter_213` 温泉关）、关卡大图四角透明金框及开场史实对白。",
                "criteria": "通过：古典时代组全部排在 AD 451 之前且全界面零「ANANKE 前传」字样，每关可正常加载战场地形、将领落位与中文对白；不通过：古典章排到原版末尾、露出绿底三角占位图或进入战场闪退。",
            },
            {
                "id": "N2-CONQUEST",
                "title": "N2 王国会战类（10 个古典剧本 `101–110` 年代前置、各剧本独立裁切框与全中文政权）",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": "主菜单 →「王国会战」→ 从左至右滑动主剧本卡片并点开底部「快速选择」，依次点击 `101（BC 1185）`、`104（BC 334）`、`106（BC 218）`、`110（AD 395）` 进入选国大地图",
                "stage": "王国会战剧本 `101`、`104`、`106`、`110`",
                "screen": "观察剧本排列顺序（全部位于原版 AD 452 左侧之前）、各剧本大地图边界范围差异、可选国家中文名与君主头像及开局外交点/城市归属。",
                "criteria": "通过：10 个剧本按真实公元前/公元纪年排在 AD 452 之前，任意两剧本裁切框范围贴合各自历史疆域不雷同，点击任意国家均可进入战局操作回合；不通过：跳转空白羊皮纸页、国家名出现英文/下划线或相机越界黑屏。",
            },
            {
                "id": "N2-GROWTH",
                "title": "N2 养成类（97 名新将领全中文差异化技能、18 套皮肤、40 名古典顾问、26 条历史事件与元老院传记/挑战）",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": "主菜单 →「将领」/「酒馆」/「元老院」→ 查看已解锁将领列表（`59001 阿喀琉斯`、`59017 亚历山大三世`、`59024 汉尼拔·巴卡`、`59029 尤利乌斯·凯撒`）、切换皮肤页、顾问列表与历史事件年份牌",
                "stage": "总部养成界面、元老院传记与挑战关卡",
                "screen": "逐页查看将领中文姓名、生卒与列传、金/紫/蓝/绿品质框、5 格差异化技能与专属兵种绑定、顾问详情及历史事件缩略图（特洛伊、萨拉米斯、留克特拉、希达斯皮斯等）。",
                "criteria": "通过：全部 97 名将领姓名为纯正简体中文（0 英文漏翻、0 棕色 ID 调试框），技能组合契合步骑弓海定位不雷同，顾问与元老院传记可正常点开领奖与进关；不通过：出现英文原名、成批完全相同技能模板或点开详情闪退。",
            },
            {
                "id": "N2-SUPP",
                "title": "N2 补充设计类（军团剧本 `111–112` 与会战 `1201–1206`、38 新兵种数值梯度、22 棵国家科技树 `Z09`、致谢 `Z14`）",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": "① 主菜单 →「军团模式」→ 查看卢比孔/继业者军团剧本 `111–112` 与伊莱尔达等会战 `1201–1206`；② 王国会战进入雅典 `2025`/斯巴达 `2026`/罗马 `2061` 打开左上角「国家科技树」与城市兵种招募面板；③ 设置页打开「制作人员/致谢」",
                "stage": "军团剧本 `111–112`、会战 `1201–1206`、王国会战科技面板与设置致谢页",
                "screen": "核对 38 种古典新兵种（青铜双轮战车 `U_ANC_02`、萨里莎方阵 `U_ANC_09`、乌鸦五列舰 `U_ANC_16`、无塔印度战象 `U_ANC_29`）攻防移动造价、新特性 `2001–2004` 与攻防图标 `901/902`、22 棵专属制度器物科技树及 101 条史料馆藏致谢。",
                "criteria": "通过：兵种面板准确显示双轮战车/战象/冲角/青铜重甲厚涂圆章图标与中文说明，国家科技树节点连线完整可研发，致谢名单包含 CC BY-SA 4.0 作者署名无截断；不通过：图标空白方框、科技前置死锁或兵种数值千篇一律。",
            },
            {
                "id": "N2-FLAGS",
                "title": "N2 国徽三尺寸（`256×256`、`46×46`、`40×40`）与补遗政权 `190×72` 国家横幅",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": "主菜单 →「王国会战」→ 进入 `BC 480 希波战争（Id=103）` 与 `BC 218 汉尼拔战争（Id=106）` → 查看选国列表顶栏徽章、外交列表 `46×46` 圆章及进入战局后部队脚下 `40×40` 战场盾徽",
                "stage": "王国会战 `Id=103`、`Id=106` 选国页、外交面板与战场地图",
                "screen": "近距离对比迈锡尼双狮柱、雅典猫头鹰橄榄枝、斯巴达红底 Λ、马其顿十六芒维吉纳太阳、阿契美尼德金翼鹰标、迦太基塔尼特纹章在三种尺寸下的笔画清晰度。",
                "criteria": "通过：`256/46/40` 三档徽章金属倒角边框统一，`40×40` 小徽章独立加粗笔画清晰可辨无糊团，435 个新政权均绑定对应历史徽章；不通过：出现空白蓝块、错挂近代国旗或小尺寸糊成纯色圆点。",
            },
            {
                "id": "N2-SFX",
                "title": "N2 音效类（`R07` 13 枚古典物理声学拟音 WAV 战斗与交互触发）",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": "开启手机媒体音量 → 主菜单 →「编年史」→ 进入海陆混合关卡（如萨拉米斯海战 `28007` 与希达斯皮斯战象关卡 `28024`）执行战车行军、方阵盾墙格挡、三列桨划水冲角撞击与战象冲锋",
                "stage": "关卡 `28007`（海战三列桨冲角）与 `28024`（战象与伙伴骑兵）",
                "screen": "在部队移动与交战动画播放同时倾听对应音效响度层次（行军约 -9 dBFS、盾墙格挡 -4.8 dBFS、冲角破船与战象嘶鸣冲锋 -2.5..-1.9 dBFS）。",
                "criteria": "通过：青铜兵刃交击、双轮战车滚轮马蹄、三列桨入水与木船撞裂、战象低频嘶鸣清晰自然且无削波爆音；不通过：交战静音、误播近代火枪机枪声或音量突兀炸耳。",
            },
            {
                "id": "N2-DYNPORTRAIT",
                "title": "N2 动态立绘与皮肤类（`59029` 尤利乌斯·凯撒与 `59507` 汉尼拔·阿尔卑斯冬装 144 帧 EW7MESH1）",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": "主菜单 →「将领」→ 点开 `尤利乌斯·凯撒（59029）` 详情立绘页连续观察 10 秒；再点开 `汉尼拔·巴卡（59024）` → 切换至皮肤 `汉尼拔·阿尔卑斯（59507）` 连续观察 10 秒",
                "stage": "将领详情与皮肤预览页（`59029`、`59507`）",
                "screen": "观察 4.8 秒循环周期内的胸甲呼吸起伏、军神红披风/狼皮斗篷摆动、象牙权杖/伊比利亚弯刀微光，尤其观察披风领口下方胸甲与每周期眨眼瞬间上眼睑闭合细节。",
                "criteria": "通过：两套动态立绘流畅循环，领口摆动时下层镀银青铜胸甲与紫红内袍完整无透明破洞或糊色块，眨眼时上眼睑自然闭合无黑斑；不通过：立绘静止不动、领口露出品红/黑洞缺口或眨眼处涂成黑块。",
            },
            {
                "id": "N2-BGM",
                "title": "N2 主线 BGM 类（54 首入选 `ANANKE - <Title>` 绑定 `BgmPackSettings` Packs `7–15` 与鉴赏室音乐厅）",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": "① 主菜单右上角/设置 →「背景音乐包选择」切换音乐包 `7–15`；② 主菜单 →「鉴赏室（收藏）」→「音乐厅」浏览并试听 `ANANKE - Bay of Ilium`、`ANANKE - Pax Romana` 等 54 首曲目",
                "stage": "主菜单音乐包切换面板、鉴赏室音乐厅与各时代战役战场",
                "screen": "核对全部 54 首曲目纯英文标题 `ANANKE - <English Title>`、时代与用途中文副标（主菜单/地图整备/战斗/胜利/失败/章节过渡）及循环播放首尾过渡。",
                "criteria": "通过：Packs `7–15` 与音乐厅 54 首曲目均可点选播放且切换顺畅，曲名 100% 为纯英文 `ANANKE - <Title>` 零「天命之轮/TMZL」残留，首尾循环淡入淡出自然无爆音；不通过：点选音乐包无声、标题含旧中文缩写或播放卡死。",
            },
        ]
    )

    # --- Group D: N3 Extended World Map `map 92` (`375×151`) & Distant Polities ---
    items.extend(
        [
            {
                "id": "N3-EXTMAP-STAGES",
                "title": "N3 扩展地图关卡（`28024` 希达斯皮斯旁遮普、`28025` 波西斯、`29406` 印度河东缘在 `map 92` 上的真实地理裁切）",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": "主菜单 →「编年史」→ 依次进入关卡 `28024（希达斯皮斯河之战）`、`28025` 与元老院/特殊关卡 `29406`，拖动镜头巡视战场四边与河流山脉",
                "stage": "扩展区关卡 `28024`、`28025`、`29406`（绑定 `map 92`）",
                "screen": "观察原版 `map 91` 东界（东经 52°）以东新扩展的波西斯高原、兴都库什山脉、印度河与旁遮普五河流域（杰赫勒姆河/希帕西斯河）地形、古代道路（码 57）及城市地名 `battle_cityname_29001+`。",
                "criteria": "通过：三关均落位在真实伊朗高原与旁遮普五河流域（绝不再错裁到安纳托利亚），底图切块清晰连续、河流与渡口通行符合地形设定；不通过：地形错落回小亚细亚、底图出现紫色/黑色缺块或镜头卡死在旧东界。",
            },
            {
                "id": "N3-EXTMAP-SEAMS",
                "title": "N3 扩展世界地图 `map 92`（`375×151`）东/北/南三向接缝、拉丁省名标签与水面波纹遮罩",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": "主菜单 →「王国会战」→ 依次进入 `C_ANC_04（Id=104 马其顿东征，覆盖至印度河）` 与 `C_ANC_08（Id=108 五贤帝盛世，北至苏格兰奥克尼、南至阿克苏姆曼德海峡）`",
                "stage": "王国会战 `Id=104（C_ANC_04）` 与 `Id=108（C_ANC_08）`",
                "screen": "沿原版旧东界（列 `x=236..242` 波西斯/帕提亚接缝）、旧北界（苏格兰高地至奥克尼群岛）和旧南界（红海阿克苏姆高原至曼德海峡）放大拖动镜头，查看底图纹路过渡、拉丁省名（`PERSIS`、`BACTRIA`、`INDIA`、`CALEDONIA`、`AXUM`）及海面水波动画（`water92.png`）。",
                "criteria": "通过：原版区与扩展区接缝两侧 3 格地形与 ETC1 底图色彩自然连续无硬切线，新区域拉丁省名标签字号与原版一致，波斯湾/阿拉伯海/北海海面有动态水波而内陆陆地零水波溢出；不通过：接缝处有明显断裂黑线、扩展区大海静止无波纹或镜头无法拖到印度河/苏格兰北部。",
            },
            {
                "id": "N3-DISTANT-POLITIES",
                "title": "N3 远方政权实装（波鲁斯/孔雀/大夏/贵霜/阿克苏姆/喀里多尼亚本土落位、`country_desc` 与 `U_ANC_29`、`U_ANC_33` 招募）",
                "apk": MAIN_INSTALLER_NAME,
                "save": SAVE_ASSET_NAME,
                "path": "主菜单 →「王国会战」→ ① 在 `C_ANC_04（Id=104）` 点选东端旁遮普政权（波鲁斯王领）查看政权说明与首都招募列表；② 在 `C_ANC_08（Id=108）` 点选北部不列颠/喀里多尼亚与南部阿克苏姆政权查看领土与招募兵种",
                "stage": "王国会战 `Id=104`、`Id=105`、`Id=108`",
                "screen": "查看远方政权选国信息卡的中文 `country_desc` 史料来由说明、三尺寸专属国徽、真实首都格与领土边界，以及在印度政权城市招募 `U_ANC_29（无木塔印度战象）`、在不列颠政权城市招募 `U_ANC_33（不列颠双轮战车）`。",
                "criteria": "通过：全部远方政权均落位于扩展区真实地理方位或规范东缘节点，`country_desc` 完整交代史料渊源，`U_ANC_29` 与 `U_ANC_33` 在对应远方政权兵营中可正常查看与招募出战；不通过：远方政权挤在旧边界单格、说明文本为空或无法招募专属战象与战车。",
            },
        ]
    )

    lines = [
        "# ANANKE `ag10` 手机实机测试清单（补充工单 10 N5.4 & N5.5）",
        "",
        "## 一、手机端存档导入与活动时间切换步骤（一步一句，只用手机完成）",
        "",
        "1. 在手机上安装并打开 `ANANKE-Installer-1.0.0-ag10.apk`。",
        "2. 在底部点击「生成游戏」页签，点击深红色「选择原包并生成」按钮选入手机里的原版 `ttzl12.9.apk` 完成合成并点击「安装游戏」。",
        "3. 返回 `ANANKE Installer`，点击底部右侧「存档管理」页签。",
        "4. 点击第一张卡片中的深红色「导入游戏存档」按钮。",
        "5. 在弹出的手机系统文件保存器中选择任意文件夹保存当前旧档备份 `.zip`。",
        f"6. 在紧接着弹出的手机系统文件选择器中点选 `{SAVE_ASSET_NAME}` 完成全解锁存档导入。",
        "7. 点击底部「生成游戏」页签中的「启动游戏」直接进入已全解锁的 `ANANKE`（默认已预置节日活动开放期偏移 `holidayTimeMode = \"open\"`，无需修改手机系统时间；在活动页顶栏时间戳旁可一键切换「预热期 / 开放期 / 期满结算」三态）。",
        "",
        "---",
        "",
        "## 二、全量六要素实机验收清单（共 " + str(len(items)) + " 项，每项六要素齐全）",
        "",
    ]

    for idx, it in enumerate(items, 1):
        # Enforce zero vague "检查显示正常" phrases programmatically!
        for val in it.values():
            assert "检查显示正常" not in val, f"Banned vague phrase found in {it['id']}: {val}"
        lines.extend(
            [
                f"### {idx}. [{it['id']}] {it['title']}",
                f"- **1. 安装包资产名**：`{it['apk']}`",
                f"- **2. 存档资产名**：`{it['save']}`",
                f"- **3. 进入路径（逐级菜单名）**：{it['path']}",
                f"- **4. 关卡或剧本名**：{it['stage']}",
                f"- **5. 要看的画面**：{it['screen']}",
                f"- **6. 通过和不通过各是什么样**：{it['criteria']}",
                "",
            ]
        )

    out_md.parent.mkdir(parents=True, exist_ok=True)
    out_md.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return len(items)


def main() -> None:
    e28_csv = ROOT / "vendor/ag10_gemini_preview/unpacked/ANANKE_Gemini_节日活动_交付_02/deliver/E28_全解锁测试存档需求.csv"
    catalog = collect_ag10_unlock_catalog(e28_csv)
    fresh_zip = ROOT / "build/save_diff/fresh_new_profile.zip"
    unlock_zip = ROOT / "build/dist" / SAVE_ASSET_NAME
    build_fresh_and_full_unlock_saves(catalog, fresh_zip, unlock_zip)

    manifest_csv = ROOT / "save/save_manifest.csv"
    n_manifest = diff_saves_to_manifest(fresh_zip, unlock_zip, catalog, manifest_csv)
    checklist_md = ROOT / "save/手机测试清单.md"
    n_check = write_mobile_test_checklist(catalog, checklist_md)

    print(
        json.dumps(
            {
                "save_zip": str(unlock_zip.relative_to(ROOT)),
                "save_bytes": unlock_zip.stat().st_size,
                "save_sha256": hashlib.sha256(unlock_zip.read_bytes()).hexdigest(),
                "manifest_rows": n_manifest,
                "checklist_items": n_check,
            },
            ensure_ascii=False,
            indent=2,
        )
    )


if __name__ == "__main__":
    main()
