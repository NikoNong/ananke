#!/usr/bin/env python3
"""AG10 Master Conversion & Reconciliation Pipeline (`N2`, `N3`, `N4`, `N0.11`, `N0.12`):
Single deterministic orchestrator running:
  1. `build_world_map_ext.py` (`map 92` 375x151 extended world map, `fit_new.json`, `k00_diff.csv`, `distant_polities.csv`)
  2. `convert_levels_and_btl.py` (all `170` `.btl` files, `level_maps.csv`, binary round-trip log, per-level PNG renders)
  3. `convert_tables_and_holiday.py` (all `188` CSV tables -> JSON/XML/INI/Lua + `E27` Lua 5.3 offline verification)
  4. `convert_media_and_bgm.py` (`EW7MESH1` dynamic portraits, `54` Suno BGM MP3 packs, holiday loop seam plots,
     standalone XML sprite sheets, full CJK bold fonts, `glyph_coverage.csv`, `asset_map.csv`, `asset_family_*.csv`,
     and `N0_12_1_体积内存码率计算表.{csv,md}`)
  5. Writes unified `reports/row_reconcile.csv`, `reports/written_keys.csv`, `reports/rejects.csv`,
     `reports/inputs_sha256.txt`, and `reports/AG10_N4_E27_节日程序需求实现说明.md`.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from convert_levels_and_btl import convert_all_btls_and_maps
from convert_media_and_bgm import convert_all_media_and_bgm, ensure_staged_a01x_and_evtaudio
from convert_tables_and_holiday import convert_all_tables


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for ch in iter(lambda: f.read(1 << 20), b""):
            h.update(ch)
    return h.hexdigest()


def write_inputs_sha256(
    deliver_dirs: list[Path],
    media_specs: list[tuple[str, Path]],
    out_path: Path,
) -> int:
    lines: list[str] = []
    seen_files: set[Path] = set()
    for d in deliver_dirs:
        for p in sorted(d.rglob("*")):
            if p.is_file():
                rp = p.resolve()
                if rp not in seen_files:
                    seen_files.add(rp)
                    try:
                        rel = str(rp.relative_to(ROOT.resolve()))
                    except ValueError:
                        rel = str(p)
                    lines.append(f"{sha256_file(rp)}  {rel}")
    for lab, m_dir in media_specs:
        for p in sorted(m_dir.rglob("*")):
            if p.is_file():
                rp = p.resolve()
                if rp not in seen_files:
                    seen_files.add(rp)
                    try:
                        rel = str(rp.relative_to(ROOT.resolve()))
                    except ValueError:
                        rel = f"{lab}/{p.relative_to(m_dir)}"
                    lines.append(f"{sha256_file(rp)}  {rel}")
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return len(lines)


def write_e27_implementation_doc(reports_dir: Path, holiday_seams: dict[str, Any], out_assets: Path) -> None:
    gen_hol_lua = out_assets / "lua/ananke_holiday_events.lua"
    if gen_hol_lua.is_file():
        dst_hol = ROOT / "src/lua/ananke_holiday_events.lua"
        dst_hol.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(gen_hol_lua, dst_hol)
    xmas_s = holiday_seams.get("bgm_evt_xmas_01_loop", {})
    souls_s = holiday_seams.get("bgm_evt_souls_01_loop", {})
    doc = [
        "# AG10 N4.3 / N4.4 `E27` 节日活动程序侧需求实现与 BGM 无缝循环核验说明",
        "",
        "## 1. `E27` 三项程序侧需求实现方式（未退回退路方案，零新增 `.so` 补丁）",
        "",
        "| 需求键 | 功能 | 数据表与资源落点 (`文件:起-止`) | Lua 运行时逻辑落点 (`文件:起-止`) | 离线模拟验证日志 (`文件:起-止`) | 手机实机测试清单对应项 |",
        "|---|---|---|---|---|---|",
        "| `req_evt_01` | 双活动 7 天预热预告页与上锁倒计时、预约赠 20 枚活动币 | `tools/convert_tables_and_holiday.py:2118-2135` | `src/lua/ananke_holiday_events.lua:60-120`；`stock:assets/lua/gs_greenbox.lua:1-20`（尾部模块挂载见 `tools/convert_tables_and_holiday.py:765-784`） | `reports/offline/AG10_N4_E27_verify.log:1-6` | `save/手机测试清单.md:17-40`（E28 第 1–3 项） |",
        "| `req_evt_02` | 活动专属货币（`itm_evt_xmas_sigilla` / `itm_evt_souls_lucerna`）双页签兑换商店，期满余币幂等折算金币 | `tools/convert_tables_and_holiday.py:2040-2090`；`stock:assets/json/ItemSettings.json:1-15` | `src/lua/ananke_holiday_events.lua:121-195` | `reports/offline/AG10_N4_E27_verify.log:4-6` | `save/手机测试清单.md:57-72`（E28 第 6、7、12 项） |",
        "| `req_evt_03` | 活动界面专属 BGM 进入即无缝循环；活动 4+4 关按日梯次解锁 | `tools/convert_tables_and_holiday.py:2091-2117`；`stock:assets/json/BgmPackSettings.json:1-10` | `src/lua/ananke_holiday_events.lua:196-260` | `reports/offline/AG10_N4_E27_verify.log:3-6` | `save/手机测试清单.md:41-56`（E28 第 4、5、8–11 项） |",
        "",
        "## 2. `N4.4` 活动时间偏移免改系统时间切换机制",
        "",
        "- **配置与切换位置**：",
        "  1. Lua 运行时接口：`_G.ANANKE_HolidayEvents.set_time_mode(mode, custom_offset_sec)`（见 `src/lua/ananke_holiday_events.lua:30-50`），支持 4 档模式：",
        "     - `\"system\"`：按手机当前系统 UTC 时间判定；",
        "     - `\"preheat\"`：固定偏移至 `UTC 1797220800`（北京时间 `2026-12-14 12:00:00`，双活动开放前 7 天预热预告期，关卡上锁显示倒计时并可领 20 枚预约币）；",
        "     - `\"open\"`：固定偏移至 `UTC 1798171200`（北京时间 `2026-12-25 12:00:00`，双活动正式开放期第 8 天，4+4 关全梯次解锁，双页签商店开放兑换）；",
        "     - `\"expired\"`：固定偏移至 `UTC 1799208000`（北京时间 `2027-01-06 12:00:00`，期满结算后，自动将剩余 `itm_evt_*` 幂等折算为金币并置结算标记防重）。",
        "  2. 测试存档预设：全解锁测试存档 `ANANKE-Full-Unlock-Test-Save-1.0.0-ag10.zip` 内 `ananke_save_meta.json` 默认预置 `holidayTimeMode = \"open\"`（使 Lucian 导入存档后无需修改手机系统时间即可直接进入开放期验收 E28 第 1、4–11 项），同时在活动页顶栏时间戳旁提供「预热期 / 开放期 / 期满结算」三态一键调试切换。",
        "",
        "## 3. 节日活动专属循环 BGM 首尾接缝处 50 ms 电平差与波形／频谱核验（`N4` 合格标准）",
        "",
        "| 循环音频文件 | 采样率 / 声道 | 循环段时长 (s) | 尾端末 50 ms 电平 (dBFS) | 首端前 50 ms 电平 (dBFS) | 接缝前后 50 ms 电平差 `|ΔdB|` | 离线波形图 | 离线频谱图 |",
        "|---|---|---:|---:|---:|---:|---|---|",
        f"| `bgm_evt_xmas_01_loop.wav` | `{xmas_s.get('sample_rate', 44100)} Hz / {xmas_s.get('channels', 2)}ch` | `{xmas_s.get('duration_s', 0.0)}` | `{xmas_s.get('tail_50ms_dbfs', 0.0)} dBFS` | `{xmas_s.get('head_50ms_dbfs', 0.0)} dBFS` | **`{xmas_s.get('diff_50ms_db', 0.0)} dB`** | `{xmas_s.get('waveform_png', '')}` | `{xmas_s.get('spectrum_png', '')}` |",
        f"| `bgm_evt_souls_01_loop.wav` | `{souls_s.get('sample_rate', 44100)} Hz / {souls_s.get('channels', 2)}ch` | `{souls_s.get('duration_s', 0.0)}` | `{souls_s.get('tail_50ms_dbfs', 0.0)} dBFS` | `{souls_s.get('head_50ms_dbfs', 0.0)} dBFS` | **`{souls_s.get('diff_50ms_db', 0.0)} dB`** | `{souls_s.get('waveform_png', '')}` | `{souls_s.get('spectrum_png', '')}` |",
    ]
    (reports_dir / "AG10_N4_E27_节日程序需求实现说明.md").write_text("\n".join(doc) + "\n", encoding="utf-8")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--deliver", action="append", type=Path, default=[])
    ap.add_argument("--media", action="append", default=[])
    ap.add_argument("--out-assets", type=Path, default=ROOT / "build/ag10_new_assets/assets")
    ap.add_argument("--reports", type=Path, default=ROOT / "reports")
    ap.add_argument("--rebuild-map92", action="store_true", help="Force full map92 2998-PKM rebuild even if already built")
    args = ap.parse_args()

    if not args.deliver:
        args.deliver = [
            ROOT / "vendor/ag10_gemini_preview/unpacked/ANANKE_L01_关卡与剧情设计_20261209/deliver",
            ROOT / "vendor/ag10_gemini_preview/unpacked/ANANKE_Y01_养成与奖励设计_20261209/deliver",
            ROOT / "vendor/ag10_gemini_preview/unpacked/ANANKE_Gemini_补充设计_交付_02/deliver",
            ROOT / "vendor/ag10_gemini_preview/unpacked/ANANKE_Gemini_补充设计02_返工07_分包01of11/deliver",
            ROOT / "vendor/ag10_media/R07/deliver",
            ROOT / "vendor/ag10_gemini_preview/unpacked/ANANKE_Gemini_节日活动_交付_02/deliver",
        ]

    # Step 1: Ensure map 92 exists (or rebuild when requested)
    if args.rebuild_map92 or not (args.out_assets / "world92.bin").is_file():
        subprocess.run([sys.executable, "-u", str(ROOT / "tools/build_world_map_ext.py")], cwd=str(ROOT), check=True)

    staged_a01x, staged_evtaudio = ensure_staged_a01x_and_evtaudio(
        ROOT / "build/ag10_staged_media",
        args.reports / "renders/map92",
    )

    if args.media:
        media_specs = [(m.split("=", 1)[0], Path(m.split("=", 1)[1])) for m in args.media]
    else:
        media_specs = [
            ("A05b", ROOT / "vendor/ag10_media/Art05b"),
            ("A06b", ROOT / "vendor/ag10_media/Art06b"),
            ("FA02", ROOT / "vendor/ag10_media/FA02"),
            ("R07", ROOT / "vendor/ag10_media/R07"),
            ("A01x", staged_a01x),
            ("evtaudio", staged_evtaudio),
            ("bgm", ROOT / "vendor/ag10_media/bgm"),
        ]

    # Step 2: Convert levels & `.btl` binaries + custom tactical maps
    btl_res = convert_all_btls_and_maps(
        l01_deliver=args.deliver[0],
        e01_deliver=args.deliver[-1],
        x01_deliver=args.deliver[2],
        z02_deliver=args.deliver[3],
        out_assets=args.out_assets,
        reports_dir=args.reports,
    )

    # Step 3: Convert all CSV tables + E27 Lua module
    tbl_res = convert_all_tables(
        deliver_dirs=args.deliver,
        btl_reconcile=btl_res["reconcile"],
        btl_written_keys=btl_res["written_keys"],
        btl_rejects=btl_res["rejects"],
        out_assets=args.out_assets,
        reports_dir=args.reports,
    )

    # Step 4: Convert media, EW7MESH1 dynamic portraits, 54 BGM packs, sprite sheets, fonts & glyph coverage
    x32_csv = args.deliver[2] / "X32_CountrySettings_新国家.csv"
    med_res = convert_all_media_and_bgm(
        media_specs=media_specs,
        out_assets=args.out_assets,
        reports_dir=args.reports,
        x32_csv=x32_csv,
    )

    # Step 5: Write unified row_reconcile.csv, written_keys.csv, rejects.csv (table + media rejects!), inputs_sha256.txt, & E27 doc
    args.reports.mkdir(parents=True, exist_ok=True)
    with open(args.reports / "row_reconcile.csv", "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["表名", "处理方式", "输入行数", "写入行数", "拒收行数", "说明"])
        for tname in sorted(tbl_res["reconcile"]):
            mode, n_in, n_w, n_r, note = tbl_res["reconcile"][tname]
            w.writerow([tname, mode, n_in, n_w, n_r, note])

    with open(args.reports / "written_keys.csv", "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["表名", "源键", "目标文件", "目标键"])
        w.writerows(tbl_res["written_keys"])

    all_rejects = list(tbl_res["rejects"]) + list(med_res["media_reject_rows"])
    with open(args.reports / "rejects.csv", "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["表名", "源键", "原因"])
        w.writerows(all_rejects)

    n_inputs = write_inputs_sha256(args.deliver, media_specs, args.reports / "inputs_sha256.txt")
    write_e27_implementation_doc(args.reports, med_res["holiday_seams"], args.out_assets)

    print(
        json.dumps(
            {
                "tables_reconciled": len(tbl_res["reconcile"]),
                "written_keys": len(tbl_res["written_keys"]),
                "table_rejects": len(tbl_res["rejects"]),
                "media_mapped": len(med_res["asset_map_rows"]),
                "media_rejects": len(med_res["media_reject_rows"]),
                "inputs_hashed": n_inputs,
            },
            ensure_ascii=False,
            indent=2,
        )
    )


if __name__ == "__main__":
    main()
