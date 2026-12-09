#!/usr/bin/env python3
"""AG08 N1.2: Align SHA256SUMS.txt across all GitHub Releases with exact attached asset names,
update Release notes removing '100% 原版', and download-verify every asset against SHA256SUMS.txt.

Never embeds or prints any token or secret. Requires GH_TOKEN in process environment when --apply is used.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import subprocess
import tempfile
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPO = "NikoNong/ananke"
DEFAULT_TAGS = [
    "v1.0.0-alpha1",
    "v1.0.0-alpha2",
    "v1.0.0-alpha3",
    "phase0-12.9-reports",
    "ag05-batch1-audit",
]


def gh_json(args: list[str]) -> dict | list:
    out = subprocess.check_output(["gh", *args], text=True)
    return json.loads(out)


def download_bytes_and_sha256(url: str) -> tuple[int, bytes, str]:
    req = urllib.request.Request(
        url,
        headers={"User-Agent": "ANANKE-AG08-Verifier/1.0", "Cache-Control": "no-cache"},
    )
    h = hashlib.sha256()
    total = 0
    chunks: list[bytes] = []
    with urllib.request.urlopen(req, timeout=120) as resp:
        status = resp.status
        if status != 200:
            raise RuntimeError(f"HTTP {status} for {url}")
        while True:
            b = resp.read(1024 * 1024)
            if not b:
                break
            total += len(b)
            h.update(b)
            if total <= 2 * 1024 * 1024:
                chunks.append(b)
    raw_small = b"".join(chunks) if total <= 2 * 1024 * 1024 else b""
    return total, raw_small, h.hexdigest()


def fix_releases(tags: list[str], apply_fixes: bool, out_dir: Path) -> None:
    out_dir.mkdir(parents=True, exist_ok=True)

    if apply_fixes:
        if not os.environ.get("GH_TOKEN"):
            raise SystemExit("ERROR: GH_TOKEN environment variable is required for --apply")

        for tag in tags:
            rel = gh_json(["release", "view", tag, "--repo", REPO, "--json", "tagName,body,assets"])
            assert isinstance(rel, dict)
            assets = [a for a in rel["assets"] if a["name"] != "SHA256SUMS.txt"]

            # Clear any non-empty label so UI and asset name match character-for-character
            for a in rel["assets"]:
                if a.get("label"):
                    asset_api_id = a["apiUrl"].rstrip("/").split("/")[-1]
                    subprocess.check_call([
                        "gh", "api", "-X", "PATCH",
                        f"repos/{REPO}/releases/assets/{asset_api_id}",
                        "-f", "label=",
                    ], stdout=subprocess.DEVNULL)

            lines: list[str] = []
            for a in sorted(assets, key=lambda x: x["name"]):
                _, _, digest = download_bytes_and_sha256(a["url"])
                lines.append(f"{digest}  {a['name']}")
            sums_text = "\n".join(lines) + "\n"
            sums_bytes = sums_text.encode("utf-8")
            sums_sha256 = hashlib.sha256(sums_bytes).hexdigest()

            with tempfile.TemporaryDirectory() as td:
                sums_path = Path(td) / "SHA256SUMS.txt"
                sums_path.write_bytes(sums_bytes)
                subprocess.check_call([
                    "gh", "release", "upload", tag,
                    str(sums_path),
                    "--clobber",
                    "--repo", REPO,
                ])

            if tag == "ag05-batch1-audit":
                new_body = (
                    "基于原版 Purgatory 12.9 基底完成的工单 05 批 1 补查包（含工单 06 / 07 安全处置报告、"
                    "34 项自检表 CSV、N1–N15 专题报告、反汇编与离线混合/渲染对比图、预上传零机密扫描日志；"
                    "libeuropean-war-6w.so 与原版 md5 相同（4e44472909398fe43dc3e78858adcd5a），零字节改动）。\n\n"
                    "- ANANKE_AG_05_Batch1_Audit.zip SHA-256: "
                    "5b45581bdcf5971d8962ddeff5685eb53c967cf2c7509ed9435fe590ac17b42a (28,813,046 B)\n"
                    f"- SHA256SUMS.txt SHA-256: {sums_sha256} ({len(sums_bytes)} B)"
                )
                subprocess.check_call([
                    "gh", "release", "edit", tag,
                    "--repo", REPO,
                    "--notes", new_body,
                ])

    # Now produce the 3 mandatory N1.2 evidence artifacts
    assets_json_blocks: list[str] = []
    sums_fulltext_blocks: list[str] = []
    verify_lines: list[str] = [
        "=== AG08 N1.2 RELEASE ASSETS LIVE DOWNLOAD & SHA256SUMS COMPARISON ===",
        f"Repository: {REPO}",
        "",
    ]

    all_ok = True
    for tag in tags:
        raw_view = subprocess.check_output(
            ["gh", "release", "view", tag, "--repo", REPO, "--json", "assets"],
            text=True,
        ).strip()
        assets_json_blocks.append(f"=== gh release view {tag} --json assets ===\n{raw_view}\n")

        parsed = json.loads(raw_view)
        assets_list = parsed["assets"]
        by_name = {a["name"]: a for a in assets_list}
        if "SHA256SUMS.txt" not in by_name:
            raise RuntimeError(f"Release {tag} is missing SHA256SUMS.txt")

        _, sums_raw, sums_digest = download_bytes_and_sha256(by_name["SHA256SUMS.txt"]["url"])
        sums_txt = sums_raw.decode("utf-8")
        sums_fulltext_blocks.append(
            f"=== {tag} / SHA256SUMS.txt ({len(sums_raw)} B, sha256={sums_digest}) ===\n{sums_txt.rstrip()}\n"
        )

        # Parse SHA256SUMS.txt entries
        listed: dict[str, str] = {}
        for ln in sums_txt.splitlines():
            ln = ln.strip()
            if not ln:
                continue
            parts = ln.split("  ", 1)
            if len(parts) != 2:
                raise RuntimeError(f"Malformed SHA256SUMS line in {tag}: {ln}")
            listed[parts[1]] = parts[0].lower()

        actual_non_sums = sorted(k for k in by_name.keys() if k != "SHA256SUMS.txt")
        listed_names = sorted(listed.keys())
        names_exact = actual_non_sums == listed_names

        verify_lines.append(f"[{tag}]")
        verify_lines.append(f"  Attached non-SHA256SUMS assets ({len(actual_non_sums)}): {actual_non_sums}")
        verify_lines.append(f"  Listed in SHA256SUMS.txt       ({len(listed_names)}): {listed_names}")
        verify_lines.append(f"  Asset filename set exact match : {'一致' if names_exact else '不一致'}")
        if not names_exact:
            all_ok = False

        for name in actual_non_sums:
            sz, _, dl_sha = download_bytes_and_sha256(by_name[name]["url"])
            exp_sha = listed.get(name, "<MISSING>")
            verdict = "一致" if dl_sha == exp_sha else "不一致"
            if verdict != "一致":
                all_ok = False
            verify_lines.append(
                f"  - {name} | bytes={sz} | downloaded_sha256={dl_sha} | listed_sha256={exp_sha} | 比对结果={verdict}"
            )
        verify_lines.append("")

    verify_lines.append(f"OVERALL_VERDICT: {'全部一致' if all_ok else '存在不一致'}")

    (out_dir / "N1_2_release_assets_json.txt").write_text("\n".join(assets_json_blocks), encoding="utf-8")
    (out_dir / "N1_2_all_sha256sums_fulltext.txt").write_text("\n".join(sums_fulltext_blocks), encoding="utf-8")
    (out_dir / "N1_2_download_verify_results.txt").write_text("\n".join(verify_lines) + "\n", encoding="utf-8")
    print("\n".join(verify_lines))
    if not all_ok:
        raise SystemExit(1)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--apply", action="store_true", help="Upload corrected SHA256SUMS.txt and notes")
    ap.add_argument("--tags", nargs="*", default=DEFAULT_TAGS)
    ap.add_argument("--out-dir", type=Path, default=ROOT / "reports/ag08_evidence")
    args = ap.parse_args()
    fix_releases(args.tags, args.apply, args.out_dir)


if __name__ == "__main__":
    main()
