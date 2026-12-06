#!/usr/bin/env python3
"""Package ANANKE-Complete-Project-With-Keystore-1.0.0-alpha3.zip encrypted with password '***REMOVED***'."""
from __future__ import annotations

import hashlib
import json
import os
import re
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT_ZIP = ROOT / "build/dist/ANANKE-Complete-Project-With-Keystore-1.0.0-alpha3.zip"
STAGE_DIR = ROOT / "build/project_package_stage"
KEYSTORE_SRC = ROOT / "build/keystore/ananke-dev.jks"
REPORT_OUT = ROOT / "reports/complete_project_package_report.json"

ZIP_PASSWORD = "***REMOVED***"

EXCLUDE_TOP = {
    "vendor", "baselines", "build", ".git", ".gemini", ".cache", ".gradle", ".android",
    ".bashrc", ".profile", ".bash_logout", ".sudo_as_admin_successful", ".config", ".local", ".ssh",
}
SECRET_PATTERNS = (
    re.compile(rb"ghp_[A-Za-z0-9]{20,}"),
    re.compile(rb"resource_ed25519\.seed_raw_bytes"),
)


def scan_no_secrets(path: Path) -> None:
    raw = path.read_bytes()
    for pat in SECRET_PATTERNS:
        if pat.search(raw):
            raise AssertionError(f"Secret leakage detected in staged file: {path}")
    # Also verify raw seed hex or PAT token not present
    if b"ghp_" in raw:
        # Ensure we only permit documented redlines or never literal 36+ char token
        for m in re.finditer(rb"ghp_[A-Za-z0-9_]+", raw):
            if len(m.group(0)) >= 20:
                raise AssertionError(f"GitHub PAT token detected in {path}")


def package_project(out_zip: Path = OUT_ZIP, report_path: Path = REPORT_OUT) -> dict:
    if not KEYSTORE_SRC.is_file():
        raise FileNotFoundError(f"Missing keystore: {KEYSTORE_SRC}")
    if STAGE_DIR.exists():
        shutil.rmtree(STAGE_DIR)
    STAGE_DIR.mkdir(parents=True, exist_ok=True)

    copied_files = 0
    for item in sorted(ROOT.iterdir()):
        if item.name in EXCLUDE_TOP:
            continue
        dst = STAGE_DIR / item.name
        if item.is_dir():
            for p in sorted(item.rglob("*")):
                if p.is_file():
                    rel_parts = p.relative_to(ROOT).parts
                    if any(x in ("__pycache__", ".cache") for x in rel_parts) or p.suffix in (".pyc", ".o", ".elf", ".so"):
                        continue
                    out_p = STAGE_DIR / p.relative_to(ROOT)
                    out_p.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copy2(p, out_p)
                    scan_no_secrets(out_p)
                    copied_files += 1
        elif item.is_file():
            shutil.copy2(item, dst)
            scan_no_secrets(dst)
            copied_files += 1

    # Add keystore & password instructions
    ks_dir = STAGE_DIR / "keystore"
    ks_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(KEYSTORE_SRC, ks_dir / "ananke-dev.jks")
    copied_files += 1

    readme_txt = (
        "ANANKE 完整工程源码与签名密钥说明\n"
        "========================================\n"
        "解压密码: ***REMOVED***\n\n"
        "签名密钥信息:\n"
        "  - 密钥文件: keystore/ananke-dev.jks\n"
        "  - Keystore 密码 (storepass): ***REMOVED***\n"
        "  - Key 别名 (alias): ananke_dev\n"
        "  - Key 密码 (keypass): ***REMOVED***\n\n"
        "说明:\n"
        "  1. 本归档不含云盘原包 (vendor/)、运行时构建缓存 (build/) 与个人凭证。\n"
        "  2. 传入原版 Purgatory 12.5 APK 后即可调用 tools/ 下脚本全量复现构建。\n"
    )
    (STAGE_DIR / "KEYSTORE_README.txt").write_text(readme_txt, encoding="utf-8")
    copied_files += 1

    out_zip.parent.mkdir(parents=True, exist_ok=True)
    if out_zip.exists():
        out_zip.unlink()

    subprocess.check_call(
        ["/usr/bin/zip", "-q", "-r", "-P", ZIP_PASSWORD, str(out_zip), "."],
        cwd=str(STAGE_DIR),
    )

    # Verify password works and wrong password fails
    subprocess.check_call(
        ["unzip", "-q", "-t", "-P", ZIP_PASSWORD, str(out_zip)],
        stdout=subprocess.DEVNULL,
    )
    wrong = subprocess.run(
        ["unzip", "-q", "-t", "-P", "wrongpassword_xyz", str(out_zip)],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    assert wrong.returncode != 0, "Expected unzip to fail with wrong password!"

    shutil.rmtree(STAGE_DIR)

    rep = {
        "schema": 1,
        "status": "PASS",
        "path": str(out_zip.relative_to(ROOT)),
        "bytes": out_zip.stat().st_size,
        "sha256": hashlib.sha256(out_zip.read_bytes()).hexdigest(),
        "filesPackaged": copied_files,
        "passwordVerified": True,
        "wrongPasswordRejected": True,
        "secretsScannedZeroHits": True,
    }
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(rep, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(rep, ensure_ascii=False, indent=2))
    return rep


if __name__ == "__main__":
    package_project()
