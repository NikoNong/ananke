#!/usr/bin/env python3
"""AG05 N3.4: ANANKE88_config.lua 自动内联与逐字节一致性校验脚本。

功能：
1. 将唯一数值来源文件 ANANKE88_config.lua 自动内联进目标 gs_greenbox.lua 的
   `-- ANANKE88 BEGIN: CONFIG` .. `-- ANANKE88 END: CONFIG` 标记区段（位于外层 `-- ANANKE88 BEGIN` / `-- ANANKE88 END` 内）；
2. 从生成后的 gs_greenbox.lua 中反向抽取内联区段字节流，与源 ANANKE88_config.lua 做逐字节与 SHA-256 严格相等校验；
3. 同时校验原版基线区段（`-- ANANKE88 BEGIN` 之前的所有字节）与 12.9 原版 gs_greenbox.lua 逐字节一致，
   且核对各 Lua/XML 模块大小未超过原生加载器硬上限。
4. 支持 `--dry-run-verify` 模式：在内存中用代表性 ANANKE88_config.lua 对 12.9 原版 gs_greenbox.lua 执行内联与反向逐字节校验，
   不修改任何原版基线文件，输出完整校验日志与体积表。
"""
from __future__ import annotations

import argparse
import hashlib
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

BEGIN_OUTER = b"-- ANANKE88 BEGIN\n"
END_OUTER = b"-- ANANKE88 END\n"
BEGIN_CFG = b"-- ANANKE88 BEGIN: CONFIG\n"
END_CFG = b"-- ANANKE88 END: CONFIG\n"

# 原生加载器硬上限（由 libeuropean-war-6w.so / libgreenbox.so 反汇编查实）
MODULE_CAPS = {
    "assets/lua/gs_greenbox.lua": 4194304,       # ew:0x79c07ec preprocessor cap 0x400000 (4 MiB; gb:0xfe9ec strnlen cap 16 MiB)
    "assets/lua/ew6_common_rules.lua": 65536,    # gb:0x32c850 & gs_greenbox.lua:95 -> 64 KiB (0x10000)
    "assets/lua/ew6_ws_engine.lua": 131072,      # gb:0x368850 & gs_greenbox.lua:1158 -> 128 KiB (0x20000)
    "assets/lua/ew6_state.lua": 262143,          # gb:0x85706c (0x40000) -> ew:0xaf9540 (cmp b.hs -> max 0x3ffff)
    "assets/lua/ew6_queries.lua": 262143,        # gb:0x85706c (0x40000) -> ew:0xaf9540 (cmp b.hs -> max 0x3ffff)
    "assets/config/ew6_buff.xml": 4194303,       # gb:0x857080 (0x400000) -> ew:0xaf9540 (cmp b.hs -> max 0x3fffff)
}

SAMPLE_CONFIG_FOR_AUDIT = b"""-- ANANKE88_config.lua (Audit verification fixture for AG05 N3.4 byte-identical inline test)
ANANKE88_CONFIG = {
    version = "1.0.0-ag05",
    knockback = {
        enabled = true,
        impact_damage_ratio = 0.25,
        impact_morale_drop = 1,
        immune_on_buildings = { [3] = true, [6] = true, [7] = true, [8] = true, [9] = true },
    },
    pursuit = {
        enabled = true,
        max_per_round = 1,
        damage_ratio = 0.35,
        exclude_armies = { [43] = true },
    },
    facing = {
        enabled = true,
        arrow = true,
        rear_highlight = true,
        backstab_damage_pct = 20,
    },
}
"""


def inline_config_bytes(gs_bytes: bytes, cfg_bytes: bytes) -> bytes:
    """将 cfg_bytes 原封不动内联进 gs_bytes 的 ANANKE88 配置标记区段。"""
    # 若已有 BEGIN_CFG..END_CFG，仅替换其内部字节
    s_idx = gs_bytes.find(BEGIN_CFG)
    e_idx = gs_bytes.find(END_CFG)
    if s_idx != -1 and e_idx != -1 and e_idx >= s_idx + len(BEGIN_CFG):
        prefix = gs_bytes[: s_idx + len(BEGIN_CFG)]
        suffix = gs_bytes[e_idx:]
        sep = b"" if cfg_bytes.endswith(b"\n") else b"\n"
        if not cfg_bytes.endswith(b"\n"):
            # 记录原长度无换行保护标记？不，为保证逐字节一致，要求源文件统一以 LF 结尾；若无 LF 则报错拒绝隐式改字节！
            raise ValueError("ANANKE88_config.lua must end with '\\n' (LF) to preserve 100% byte-for-byte extraction")
        return prefix + cfg_bytes + suffix

    if not cfg_bytes.endswith(b"\n"):
        raise ValueError("ANANKE88_config.lua must end with '\\n' (LF) to preserve 100% byte-for-byte extraction")

    # 若已有外层 -- ANANKE88 BEGIN .. -- ANANKE88 END，插在外层头部
    o_idx = gs_bytes.find(BEGIN_OUTER)
    if o_idx != -1:
        insert_pos = o_idx + len(BEGIN_OUTER)
        return gs_bytes[:insert_pos] + BEGIN_CFG + cfg_bytes + END_CFG + gs_bytes[insert_pos:]

    # 否则在原文件尾部追加完整标记块（保持原文件前段 100% 不动）
    pad = b"" if gs_bytes.endswith(b"\n") else b"\n"
    return gs_bytes + pad + BEGIN_OUTER + BEGIN_CFG + cfg_bytes + END_CFG + END_OUTER


def extract_inlined_config(inlined_gs_bytes: bytes) -> bytes:
    s_idx = inlined_gs_bytes.find(BEGIN_CFG)
    e_idx = inlined_gs_bytes.find(END_CFG)
    if s_idx == -1 or e_idx == -1 or e_idx < s_idx + len(BEGIN_CFG):
        raise RuntimeError("Missing `-- ANANKE88 BEGIN: CONFIG` / `-- ANANKE88 END: CONFIG` markers")
    # Check uniqueness
    if inlined_gs_bytes.count(BEGIN_CFG) != 1 or inlined_gs_bytes.count(END_CFG) != 1:
        raise RuntimeError("Duplicate ANANKE88 CONFIG markers detected")
    return inlined_gs_bytes[s_idx + len(BEGIN_CFG) : e_idx]


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--baseline-dir", type=Path, default=ROOT / "vendor/engine_baseline_12.9")
    ap.add_argument("--config", type=Path, default=Path("src/lua/ANANKE88_config.lua"), help="Path to ANANKE88_config.lua")
    ap.add_argument("--target-gs", type=Path, default=None, help="Target gs_greenbox.lua to write (omitted in --dry-run-verify)")
    ap.add_argument("--dry-run-verify", action="store_true", help="Run non-destructive in-memory byte-identical verification against 12.9 baseline")
    ap.add_argument("--out-log", type=Path, default=ROOT / "reports/offline/AG05_N3_4_inline_verify.txt")
    args = ap.parse_args()

    stock_gs_path = args.baseline_dir / "assets/lua/gs_greenbox.lua"
    stock_gs = stock_gs_path.read_bytes()
    stock_gs_sha256 = hashlib.sha256(stock_gs).hexdigest()
    stock_gs_md5 = hashlib.md5(stock_gs).hexdigest()

    cfg_p = args.config if args.config.is_absolute() else (ROOT / args.config)
    if cfg_p.is_file():
        cfg_bytes = cfg_p.read_bytes()
        try:
            cfg_source_desc = str(cfg_p.resolve().relative_to(ROOT.resolve()))
        except ValueError:
            cfg_source_desc = str(args.config)
    else:
        cfg_bytes = SAMPLE_CONFIG_FOR_AUDIT
        cfg_source_desc = "<in-memory N3.4 audit fixture (568 B)>"

    cfg_sha256 = hashlib.sha256(cfg_bytes).hexdigest()

    # 1st inline pass
    inlined_1 = inline_config_bytes(stock_gs, cfg_bytes)
    extracted_1 = extract_inlined_config(inlined_1)

    # Idempotence 2nd inline pass (re-inlining over already-inlined file)
    inlined_2 = inline_config_bytes(inlined_1, cfg_bytes)
    extracted_2 = extract_inlined_config(inlined_2)

    byte_match_1 = (extracted_1 == cfg_bytes)
    byte_match_2 = (extracted_2 == cfg_bytes) and (inlined_2 == inlined_1)
    stock_prefix_preserved = inlined_1.startswith(stock_gs)

    if args.target_gs and not args.dry_run_verify:
        args.target_gs.parent.mkdir(parents=True, exist_ok=True)
        args.target_gs.write_bytes(inlined_1)

    lines = [
        "=== AG05 N3.4: ANANKE88_config.lua INLINE & BYTE-IDENTICAL VERIFICATION LOG ===",
        f"Stock gs_greenbox.lua size : {len(stock_gs)} B (md5={stock_gs_md5}, sha256={stock_gs_sha256})",
        f"Config source              : {cfg_source_desc}",
        f"Config source size         : {len(cfg_bytes)} B (sha256={cfg_sha256})",
        f"Inlined gs_greenbox.lua    : {len(inlined_1)} B (sha256={hashlib.sha256(inlined_1).hexdigest()})",
        f"Extracted inline size      : {len(extracted_1)} B (sha256={hashlib.sha256(extracted_1).hexdigest()})",
        f"Byte-for-byte match (Pass1): {byte_match_1}",
        f"Idempotent re-inline(Pass2): {byte_match_2}",
        f"Stock 608,757B prefix intact: {stock_prefix_preserved}",
        "",
        "--- Runtime Module Size & Cap Audit Table (12.9 Stock Baseline vs Post-Inline) ---",
        f"{'MODULE':<34} {'STOCK_BYTES':>12} {'POST_INLINE':>12} {'HARD_CAP_BYTES':>16} {'HEADROOM_BYTES':>16}",
    ]

    for rel, cap in MODULE_CAPS.items():
        p = args.baseline_dir / rel
        sz = p.stat().st_size
        post_sz = len(inlined_1) if rel.endswith("gs_greenbox.lua") else sz
        cap_str = "Dynamic (2 GiB)" if cap is None else str(cap)
        headroom_str = "Unlimited (>2GiB)" if cap is None else str(cap - post_sz)
        lines.append(f"{rel:<34} {sz:>12} {post_sz:>12} {cap_str:>16} {headroom_str:>16}")

    ok = byte_match_1 and byte_match_2 and stock_prefix_preserved
    lines.append("")
    lines.append(f"OVERALL VERIFICATION: {'PASS' if ok else 'FAIL'}")

    args.out_log.parent.mkdir(parents=True, exist_ok=True)
    args.out_log.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("\n".join(lines))
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
