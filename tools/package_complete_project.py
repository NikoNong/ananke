#!/usr/bin/env python3
"""Package ANANKE-Complete-Project-<ver>.zip as an unencrypted archive with zero key files or secrets."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import subprocess
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_OUT_ZIP = ROOT / "build/dist/ANANKE-Complete-Project-1.0.0-alpha3.zip"
STAGE_DIR = ROOT / "build/project_package_stage"
REPORT_OUT = ROOT / "reports/complete_project_package_report.json"

EXCLUDE_TOP = {
    "vendor", "baselines", "build", ".git", ".gemini", ".cache", ".gradle", ".android", "upload",
    ".bashrc", ".profile", ".bash_logout", ".sudo_as_admin_successful", ".config", ".local", ".ssh",
}
FORBIDDEN_KEY_EXTS = (".jks", ".p12", ".keystore", ".pem", ".seed", ".pk8", ".pfx")
SECRET_PATTERNS = (
    re.compile(rb"ghp_[A-Za-z0-9]{20,}"),
    re.compile(rb"github_pat_[A-Za-z0-9_]{20,}"),
    re.compile(rb"resource_ed25519\.seed_raw_bytes"),
)


def scan_no_secrets_or_keys(path: Path) -> None:
    low = path.name.lower()
    if low.endswith(FORBIDDEN_KEY_EXTS):
        raise AssertionError(f"Forbidden key file staged: {path}")
    raw = path.read_bytes()
    if raw[:4] in (b"\xfe\xed\xfe\xed", b"\xce\xce\xce\xce"):
        raise AssertionError(f"Forbidden keystore header detected: {path}")
    for pat in SECRET_PATTERNS:
        if pat.search(raw):
            raise AssertionError(f"Secret token pattern detected in staged file: {path}")


def package_project(out_zip: Path = DEFAULT_OUT_ZIP, report_path: Path = REPORT_OUT) -> dict:
    if STAGE_DIR.exists():
        shutil.rmtree(STAGE_DIR)
    STAGE_DIR.mkdir(parents=True, exist_ok=True)

    copied_files = 0
    for item in sorted(ROOT.iterdir()):
        if item.name in EXCLUDE_TOP or item.is_symlink():
            continue
        dst = STAGE_DIR / item.name
        if item.is_dir():
            for p_sub in sorted(item.rglob("*")):
                if p_sub.is_symlink() or not p_sub.is_file():
                    continue
                rel_parts = p_sub.relative_to(ROOT).parts
                if any(x in ("__pycache__", ".cache", "keystore") for x in rel_parts):
                    continue
                if p_sub.suffix.lower() in (".pyc", ".o", ".elf", ".so") + FORBIDDEN_KEY_EXTS:
                    continue
                out_p = STAGE_DIR / p_sub.relative_to(ROOT)
                out_p.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy2(p_sub, out_p)
                scan_no_secrets_or_keys(out_p)
                copied_files += 1
        elif item.is_file():
            if item.suffix.lower() in FORBIDDEN_KEY_EXTS or item.name == "KEYSTORE_README.txt":
                continue
            shutil.copy2(item, dst)
            scan_no_secrets_or_keys(dst)
            copied_files += 1

    out_zip.parent.mkdir(parents=True, exist_ok=True)
    if out_zip.exists():
        out_zip.unlink()

    subprocess.check_call(
        ["/usr/bin/zip", "-q", "-r", str(out_zip), "."],
        cwd=str(STAGE_DIR),
    )
    subprocess.check_call(["unzip", "-q", "-t", str(out_zip)], stdout=subprocess.DEVNULL)

    with zipfile.ZipFile(out_zip, "r") as zf:
        for info in zf.infolist():
            assert not (info.flag_bits & 0x1), f"Unexpected encrypted entry: {info.filename}"
            assert not info.filename.startswith("keystore/"), f"Forbidden keystore dir: {info.filename}"
            assert info.filename != "KEYSTORE_README.txt", "Forbidden KEYSTORE_README.txt"
            assert not info.filename.lower().endswith(FORBIDDEN_KEY_EXTS), f"Forbidden key ext: {info.filename}"

    shutil.rmtree(STAGE_DIR)

    rep = {
        "schema": 2,
        "status": "PASS",
        "path": str(out_zip.relative_to(ROOT)) if out_zip.is_relative_to(ROOT) else str(out_zip),
        "bytes": out_zip.stat().st_size,
        "sha256": hashlib.sha256(out_zip.read_bytes()).hexdigest(),
        "filesPackaged": copied_files,
        "encrypted": False,
        "containsKeystore": False,
        "secretsScannedZeroHits": True,
    }
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(rep, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(rep, ensure_ascii=False, indent=2))
    return rep


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT_ZIP)
    ap.add_argument("--report", type=Path, default=REPORT_OUT)
    ns = ap.parse_args()
    package_project(out_zip=ns.out, report_path=ns.report)
