#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""ANANKE · 补充工单 11：更新 docs/index.html 挂载 N0 门禁校验与拦截报告直链及 SHA-256 校验值。"""

from __future__ import annotations

import hashlib
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent


def sha256_file(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()


def fmt_size(num_bytes: int) -> str:
    if num_bytes >= 1024 * 1024:
        return f"{num_bytes / (1024 * 1024):.2f} MB ({num_bytes:,} B)"
    if num_bytes >= 1024:
        return f"{num_bytes / 1024:.1f} KB ({num_bytes:,} B)"
    return f"{num_bytes} B"


def main() -> None:
    dist_dir = ROOT / "build/dist"
    zip_path = dist_dir / "ANANKE_AG_11_N0_Gate_Report.zip"
    scan_path = dist_dir / "AG11_final_zip_secret_scan.log"
    sums_path = ROOT / "docs/ag11_n0_gate/SHA256SUMS.txt"

    zip_bytes = zip_path.stat().st_size
    zip_sha = sha256_file(zip_path)
    scan_bytes = scan_path.stat().st_size
    scan_sha = sha256_file(scan_path)
    sums_bytes = sums_path.stat().st_size
    sums_sha = sha256_file(sums_path)

    zip_kb = f"{zip_bytes / 1024:.1f} KB" if zip_bytes < 1024 * 1024 else f"{zip_bytes / (1024 * 1024):.2f} MB"

    index_path = ROOT / "docs/index.html"
    html = index_path.read_text(encoding="utf-8")

    # 若已插入旧版 ag11-n0-gate 区块则先移除重插，保持幂等
    start_marker = "      <!-- AG11_N0_GATE_START -->"
    end_marker = "      <!-- AG11_N0_GATE_END -->"
    if start_marker in html and end_marker in html:
        s = html.index(start_marker)
        e = html.index(end_marker) + len(end_marker) + 1
        html = html[:s] + html[e:]

    sha_start = "          <!-- AG11_SHA_START -->"
    sha_end = "          <!-- AG11_SHA_END -->"
    if sha_start in html and sha_end in html:
        s = html.index(sha_start)
        e = html.index(sha_end) + len(sha_end) + 1
        html = html[:s] + html[e:]

    ag11_block = f"""      <!-- AG11_N0_GATE_START -->
      <h2 class="sec-heading">Purgatory 12.9 补充工单 11 · Gemini 09 回传 N0 门禁校验与拦截报告（Release ag11-n0-gate）</h2>
      <p class="sec-desc">
        按补充工单 11 对 Gemini 09 交付总文件夹全部 51 个文件完成 SHA-256 与字节数逐项核对（0 不一致），并以我方 24 个官方验收脚本（补丁 01 更新版，24/24 MD5 一致）对 8 个交付包逐包运行全量 153 次调用：检出 <strong>9 次非 0 退出码（rc=1，涉及 L01、Y01、E01、Art06b、Audit10 共 5 个包）</strong> 及跨包表头注入 <span class="mono-inline">Id</span> 规避 <span class="mono-inline">loophole_check.py</span> C3、擅改/删空官方模板只读预填行等问题。依 N0.4、N0.5、N1、N3.3 硬规定<strong>已立即停止 N1 接入，全程零修改 Gemini 数据与官方脚本</strong>，原样交付全部日志、退出码汇总与附原始数据行的回报表。
      </p>
      <div class="secondary-row" style="margin-top: 0;">
        <a class="btn-secondary" href="https://github.com/NikoNong/ananke/releases/download/ag11-n0-gate/ANANKE_AG_11_N0_Gate_Report.zip" target="_blank" rel="noopener">
          下载工单 11 门禁证据包 (GitHub Release)
        </a>
        <a class="btn-secondary" href="ag11_n0_gate/ANANKE_AG_11_N0_Gate_Report.zip" download="ANANKE_AG_11_N0_Gate_Report.zip">
          Pages 镜像 (.zip · {zip_kb})
        </a>
      </div>
      <p class="btn-caption">{fmt_size(zip_bytes)} · <a class="doc-link" href="https://github.com/NikoNong/ananke/releases/download/ag11-n0-gate/SHA256SUMS.txt" target="_blank" rel="noopener">Release SHA256SUMS.txt</a> · <a class="doc-link" href="https://github.com/NikoNong/ananke/releases/download/ag11-n0-gate/MD5SUMS.txt" target="_blank" rel="noopener">Release MD5SUMS.txt</a> · <a class="doc-link" href="ag11_n0_gate/SHA256SUMS.txt" download="SHA256SUMS.txt">Pages SHA256SUMS.txt</a> · <a class="doc-link" href="phase0/read.html?doc=ag11/AG11_final_zip_secret_scan.log">零机密自扫日志</a></p>

      <ul class="bullet-list" style="margin-top: 18px; margin-bottom: 26px;">
        <li>
          <strong>门禁失败项原始输出与对应数据行报告（含自检表）</strong>：
          <a class="doc-link" href="phase0/read.html?doc=ag11/N0_4_失败项原始输出与对应数据行报告.md">在线阅读失败项与数据行对照报告</a> ·
          <a class="doc-link" href="phase0/read.html?doc=ag11/AG11_自检表.csv">AG11_自检表.csv</a> ·
          <a class="doc-link" href="phase0/ag11/N3_数据问题回报.csv" download="N3_数据问题回报.csv">下载 N3_数据问题回报.csv</a> ·
          <a class="doc-link" href="phase0/read.html?doc=ag11/N3_数据问题回报.csv">在线查阅 N3_数据问题回报.csv</a>
        </li>
        <li>
          <strong>N0.2–N0.4 全量原样校验表与无删减运行日志</strong>：
          <a class="doc-link" href="phase0/read.html?doc=ag11/N0_2_文件校验.csv">N0_2_文件校验.csv (51/51)</a> ·
          <a class="doc-link" href="phase0/ag11/N0_2_文件校验.csv" download="N0_2_文件校验.csv">下载 N0_2</a> ·
          <a class="doc-link" href="phase0/read.html?doc=ag11/N0_3_脚本MD5校验.csv">N0_3_脚本MD5校验.csv (24/24)</a> ·
          <a class="doc-link" href="phase0/read.html?doc=ag11/N0_4_退出码汇总.csv">N0_4_退出码汇总.csv</a> ·
          <a class="doc-link" href="phase0/ag11/N0_4_退出码汇总.csv" download="N0_4_退出码汇总.csv">下载退出码汇总</a> ·
          <a class="doc-link" href="phase0/read.html?doc=ag11/N0_4_脚本运行.log">在线查看 N0_4_脚本运行.log</a> ·
          <a class="doc-link" href="phase0/ag11/N0_4_脚本运行.log" download="N0_4_脚本运行.log">下载原样运行日志</a>
        </li>
      </ul>
      <!-- AG11_N0_GATE_END -->
"""

    anchor = '    <section class="section" id="phase0-reports">\n'
    assert anchor in html, "Could not find #phase0-reports section in docs/index.html"
    html = html.replace(anchor, anchor + ag11_block, 1)

    sha_rows = f"""          <!-- AG11_SHA_START -->
          <div class="checksum-row">
            <div class="checksum-meta">
              <span class="checksum-file">ANANKE_AG_11_N0_Gate_Report.zip (Release ag11-n0-gate)</span>
              <span class="checksum-bytes">{fmt_size(zip_bytes)}</span>
            </div>
            <div class="checksum-hash-line">
              <code class="checksum-hash">{zip_sha}</code>
            </div>
          </div>
          <div class="checksum-row">
            <div class="checksum-meta">
              <span class="checksum-file">AG11_final_zip_secret_scan.log (Release ag11-n0-gate)</span>
              <span class="checksum-bytes">{fmt_size(scan_bytes)}</span>
            </div>
            <div class="checksum-hash-line">
              <code class="checksum-hash">{scan_sha}</code>
            </div>
          </div>
          <div class="checksum-row">
            <div class="checksum-meta">
              <span class="checksum-file">SHA256SUMS.txt (Pages ag11_n0_gate)</span>
              <span class="checksum-bytes">{fmt_size(sums_bytes)}</span>
            </div>
            <div class="checksum-hash-line">
              <code class="checksum-hash">{sums_sha}</code>
            </div>
          </div>
          <!-- AG11_SHA_END -->
"""
    sha_anchor = '        <div class="checksum-list">\n'
    pos = html.find(sha_anchor, html.find('id="phase0-sha-details"'))
    assert pos != -1, "Could not find phase0-sha-details checksum-list"
    insert_at = pos + len(sha_anchor)
    html = html[:insert_at] + sha_rows + html[insert_at:]

    index_path.write_text(html, encoding="utf-8")
    print("Updated docs/index.html with AG11 N0 Gate links and SHA-256 rows.")


if __name__ == "__main__":
    main()
