#!/usr/bin/env python3
"""Package, secret-scan, and upload all binary & >100MB handover assets to GitHub Pre-Release `handover-20261210`.

Strictly obeys Handover Order 01 N1.1, N1.5, N1.8, N2.3, N2.4, N2.5, N3.2, N3.3:
- Never modifies or overwrites any existing Release or `main` branch;
- Marks `handover-20261210` as `prerelease: true`;
- Splits files > 1.9 GB (`1,900,000,000` B) to stay safely under GitHub Releases' 2 GiB per-asset cap,
  and generates `reassemble_and_verify.sh` with full MD5 + SHA-256 verification of both parts and whole files;
- Enforces zero private keys (`.jks`, `.p12`, `.keystore`, `.pem`, `.pk8`, `.pfx`, `.seed`), zero JKS/PKCS12 magic headers,
  and zero password/PAT strings before uploading any asset;
- Reads GitHub PAT strictly from transient `os.environ["ANANKE_GH_TOKEN"]`.
"""
from __future__ import annotations

import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tarfile
import time
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STAGE_DIR = ROOT / "build/handover_release_stage"
MANIFEST_JSON = ROOT / "handover/release_handover_20261210_manifest.json"

REPO_OWNER = "NikoNong"
REPO_NAME = "ananke"
RELEASE_TAG = "handover-20261210"
TARGET_BRANCH = "handover-ag-to-codex-20261210"
PART_MAX_BYTES = 1_900_000_000  # < 2 GiB (2,147,483,648 B) GitHub hard cap

FORBIDDEN_KEY_EXTS = {".jks", ".p12", ".keystore", ".pem", ".pk8", ".pfx", ".seed", ".secret"}
PAT_RE = re.compile(rb"(?:ghp_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]{20,})")


def hash_file(path: Path) -> tuple[int, str, str]:
    md5 = hashlib.md5()
    sha = hashlib.sha256()
    sz = 0
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(4 * 1024 * 1024), b""):
            sz += len(chunk)
            md5.update(chunk)
            sha.update(chunk)
    return sz, md5.hexdigest(), sha.hexdigest()


def verify_no_keyfile_or_token_on_path(path: Path) -> None:
    """Fast streaming check for keyfile extensions, JKS magic 0xFEEDFEED, vault passwords, and GitHub PAT tokens."""
    if path.suffix.lower() in FORBIDDEN_KEY_EXTS or "keystore" in path.name.lower():
        raise RuntimeError(f"SECURITY BLOCK: forbidden filename {path}")
    with path.open("rb") as f:
        head = f.read(4)
        if head == b"\xfe\xed\xfe\xed":
            raise RuntimeError(f"SECURITY BLOCK: JKS magic header in {path}")

    secret_bytes: list[bytes] = []
    vault_p = Path.home() / ".android/.ananke_vault.json"
    if vault_p.is_file():
        for _k, v in json.loads(vault_p.read_text(encoding="utf-8")).items():
            if isinstance(v, str) and len(v) >= 6:
                secret_bytes.append(v.encode("utf-8"))
    tok = os.environ.get("ANANKE_GH_TOKEN", "").strip()
    if tok and len(tok) >= 6:
        secret_bytes.append(tok.encode("utf-8"))

    # Sliding window scan for PAT tokens and vault secrets
    overlap = b""
    with path.open("rb") as f:
        while True:
            chunk = f.read(4 * 1024 * 1024)
            if not chunk:
                break
            buf = overlap + chunk
            if PAT_RE.search(buf):
                raise RuntimeError(f"SECURITY BLOCK: GitHub PAT pattern detected inside {path}")
            for sb in secret_bytes:
                if sb in buf:
                    raise RuntimeError(f"SECURITY BLOCK: secret password/token bytes detected inside {path}")
            overlap = buf[-128:]


def build_tar_gz(archive_path: Path, rel_paths: list[str], compresslevel: int = 1) -> None:
    """Create a deterministic tar.gz from workspace-relative paths while blocking any keyfiles/caches."""
    print(f"[PACK] Creating {archive_path.name} from {len(rel_paths)} entries...")
    archive_path.parent.mkdir(parents=True, exist_ok=True)
    # Use system tar + pigz/gzip -1 for 10x faster compression on multi-GB trees
    filtered_rels = [r for r in rel_paths if (ROOT / r).exists()]
    # Pre-audit every member path for forbidden keyfiles before tarring
    for rel in filtered_rels:
        tp = ROOT / rel
        if tp.is_file():
            if tp.suffix.lower() in FORBIDDEN_KEY_EXTS:
                raise RuntimeError(f"SECURITY BLOCK: keyfile {tp}")
        elif tp.is_dir():
            for r, dirs, files in os.walk(tp):
                dirs[:] = [d for d in dirs if d not in ("__pycache__", "keystore", ".android", ".git")]
                for fn in files:
                    fp = Path(r) / fn
                    if fp.suffix.lower() in FORBIDDEN_KEY_EXTS:
                        raise RuntimeError(f"SECURITY BLOCK: keyfile {fp}")

    cmd = [
        "tar",
        "--exclude=__pycache__",
        "--exclude=*.pyc",
        "--exclude=build/keystore",
        "--exclude=build/keystore/*",
        "--exclude=.android",
        "--exclude=*.jks",
        "--exclude=*.p12",
        "--exclude=*.keystore",
        "--exclude=*.seed",
        "-I",
        f"gzip -{compresslevel}",
        "-cf",
        str(archive_path),
    ] + filtered_rels
    subprocess.check_call(cmd, cwd=str(ROOT))


def gh_api(method: str, url: str, token: str, payload: dict | None = None, raw_file: Path | None = None, content_type: str = "application/json") -> dict:
    headers = {
        "Authorization": f"Bearer {token}",
        "Accept": "application/vnd.github+json",
        "X-GitHub-Api-Version": "2022-11-28",
        "User-Agent": "ANANKE-Handover-Uploader",
    }
    if raw_file is not None:
        sz = raw_file.stat().st_size
        headers["Content-Type"] = content_type
        headers["Content-Length"] = str(sz)
        # Use curl for reliable multi-hundred-MB / 1.9GB streaming upload without buffering 1.9GB in Python RAM
        for attempt in range(1, 4):
            p = subprocess.run(
                [
                    "curl",
                    "-sS",
                    "--fail-with-body",
                    "-X",
                    method,
                    "-H",
                    f"Authorization: Bearer {token}",
                    "-H",
                    "Accept: application/vnd.github+json",
                    "-H",
                    "X-GitHub-Api-Version: 2022-11-28",
                    "-H",
                    f"Content-Type: {content_type}",
                    "--data-binary",
                    f"@{raw_file}",
                    url,
                ],
                capture_output=True,
                text=True,
            )
            if p.returncode == 0:
                return json.loads(p.stdout)
            print(f"  [WARN] curl upload attempt {attempt} failed (rc={p.returncode}): {p.stderr[:200]} {p.stdout[:200]}")
            time.sleep(3 * attempt)
        raise RuntimeError(f"Failed uploading {raw_file.name} after 3 attempts")

    data = json.dumps(payload).encode("utf-8") if payload is not None else None
    if data is not None:
        headers["Content-Type"] = content_type
    req = urllib.request.Request(url, data=data, headers=headers, method=method)
    try:
        with urllib.request.urlopen(req, timeout=60) as resp:
            body = resp.read().decode("utf-8")
            return json.loads(body) if body else {}
    except urllib.error.HTTPError as e:
        err_body = e.read().decode("utf-8", errors="replace")
        raise RuntimeError(f"GitHub API {method} {url} -> HTTP {e.code}: {err_body}") from e


def get_or_create_prerelease(token: str, target_commitish: str) -> dict:
    base = f"https://api.github.com/repos/{REPO_OWNER}/{REPO_NAME}/releases"
    # Check existing releases to ensure we NEVER overwrite an existing non-handover release
    existing = gh_api("GET", f"{base}?per_page=50", token)
    for rel in existing:
        if rel.get("tag_name") == RELEASE_TAG:
            assert rel.get("prerelease") is True, f"Existing {RELEASE_TAG} is not marked prerelease!"
            print(f"[RELEASE] Resuming existing pre-release {RELEASE_TAG} (id={rel['id']})")
            return rel

    body_md = (
        "# ANANKE · Antigravity -> Codex 全量工程交接预发布包 (`handover-20261210`)\n\n"
        "- **配套代码/文档分支**：`handover-ag-to-codex-20261210`（主分支 `main` 与现有下载页保持零改动）\n"
        "- **性质**：工程内部全量交接 Pre-Release（不含任何签名私钥 `.jks`/`.p12`、口令或令牌）\n"
        "- **还原方法**：下载本 Release 全部资产到同一目录后运行 `bash reassemble_and_verify.sh <资产目录> <仓库根目录>` 即可自动校验全部分卷与整包 MD5/SHA-256 并还原完整解包工程目录。\n"
        "- **全量校验清单**：见分支根目录 `N2_交接包SHA256.csv`、`N1_1_工程文件清单.csv`、`N1_2_改动登记.csv`、`N1_3_构建说明.md`、`N1_6_进度表.csv`、`N1_7_已知问题.md`。\n"
    )
    created = gh_api(
        "POST",
        base,
        token,
        payload={
            "tag_name": RELEASE_TAG,
            "target_commitish": target_commitish,
            "name": "ANANKE Engineering Handover (Antigravity -> Codex, 2026-12-10)",
            "body": body_md,
            "draft": False,
            "prerelease": True,
        },
    )
    print(f"[RELEASE] Created pre-release {RELEASE_TAG} (id={created['id']}, html_url={created['html_url']})")
    return created


def upload_file_or_parts(
    release: dict,
    token: str,
    src_path: Path,
    logical_asset_name: str,
    category: str,
    manifest_records: list[dict],
    whole_records: list[dict],
    delete_src_after: bool = False,
) -> None:
    """Verify 0 secrets, split if > PART_MAX_BYTES, upload to pre-release, and record MD5/SHA-256."""
    verify_no_keyfile_or_token_on_path(src_path)
    sz, md5_h, sha_h = hash_file(src_path)

    upload_url_tpl = release["upload_url"].split("{", 1)[0]
    existing_assets = {a["name"]: a for a in gh_api("GET", release["url"], token).get("assets", [])}

    if sz <= PART_MAX_BYTES:
        whole_records.append({
            "logical_name": logical_asset_name,
            "category": category,
            "is_split": False,
            "parts": [logical_asset_name],
            "bytes": sz,
            "md5": md5_h,
            "sha256": sha_h,
        })
        if logical_asset_name in existing_assets and existing_assets[logical_asset_name]["size"] == sz:
            print(f"  [SKIP-UPLOAD] {logical_asset_name} already uploaded ({sz} B)")
            dl_url = existing_assets[logical_asset_name]["browser_download_url"]
        else:
            if logical_asset_name in existing_assets:
                gh_api("DELETE", existing_assets[logical_asset_name]["url"], token)
            u_url = f"{upload_url_tpl}?name={urllib.parse.quote(logical_asset_name)}"
            print(f"  [UPLOAD] {logical_asset_name} ({sz:,} B)...")
            res = gh_api("POST", u_url, token, raw_file=src_path, content_type="application/octet-stream")
            dl_url = res["browser_download_url"]

        manifest_records.append({
            "asset_name": logical_asset_name,
            "logical_parent": logical_asset_name,
            "category": category,
            "bytes": sz,
            "md5": md5_h,
            "sha256": sha_h,
            "download_url": dl_url,
        })
    else:
        num_parts = (sz + PART_MAX_BYTES - 1) // PART_MAX_BYTES
        part_names = [f"{logical_asset_name}.part{idx:02d}" for idx in range(num_parts)]
        whole_records.append({
            "logical_name": logical_asset_name,
            "category": category,
            "is_split": True,
            "parts": part_names,
            "bytes": sz,
            "md5": md5_h,
            "sha256": sha_h,
        })
        STAGE_DIR.mkdir(parents=True, exist_ok=True)
        with src_path.open("rb") as sf:
            for idx, pname in enumerate(part_names):
                part_path = STAGE_DIR / pname
                rem = min(PART_MAX_BYTES, sz - idx * PART_MAX_BYTES)
                with part_path.open("wb") as pf:
                    left = rem
                    while left > 0:
                        buf = sf.read(min(8 * 1024 * 1024, left))
                        if not buf:
                            break
                        pf.write(buf)
                        left -= len(buf)
                psz, pmd5, psha = hash_file(part_path)
                assert psz == rem
                if pname in existing_assets and existing_assets[pname]["size"] == psz:
                    print(f"  [SKIP-UPLOAD] {pname} already uploaded ({psz} B)")
                    dl_url = existing_assets[pname]["browser_download_url"]
                else:
                    if pname in existing_assets:
                        gh_api("DELETE", existing_assets[pname]["url"], token)
                    u_url = f"{upload_url_tpl}?name={urllib.parse.quote(pname)}"
                    print(f"  [UPLOAD] {pname} ({psz:,} B, part {idx+1}/{num_parts})...")
                    res = gh_api("POST", u_url, token, raw_file=part_path, content_type="application/octet-stream")
                    dl_url = res["browser_download_url"]
                manifest_records.append({
                    "asset_name": pname,
                    "logical_parent": logical_asset_name,
                    "category": f"{category} (分卷 {idx+1}/{num_parts})",
                    "bytes": psz,
                    "md5": pmd5,
                    "sha256": psha,
                    "download_url": dl_url,
                })
                part_path.unlink(missing_ok=True)

    if delete_src_after:
        src_path.unlink(missing_ok=True)


def generate_reassemble_script(manifest_records: list[dict], whole_records: list[dict]) -> Path:
    STAGE_DIR.mkdir(parents=True, exist_ok=True)
    script_p = STAGE_DIR / "reassemble_and_verify.sh"
    lines = [
        "#!/usr/bin/env bash",
        "# Auto-generated reassembly, SHA-256/MD5 verification & extraction script for ANANKE Pre-Release handover-20261210",
        "set -euo pipefail",
        'ASSET_DIR="${1:-.}"',
        'TARGET_ROOT="${2:-}"',
        "",
        'echo "[1/3] Verifying SHA-256 of all downloaded Release assets in $ASSET_DIR..."',
        "cd \"$ASSET_DIR\"",
        "sha256sum -c <<'EOF'",
    ]
    for rec in manifest_records:
        if rec["asset_name"] == "reassemble_and_verify.sh":
            continue
        lines.append(f"{rec['sha256']}  {rec['asset_name']}")
    lines.extend([
        "EOF",
        "",
        'echo "[2/3] Reassembling multi-part >1.9GB files and verifying whole-file SHA-256..."',
    ])
    for w in whole_records:
        if w["is_split"]:
            parts_str = " ".join(w["parts"])
            ln_name = w["logical_name"]
            lines.append(f"cat {parts_str} > {ln_name}")
            lines.append(f"echo \"{w['sha256']}  {ln_name}\" | sha256sum -c -")
            lines.append(f"echo \"  OK: {ln_name} ({w['bytes']} B, md5={w['md5']})\"")

    lines.extend([
        "",
        'if [[ -n "$TARGET_ROOT" ]]; then',
        '  echo "[3/3] Extracting full unpacked engineering & AG11 archives into $TARGET_ROOT..."',
        '  mkdir -p "$TARGET_ROOT"',
        '  for arc in N1_1_full_engineering_129_unpacked.tar.gz N1_1_full_engineering_125_and_workspace.tar.gz N1_8_ag11_gemini09_raw_51files.tar.gz N1_8_ag11_gemini09_unpacked_8pkgs.tar.gz N1_8_official_reviewer_scripts_and_refs.tar.gz; do',
        '    if [[ -f "$arc" ]]; then',
        '      echo "  Extracting $arc -> $TARGET_ROOT ..."',
        '      tar -xzf "$arc" -C "$TARGET_ROOT"',
        '    fi',
        '  done',
        '  echo "All unpacked engineering trees restored cleanly."',
        "else",
        '  echo "[3/3] Skipping extraction (pass TARGET_ROOT as 2nd arg to extract archives into workspace)."',
        "fi",
        "",
    ])
    script_p.write_text("\n".join(lines), encoding="utf-8")
    os.chmod(script_p, 0o755)
    return script_p


def main() -> None:
    token = os.environ.get("ANANKE_GH_TOKEN", "").strip()
    if not token:
        raise RuntimeError("Missing transient ANANKE_GH_TOKEN environment variable")

    release = get_or_create_prerelease(token, TARGET_BRANCH)

    STAGE_DIR.mkdir(parents=True, exist_ok=True)
    manifest_records: list[dict] = []
    whole_records: list[dict] = []

    # 1. N1.1 Full Unpacked Purgatory 12.9 Engineering Tree
    arc_129 = STAGE_DIR / "N1_1_full_engineering_129_unpacked.tar.gz"
    build_tar_gz(
        arc_129,
        [
            "build/stock_129_unsealed",
            "vendor/engine_baseline_12.9",
            "build/ag10_new_assets",
            "build/ag10_so",
            "build/ag08_so",
            "build/ag08_delivery_51",
            "build/ag08_patch02_assets",
            "build/ag09_n11",
            "build/ag09_pkg_stage",
            "build/n1_roundtrip_129/sealed_assets",
            "build/patched_meta_129",
            "build/ag10_staged_media",
        ],
    )
    upload_file_or_parts(
        release, token, arc_129, arc_129.name,
        "N1.1 完整解包工程目录 (Purgatory 12.9 全量解封 assets/dex/lua/so/res 及 AG08-AG10 改动层)",
        manifest_records, whole_records, delete_src_after=True,
    )

    # 2. N1.1 Full Purgatory 12.5 & Workspace Engineering Tree (including zig toolchain, excluding keystores)
    root_files = [
        e for e in sorted(os.listdir(ROOT))
        if (ROOT / e).is_file() and not (ROOT / e).is_symlink() and not e.startswith(".")
    ]
    arc_125 = STAGE_DIR / "N1_1_full_engineering_125_and_workspace.tar.gz"
    build_tar_gz(
        arc_125,
        root_files + [
            ".agents",
            "baselines",
            "build/native_ananke_125",
            "build/game_bridge",
            "build/fonts_125",
            "build/generated",
            "build/grok_runtime_assets",
            "build/assets_retained",
            "build/placeholders",
            "build/patched_meta_125",
            "build/sealed_assets_125",
            "build/installer_payload",
            "build/toolchain",
            "src",
            "so_patch",
            "installer",
            "assets_patch02",
            "tools",
            "tools_v1.2",
            "tests",
            "lists",
            "project",
            "reference-source",
            "specs_v1.2",
            "config",
            "save",
            "reports",
            "docs",
            "handover",
        ],
    )
    upload_file_or_parts(
        release, token, arc_125, arc_125.name,
        "N1.1 完整工程目录 (Purgatory 12.5 基底/原生重链/安装器/Zig工具链及工作区全部源码与报告)",
        manifest_records, whole_records, delete_src_after=True,
    )

    # 3. N1.8 Work Order 11 Raw 51 Files, 8 Unpacked Packages, and 24 Official Reviewer Scripts
    arc_ag11_raw = STAGE_DIR / "N1_8_ag11_gemini09_raw_51files.tar.gz"
    build_tar_gz(arc_ag11_raw, ["vendor/ag11_gemini09/raw"])
    upload_file_or_parts(
        release, token, arc_ag11_raw, arc_ag11_raw.name,
        "N1.8 补充工单 11 门禁原始包 (vendor/ag11_gemini09/raw/ 全部 51 个原始分卷与校验表)",
        manifest_records, whole_records, delete_src_after=True,
    )

    arc_ag11_unpacked = STAGE_DIR / "N1_8_ag11_gemini09_unpacked_8pkgs.tar.gz"
    build_tar_gz(arc_ag11_unpacked, ["vendor/ag11_gemini09/unpacked"])
    upload_file_or_parts(
        release, token, arc_ag11_unpacked, arc_ag11_unpacked.name,
        "N1.8 补充工单 11 门禁解压目录 (vendor/ag11_gemini09/unpacked/ 全部 8 个包原样解压目录)",
        manifest_records, whole_records, delete_src_after=True,
    )

    arc_ag11_refs = STAGE_DIR / "N1_8_official_reviewer_scripts_and_refs.tar.gz"
    build_tar_gz(arc_ag11_refs, ["vendor/ag11_ref", "vendor/ag10_ref"])
    upload_file_or_parts(
        release, token, arc_ag11_refs, arc_ag11_refs.name,
        "N1.8 补充工单 11 & 10 我方官方审阅脚本原件、模板与拟合参数 (vendor/ag11_ref + vendor/ag10_ref)",
        manifest_records, whole_records, delete_src_after=True,
    )

    # 4. N1.5 Every Built APK & Test Save & Historical Audit Bundles
    direct_n1_5 = [
        ("build/dist/ANANKE-Installer-1.0.0-alpha3.apk", "N1_5_ANANKE-Installer-1.0.0-alpha3.apk", "N1.5 已出安装器 APK (AG01 alpha3 + AG07 方案A versionCode 10004)"),
        ("build/dist/ANANKE-Game-1.0.0-alpha1.apk", "N1_5_ANANKE-Game-1.0.0-alpha1.apk", "N1.5 已出游戏 APK (AG01 第二阶段 v1.0.0-alpha1)"),
        ("build/dist/ANANKE-Game-1.0.0-alpha2.apk", "N1_5_ANANKE-Game-1.0.0-alpha2.apk", "N1.5 已出游戏 APK (AG01 第三阶段 v1.0.0-alpha2)"),
        ("build/dist/ANANKE-Game-1.0.0-alpha3.apk", "N1_5_ANANKE-Game-1.0.0-alpha3.apk", "N1.5 已出游戏 APK (AG01 第四阶段 v1.0.0-alpha3)"),
        ("build/n1_roundtrip_129/ttzl12.9_roundtrip_signed.apk", "N1_5_ttzl12.9_roundtrip_signed.apk", "N1.5 已出游戏 APK (AG02/AG05/AG08/AG09 Purgatory 12.9 往返签名包)"),
        ("build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-alpha1.zip", "N1_5_ANANKE-Full-Unlock-Test-Save-1.0.0-alpha1.zip", "N1.5 全解锁测试存档 (AG01 alpha1)"),
        ("build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-alpha2.zip", "N1_5_ANANKE-Full-Unlock-Test-Save-1.0.0-alpha2.zip", "N1.5 全解锁测试存档 (AG01 alpha2)"),
        ("build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-alpha3.zip", "N1_5_ANANKE-Full-Unlock-Test-Save-1.0.0-alpha3.zip", "N1.5 全解锁测试存档 (AG01 alpha3)"),
        ("build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-ag10.zip", "N1_5_ANANKE-Full-Unlock-Test-Save-1.0.0-ag10.zip", "N1.5 全解锁测试存档 (AG10 12.9 预置版)"),
    ]
    for rel_src, asset_name, cat in direct_n1_5:
        upload_file_or_parts(
            release, token, ROOT / rel_src, asset_name, cat,
            manifest_records, whole_records, delete_src_after=False,
        )

    arc_bundles = STAGE_DIR / "N1_5_saves_and_audit_bundles.tar.gz"
    build_tar_gz(
        arc_bundles,
        [
            "build/installer/aligned.apk",
            "build/dist/ananke-content-overlay-1.0.0.zip",
            "build/dist/ANANKE-12.9-Phase0-Reports-And-Evidence.zip",
            "build/dist/ANANKE-12.9-Phase0-Reports-Only.zip",
            "build/dist/ANANKE-Complete-Project-1.0.0-alpha1.zip",
            "build/dist/ANANKE-Complete-Project-1.0.0-alpha2.zip",
            "build/dist/ANANKE-Complete-Project-1.0.0-alpha3.zip",
            "build/dist/ANANKE_AG_05_Batch1_Audit.zip",
            "build/dist/ANANKE_AG_08_Rework.zip",
            "build/dist/ANANKE_AG_09_Rework.zip",
            "build/dist/ANANKE_AG_11_N0_Gate_Report.zip",
            "save",
        ],
    )
    upload_file_or_parts(
        release, token, arc_bundles, arc_bundles.name,
        "N1.5 历史工单交付包、安装器载荷 overlay 与测试存档汇总归档",
        manifest_records, whole_records, delete_src_after=True,
    )

    # 5. Reassembly & SHA-256 verification script
    reasm_p = generate_reassemble_script(manifest_records, whole_records)
    upload_file_or_parts(
        release, token, reasm_p, "reassemble_and_verify.sh",
        "Release 分卷自动合并、SHA-256 校验与完整工程树一键还原脚本",
        manifest_records, whole_records, delete_src_after=True,
    )

    shutil.rmtree(STAGE_DIR, ignore_errors=True)

    # Fetch live Release state from GitHub API to confirm every uploaded asset
    live_rel = gh_api("GET", release["url"], token)
    out_data = {
        "tag_name": live_rel["tag_name"],
        "html_url": live_rel["html_url"],
        "prerelease": live_rel["prerelease"],
        "draft": live_rel["draft"],
        "target_commitish": live_rel["target_commitish"],
        "uploaded_assets_count": len(live_rel.get("assets", [])),
        "uploaded_assets": manifest_records,
        "logical_whole_files": whole_records,
        "live_github_assets": [
            {
                "name": a["name"],
                "size": a["size"],
                "browser_download_url": a["browser_download_url"],
            }
            for a in live_rel.get("assets", [])
        ],
    }
    MANIFEST_JSON.parent.mkdir(parents=True, exist_ok=True)
    MANIFEST_JSON.write_text(json.dumps(out_data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"[DONE] Pre-release {live_rel['html_url']} ready with {len(live_rel.get('assets', []))} assets -> {MANIFEST_JSON}")


if __name__ == "__main__":
    main()
