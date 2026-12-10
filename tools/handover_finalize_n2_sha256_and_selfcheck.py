#!/usr/bin/env python3
"""Generate N2_交接包SHA256.csv (N2.5) and run mandatory git log -p + Release asset list secret self-check (N2.4)."""
from __future__ import annotations

import csv
import hashlib
import json
import os
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST_JSON = ROOT / "handover/release_handover_20261210_manifest.json"
SELFCHECK_TXT = ROOT / "handover/N2_4_自查结果_git_log与Release清单.txt"
OUT_SHA_CSV = ROOT / "N2_交接包SHA256.csv"

FORBIDDEN_EXTS = (".jks", ".p12", ".keystore", ".pem", ".pk8", ".pfx", ".seed", ".secret")
PAT_RE = re.compile(r"(?:ghp_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]{20,})")
PEM_PRIV_RE = re.compile(r"-----BEGIN [A-Z0-9 ]*PRIVATE KEY-----")


def hash_file(path: Path) -> tuple[int, str, str]:
    md5 = hashlib.md5()
    sha = hashlib.sha256()
    sz = 0
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            sz += len(chunk)
            md5.update(chunk)
            sha.update(chunk)
    return sz, md5.hexdigest(), sha.hexdigest()


def load_vault_secrets() -> list[tuple[str, str]]:
    """Load local vault secrets (outside repo, ~/.android/.ananke_vault.json) strictly in memory for 0-hit verification."""
    vault_p = Path.home() / ".android/.ananke_vault.json"
    out: list[tuple[str, str]] = []
    if vault_p.is_file():
        data = json.loads(vault_p.read_text(encoding="utf-8"))
        for k, v in data.items():
            if isinstance(v, str) and len(v) >= 4:
                out.append((f"vault:{k}", v))
    for env_k in ("ANANKE_KS_PASS", "ANANKE_OLD_KS_PASS", "ANANKE_ZIP_PASS", "ANANKE_P12_PASS", "ANANKE_GH_TOKEN"):
        ev = os.environ.get(env_k, "").strip()
        if ev and len(ev) >= 4:
            out.append((f"env:{env_k}", ev))
    return out


def build_n2_sha256_csv() -> tuple[int, int]:
    """Write N2_交接包SHA256.csv covering every git-tracked file on the branch + every Release asset."""
    raw_tracked = subprocess.check_output(["git", "ls-files", "-z"], cwd=str(ROOT)).decode("utf-8").split("\x00")
    tracked = [t for t in sorted(x for x in raw_tracked if x) if t != "N2_交接包SHA256.csv"]

    rel_data = json.loads(MANIFEST_JSON.read_text(encoding="utf-8"))
    uploaded_assets = rel_data["uploaded_assets"]
    whole_files = rel_data["logical_whole_files"]

    rows: list[list[str]] = []
    for rel in tracked:
        fp = ROOT / rel
        assert fp.is_file(), f"Tracked git file missing on disk: {rel}"
        sz, md5_h, sha_h = hash_file(fp)
        if sz >= 100_000_000:
            raise RuntimeError(f"Git-tracked file exceeds 100 MB limit: {rel} ({sz} B)")
        if rel.lower().endswith(FORBIDDEN_EXTS):
            raise RuntimeError(f"SECURITY BLOCK: forbidden keyfile tracked in git: {rel}")
        rows.append([
            "branch:handover-ag-to-codex-20261210",
            rel,
            str(sz),
            sha_h,
            md5_h,
            "Git 交接分支受管文本/源码/脚本/报告文件",
        ])

    for asset in uploaded_assets:
        rows.append([
            "release:handover-20261210 (uploaded_asset)",
            asset["asset_name"],
            str(asset["bytes"]),
            asset["sha256"],
            asset["md5"],
            asset["category"],
        ])

    for wf in whole_files:
        if wf["is_split"]:
            rows.append([
                "release:handover-20261210 (reassembled_whole_file)",
                wf["logical_name"],
                str(wf["bytes"]),
                wf["sha256"],
                wf["md5"],
                f"由 {' + '.join(wf['parts'])} 合并还原后的完整文件 ({wf['category']})",
            ])

    with OUT_SHA_CSV.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["所在位置", "文件路径或Release资产名", "字节数", "sha256", "md5", "说明"])
        w.writerows(rows)

    return len(tracked), len(uploaded_assets)


def run_n2_4_selfcheck() -> None:
    """Audit git log -p origin/main..HEAD, working tree tracked files, and Release handover-20261210 asset list."""
    secrets = load_vault_secrets()
    branch = subprocess.check_output(["git", "branch", "--show-current"], cwd=str(ROOT)).decode().strip()
    main_sha = subprocess.check_output(["git", "rev-parse", "main"], cwd=str(ROOT)).decode().strip()
    origin_main_sha = subprocess.check_output(["git", "rev-parse", "origin/main"], cwd=str(ROOT)).decode().strip()
    assert main_sha == origin_main_sha, "main diverged from origin/main!"

    docs_diff = subprocess.check_output(["git", "diff", "origin/main..HEAD", "--", "docs/"], cwd=str(ROOT)).decode()
    assert docs_diff == "", "N2.2 VIOLATION: docs/ was modified!"

    # 1. git log -p origin/main..HEAD scan
    patch_text = subprocess.check_output(["git", "log", "-p", "origin/main..HEAD"], cwd=str(ROOT)).decode("utf-8", errors="replace")
    pat_hits_git = len(PAT_RE.findall(patch_text))
    pem_hits_git = len(PEM_PRIV_RE.findall(patch_text))
    secret_hits_git = 0
    for _label, val in secrets:
        secret_hits_git += patch_text.count(val)

    # Check added files in git diff -z --name-only origin/main..HEAD
    changed_files = [x for x in subprocess.check_output(["git", "diff", "-z", "--name-only", "origin/main..HEAD"], cwd=str(ROOT)).decode("utf-8").split("\x00") if x]
    keyfile_hits_git = sum(1 for p in changed_files if p.lower().endswith(FORBIDDEN_EXTS))

    # 2. All tracked files scan for PAT / PEM / keyfile extensions / secrets
    tracked = [x for x in subprocess.check_output(["git", "ls-files", "-z"], cwd=str(ROOT)).decode("utf-8").split("\x00") if x]
    tracked_keyfile_hits = 0
    tracked_pat_hits = 0
    tracked_pem_hits = 0
    tracked_secret_hits = 0
    max_tracked_size = 0
    max_tracked_file = ""
    for rel in tracked:
        if rel.lower().endswith(FORBIDDEN_EXTS):
            tracked_keyfile_hits += 1
        fp = ROOT / rel
        assert fp.is_file(), f"Tracked file missing: {rel}"
        sz = fp.stat().st_size
        if sz > max_tracked_size:
            max_tracked_size = sz
            max_tracked_file = rel
        raw = fp.read_bytes()
        if raw[:4] == b"\xfe\xed\xfe\xed":
            tracked_keyfile_hits += 1
        txt = raw.decode("utf-8", errors="ignore")
        tracked_pat_hits += len(PAT_RE.findall(txt))
        tracked_pem_hits += len(PEM_PRIV_RE.findall(txt))
        for _label, val in secrets:
            tracked_secret_hits += txt.count(val)

    # 3. Release handover-20261210 asset list inspection
    rel_data = json.loads(MANIFEST_JSON.read_text(encoding="utf-8"))
    live_assets = rel_data["live_github_assets"]
    rel_keyfile_hits = sum(
        1 for a in live_assets
        if a["name"].lower().endswith(FORBIDDEN_EXTS) or "with-keystore" in a["name"].lower() or "keystore" in a["name"].lower()
    )
    assert rel_data["prerelease"] is True, "Release handover-20261210 MUST be prerelease=True!"

    assert pat_hits_git == 0, f"PAT hit in git log -p: {pat_hits_git}"
    assert pem_hits_git == 0, f"PEM private key hit in git log -p: {pem_hits_git}"
    assert secret_hits_git == 0, f"Password/secret hit in git log -p: {secret_hits_git}"
    assert keyfile_hits_git == 0, f"Keyfile hit in git diff: {keyfile_hits_git}"
    assert tracked_keyfile_hits == 0, f"Tracked keyfile hit: {tracked_keyfile_hits}"
    assert tracked_pat_hits == 0, f"Tracked PAT hit: {tracked_pat_hits}"
    assert tracked_pem_hits == 0, f"Tracked PEM hit: {tracked_pem_hits}"
    assert tracked_secret_hits == 0, f"Tracked secret hit: {tracked_secret_hits}"
    assert rel_keyfile_hits == 0, f"Release keyfile hit: {rel_keyfile_hits}"

    commits_out = subprocess.check_output(["git", "log", "--oneline", "origin/main..HEAD"], cwd=str(ROOT)).decode().strip()
    diff_stat = subprocess.check_output(["git", "diff", "--stat", "origin/main..HEAD"], cwd=str(ROOT)).decode().strip()

    report_lines = [
        "=== ANANKE 交接单 01 N2.4 提交前强制安全自查报告（git log -p + 分支全文件 + Release 资产列表） ===",
        f"当前交接分支: {branch}",
        f"主分支隔离核验: main == origin/main == {main_sha} (0 改动推送至 main)",
        f"下载页 docs/ 零改动核验: git diff origin/main..HEAD -- docs/ 输出为空 (0 行改动)",
        "",
        "--- [1] git log -p origin/main..HEAD 新增提交补丁流扫描结果 ---",
        f"扫描补丁流总字节数: {len(patch_text.encode('utf-8')):,} B",
        f"新增/修改文件数: {len(changed_files)}",
        f"已加载内存口令/令牌特征项数: {len(secrets)} 项（含签名库新旧口令、历史压缩口令、历史 p12 口令及当前会话令牌，值不落盘）",
        f"密钥文件扩展名 (.jks/.p12/.keystore/.pem/.pk8/.pfx/.seed) 命中数: {keyfile_hits_git}",
        f"PEM 私钥头 (-----BEGIN * PRIVATE KEY-----) 命中数: {pem_hits_git}",
        f"GitHub PAT 令牌正则 (ghp_* / github_pat_*) 命中数: {pat_hits_git}",
        f"全部口令与敏感字面量命中数: {secret_hits_git}",
        "新增提交列表 (origin/main..HEAD):",
        commits_out or "(当前正在生成首笔或增量交接提交)",
        "",
        "--- [2] 分支全量受管文件 (git ls-files) 扫描与单文件 <100MB 核验 ---",
        f"分支受管文件总数: {len(tracked)}",
        f"最大单文件: {max_tracked_file} ({max_tracked_size:,} B < 100,000,000 B)",
        f"密钥扩展名与 JKS (0xFEEDFEED) 文件头命中数: {tracked_keyfile_hits}",
        f"PEM 私钥头命中数: {tracked_pem_hits}",
        f"GitHub PAT 令牌正则命中数: {tracked_pat_hits}",
        f"全部口令与敏感字面量命中数: {tracked_secret_hits}",
        "",
        f"--- [3] GitHub Pre-Release ({rel_data['tag_name']}) 线上实际文件列表自查 ---",
        f"Release URL: {rel_data['html_url']}",
        f"prerelease 标记: {rel_data['prerelease']} (draft={rel_data['draft']})",
        f"线上附件总数: {len(live_assets)}",
        f"附件名含密钥/keystore 命中数: {rel_keyfile_hits}",
        "线上 Release 资产逐项清单 (文件名 | 字节数):",
    ]
    for idx, a in enumerate(live_assets, 1):
        report_lines.append(f"  [{idx:02d}] {a['name']} | {a['size']:,} B")

    report_lines.extend([
        "",
        "--- [4] git diff --stat origin/main..HEAD 摘要 ---",
        diff_stat,
        "",
        "自查最终结论: PASS（密钥文件 0、私钥头 0、口令 0、GitHub Token 0、main 分支与 docs/ 下载页 0 改动）。",
        "",
    ])
    SELFCHECK_TXT.write_text("\n".join(report_lines), encoding="utf-8")
    print(f"[N2.4] Self-check PASSED -> {SELFCHECK_TXT}")


def main() -> None:
    t_cnt, a_cnt = build_n2_sha256_csv()
    print(f"[N2.5] Wrote {OUT_SHA_CSV} (branch_files={t_cnt}, release_assets={a_cnt})")
    run_n2_4_selfcheck()
    # Re-generate N2_交接包SHA256.csv once more so SELFCHECK_TXT's updated SHA-256 is exact!
    t_cnt, a_cnt = build_n2_sha256_csv()
    print(f"[N2.5] Finalized {OUT_SHA_CSV} (branch_files={t_cnt}, release_assets={a_cnt})")


if __name__ == "__main__":
    main()
