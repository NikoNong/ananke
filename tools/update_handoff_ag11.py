#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""ANANKE · 补充工单 11：同步更新 handoff-state.json 状态登记（如实区分 host_executed / planned）。"""

from __future__ import annotations

import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent


def sha256_file(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()


def main() -> None:
    hs_path = ROOT / "handoff-state.json"
    data = json.loads(hs_path.read_text(encoding="utf-8"))
    data["lastUpdated"] = "2026-12-10"

    dist_dir = ROOT / "build/dist"
    zip_path = dist_dir / "ANANKE_AG_11_N0_Gate_Report.zip"
    scan_path = dist_dir / "AG11_final_zip_secret_scan.log"

    data["tracks"]["ag10SoPatch04AndBoot129"] = {
        "status": "host_executed",
        "device_validated": False,
        "assignedTo": "Google Antigravity",
        "baseline129SoMd5": "4e44472909398fe43dc3e78858adcd5a",
        "singlePatch04SoMd5": "ab757977d808a93a1e0a6f73fb730b3c",
        "combined1234SoMd5": "7e705b99814e23cfdd6a7c2a3f34f739",
        "artifacts": [
            "so_patch/patch_04.py",
            "so_patch/revert_04.py",
            "so_patch/ANANKE88_SOPATCH_04.md",
            "CHANGES.md",
        ],
        "summary": "Fixed CGameData::m_armyGroups overflow for Army=81..256 (Z06 Army=101 Chariot & Army=102 War Elephant) in SO-PATCH 04 (588B cave at 0x01f18400 + unreferenced .bss 0x016d8000..0x016d9fff), verified revert_04.py exact MD5 round-trip to stock 4e44472909398fe43dc3e78858adcd5a, and verified full unstubbed Unicorn boot_full_129 (app_ptr=0x6009ede0).",
    }

    data["tracks"]["ag11Gemini09Gate_129"] = {
        "status": "host_executed",
        "device_validated": False,
        "assignedTo": "Google Antigravity",
        "releaseTag": "ag11-n0-gate",
        "n02FilesChecked": 51,
        "n02MismatchCount": 0,
        "n03OfficialScriptsVerified": 24,
        "n03Md5MismatchCount": 0,
        "n04TotalScriptInvocations": 153,
        "n04NonZeroExitCodes": 9,
        "n05GeminiDataModified": False,
        "n05OfficialScriptsModified": False,
        "n1IntegrationStatus": "blocked_by_n0_gate",
        "gateReportPackage": {
            "path": "build/dist/ANANKE_AG_11_N0_Gate_Report.zip",
            "bytes": zip_path.stat().st_size,
            "sha256": sha256_file(zip_path),
            "finalZipSecretScanLog": "build/dist/AG11_final_zip_secret_scan.log",
            "finalZipSecretScanBytes": scan_path.stat().st_size,
            "finalZipSecretScanSHA256": sha256_file(scan_path),
        },
        "artifacts": [
            "reports/AG11_自检表.csv",
            "reports/ag11/N0_2_文件校验.csv",
            "reports/ag11/N0_3_脚本MD5校验.csv",
            "reports/ag11/N0_4_脚本运行.log",
            "reports/ag11/N0_4_退出码汇总.csv",
            "reports/ag11/N3_数据问题回报.csv",
            "reports/ag11/N0_4_失败项原始输出与对应数据行报告.md",
            "tools/ag11_run_n0_gate.py",
            "tools/ag11_package_n0_gate.py",
            "docs/ag11_n0_gate/ANANKE_AG_11_N0_Gate_Report.zip",
        ],
        "summary": "Executed Supplemental Work Order 11 N0 Gate on all 51 Gemini 09 files (50 archives + 00 table, 0 SHA-256/byte mismatches) using all 24 MD5-verified official reviewer scripts (Patch 01 applied, 153 invocations across 8 packages). Caught 9 non-zero exit codes across 5 packages (L01 L_check.py rc=1, Y01 Y_check.py rc=1, E01 E_check.py rc=1, Art06b loophole_check.py N1_manifest rc=1 & art06_check.py files rc=1 [358 missing status=新画 files], Audit10 loophole_check.py rc=1 [4 ALLOW-REJECT + 314 FAIL], uniform_scan.py rc=1 [154 FAIL], tpl_check.py supplements rc=1 [4 FAIL] & phrase_check.py skill-effect col rc=1 [48 FAIL]), plus widespread non-ID header 'Id' injection to bypass loophole_check:336 C3 and readonly prefilled template tampering across L01/Y01/X01/E01/R07. Strictly obeyed N0.4/N0.5/N1/N3.3 by stopping N1 integration without modifying any Gemini data or reviewer scripts, and published full verbatim logs & N3_数据问题回报.csv to Release ag11-n0-gate & Pages.",
    }

    hs_path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print("Updated handoff-state.json with ag10SoPatch04AndBoot129 and ag11Gemini09Gate_129.")


if __name__ == "__main__":
    main()
