#!/usr/bin/env python3
"""AG10 N0.9.1: Run `aapt dump badging` and `apksigner verify --print-certs -v` on target APKs,
save verbatim outputs to `reports/aapt_badging.txt` and `reports/apksigner_out.txt`, and extract
package name, versionCode, versionName, v1/v2/v3 verification booleans, and certificate SHA-256
strictly from the verbatim tool outputs (zero hand-written signing claims).
"""
from __future__ import annotations

import argparse
import hashlib
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ANDROID_HOME = Path(os.environ.get("ANDROID_HOME", "/opt/android-sdk"))
BUILD_TOOLS = ANDROID_HOME / "build-tools" / "35.0.0"
AAPT = BUILD_TOOLS / "aapt"
APKSIGNER = BUILD_TOOLS / "apksigner"
EXPECTED_CERT_SHA256 = "bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729"


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def parse_aapt_badging(raw: str) -> dict[str, str]:
    m = re.search(
        r"^package:\s+name='([^']*)'\s+versionCode='([^']*)'\s+versionName='([^']*)'",
        raw,
        re.MULTILINE,
    )
    if not m:
        raise ValueError("Failed to parse package/versionCode/versionName from `aapt dump badging` output")
    sdk = re.search(r"^sdkVersion:'([^']*)'", raw, re.MULTILINE)
    tsdk = re.search(r"^targetSdkVersion:'([^']*)'", raw, re.MULTILINE)
    label = re.search(r"^application-label:'([^']*)'", raw, re.MULTILINE)
    return {
        "package": m.group(1),
        "versionCode": m.group(2),
        "versionName": m.group(3),
        "sdkVersion": sdk.group(1) if sdk else "",
        "targetSdkVersion": tsdk.group(1) if tsdk else "",
        "applicationLabel": label.group(1) if label else "",
    }


def parse_apksigner_output(raw: str) -> dict[str, object]:
    def flag(pattern: str) -> bool | None:
        m = re.search(pattern, raw, re.MULTILINE)
        if not m:
            return None
        return m.group(1).lower() == "true"

    v1 = flag(r"^Verified using v1 scheme \(JAR signing\):\s*(true|false)")
    v2 = flag(r"^Verified using v2 scheme \(APK Signature Scheme v2\):\s*(true|false)")
    v3 = flag(r"^Verified using v3 scheme \(APK Signature Scheme v3\):\s*(true|false)")
    v31 = flag(r"^Verified using v3\.1 scheme \(APK Signature Scheme v3\.1\):\s*(true|false)")
    v4 = flag(r"^Verified using v4 scheme \(APK Signature Scheme v4\):\s*(true|false)")
    certs = [m.group(1).lower() for m in re.finditer(r"certificate SHA-256 digest:\s*([0-9a-fA-F]{64})", raw)]
    verifies = bool(re.search(r"^Verifies\s*$", raw, re.MULTILINE))
    return {
        "verifies": verifies,
        "v1": v1,
        "v2": v2,
        "v3": v3,
        "v3.1": v31,
        "v4": v4,
        "cert_sha256_list": certs,
    }


def inspect_apk(label: str, apk_path: Path) -> tuple[str, str, dict[str, object]]:
    if not apk_path.is_file():
        raise FileNotFoundError(f"APK not found for {label}: {apk_path}")
    p_aapt = subprocess.run([str(AAPT), "dump", "badging", str(apk_path)], capture_output=True, text=True, check=True)
    p_sig = subprocess.run(
        [str(APKSIGNER), "verify", "--print-certs", "-v", str(apk_path)],
        capture_output=True,
        text=True,
        check=True,
    )
    badging_info = parse_aapt_badging(p_aapt.stdout)
    sig_info = parse_apksigner_output(p_sig.stdout)
    meta = {
        "label": label,
        "file": apk_path.name,
        "bytes": apk_path.stat().st_size,
        "sha256": sha256_file(apk_path),
        **badging_info,
        **sig_info,
    }
    return p_aapt.stdout, p_sig.stdout, meta


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--apk", action="append", required=True, help="label=path/to/file.apk")
    ap.add_argument("--out-aapt", type=Path, default=ROOT / "reports/aapt_badging.txt")
    ap.add_argument("--out-apksigner", type=Path, default=ROOT / "reports/apksigner_out.txt")
    ap.add_argument("--out-summary", type=Path, default=ROOT / "reports/apk_signing_extracted.txt")
    ap.add_argument("--require-v1", action="store_true", help="Assert v1=true in addition to v2=true and v3=true")
    ap.add_argument("--expect-cert", default=EXPECTED_CERT_SHA256)
    args = ap.parse_args()

    aapt_blocks: list[str] = []
    sig_blocks: list[str] = []
    summary_lines: list[str] = [
        "=== AG10 N0.9.1: AUTOMATED EXTRACTION FROM VERBATIM aapt & apksigner OUTPUTS ===",
    ]
    fails = 0

    for item in args.apk:
        if "=" in item:
            label, raw_p = item.split("=", 1)
        else:
            raw_p = item
            label = Path(raw_p).stem
        apk_path = Path(raw_p).resolve()
        aapt_out, sig_out, meta = inspect_apk(label, apk_path)
        header = f"===== [{label}] {apk_path.name} ({meta['bytes']} B, sha256={meta['sha256']}) ====="
        aapt_blocks.append(header + "\n" + aapt_out.rstrip() + "\n")
        sig_blocks.append(header + "\n" + sig_out.rstrip() + "\n")

        certs = meta["cert_sha256_list"]
        cert_ok = bool(certs) and all(c == args.expect_cert.lower() for c in certs)
        v_ok = bool(meta["verifies"]) and (meta["v2"] is True) and (meta["v3"] is True)
        if args.require_v1:
            v_ok = v_ok and (meta["v1"] is True)
        ok = cert_ok and v_ok
        if not ok:
            fails += 1

        summary_lines.append(
            f"[{'PASS' if ok else 'FAIL'}] {label}: file={meta['file']} | bytes={meta['bytes']} | "
            f"sha256={meta['sha256']} | package={meta['package']} | versionCode={meta['versionCode']} | "
            f"versionName={meta['versionName']} | label={meta['applicationLabel']} | "
            f"v1={meta['v1']} | v2={meta['v2']} | v3={meta['v3']} | certs={certs}"
        )

    args.out_aapt.parent.mkdir(parents=True, exist_ok=True)
    args.out_apksigner.parent.mkdir(parents=True, exist_ok=True)
    args.out_summary.parent.mkdir(parents=True, exist_ok=True)
    args.out_aapt.write_text("\n".join(aapt_blocks), encoding="utf-8")
    args.out_apksigner.write_text("\n".join(sig_blocks), encoding="utf-8")
    summary_lines.append(f"TOTAL_APKS={len(args.apk)} FAILS={fails}")
    args.out_summary.write_text("\n".join(summary_lines) + "\n", encoding="utf-8")
    print("\n".join(summary_lines))
    return 1 if fails else 0


if __name__ == "__main__":
    raise SystemExit(main())
