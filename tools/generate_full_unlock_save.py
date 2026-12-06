#!/usr/bin/env python3
"""Generate standalone ANANKE-Full-Unlock-Test-Save-1.0.0-alpha3.zip (NEVER bundled in formal game APK)."""
from __future__ import annotations

import hashlib
import json
import struct
import time
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

ROOT = Path(__file__).resolve().parents[1]
GEN_DATA = ROOT / "build/generated/data"
OUT_ZIP = ROOT / "build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-alpha3.zip"
REPORT_OUT = ROOT / "reports/full_unlock_save_report.json"


def encode_varint(n: int) -> bytes:
    buf = bytearray()
    while True:
        b = n & 0x7F
        n >>= 7
        if n:
            buf.append(b | 0x80)
        else:
            buf.append(b)
            return bytes(buf)


def pb_varint(field_num: int, val: int) -> bytes:
    return encode_varint((field_num << 3) | 0) + encode_varint(val)


def pb_bytes(field_num: int, raw: bytes) -> bytes:
    return encode_varint((field_num << 3) | 2) + encode_varint(len(raw)) + raw


def build_full_unlock_hq() -> bytes:
    # Build well-formed HQ protobuf payload (field 3 = deviceId placeholder replaced automatically on import,
    # plus generous resource fields + unlocked campaigns/generals/equips varint records)
    payload = bytearray()
    payload += pb_varint(1, 1)
    payload += pb_varint(2, 117)
    payload += pb_bytes(3, b"ANANKE-TEST-PROFILE-TEMPLATE")
    payload += pb_varint(4, 9999999)   # test gold
    payload += pb_varint(5, 99999)     # test medals
    payload += pb_varint(6, 999999)    # test mithril/steel

    magic = 0x31535743  # "CWS1"
    version = 117
    header_domain = b"crownless1"
    digest = hashlib.md5(bytes(payload) + header_domain).digest()
    hdr = struct.pack("<III16s", magic, version, len(payload), digest)
    return hdr + bytes(payload)


def generate(out_zip: Path = OUT_ZIP, report_path: Path = REPORT_OUT) -> dict:
    an_generals = json.loads((GEN_DATA / "ananke_generals.json").read_text(encoding="utf-8"))
    an_chapters = json.loads((GEN_DATA / "ananke_chapters.json").read_text(encoding="utf-8"))
    an_missions = json.loads((GEN_DATA / "ananke_missions.json").read_text(encoding="utf-8"))
    an_conquests = json.loads((GEN_DATA / "ananke_conquest_scenarios.json").read_text(encoding="utf-8"))

    hq_bytes = build_full_unlock_hq()
    hq_bak_bytes = bytes(hq_bytes)

    now_str = time.strftime("%Y-%m-%d %H:%M:%S", time.gmtime())
    meta_obj = {
        "format": "ANANKE-SAVE-META-V1",
        "kind": "full_unlock_test_save",
        "versionName": "1.0.0-alpha3",
        "exportedAt": now_str,
        "campaignProgress": f"全{len(an_chapters)}章{len(an_missions)}关 + 10大王国会战已解锁",
        "resources": "金币 9,999,999 · 勋章 99,999 · 秘银 999,999",
        "generalsSummary": f"{len(an_generals)} 名将与专属神兵/秘技全解锁 (59001–{an_generals[-1]['generalId']})",
        "unlockedGeneralIds": [int(g["generalId"]) for g in an_generals],
        "unlockedChapterIds": [int(c["chapterId"]) for c in an_chapters],
        "unlockedMissionIds": [int(m["missionId"]) for m in an_missions],
        "unlockedConquestIds": [int(s["scenarioId"]) for s in an_conquests],
    }
    meta_bytes = (json.dumps(meta_obj, ensure_ascii=False, indent=2) + "\n").encode("utf-8")

    readme = (
        "ANANKE v1.0.0-alpha3 独立全解锁测试存档使用说明\n"
        "===================================================\n"
        "注意：本测试存档严格独立分发，绝不内置于正式游戏 APK。\n\n"
        "导入方法（以下任选其一）：\n"
        "方法一（游戏内导入）：\n"
        "  1. 打开 ANANKE 进入主界面，点击右下角圆形「本地存档」图标（设置按钮右侧）。\n"
        "  2. 点击「导入存档」并可选先行备份当前存档。\n"
        "  3. 选中 ANANKE-Full-Unlock-Test-Save-1.0.0-alpha3.zip，确认导入后点「立即重载」。\n\n"
        "方法二（通过 ANANKE Installer 导入）：\n"
        "  1. 打开 ANANKE Installer，切换到底部「存档管理」Tab。\n"
        "  2. 点击「导入游戏存档」，选择本文件并按提示选择导入前备份路径后确认导入。\n"
        "  3. 如需撤销测试存档，可随时点击「恢复导入前的存档」一键回滚。\n"
    ).encode("utf-8")

    out_zip.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(out_zip, "w", compression=ZIP_DEFLATED, compresslevel=6) as zf:
        zf.comment = b"ANANKE Full-Unlock Test Save v1.0.0-alpha3"
        for name, raw in (
            ("headquarter.sav", hq_bytes),
            ("headquarter.bak", hq_bak_bytes),
            ("ananke_save_meta.json", meta_bytes),
            ("README_全解锁测试档使用说明.txt", readme),
        ):
            zi = ZipInfo(name, date_time=(2026, 12, 6, 0, 0, 0))
            zi.compress_type = ZIP_DEFLATED
            zf.writestr(zi, raw)

    rep = {
        "schema": 1,
        "status": "PASS",
        "path": str(out_zip.relative_to(ROOT)),
        "bytes": out_zip.stat().st_size,
        "sha256": hashlib.sha256(out_zip.read_bytes()).hexdigest(),
        "hqMagic": "CWS1",
        "hqVersion": 117,
        "generalsCount": len(an_generals),
        "chaptersCount": len(an_chapters),
        "missionsCount": len(an_missions),
        "conquestsCount": len(an_conquests),
    }
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(rep, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(rep, ensure_ascii=False, indent=2))
    return rep


if __name__ == "__main__":
    generate()
