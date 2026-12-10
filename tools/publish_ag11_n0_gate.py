#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""ANANKE · 补充工单 11：将 N0 门禁校验包与原样日志文件发布至 GitHub Release ag11-n0-gate。

安全红线：仅从临时环境变量 GITHUB_TOKEN 读取令牌，严禁硬编码或打印任何令牌内容。
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import sys
import urllib.error
import urllib.parse
import urllib.request
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent


def gh_request(
    method: str,
    url: str,
    token: str,
    data: bytes | None = None,
    content_type: str = "application/json",
) -> dict | list:
    headers = {
        "Authorization": f"Bearer {token}",
        "Accept": "application/vnd.github+json",
        "X-GitHub-Api-Version": "2022-11-28",
        "User-Agent": "ANANKE-Release-Publisher/1.0",
    }
    if data is not None:
        headers["Content-Type"] = content_type
    req = urllib.request.Request(url, data=data, headers=headers, method=method)
    with urllib.request.urlopen(req, timeout=120) as resp:
        raw = resp.read().decode("utf-8")
        return json.loads(raw) if raw else {}


def ensure_release(repo: str, tag: str, title: str, body: str, token: str) -> dict:
    api_base = f"https://api.github.com/repos/{repo}/releases"
    try:
        rel = gh_request("GET", f"{api_base}/tags/{tag}", token)
        assert isinstance(rel, dict)
        rel_id = rel["id"]
        rel = gh_request(
            "PATCH",
            f"{api_base}/{rel_id}",
            token,
            data=json.dumps({"name": title, "body": body, "draft": False, "prerelease": True}).encode("utf-8"),
        )
        assert isinstance(rel, dict)
        return rel
    except urllib.error.HTTPError as e:
        if e.code != 404:
            raise
    rel = gh_request(
        "POST",
        api_base,
        token,
        data=json.dumps({
            "tag_name": tag,
            "target_commitish": "main",
            "name": title,
            "body": body,
            "draft": False,
            "prerelease": True,
        }).encode("utf-8"),
    )
    assert isinstance(rel, dict)
    return rel


def upload_release_assets(repo: str, rel: dict, assets: list[tuple[str, Path, str]], token: str) -> None:
    rel_id = rel["id"]
    existing = gh_request("GET", f"https://api.github.com/repos/{repo}/releases/{rel_id}/assets", token)
    assert isinstance(existing, list)
    for item in existing:
        aid = item["id"]
        req = urllib.request.Request(
            f"https://api.github.com/repos/{repo}/releases/assets/{aid}",
            headers={
                "Authorization": f"Bearer {token}",
                "Accept": "application/vnd.github+json",
                "X-GitHub-Api-Version": "2022-11-28",
                "User-Agent": "ANANKE-Release-Publisher/1.0",
            },
            method="DELETE",
        )
        urllib.request.urlopen(req, timeout=60).close()

    upload_base = rel["upload_url"].split("{")[0]
    for asset_name, path, ctype in assets:
        payload = path.read_bytes()
        url = f"{upload_base}?name={urllib.parse.quote(asset_name)}"
        res = gh_request("POST", url, token, data=payload, content_type=ctype)
        assert isinstance(res, dict)
        print(f"  [UPLOADED] {asset_name} ({len(payload)} B) -> {res.get('browser_download_url')}")


def main() -> int:
    ap = argparse.ArgumentParser(description="Publish AG11 N0 gate evidence to GitHub Release")
    ap.add_argument("--repo", default="NikoNong/ananke")
    ap.add_argument("--tag", default="ag11-n0-gate")
    args = ap.parse_args()

    token = os.environ.get("GITHUB_TOKEN", "").strip()
    if not token:
        print("ERROR: GITHUB_TOKEN environment variable is required.", file=sys.stderr)
        return 1

    ag11_dir = ROOT / "reports/ag11"
    dist_dir = ROOT / "build/dist"

    # Build combined outer SHA256SUMS.txt and MD5SUMS.txt covering every uploaded Release asset
    release_files: list[tuple[str, Path, str]] = [
        ("ANANKE_AG_11_N0_Gate_Report.zip", dist_dir / "ANANKE_AG_11_N0_Gate_Report.zip", "application/zip"),
        ("AG11_final_zip_secret_scan.log", dist_dir / "AG11_final_zip_secret_scan.log", "text/plain; charset=utf-8"),
        ("N0_2_File_Verification.csv", ag11_dir / "N0_2_文件校验.csv", "text/csv; charset=utf-8"),
        ("N0_3_Script_MD5_Verification.csv", ag11_dir / "N0_3_脚本MD5校验.csv", "text/csv; charset=utf-8"),
        ("N0_4_Script_Run.log", ag11_dir / "N0_4_脚本运行.log", "text/plain; charset=utf-8"),
        ("N0_4_Exit_Code_Summary.csv", ag11_dir / "N0_4_退出码汇总.csv", "text/csv; charset=utf-8"),
        ("N3_Data_Issues_Report.csv", ag11_dir / "N3_数据问题回报.csv", "text/csv; charset=utf-8"),
    ]

    sha_lines = []
    md5_lines = []
    for name, p, _ in sorted(release_files, key=lambda x: x[0]):
        b = p.read_bytes()
        sha_lines.append(f"{hashlib.sha256(b).hexdigest()}  {name}")
        md5_lines.append(f"{hashlib.md5(b).hexdigest()}  {name}")

    rel_sha_path = dist_dir / "AG11_RELEASE_SHA256SUMS.txt"
    rel_md5_path = dist_dir / "AG11_RELEASE_MD5SUMS.txt"
    rel_sha_path.write_text("\n".join(sha_lines) + "\n", encoding="utf-8")
    rel_md5_path.write_text("\n".join(md5_lines) + "\n", encoding="utf-8")

    release_files.append(("SHA256SUMS.txt", rel_sha_path, "text/plain; charset=utf-8"))
    release_files.append(("MD5SUMS.txt", rel_md5_path, "text/plain; charset=utf-8"))

    body = (
        "## ANANKE · 补充工单 11：Gemini 09 回传 N0 门禁校验与拦截报告\n\n"
        "- **N0.1 / N0.2 文件完整性**：51/51 个交付文件下载并完成字节数与 SHA-256 核对（`00_返工单09_全包字节数与SHA256校验表.csv` 内 50 个压缩包 `0` 不一致）。\n"
        "- **N0.3 官方脚本核验**：我方全部 24 个验收脚本（已按补丁 01 替换 `people_check.py`、`ruler_check.py`、`loophole_check.py`）MD5 24/24 一致。\n"
        "- **N0.4 全量脚本门禁判定**：8 个交付包运行全部 24 个官方脚本（共 153 次调用）后，检出 **9 次非 0 退出码（`rc=1`）**，涉及 `L01`、`Y01`、`E01`、`Art06b`、`Audit10` 共 5 个包（另 `X01` 在 `X_check.py` 内输出 `FAIL 6`、`R07` 存在同等表头注入 `Id` 规避 `C3` 与删减 `Z03` 预填行问题）。\n"
        "- **执行动作**：严格遵循《补充工单 11》第 N0.4、N0.5、N1、N3.3 条规定，**已立即停止 N1 接入，全程未修改 Gemini 任何数据文件或我方任何验收脚本**，随本 Release 附上原样无删减 `N0_4_脚本运行.log`、`N0_4_退出码汇总.csv`、`N0_2_文件校验.csv`、`N3_数据问题回报.csv` 与完整门禁证据包 `ANANKE_AG_11_N0_Gate_Report.zip`。\n"
    )

    rel = ensure_release(
        args.repo,
        args.tag,
        "ANANKE AG11 — Gemini 09 N0 Gate Verification & Block Report",
        body,
        token,
    )
    upload_release_assets(args.repo, rel, release_files, token)
    print("Release URL:", rel.get("html_url"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
