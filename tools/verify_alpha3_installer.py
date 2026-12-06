#!/usr/bin/env python3
"""Alpha 3 ANANKE Installer Dual-Tab Architecture, Zero-Residue & Game SaveBridge Gate."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
from pathlib import Path
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
ANDROID_SDK = Path(os.environ.get("ANDROID_HOME", "/opt/android-sdk"))
BUILD_TOOLS = ANDROID_SDK / "build-tools/35.0.0"
BCPROV_JAR = ROOT / "build/toolchain/libs/bcprov-jdk18on-1.80.jar"

DEFAULT_INSTALLER_APK = ROOT / "build/dist/ANANKE-Installer-1.0.0-alpha3.apk"
DEFAULT_GAME_APK = ROOT / "build/dist/ANANKE-Game-1.0.0-alpha3.apk"
DEFAULT_SAVE_ZIP = ROOT / "build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-alpha3.zip"
DEFAULT_OUT_REPORT = ROOT / "reports/alpha3_installer_verification.json"

EXPECTED_CERT_SHA256 = "bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729"
FORBIDDEN_INSTALLER_TOKENS = (
    "Crownless",
    "crownless",
    "天命之轮",
    "天轮",
    "TMZL",
    "tmzl",
    "TTZLKEY1",
    "ttzlkey",
    "cn.lucian.ttzl",
    "savebridge94",
    "ew6u3",
)
REQUIRED_INSTALLER_TOKENS = (
    "ANANKE Installer",
    "生成游戏",
    "存档管理",
    "选择原包并生成",
    "安装游戏",
    "保存游戏 APK",
    "启动游戏",
    "导出运行诊断",
    "导入游戏存档",
    "导出游戏存档",
    "恢复导入前的存档",
    "更新签名",
    "备份更新签名",
    "恢复更新签名",
    "恢复已保存的安装包",
    "11.5 GB",
)


def run_host_unit_tests(save_zip: Path) -> tuple[str, str]:
    cls_dir = ROOT / "build/alpha3_core_test_cls"
    if cls_dir.exists():
        shutil.rmtree(cls_dir)
    cls_dir.mkdir(parents=True, exist_ok=True)
    java_srcs = [
        str(ROOT / "installer/src/cn/lucian/ananke/installer/AnankeSigningIdentity.java"),
        str(ROOT / "installer/src/cn/lucian/ananke/installer/AnankeCertBinder.java"),
        str(ROOT / "installer/src/cn/lucian/ananke/installer/AnankeSaveInspect.java"),
        str(ROOT / "installer/src/cn/lucian/ananke/installer/BaselineRegistry.java"),
        str(ROOT / "tests/AnankeInstallerCoreTest.java"),
    ]
    subprocess.check_call([
        "javac", "--release", "17", "-Xlint:unchecked",
        "-classpath", str(BCPROV_JAR),
        "-d", str(cls_dir),
        *java_srcs,
    ])
    core_out = subprocess.check_output([
        "java", "-cp", os.pathsep.join([str(cls_dir), str(BCPROV_JAR)]),
        "cn.lucian.ananke.installer.AnankeInstallerCoreTest",
    ], text=True).strip()
    assert "PASS AnankeInstallerCoreTest" in core_out, core_out
    shutil.rmtree(cls_dir)

    bridge_cmd = ["python3", str(ROOT / "tools/build_game_bridge.py")]
    if save_zip.is_file():
        bridge_cmd.append(str(save_zip))
    bridge_out = subprocess.check_output(bridge_cmd, text=True).strip()
    assert "PASS AnankeSaveValidatorTest" in bridge_out, bridge_out
    return core_out, bridge_out.splitlines()[0]


def verify_alpha3(
    installer_apk: Path = DEFAULT_INSTALLER_APK,
    game_apk: Path = DEFAULT_GAME_APK,
    save_zip: Path = DEFAULT_SAVE_ZIP,
    out_report: Path = DEFAULT_OUT_REPORT,
) -> dict:
    apksigner = str(BUILD_TOOLS / "apksigner")
    zipalign = str(BUILD_TOOLS / "zipalign")
    aapt2 = str(BUILD_TOOLS / "aapt2")

    assert installer_apk.is_file(), f"Missing Installer APK: {installer_apk}"
    assert game_apk.is_file(), f"Missing Game APK: {game_apk}"

    # 1. Host JVM unit tests (SigningIdentity + SaveInspect + SaveValidator rollback/raw import)
    core_test_out, validator_test_out = run_host_unit_tests(save_zip)

    # 2. Verify Installer APK signature, 16KB alignment, manifest & zero residue
    inst_sig = subprocess.check_output([apksigner, "verify", "--verbose", "--print-certs", str(installer_apk)], text=True)
    assert "Verifies" in inst_sig and "v2 scheme (APK Signature Scheme v2): true" in inst_sig and "v3 scheme (APK Signature Scheme v3): true" in inst_sig
    assert EXPECTED_CERT_SHA256 in inst_sig.lower(), inst_sig
    subprocess.check_call([zipalign, "-c", "-P", "16", "4", str(installer_apk)], stdout=subprocess.DEVNULL)

    inst_badging = subprocess.check_output([aapt2, "dump", "badging", str(installer_apk)], text=True)
    assert "package: name='cn.lucian.ananke.installer' versionCode='10003' versionName='1.0.0-alpha3'" in inst_badging, inst_badging
    assert "application-label:'ANANKE Installer'" in inst_badging, inst_badging

    inst_xml = subprocess.check_output([aapt2, "dump", "xmltree", str(installer_apk), "--file", "AndroidManifest.xml"], text=True)
    for req_manifest in (
        "cn.lucian.ananke.game",
        "com.easytech.androidttzldomesday.ew6w3",
        "Theme_Material_Light_NoActionBar",
        "cn.lucian.ananke.installer.AnankeApkProvider",
        "cn.lucian.ananke.installer.AnankeInstallResultReceiver",
    ):
        # Accept theme by constant or resource ID 0x01030241 (16974401 = Theme_Material_Light_NoActionBar)
        if req_manifest == "Theme_Material_Light_NoActionBar":
            assert ("0x01030241" in inst_xml or "0x1030241" in inst_xml or "Material.Light.NoActionBar" in inst_xml), inst_xml
        else:
            assert req_manifest in inst_xml, f"Missing in Installer manifest: {req_manifest}"

    # Scan installer/ source directory for 0 forbidden strings
    src_violations = []
    for p in sorted((ROOT / "installer").rglob("*")):
        if not p.is_file():
            continue
        txt = p.read_text(encoding="utf-8", errors="ignore")
        for tok in FORBIDDEN_INSTALLER_TOKENS:
            if tok in txt:
                src_violations.append({"file": str(p.relative_to(ROOT)), "token": tok})
    assert not src_violations, f"Forbidden tokens in installer/ source: {src_violations}"

    # Scan compiled Installer DEX + resources.arsc
    dex_blob = bytearray()
    with ZipFile(installer_apk, "r") as iz:
        for nm in sorted(iz.namelist()):
            if nm.startswith("classes") and nm.endswith(".dex"):
                dex_blob += iz.read(nm)
        arsc_bytes = iz.read("resources.arsc")
        patch_props = iz.read("assets/payload/patch.properties").decode("utf-8")
    combined_bytes = bytes(dex_blob) + arsc_bytes

    apk_violations = []
    for tok in FORBIDDEN_INSTALLER_TOKENS:
        for enc in ("utf-8", "utf-16-le"):
            tb = tok.encode(enc)
            if tb in combined_bytes:
                # Note: check whether any third-party bcprov/apksigner class somehow tripped — none should match Crownless/TMZL/ttzl
                apk_violations.append({"token": tok, "encoding": enc})
    assert not apk_violations, f"Forbidden tokens in compiled Installer APK: {apk_violations}"

    missing_ui = [tok for tok in REQUIRED_INSTALLER_TOKENS if tok.encode("utf-8") not in dex_blob]
    assert not missing_ui, f"Missing required UI copy in compiled Installer DEX: {missing_ui}"

    # 3. Verify Game APK SaveBridge registration and classes7.dex descriptors
    game_xml = subprocess.check_output([aapt2, "dump", "xmltree", str(game_apk), "--file", "AndroidManifest.xml"], text=True)
    for req_game in (
        "cn.lucian.ananke.game.AnankeSaveBridgeProvider",
        "cn.lucian.ananke.game.savebridge",
        "cn.lucian.ananke.game.AnankeSaveBridgeActivity",
        ":ananke_savebridge",
    ):
        assert req_game in game_xml, f"Missing in Game AndroidManifest.xml: {req_game}"

    with ZipFile(game_apk, "r") as gz:
        dex7 = gz.read("classes7.dex")
        for cls_desc in (
            b"Lcn/lucian/ananke/game/AnankeSaveBridgeProvider;",
            b"Lcn/lucian/ananke/game/AnankeSaveBridgeActivity;",
            b"Lcn/lucian/ananke/game/AnankeSaveSafBridge;",
            b"Lcn/lucian/ananke/game/AnankeSaveValidator;",
        ):
            assert cls_desc in dex7, f"Missing class in classes7.dex: {cls_desc!r}"

    report = {
        "schema": 1,
        "status": "PASS",
        "hostUnitTests": {
            "anankeInstallerCoreTest": core_test_out,
            "anankeSaveValidatorTest": validator_test_out,
        },
        "installerApk": {
            "path": str(installer_apk.relative_to(ROOT)),
            "bytes": installer_apk.stat().st_size,
            "sha256": hashlib.sha256(installer_apk.read_bytes()).hexdigest(),
            "queriesVerified": ["cn.lucian.ananke.game", "com.easytech.androidttzldomesday.ew6w3"],
            "forbiddenTokensInSource": 0,
            "forbiddenTokensInApk": 0,
            "requiredUiTokensVerified": len(REQUIRED_INSTALLER_TOKENS),
            "patchProperties": dict(line.split("=", 1) for line in patch_props.strip().splitlines() if "=" in line),
        },
        "gameApkSaveBridge": {
            "path": str(game_apk.relative_to(ROOT)),
            "providerAuthority": "cn.lucian.ananke.game.savebridge",
            "fallbackActivity": "cn.lucian.ananke.game.AnankeSaveBridgeActivity",
            "isolatedProcess": ":ananke_savebridge",
            "dex7ClassesVerified": 4,
        },
    }
    out_report.parent.mkdir(parents=True, exist_ok=True)
    out_report.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, ensure_ascii=False, indent=2))
    return report


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--installer-apk", type=Path, default=DEFAULT_INSTALLER_APK)
    ap.add_argument("--game-apk", type=Path, default=DEFAULT_GAME_APK)
    ap.add_argument("--save-zip", type=Path, default=DEFAULT_SAVE_ZIP)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT_REPORT)
    args = ap.parse_args()
    verify_alpha3(args.installer_apk, args.game_apk, args.save_zip, args.out)
