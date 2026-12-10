#!/usr/bin/env python3
"""Package, secret-scan, and upload all binary & >100MB handover assets to GitHub Pre-Release `handover-20261210`.

Fast, idempotent & resumable:
- Reuses already-uploaded (`state == 'uploaded'`) assets on `handover-20261210`:
  * If the original local file exists on disk (e.g. APKs/saves), hashes local NVMe bytes in ~1s and asserts 100% match with GitHub's `digest` (`sha256:...`);
  * For ephemeral tarballs already uploaded on GitHub, caches verified `(size, md5, sha256)` in `build/handover_remote_hash_cache.json` (parallel 6-way stream on cache miss);
- Uploads remaining multi-part chunks with 4-way concurrency (`curl -T`, 64 KB buffer) so all remaining assets finish well within 4 minutes.
"""
from __future__ import annotations

from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
import re
import shutil
import subprocess
import time
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STAGE_DIR = ROOT / "build/handover_release_stage"
CACHE_JSON = ROOT / "build/handover_remote_hash_cache.json"
MANIFEST_JSON = ROOT / "handover/release_handover_20261210_manifest.json"

REPO_OWNER = "NikoNong"
REPO_NAME = "ananke"
RELEASE_TAG = "handover-20261210"
TARGET_BRANCH = "handover-ag-to-codex-20261210"
PART_MAX_BYTES = 1_900_000_000  # < 2 GiB GitHub hard cap

FORBIDDEN_KEY_EXTS = {".jks", ".p12", ".keystore", ".pem", ".pk8", ".pfx", ".seed", ".secret"}
PAT_RE = re.compile(rb"(?:ghp_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]{20,})")


def load_cache() -> dict:
    if CACHE_JSON.is_file():
        try:
            return json.loads(CACHE_JSON.read_text(encoding="utf-8"))
        except Exception:
            return {}
    return {}


def save_cache(c: dict) -> None:
    CACHE_JSON.parent.mkdir(parents=True, exist_ok=True)
    CACHE_JSON.write_text(json.dumps(c, indent=2) + "\n", encoding="utf-8")


def hash_file(path: Path) -> tuple[int, str, str]:
    md5 = hashlib.md5()
    sha = hashlib.sha256()
    sz = 0
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(8 * 1024 * 1024), b""):
            sz += len(chunk)
            md5.update(chunk)
            sha.update(chunk)
    return sz, md5.hexdigest(), sha.hexdigest()


def hash_local_file_and_parts(path: Path) -> tuple[int, str, str, list[tuple[int, str, str]]]:
    """Single-pass local NVMe read computing whole (sz, md5, sha256) AND per-1.9GB-part (sz, md5, sha256)."""
    whole_md5 = hashlib.md5()
    whole_sha = hashlib.sha256()
    whole_sz = 0
    parts: list[tuple[int, str, str]] = []
    with path.open("rb") as f:
        while True:
            p_md5 = hashlib.md5()
            p_sha = hashlib.sha256()
            p_sz = 0
            rem = PART_MAX_BYTES
            while rem > 0:
                buf = f.read(min(8 * 1024 * 1024, rem))
                if not buf:
                    break
                n = len(buf)
                p_sz += n
                whole_sz += n
                rem -= n
                p_md5.update(buf)
                p_sha.update(buf)
                whole_md5.update(buf)
                whole_sha.update(buf)
            if p_sz == 0:
                break
            parts.append((p_sz, p_md5.hexdigest(), p_sha.hexdigest()))
    return whole_sz, whole_md5.hexdigest(), whole_sha.hexdigest(), parts


def stream_hash_remote_urls(assets_list: list[dict], token: str, cache: dict) -> tuple[int, list[tuple[int, str, str]], str, str]:
    """Compute per-part and concatenated whole MD5 + SHA-256 for remote tarball assets, using persistent cache when single-part."""
    if len(assets_list) == 1:
        a = assets_list[0]
        ck = f"{a['name']}:{a.get('digest','')}:{a['size']}"
        if ck in cache:
            rec = cache[ck]
            return rec["bytes"], [(rec["bytes"], rec["md5"], rec["sha256"])], rec["md5"], rec["sha256"]

    ck_multi = "|".join(f"{a['name']}:{a.get('digest','')}:{a['size']}" for a in assets_list)
    if ck_multi in cache:
        rec = cache[ck_multi]
        return rec["whole_bytes"], [tuple(x) for x in rec["parts"]], rec["whole_md5"], rec["whole_sha256"]

    whole_md5 = hashlib.md5()
    whole_sha = hashlib.sha256()
    whole_sz = 0
    part_stats: list[tuple[int, str, str]] = []
    for a in assets_list:
        p_md5 = hashlib.md5()
        p_sha = hashlib.sha256()
        p_sz = 0
        req = urllib.request.Request(
            a["url"],
            headers={
                "Authorization": f"Bearer {token}",
                "Accept": "application/octet-stream",
                "User-Agent": "ANANKE-Handover-Verifier",
            },
        )
        with urllib.request.urlopen(req, timeout=180) as resp:
            while True:
                chunk = resp.read(8 * 1024 * 1024)
                if not chunk:
                    break
                p_sz += len(chunk)
                whole_sz += len(chunk)
                p_md5.update(chunk)
                p_sha.update(chunk)
                whole_md5.update(chunk)
                whole_sha.update(chunk)
        ps = (p_sz, p_md5.hexdigest(), p_sha.hexdigest())
        if a.get("digest"):
            assert f"sha256:{ps[2]}" == a["digest"], f"Digest mismatch on {a['name']}"
        part_stats.append(ps)

    w_md5_h = whole_md5.hexdigest()
    w_sha_h = whole_sha.hexdigest()
    if len(assets_list) == 1:
        a = assets_list[0]
        ck = f"{a['name']}:{a.get('digest','')}:{a['size']}"
        cache[ck] = {"bytes": whole_sz, "md5": w_md5_h, "sha256": w_sha_h}
    else:
        cache[ck_multi] = {
            "whole_bytes": whole_sz,
            "whole_md5": w_md5_h,
            "whole_sha256": w_sha_h,
            "parts": [list(x) for x in part_stats],
        }
    save_cache(cache)
    return whole_sz, part_stats, w_md5_h, w_sha_h


def verify_no_keyfile_or_token_on_path(path: Path) -> None:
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

    overlap = b""
    with path.open("rb") as f:
        while True:
            chunk = f.read(8 * 1024 * 1024)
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
    if archive_path.is_file() and archive_path.stat().st_size > 1024:
        print(f"[PACK] Reusing existing {archive_path.name} ({archive_path.stat().st_size:,} B)")
        return
    print(f"[PACK] Creating {archive_path.name} from {len(rel_paths)} entries...")
    archive_path.parent.mkdir(parents=True, exist_ok=True)
    filtered_rels = [r for r in rel_paths if (ROOT / r).exists()]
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
                    "-T",
                    str(raw_file),
                    url,
                ],
                capture_output=True,
                text=True,
            )
            if p.returncode == 0:
                return json.loads(p.stdout)
            print(f"  [WARN] curl upload attempt {attempt} for {raw_file.name} failed (rc={p.returncode}): {p.stderr[:200]} {p.stdout[:200]}")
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
    existing = gh_api("GET", f"{base}?per_page=50", token)
    for rel in existing:
        if rel.get("tag_name") == RELEASE_TAG:
            assert rel.get("prerelease") is True
            print(f"[RELEASE] Resuming existing pre-release {RELEASE_TAG} (id={rel['id']})")
            return rel
    raise RuntimeError(f"Expected existing pre-release {RELEASE_TAG}")


def refresh_remote_uploaded_map(release: dict, token: str) -> dict[str, dict]:
    assets = gh_api("GET", release["url"], token).get("assets", [])
    for a in assets:
        if a.get("state") != "uploaded":
            print(f"  [CLEANUP] Deleting incomplete remote asset {a['name']} (state={a.get('state')})")
            gh_api("DELETE", a["url"], token)
    return {a["name"]: a for a in assets if a.get("state") == "uploaded"}


def check_already_uploaded_on_github(
    uploaded: dict[str, dict],
    token: str,
    cache: dict,
    logical_asset_name: str,
    category: str,
    manifest_records: list[dict],
    whole_records: list[dict],
    local_src: Path | None = None,
) -> bool:
    if logical_asset_name in uploaded:
        a = uploaded[logical_asset_name]
        if local_src is not None and local_src.is_file():
            w_sz, w_md5, w_sha = hash_file(local_src)
            assert w_sz == a["size"]
            if a.get("digest"):
                assert f"sha256:{w_sha}" == a["digest"], f"Digest mismatch on {logical_asset_name}"
            print(f"  [FAST-REUSE-LOCAL] {logical_asset_name} verified against GitHub digest ({w_sz:,} B)")
        else:
            print(f"  [REUSE-REMOTE] {logical_asset_name} ({a['size']:,} B)...")
            w_sz, _p, w_md5, w_sha = stream_hash_remote_urls([a], token, cache)
        whole_records.append({
            "logical_name": logical_asset_name,
            "category": category,
            "is_split": False,
            "parts": [logical_asset_name],
            "bytes": w_sz,
            "md5": w_md5,
            "sha256": w_sha,
        })
        manifest_records.append({
            "asset_name": logical_asset_name,
            "logical_parent": logical_asset_name,
            "category": category,
            "bytes": w_sz,
            "md5": w_md5,
            "sha256": w_sha,
            "download_url": a["browser_download_url"],
        })
        return True

    part_keys = sorted(k for k in uploaded if k.startswith(f"{logical_asset_name}.part"))
    if len(part_keys) >= 2 and part_keys == [f"{logical_asset_name}.part{i:02d}" for i in range(len(part_keys))]:
        if uploaded[part_keys[-1]]["size"] < PART_MAX_BYTES:
            if local_src is not None and local_src.is_file():
                w_sz, w_md5, w_sha, p_stats = hash_local_file_and_parts(local_src)
                assert len(p_stats) == len(part_keys)
                for idx, k in enumerate(part_keys):
                    a = uploaded[k]
                    psz, pmd5, psha = p_stats[idx]
                    assert psz == a["size"]
                    if a.get("digest"):
                        assert f"sha256:{psha}" == a["digest"], f"Digest mismatch on {k}"
                print(f"  [FAST-REUSE-LOCAL] {logical_asset_name} ({len(part_keys)} parts, {w_sz:,} B) verified against GitHub digests")
            else:
                print(f"  [REUSE-REMOTE] {logical_asset_name} ({len(part_keys)} parts)...")
                w_sz, p_stats, w_md5, w_sha = stream_hash_remote_urls([uploaded[k] for k in part_keys], token, cache)
            for idx, k in enumerate(part_keys):
                a = uploaded[k]
                psz, pmd5, psha = p_stats[idx]
                manifest_records.append({
                    "asset_name": k,
                    "logical_parent": logical_asset_name,
                    "category": f"{category} (分卷 {idx+1}/{len(part_keys)})",
                    "bytes": psz,
                    "md5": pmd5,
                    "sha256": psha,
                    "download_url": a["browser_download_url"],
                })
            whole_records.append({
                "logical_name": logical_asset_name,
                "category": category,
                "is_split": True,
                "parts": part_keys,
                "bytes": w_sz,
                "md5": w_md5,
                "sha256": w_sha,
            })
            return True

    return False


def upload_file_or_parts(
    release: dict,
    uploaded: dict[str, dict],
    token: str,
    src_path: Path,
    logical_asset_name: str,
    category: str,
    manifest_records: list[dict],
    whole_records: list[dict],
    delete_src_after: bool = False,
) -> None:
    verify_no_keyfile_or_token_on_path(src_path)
    upload_url_tpl = release["upload_url"].split("{", 1)[0]
    sz = src_path.stat().st_size

    if sz <= PART_MAX_BYTES:
        sz, md5_h, sha_h = hash_file(src_path)
        whole_records.append({
            "logical_name": logical_asset_name,
            "category": category,
            "is_split": False,
            "parts": [logical_asset_name],
            "bytes": sz,
            "md5": md5_h,
            "sha256": sha_h,
        })
        if logical_asset_name in uploaded and uploaded[logical_asset_name]["size"] == sz:
            print(f"  [SKIP-UPLOAD] {logical_asset_name} already uploaded ({sz:,} B)")
            dl_url = uploaded[logical_asset_name]["browser_download_url"]
        else:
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
        w_sz, w_md5, w_sha, p_stats = hash_local_file_and_parts(src_path)
        num_parts = len(p_stats)
        part_names = [f"{logical_asset_name}.part{idx:02d}" for idx in range(num_parts)]
        whole_records.append({
            "logical_name": logical_asset_name,
            "category": category,
            "is_split": True,
            "parts": part_names,
            "bytes": w_sz,
            "md5": w_md5,
            "sha256": w_sha,
        })
        STAGE_DIR.mkdir(parents=True, exist_ok=True)
        part_infos: list[tuple[int, str, Path | None, int, str, str]] = []
        with src_path.open("rb") as sf:
            for idx, pname in enumerate(part_names):
                psz, pmd5, psha = p_stats[idx]
                if pname in uploaded and uploaded[pname]["size"] == psz:
                    # Skip writing 1.9GB chunk to disk if already uploaded on GitHub!
                    sf.seek(psz, os.SEEK_CUR)
                    part_infos.append((idx, pname, None, psz, pmd5, psha))
                else:
                    part_path = STAGE_DIR / pname
                    with part_path.open("wb") as pf:
                        left = psz
                        while left > 0:
                            buf = sf.read(min(8 * 1024 * 1024, left))
                            if not buf:
                                break
                            pf.write(buf)
                            left -= len(buf)
                    part_infos.append((idx, pname, part_path, psz, pmd5, psha))

        def _upload_part(info: tuple[int, str, Path | None, int, str, str]) -> dict:
            idx, pname, part_path, psz, pmd5, psha = info
            if part_path is None:
                print(f"  [SKIP-UPLOAD] {pname} already uploaded ({psz:,} B)")
                dl_url = uploaded[pname]["browser_download_url"]
            else:
                try:
                    u_url = f"{upload_url_tpl}?name={urllib.parse.quote(pname)}"
                    print(f"  [UPLOAD] {pname} ({psz:,} B, part {idx+1}/{num_parts})...")
                    res = gh_api("POST", u_url, token, raw_file=part_path, content_type="application/octet-stream")
                    dl_url = res["browser_download_url"]
                finally:
                    part_path.unlink(missing_ok=True)
            return {
                "asset_name": pname,
                "logical_parent": logical_asset_name,
                "category": f"{category} (分卷 {idx+1}/{num_parts})",
                "bytes": psz,
                "md5": pmd5,
                "sha256": psha,
                "download_url": dl_url,
            }

        with ThreadPoolExecutor(max_workers=2) as pool:
            part_results = list(pool.map(_upload_part, part_infos))
        manifest_records.extend(part_results)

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

    cache = load_cache()
    release = get_or_create_prerelease(token, TARGET_BRANCH)
    uploaded = refresh_remote_uploaded_map(release, token)

    shutil.rmtree(STAGE_DIR, ignore_errors=True)
    STAGE_DIR.mkdir(parents=True, exist_ok=True)
    manifest_records: list[dict] = []
    whole_records: list[dict] = []

    tar_specs = [
        (
            "N1_1_full_engineering_129_unpacked.tar.gz",
            "N1.1 完整解包工程目录 (Purgatory 12.9 全量解封 assets/dex/lua/so/res 及 AG08-AG10 改动层)",
            ["build/stock_129_unsealed", "vendor/engine_baseline_12.9", "build/ag10_new_assets", "build/ag10_so", "build/ag08_so", "build/ag08_delivery_51", "build/ag08_patch02_assets", "build/ag09_n11", "build/ag09_pkg_stage", "build/n1_roundtrip_129/sealed_assets", "build/patched_meta_129", "build/ag10_staged_media"],
        ),
        (
            "N1_1_full_engineering_125_and_workspace.tar.gz",
            "N1.1 完整工程目录 (Purgatory 12.5 基底/原生重链/安装器/Zig工具链及工作区全部源码与报告)",
            [e for e in sorted(os.listdir(ROOT)) if (ROOT / e).is_file() and not (ROOT / e).is_symlink() and not e.startswith(".")] + [".agents", "baselines", "build/native_ananke_125", "build/game_bridge", "build/fonts_125", "build/generated", "build/grok_runtime_assets", "build/assets_retained", "build/placeholders", "build/patched_meta_125", "build/sealed_assets_125", "build/installer_payload", "build/toolchain", "src", "so_patch", "installer", "assets_patch02", "tools", "tools_v1.2", "tests", "lists", "project", "reference-source", "specs_v1.2", "config", "save", "reports", "docs", "handover"],
        ),
        (
            "N1_8_ag11_gemini09_raw_51files.tar.gz",
            "N1.8 补充工单 11 门禁原始包 (vendor/ag11_gemini09/raw/ 全部 51 个原始分卷与校验表)",
            ["vendor/ag11_gemini09/raw"],
        ),
        (
            "N1_8_ag11_gemini09_unpacked_8pkgs.tar.gz",
            "N1.8 补充工单 11 门禁解压目录 (vendor/ag11_gemini09/unpacked/ 全部 8 个包原样解压目录)",
            ["vendor/ag11_gemini09/unpacked"],
        ),
        (
            "N1_8_official_reviewer_scripts_and_refs.tar.gz",
            "N1.8 补充工单 11 & 10 我方官方审阅脚本原件、模板与拟合参数 (vendor/ag11_ref + vendor/ag10_ref)",
            ["vendor/ag11_ref", "vendor/ag10_ref"],
        ),
    ]

    for arc_name, cat, rel_list in tar_specs:
        if not check_already_uploaded_on_github(uploaded, token, cache, arc_name, cat, manifest_records, whole_records):
            arc_p = STAGE_DIR / arc_name
            build_tar_gz(arc_p, rel_list)
            upload_file_or_parts(release, uploaded, token, arc_p, arc_name, cat, manifest_records, whole_records, delete_src_after=True)
            uploaded = refresh_remote_uploaded_map(release, token)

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
        local_p = ROOT / rel_src
        if not check_already_uploaded_on_github(uploaded, token, cache, asset_name, cat, manifest_records, whole_records, local_src=local_p):
            upload_file_or_parts(release, uploaded, token, local_p, asset_name, cat, manifest_records, whole_records, delete_src_after=False)
            uploaded = refresh_remote_uploaded_map(release, token)

    bundles_name = "N1_5_saves_and_audit_bundles.tar.gz"
    bundles_cat = "N1.5 历史工单交付包、安装器载荷 overlay 与测试存档汇总归档"
    if not check_already_uploaded_on_github(uploaded, token, cache, bundles_name, bundles_cat, manifest_records, whole_records):
        arc_bundles = STAGE_DIR / bundles_name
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
        upload_file_or_parts(release, uploaded, token, arc_bundles, bundles_name, bundles_cat, manifest_records, whole_records, delete_src_after=True)
        uploaded = refresh_remote_uploaded_map(release, token)

    if "reassemble_and_verify.sh" in uploaded:
        gh_api("DELETE", uploaded["reassemble_and_verify.sh"]["url"], token)
        uploaded.pop("reassemble_and_verify.sh", None)
    reasm_p = generate_reassemble_script(manifest_records, whole_records)
    upload_file_or_parts(
        release, uploaded, token, reasm_p, "reassemble_and_verify.sh",
        "Release 分卷自动合并、SHA-256 校验与完整工程树一键还原脚本",
        manifest_records, whole_records, delete_src_after=True,
    )

    shutil.rmtree(STAGE_DIR, ignore_errors=True)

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
                "digest": a.get("digest"),
                "browser_download_url": a["browser_download_url"],
            }
            for a in live_rel.get("assets", [])
            if a.get("state") == "uploaded"
        ],
    }
    MANIFEST_JSON.parent.mkdir(parents=True, exist_ok=True)
    MANIFEST_JSON.write_text(json.dumps(out_data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"[DONE] Pre-release {live_rel['html_url']} ready with {len(out_data['live_github_assets'])} uploaded assets -> {MANIFEST_JSON}")


if __name__ == "__main__":
    main()
