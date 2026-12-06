#!/usr/bin/env python3
"""Automated ANANKE GitHub Release publisher, docs/releases.json updater, and GitHub Pages deployer.

Reads GITHUB_TOKEN strictly from environment variables (never writes, logs, or commits tokens).
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RELEASES_JSON = ROOT / "docs/releases.json"
MAX_GITHUB_ASSET_BYTES = 2 * 1024 * 1024 * 1024  # 2 GiB GitHub Releases hard per-asset cap

ASSET_CATALOG = {
    "installer_apk": {
        "label": "① ANANKE Installer (Android 安装器 APK)",
        "description": "推荐安卓设备直接安装；双 Tab 卡片架构支持 Purgatory 12.5 离线合成、APK 另存/恢复、应用外存档互通与前备份回滚、更新签名加解密备份与诊断导出。",
    },
    "installer_zip": {
        "label": "① 补充：ANANKE Installer (外层 ZIP)",
        "description": "推荐受浏览器限制无法直装 .apk 时下载；无压缩 ZIP 封装，解压即得 ANANKE-Installer APK。",
    },
    "game_apk": {
        "label": "② ANANKE 预合成游戏整包 (Android arm64 APK)",
        "description": "基于 Purgatory 12.5 重链重封的预合成整包（2.98 GiB，超出 GitHub Releases 单文件 2 GiB 物理上限；通过 Installer 手机端本地合成可得逐字节一致产物）。",
    },
    "game_zip": {
        "label": "② 补充：ANANKE 游戏整包 (外层 ZIP64)",
        "description": "游戏整包对应的外层 ZIP64 封装（2.98 GiB，超 GitHub 单文件 2 GiB 上限）。",
    },
    "save_zip": {
        "label": "③ 独立全解锁测试存档",
        "description": "含 12 章 48 关古典时代战役、10 大王国会战与 97 名将全解锁档案；严禁内置进正式包，可在游戏主界面右下角「本地存档」或 Installer「存档管理」直接导入。",
    },
    "handoff_zip": {
        "label": "④ 完整工程源码 + 签名密钥包",
        "description": "含全量工程源码、原生模块、导表与构建脚本及签名密钥（加密解压密码：***REMOVED***）。",
    },
    "checksums": {
        "label": "⑤ SHA-256 完整校验清单",
        "description": "包含全套构建产物（含 2.98 GiB 预合成游戏整包）的 SHA-256 哈希核验文本。",
    },
}


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        while True:
            chunk = f.read(1024 * 1024)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest()


def human_size(n: int) -> str:
    if n >= 1024 * 1024 * 1024:
        return f"{n / (1024 * 1024 * 1024):.2f} GiB"
    if n >= 1024 * 1024:
        return f"{n / (1024 * 1024):.2f} MiB"
    if n >= 1024:
        return f"{n / 1024:.1f} KiB"
    return f"{n} B"


def classify_asset(filename: str) -> dict:
    low = filename.lower()
    if low == "sha256sums.txt":
        return ASSET_CATALOG["checksums"]
    if "installer" in low and low.endswith(".apk.zip"):
        return ASSET_CATALOG["installer_zip"]
    if "installer" in low and low.endswith(".apk"):
        return ASSET_CATALOG["installer_apk"]
    if "ananke-game" in low and low.endswith(".apk.zip"):
        return ASSET_CATALOG["game_zip"]
    if "ananke-game" in low and low.endswith(".apk"):
        return ASSET_CATALOG["game_apk"]
    if "test-save" in low or "full-unlock" in low:
        return ASSET_CATALOG["save_zip"]
    if "complete-project" in low or "keystore" in low:
        return ASSET_CATALOG["handoff_zip"]
    return {"label": "Release Asset", "description": filename}


def parse_external_spec(spec: str) -> tuple[Path, str]:
    if "=" in spec:
        path_str, url = spec.split("=", 1)
        return Path(path_str), url.strip()
    return Path(spec), ""


def gh_request(
    method: str,
    url: str,
    token: str,
    payload: dict | None = None,
    raw_bytes: bytes | None = None,
    content_type: str = "application/json",
    timeout: int = 600,
) -> tuple[int, dict | str]:
    headers = {
        "Accept": "application/vnd.github+json",
        "Authorization": f"Bearer {token}",
        "X-GitHub-Api-Version": "2022-11-28",
        "User-Agent": "ananke-release-publisher",
    }
    data = None
    if payload is not None:
        data = json.dumps(payload).encode("utf-8")
        headers["Content-Type"] = "application/json"
    elif raw_bytes is not None:
        data = raw_bytes
        headers["Content-Type"] = content_type
        headers["Content-Length"] = str(len(raw_bytes))

    req = urllib.request.Request(url, data=data, headers=headers, method=method)
    try:
        with urllib.request.urlopen(req, timeout=timeout) as resp:
            body = resp.read().decode("utf-8", "replace")
            try:
                return resp.status, json.loads(body) if body else {}
            except json.JSONDecodeError:
                return resp.status, body
    except urllib.error.HTTPError as e:
        body = e.read().decode("utf-8", "replace")
        try:
            return e.code, json.loads(body) if body else {"message": e.reason}
        except json.JSONDecodeError:
            return e.code, body


def write_sha256sums(all_paths: list[Path], out_path: Path) -> Path:
    lines = []
    seen = set()
    for p in all_paths:
        if p.name in seen:
            continue
        seen.add(p.name)
        lines.append(f"{sha256_file(p)}  {p.name}")
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return out_path


def update_releases_json(
    repo: str,
    tag: str,
    version: str,
    title: str,
    engine: str,
    highlights: list[str],
    changelog: list[str],
    github_assets: list[Path],
    external_assets: list[tuple[Path, str]],
    published_at: str,
) -> dict:
    owner, repo_name = repo.split("/", 1)
    pages_url = f"https://{owner.lower()}.github.io/{repo_name}/"

    if RELEASES_JSON.is_file():
        doc = json.loads(RELEASES_JSON.read_text(encoding="utf-8"))
    else:
        doc = {"schema": 1, "game": "ANANKE", "repo": repo, "pages_url": pages_url, "releases": []}

    assets_entries = []
    for p in github_assets:
        meta = classify_asset(p.name)
        size = p.stat().st_size
        assets_entries.append({
            "filename": p.name,
            "label": meta["label"],
            "description": meta["description"],
            "bytes": size,
            "human_size": human_size(size),
            "sha256": sha256_file(p),
            "hosted_on": "github_release",
            "download_url": f"https://github.com/{repo}/releases/download/{tag}/{p.name}",
        })

    for p, ext_url in external_assets:
        meta = classify_asset(p.name)
        size = p.stat().st_size
        assets_entries.append({
            "filename": p.name,
            "label": meta["label"],
            "description": meta["description"],
            "bytes": size,
            "human_size": human_size(size),
            "sha256": sha256_file(p),
            "hosted_on": "external_mirror" if ext_url else "external_pending",
            "download_url": ext_url,
        })

    new_entry = {
        "tag": tag,
        "version": version,
        "title": title,
        "published_at_utc": published_at,
        "engine": engine,
        "release_url": f"https://github.com/{repo}/releases/tag/{tag}",
        "highlights": highlights,
        "changelog": changelog,
        "assets": assets_entries,
    }

    existing = [r for r in doc.get("releases", []) if r.get("tag") != tag]
    doc["schema"] = 1
    doc["game"] = "ANANKE"
    doc["repo"] = repo
    doc["pages_url"] = pages_url
    doc["updated_at_utc"] = published_at
    doc["releases"] = [new_entry] + existing

    RELEASES_JSON.parent.mkdir(parents=True, exist_ok=True)
    RELEASES_JSON.write_text(json.dumps(doc, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    return new_entry


def build_release_body(entry: dict) -> str:
    game_apk_asset = next(
        (a for a in entry.get("assets", []) if "ananke-game" in a["filename"].lower() and a["filename"].lower().endswith(".apk")),
        None,
    )
    game_size_note = f"{game_apk_asset['bytes']:,}" if game_apk_asset else "3,202,075,875+"
    lines = [
        f"# {entry['title']} (`{entry['tag']}`)",
        "",
        "- **永久发布下载站（GitHub Pages）**：https://nikonong.github.io/ananke/",
        f"- **引擎与基底**：`{entry['engine']}`",
        f"- **发布时间 (UTC)**：`{entry['published_at_utc']}`",
        "",
        "## 更新内容",
    ]
    for item in entry.get("changelog", []):
        lines.append(f"- {item}")
    lines.extend(["", "## 本版交付清单与 SHA-256 校验", "", "| 资产 | 大小 | 托管状态 | SHA-256 |", "| --- | --- | --- | --- |"])
    for a in entry.get("assets", []):
        host_note = "GitHub Release 直传" if a.get("hosted_on") == "github_release" else ("外链镜像" if a.get("download_url") else "超 GitHub 2 GiB 上限，由 Installer 合成")
        lines.append(f"| `{a['filename']}` | {a['human_size']} ({a['bytes']:,} B) | {host_note} | `{a['sha256']}` |")
    lines.extend([
        "",
        "> **说明**：",
        f"> 1. 因原版基底 `ttzl12.5_sign.apk.1`（`2,994,926,102` B）已接近 2.8 GiB，完整游戏包 `ANANKE-Game-*.apk`（`{game_size_note}` B）物理超出 GitHub Releases 单文件 2 GiB 上限。请下载 **ANANKE Installer** 搭配原版 `ttzl12.5_sign.apk.1` 在手机端本地合成，产物与上表 SHA-256 逐字节一致。",
        "> 2. `ANANKE-Complete-Project-With-Keystore-*.zip` 解压密码为 `***REMOVED***`。",
        "> 3. `ANANKE-Full-Unlock-Test-Save-*.zip` 为独立全解锁测试存档，严禁内置正式包，可在游戏主界面右下角「本地存档」或 Installer「存档管理」直接导入。",
    ])
    return "\n".join(lines)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--repo", default="NikoNong/ananke")
    ap.add_argument("--tag", required=True)
    ap.add_argument("--version", required=True)
    ap.add_argument("--title", default="ANANKE Alpha 1")
    ap.add_argument("--engine", default="Purgatory 12.5 ARM64 + EW6GRD1 + Grok v2")
    ap.add_argument("--branch", default="main")
    ap.add_argument("--prerelease", action="store_true")
    ap.add_argument("--highlights", nargs="*", default=["arm64-v8a", "16KB对齐", "v1/v2/v3签名", "12章48关+10王国会战", "97名将", "0缺字粗体字库"])
    ap.add_argument("--changelog", nargs="+", required=True)
    ap.add_argument("--assets", nargs="+", type=Path, required=True, help="Assets <= 2 GiB uploaded directly to GitHub Releases")
    ap.add_argument("--external-asset", nargs="*", default=[], help="Oversized or externally hosted assets as <path> or <path>=<url>")
    ap.add_argument("--sha256sums-out", type=Path, default=ROOT / "build/dist/SHA256SUMS.txt")
    ap.add_argument("--update-json-only", action="store_true")
    args = ap.parse_args()

    github_assets: list[Path] = []
    for p in args.assets:
        if not p.is_file():
            print(f"ERROR: Missing asset file: {p}", file=sys.stderr)
            return 2
        sz = p.stat().st_size
        if sz > MAX_GITHUB_ASSET_BYTES:
            print(f"ERROR: Asset exceeds GitHub Releases 2 GiB single-file limit ({sz} > {MAX_GITHUB_ASSET_BYTES}): {p}", file=sys.stderr)
            return 2
        github_assets.append(p)

    external_assets: list[tuple[Path, str]] = []
    for spec in args.external_asset:
        ep, url = parse_external_spec(spec)
        if not ep.is_file():
            print(f"ERROR: Missing external asset file: {ep}", file=sys.stderr)
            return 2
        external_assets.append((ep, url))

    sums_file = write_sha256sums(github_assets + [p for p, _ in external_assets], args.sha256sums_out)
    all_github_uploads = github_assets + [sums_file]

    published_at = datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    entry = update_releases_json(
        args.repo,
        args.tag,
        args.version,
        args.title,
        args.engine,
        args.highlights,
        args.changelog,
        all_github_uploads,
        external_assets,
        published_at,
    )
    print(json.dumps({
        "releasesJsonUpdated": str(RELEASES_JSON),
        "sha256Sums": str(sums_file),
        "tag": args.tag,
        "githubUploadCount": len(all_github_uploads),
        "externalAssetsCount": len(external_assets),
    }, ensure_ascii=False))
    if args.update_json_only:
        return 0

    token = os.environ.get("GITHUB_TOKEN", "").strip()
    if not token:
        print("ERROR: GITHUB_TOKEN environment variable is required", file=sys.stderr)
        return 2

    base_api = f"https://api.github.com/repos/{args.repo}"
    body_md = build_release_body(entry)

    code, rel = gh_request("GET", f"{base_api}/releases/tags/{args.tag}", token)
    if code == 404:
        code, rel = gh_request(
            "POST",
            f"{base_api}/releases",
            token,
            payload={
                "tag_name": args.tag,
                "target_commitish": args.branch,
                "name": f"{args.tag} — {args.title}",
                "body": body_md,
                "draft": False,
                "prerelease": args.prerelease,
            },
        )
    elif code == 200 and isinstance(rel, dict):
        code, rel = gh_request(
            "PATCH",
            f"{base_api}/releases/{rel['id']}",
            token,
            payload={
                "tag_name": args.tag,
                "name": f"{args.tag} — {args.title}",
                "body": body_md,
                "draft": False,
                "prerelease": args.prerelease,
            },
        )
    if code not in (200, 201) or not isinstance(rel, dict):
        print(f"ERROR creating/updating release: HTTP {code} -> {rel}", file=sys.stderr)
        return 1

    release_id = rel["id"]
    existing_assets = {a["name"]: a["id"] for a in rel.get("assets", [])}
    uploaded = []

    for p in all_github_uploads:
        if p.name in existing_assets:
            dcode, dres = gh_request("DELETE", f"{base_api}/releases/assets/{existing_assets[p.name]}", token)
            if dcode not in (200, 204):
                print(f"ERROR deleting old asset {p.name}: {dcode} {dres}", file=sys.stderr)
                return 1
        up_url = f"https://uploads.github.com/repos/{args.repo}/releases/{release_id}/assets?name={urllib.parse.quote(p.name)}"
        raw = p.read_bytes()
        if p.name.endswith(".apk"):
            ctype = "application/vnd.android.package-archive"
        elif p.name.endswith(".zip"):
            ctype = "application/zip"
        else:
            ctype = "text/plain; charset=utf-8"
        ucode, ures = gh_request("POST", up_url, token, raw_bytes=raw, content_type=ctype, timeout=900)
        if ucode not in (200, 201) or not isinstance(ures, dict):
            print(f"ERROR uploading {p.name}: HTTP {ucode} -> {ures}", file=sys.stderr)
            return 1
        uploaded.append({"name": p.name, "size": ures.get("size"), "url": ures.get("browser_download_url")})

    # Enable / update GitHub Pages (branch=main, path=/docs)
    pcode, pinfo = gh_request("GET", f"{base_api}/pages", token)
    if pcode == 404:
        pcode, pinfo = gh_request("POST", f"{base_api}/pages", token, payload={"source": {"branch": args.branch, "path": "/docs"}})
    elif pcode == 200:
        pcode, pinfo = gh_request("PUT", f"{base_api}/pages", token, payload={"source": {"branch": args.branch, "path": "/docs"}})

    if pcode not in (200, 201, 204, 409):
        print(f"WARNING GitHub Pages API returned HTTP {pcode}: {pinfo}", file=sys.stderr)

    owner, repo_name = args.repo.split("/", 1)
    pages_url = f"https://{owner.lower()}.github.io/{repo_name}/"
    pages_ready = False
    pages_status = 0
    for _ in range(36):
        try:
            with urllib.request.urlopen(urllib.request.Request(pages_url + "releases.json", method="GET"), timeout=10) as r:
                pages_status = r.status
                if r.status == 200:
                    pages_ready = True
                    break
        except Exception:
            pass
        time.sleep(5)

    print(json.dumps({
        "releaseTag": args.tag,
        "releaseHtmlUrl": rel.get("html_url"),
        "uploadedAssets": uploaded,
        "pagesApiCode": pcode,
        "pagesUrl": pages_url,
        "pagesLive": pages_ready,
        "pagesStatus": pages_status,
    }, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
