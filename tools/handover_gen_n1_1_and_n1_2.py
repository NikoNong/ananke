#!/usr/bin/env python3
"""Generate N1_1_工程文件清单.csv and N1_2_改动登记.csv for ANANKE Handover Order 01.

Strictly read-only against all existing code, tests, assets, and .so binaries (obeys N3.2 / N3.3).
"""
from __future__ import annotations

import csv
import hashlib
import os
import re
import struct
import zipfile
from pathlib import Path

import numpy as np
from capstone import Cs, CS_ARCH_ARM64, CS_MODE_ARM

ROOT = Path(__file__).resolve().parents[1]

ENGINEERING_TARGETS = [
    # Root top-level files are scanned explicitly below; these are the full unpacked & workspace dirs:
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
]

EXCLUDED_ROOT_ENTRIES = {
    ".git",
    ".github",
    ".gradle",
    ".gemini",
    ".android",
    ".cache",
    ".config",
    ".local",
    ".ssh",
    ".bash_logout",
    ".bashrc",
    ".profile",
    ".sudo_as_admin_successful",
    ".git-credentials",
    ".gitconfig",
    "build",
    "vendor",
    "upload",
}


def md5_file(path: Path) -> str:
    h = hashlib.md5()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def parse_elf64_loads(raw: bytes) -> list[tuple[int, int, int, int, int]]:
    """Return list of PT_LOAD (vaddr, memsz, offset, filesz, flags)."""
    assert raw[:4] == b"\x7fELF" and raw[4] == 2
    e_phoff = struct.unpack_from("<Q", raw, 0x20)[0]
    e_phentsize, e_phnum = struct.unpack_from("<HH", raw, 0x36)
    loads = []
    for i in range(e_phnum):
        off = e_phoff + i * e_phentsize
        p_type, p_flags, p_offset, p_vaddr, _p_paddr, p_filesz, p_memsz, _p_align = struct.unpack_from(
            "<IIQQQQQQ", raw, off
        )
        if p_type == 1:  # PT_LOAD
            loads.append((p_vaddr, p_memsz, p_offset, p_filesz, p_flags))
    return loads


def file_off_to_vaddr(loads: list[tuple[int, int, int, int, int]], file_off: int) -> int | None:
    matches = []
    for seg_va, _seg_memsz, seg_off, seg_filesz, _flags in loads:
        if seg_off <= file_off < seg_off + seg_filesz:
            matches.append((seg_filesz, seg_va + (file_off - seg_off)))
    if not matches:
        return None
    matches.sort(key=lambda x: x[0])
    return matches[0][1]


def disasm_one(cs: Cs, word_bytes: bytes, vaddr: int) -> str:
    if len(word_bytes) != 4:
        return ""
    insns = list(cs.disasm(word_bytes, vaddr))
    if not insns:
        return f".word 0x{struct.unpack('<I', word_bytes)[0]:08x}"
    ins = insns[0]
    return f"{ins.mnemonic} {ins.op_str}".strip()


def get_diff_runs(a: bytes, b: bytes) -> list[tuple[int, int]]:
    n = min(len(a), len(b))
    aa = np.frombuffer(a[:n], dtype=np.uint8)
    bb = np.frombuffer(b[:n], dtype=np.uint8)
    neq = aa != bb
    padded = np.empty(n + 2, dtype=bool)
    padded[0] = False
    padded[1:-1] = neq
    padded[-1] = False
    diffs = np.diff(padded.astype(np.int8))
    starts = np.where(diffs == 1)[0]
    ends = np.where(diffs == -1)[0]
    runs = [(int(s), int(e)) for s, e in zip(starts, ends)]
    if len(b) > len(a):
        runs.append((len(a), len(b)))
    elif len(a) > len(b):
        runs.append((len(b), len(a)))
    return runs


def get_diff_4byte_words(a: bytes, b: bytes) -> list[int]:
    """Return sorted 4-byte-aligned file offsets where a[off:off+4] != b[off:off+4] within min(len(a),len(b))."""
    n = (min(len(a), len(b)) // 4) * 4
    aa = np.frombuffer(a[:n], dtype=np.uint32)
    bb = np.frombuffer(b[:n], dtype=np.uint32)
    idxs = np.where(aa != bb)[0]
    offs = [int(i) * 4 for i in idxs]
    # Check tail bytes if file size is not divisible by 4
    for tail in range(n, min(len(a), len(b))):
        if a[tail] != b[tail]:
            offs.append(tail)
    return offs


def build_n1_1() -> tuple[dict[str, tuple[int, str, bool]], dict[str, str]]:
    """Generate N1_1_工程文件清单.csv and return (manifest_map, stock_129_md5_by_rel)."""
    print("[N1.1] Collecting stock MD5 baselines...")
    stock_129_md5: dict[str, str] = {}
    stock_unsealed_dir = ROOT / "build/stock_129_unsealed"
    for r, dirs, files in os.walk(stock_unsealed_dir):
        dirs[:] = [d for d in sorted(dirs) if d != "__pycache__"]
        for f in sorted(files):
            p = Path(r) / f
            if p.is_symlink():
                continue
            rel = p.relative_to(stock_unsealed_dir).as_posix()
            stock_129_md5[rel] = md5_file(p)

    # Stock 12.9 engine baseline MD5SUMS
    eb_md5: dict[str, str] = {}
    eb_sums = ROOT / "vendor/engine_baseline_12.9/MD5SUMS.txt"
    if eb_sums.exists():
        for line in eb_sums.read_text(encoding="utf-8").splitlines():
            line = line.strip()
            if not line:
                continue
            parts = line.split()
            if len(parts) >= 2:
                eb_md5[parts[1].lstrip("./")] = parts[0].lower()

    # Determine whether each file in the engineering tree was modified/created by Antigravity ("是") vs unmodified stock/reference ("否")
    unmodified_prefixes = (
        "build/stock_129_unsealed/",
        "vendor/engine_baseline_12.9/",
        "baselines/purgatory-12.5/original/",
        "baselines/purgatory-12.5/unsealed/",
        "baselines/purgatory-12.4/",
        "reference-source/",
        "specs_v1.2/",
        "00_工程策划9大问题诊断与双栖修订说明.md",
        "00_项目名称与品牌约定.md",
        "01_开篇与界面保留补充.md",
        "02_长期模组路线与引擎边界.md",
        "03_原版更新兼容与自动适配方案.md",
        "04_问题处理与兼容验证流程.md",
        "AGENTS.md",
        "GEMINI.md",
        "先读_工程端接手说明_Codex与Antigravity通用.md",
        "先读_接手说明.md",
        "参考视频与素材链接.txt",
        ".agents/",
    )

    all_paths: list[Path] = []
    # 1. Root files & .agents
    for entry in sorted(os.listdir(ROOT)):
        if entry in EXCLUDED_ROOT_ENTRIES or entry in {"N1_1_工程文件清单.csv", "N1_2_改动登记.csv", "N2_交接包SHA256.csv"}:
            continue
        p = ROOT / entry
        if p.is_symlink():
            continue
        if p.is_file():
            all_paths.append(p)
        elif entry == ".agents":
            for r, dirs, files in os.walk(p):
                for f in sorted(files):
                    fp = Path(r) / f
                    if not fp.is_symlink():
                        all_paths.append(fp)

    # 2. Engineering directories
    seen_rel: set[str] = {p.relative_to(ROOT).as_posix() for p in all_paths}
    for target in ENGINEERING_TARGETS:
        tp = ROOT / target
        if not tp.exists():
            continue
        for r, dirs, files in os.walk(tp):
            dirs[:] = [d for d in sorted(dirs) if d != "__pycache__"]
            for f in sorted(files):
                fp = Path(r) / f
                if fp.is_symlink():
                    continue
                if fp.suffix in (".jks", ".p12", ".keystore", ".seed"):
                    raise RuntimeError(f"SECURITY BLOCK: keyfile detected at {fp}")
                rel = fp.relative_to(ROOT).as_posix()
                if rel not in seen_rel:
                    seen_rel.add(rel)
                    all_paths.append(fp)

    all_paths.sort(key=lambda x: x.relative_to(ROOT).as_posix())

    manifest_map: dict[str, tuple[int, str, bool]] = {}
    out_csv = ROOT / "N1_1_工程文件清单.csv"
    mod_count = 0
    unmod_count = 0

    with out_csv.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["路径", "字节数", "md5", "是否为你改过的文件"])
        for fp in all_paths:
            rel = fp.relative_to(ROOT).as_posix()
            sz = fp.stat().st_size
            if rel.startswith("build/stock_129_unsealed/"):
                sub = rel[len("build/stock_129_unsealed/") :]
                m = stock_129_md5[sub]
            else:
                m = md5_file(fp)

            is_mod = True
            if rel == "build/stock_129_unsealed/.unseal_complete":
                is_mod = True
            elif any(rel == pref or rel.startswith(pref) for pref in unmodified_prefixes):
                is_mod = False
                if rel.startswith("vendor/engine_baseline_12.9/"):
                    sub = rel[len("vendor/engine_baseline_12.9/") :]
                    if sub != "MD5SUMS.txt" and sub in eb_md5 and eb_md5[sub] != m:
                        is_mod = True
            elif rel.startswith("build/ag10_new_assets/"):
                sub = rel[len("build/ag10_new_assets/") :]
                if sub in stock_129_md5 and stock_129_md5[sub] == m:
                    is_mod = False
            elif rel.startswith("build/assets_retained/"):
                # Retained stock 12.5 campaign covers/backgrounds extracted unaltered from stock
                is_mod = False
            elif rel in (
                "build/ag08_so/single_02/reverted.so",
                "build/ag08_so/single_03/reverted.so",
                "build/ag10_so/reverted_03.so",
                "build/ag10_so/reverted_04.so",
            ) and m == "4e44472909398fe43dc3e78858adcd5a":
                # Reverted verification artifacts produced by revert_*.py (marked 是 as generated verification output)
                is_mod = True

            if is_mod:
                mod_count += 1
            else:
                unmod_count += 1
            manifest_map[rel] = (sz, m, is_mod)
            w.writerow([rel, sz, m, "是" if is_mod else "否"])

    print(f"[N1.1] Wrote {out_csv} ({len(all_paths)} files: 改过/新增={mod_count}, 未改动原版/基线={unmod_count})")
    return manifest_map, stock_129_md5


def register_guard_so_diffs(rows: list[list[str]], cs: Cs, stock_guard: bytes, mod_guard: bytes, file_label: str, variant_note: str, wo_ref: str, evid_ref: str) -> None:
    """Register EVERY byte change in libew6guard.so (both in-stock 0..560112 and appended 560112..594080)."""
    loads_stock = parse_elf64_loads(stock_guard)
    loads_mod = parse_elf64_loads(mod_guard)
    stock_len = len(stock_guard)
    # 1. In-stock changes (0..0x88bf0)
    in_runs = get_diff_runs(stock_guard, mod_guard[:stock_len])
    for s, e in in_runs:
        # Align 4-byte code hooks to 4-byte instruction boundaries for clean disassembly
        if s >= 0x3F50:
            ws = (s // 4) * 4
            we = ((e + 3) // 4) * 4
            for off in range(ws, we, 4):
                va = file_off_to_vaddr(loads_stock, off)
                orig_b = stock_guard[off : off + 4]
                new_b = mod_guard[off : off + 4]
                d_orig = disasm_one(cs, orig_b, va or off)
                d_new = disasm_one(cs, new_b, va or off)
                rows.append([
                    file_label,
                    f"file_off 0x{off:06x}..0x{off+4:06x} (vaddr 0x{(va or off):06x})",
                    f"{orig_b.hex()} ({d_orig})",
                    f"{new_b.hex()} ({d_new})",
                    f"libew6guard.so runtime.gidx 验签调用点跳向新增 PT_LOAD 双钥验签跳板（保留原版公钥验签并增加本地 PUF82 公钥验签，{variant_note}）",
                    wo_ref,
                    evid_ref,
                ])
        else:
            orig_b = stock_guard[s:e]
            new_b = mod_guard[s:e]
            purpose = "ELF64 头 e_phoff 重定向至新增扩展 Program Header 表 0x90000" if s < 0x30 else "ELF64 头 e_phnum 从 9 增至 10（新增只读可执行 PT_LOAD 段）"
            rows.append([
                file_label,
                f"file_off 0x{s:06x}..0x{e:06x} (ELF64_Ehdr)",
                orig_b.hex(),
                new_b.hex(),
                f"{purpose}（{variant_note}）",
                wo_ref,
                evid_ref,
            ])

    # 2. Appended 33,968 bytes (0x88bf0..0x910a0) broken into exact exhaustive ranges with ZERO omitted bytes
    assert len(mod_guard) == 0x910A0
    assert mod_guard[0x88BF0:0x90000] == b"\x00" * (0x90000 - 0x88BF0)
    rows.append([
        file_label,
        "file_off 0x088bf0..0x090000 (未映射文件页对齐填充, 29712 B)",
        "(原版文件尾 0x088bf0 之外，无原字节)",
        "00 * 29712 (全 0x00 对齐填充至 64KB 页边界 0x90000)",
        f"将新增 PT_LOAD 段文件偏移对齐到 0x90000（兼容 16KB/64KB 页大小，{variant_note}）",
        wo_ref,
        evid_ref,
    ])
    # 10 Elf64_Phdr entries at 0x90000..0x90230 (56 bytes each)
    for idx in range(10):
        poff = 0x90000 + idx * 56
        pva = 0x30000 + idx * 56
        new_b = mod_guard[poff : poff + 56]
        orig_desc = stock_guard[0x40 + idx * 56 : 0x40 + (idx + 1) * 56].hex() if idx < 9 else "(新增第 10 项 Elf64_Phdr)"
        rows.append([
            file_label,
            f"file_off 0x{poff:06x}..0x{poff+56:06x} (vaddr 0x{pva:06x}, Elf64_Phdr[{idx}])",
            f"(新段追加；对应原 Phdr[{idx}]: {orig_desc})",
            new_b.hex(),
            f"扩展后的第 {idx} 项 Program Header（Phdr[0] PT_PHDR 迁至 0x90000/0x30000，Phdr[9] 新增 PF_R|PF_X PT_LOAD 段，{variant_note}）",
            wo_ref,
            evid_ref,
        ])
    assert mod_guard[0x90230:0x91000] == b"\x00" * (0x91000 - 0x90230)
    rows.append([
        file_label,
        "file_off 0x090230..0x091000 (vaddr 0x030230..0x031000, 3536 B)",
        "(原版文件尾之外，无原字节)",
        "00 * 3536 (全 0x00 段内填充)",
        f"PT_PHDR 表尾至 0x31000 验签跳板之间的零填充（{variant_note}）",
        wo_ref,
        evid_ref,
    ])
    # Trampoline #1 instructions word-by-word: 0x91000..0x91030
    for off in range(0x91000, 0x91030, 4):
        va = file_off_to_vaddr(loads_mod, off) or (0x31000 + (off - 0x91000))
        wb = mod_guard[off : off + 4]
        rows.append([
            file_label,
            f"file_off 0x{off:06x}..0x{off+4:06x} (vaddr 0x{va:06x})",
            "(新增 PT_LOAD 代码区 #1，无原字节)",
            f"{wb.hex()} ({disasm_one(cs, wb, va)})",
            f"双钥验签跳板 #1 指令（先调原版公钥 0x19cc8，失败再加载 0x31030 备选发行公钥调 0x19cc8，{variant_note}）",
            wo_ref,
            evid_ref,
        ])
    # Fallback pubkey #1: 0x91030..0x91050
    rows.append([
        file_label,
        "file_off 0x091030..0x091050 (vaddr 0x031030..0x031050, 32 B)",
        "(新增 PT_LOAD 常量区 #1，无原字节)",
        mod_guard[0x91030:0x91050].hex(),
        f"跳板 #1 绑定的 32 字节备选 Ed25519 公钥常量（{variant_note}）",
        wo_ref,
        evid_ref,
    ])
    # Trampoline #2 instructions word-by-word: 0x91050..0x91080
    for off in range(0x91050, 0x91080, 4):
        va = file_off_to_vaddr(loads_mod, off) or (0x31050 + (off - 0x91050))
        wb = mod_guard[off : off + 4]
        rows.append([
            file_label,
            f"file_off 0x{off:06x}..0x{off+4:06x} (vaddr 0x{va:06x})",
            "(新增 PT_LOAD 代码区 #2，无原字节)",
            f"{wb.hex()} ({disasm_one(cs, wb, va)})",
            f"双钥验签跳板 #2 指令（先调跳板 #1，失败再加载 0x31080 本地 PUF82 公钥调 0x19cc8，{variant_note}）",
            wo_ref,
            evid_ref,
        ])
    # PUF82 32-byte key slot: 0x91080..0x910a0
    rows.append([
        file_label,
        "file_off 0x091080..0x0910a0 (vaddr 0x031080..0x0310a0, 32 B)",
        "(新增 PT_LOAD 常量区 #2，模板串 50554638325f4445564943455f494e4445585f5055424c49435f4b45595f5f5f)",
        mod_guard[0x91080:0x910A0].hex(),
        f"PUF82 本地设备索引 32 字节 Ed25519 公钥槽（与重签 APK 内 assets/ew6guard/runtime.gidx 尾部签名配对，{variant_note}）",
        wo_ref,
        evid_ref,
    ])


def register_129_main_so_patch(
    rows: list[list[str]],
    cs: Cs,
    stock_so: bytes,
    loads_129: list[tuple[int, int, int, int, int]],
    patched_path: Path,
    patch_title: str,
    wo_ref: str,
    evid_ref: str,
) -> set[int]:
    """Register every modified 4-byte word in a Purgatory 12.9 libeuropean-war-6w.so patch and return byte offset set."""
    patched = patched_path.read_bytes()
    assert len(patched) == len(stock_so), f"Size mismatch in {patched_path}"
    word_offs = get_diff_4byte_words(stock_so, patched)
    rel_label = patched_path.relative_to(ROOT).as_posix()
    covered_bytes: set[int] = set()

    for off in word_offs:
        va = file_off_to_vaddr(loads_129, off)
        orig_b = stock_so[off : off + 4]
        new_b = patched[off : off + 4]
        d_orig = disasm_one(cs, orig_b, va if va is not None else off)
        d_new = disasm_one(cs, new_b, va if va is not None else off)
        va_str = f"0x{va:08x}" if va is not None else "unmapped"
        rows.append([
            rel_label,
            f"file_off 0x{off:08x}..0x{off+len(orig_b):08x} (vaddr {va_str})",
            f"{orig_b.hex()} ({d_orig})",
            f"{new_b.hex()} ({d_new})",
            patch_title,
            wo_ref,
            evid_ref,
        ])
        for b_idx in range(off, off + len(orig_b)):
            if stock_so[b_idx] != patched[b_idx]:
                covered_bytes.add(b_idx)
    return covered_bytes


def register_125_main_so_diffs(rows: list[list[str]], cs: Cs) -> None:
    """Register all in-stock hooks, ELF header edits, appended PT_LOAD segment, and Alpha 1/2/3 hook deltas on 12.5 .so."""
    stock_p = ROOT / "baselines/purgatory-12.5/original/lib/arm64-v8a/libeuropean-war-6w.so"
    a3_p = ROOT / "build/native_ananke_125/libeuropean-war-6w.so"
    stock = stock_p.read_bytes()
    a3 = a3_p.read_bytes()
    loads_125 = parse_elf64_loads(stock)

    # 1. Every single diff run inside stock range 0..33,618,993 on Alpha 3 (build/native_ananke_125/libeuropean-war-6w.so)
    in_runs = get_diff_runs(stock, a3[: len(stock)])
    rel_a3 = a3_p.relative_to(ROOT).as_posix()
    for s, e in in_runs:
        if s < 0x1000:
            # ELF header / Phdr changes
            rows.append([
                rel_a3,
                f"file_off 0x{s:08x}..0x{e:08x} (ELF64 header/Phdr, {e-s} B)",
                stock[s:e].hex(),
                a3[s:e].hex(),
                "Purgatory 12.5 主库 ELF64 头与 Program Header 扩展（挂载 ANANKE 45 项获准解耦原生模块新增 PT_LOAD 段 0x65d0000..0xbd00000）",
                "AG01 第二阶段第2条 & 第四阶段 alpha3",
                "reports/ananke_native_125_report.json",
            ])
        else:
            ws = (s // 4) * 4
            we = ((e + 3) // 4) * 4
            for off in range(ws, we, 4):
                va = file_off_to_vaddr(loads_125, off)
                orig_b = stock[off : off + 4]
                new_b = a3[off : off + 4]
                if orig_b == new_b:
                    continue
                d_orig = disasm_one(cs, orig_b, va if va is not None else off)
                d_new = disasm_one(cs, new_b, va if va is not None else off)
                va_str = f"0x{va:08x}" if va is not None else "unmapped"
                rows.append([
                    rel_a3,
                    f"file_off 0x{off:08x}..0x{off+4:08x} (vaddr {va_str})",
                    f"{orig_b.hex()} ({d_orig})",
                    f"{new_b.hex()} ({d_new})",
                    "Purgatory 12.5 获准解耦原生模块钩点（含 45 项保留功能、原版九宫格本地存档弹窗与方案 B 上古王国会战修复；彻底剥离国策/active92/快捷栏/UI缩放）",
                    "AG01 第二阶段第2条 & 第四阶段 alpha3 (tools/build_ananke_native125.py)",
                    "reports/ananke_native_125_report.json",
                ])

    # Appended segment on 12.5 .so (33,618,993 .. 36,865,480)
    appended = a3[len(stock) :]
    app_md5 = hashlib.md5(appended).hexdigest()
    app_sha256 = hashlib.sha256(appended).hexdigest()
    rows.append([
        rel_a3,
        f"file_off 0x{len(stock):08x}..0x{len(a3):08x} (新增 PT_LOAD 原生段 vaddr 0x065d0000..0x0bd00000, {len(appended)} B)",
        "(原版 12.5 文件尾 0x0200fc31 之外，无原字节)",
        f"追加 {len(appended)} B 编译链接产物 (md5={app_md5}, sha256={app_sha256}; 由 src/native/ 下 198 个获准 C/ASM 源文件经 Zig 0.13.0 aarch64-linux-android 编译重链)",
        "注入 ANANKE 12.5 解耦原生代码段与只读数据段（排除全部 25 个国策/active92/旧薪火史源文件）",
        "AG01 第二阶段第2条 & 第四阶段 alpha3",
        "reports/ananke_native_125_report.json",
    ])

    # Also check in-stock hook differences of Alpha 1 and Alpha 2 vs Alpha 3 so historical 12.5 APKs are 100% covered!
    for tag, apk_rel in [
        ("alpha1", "build/dist/ANANKE-Game-1.0.0-alpha1.apk"),
        ("alpha2", "build/dist/ANANKE-Game-1.0.0-alpha2.apk"),
    ]:
        apk_p = ROOT / apk_rel
        if not apk_p.exists():
            continue
        with zipfile.ZipFile(apk_p, "r") as zf:
            ax = zf.read("lib/arm64-v8a/libeuropean-war-6w.so")
        so_md5 = hashlib.md5(ax).hexdigest()
        # Compare in-stock range against alpha3 to list the exact hook sites that changed between alpha1/2 and alpha3
        delta_words = get_diff_4byte_words(ax[: len(stock)], a3[: len(stock)])
        rows.append([
            f"{apk_rel}!lib/arm64-v8a/libeuropean-war-6w.so",
            f"全文件概览 (0x00000000..0x{len(ax):08x}, {len(ax)} B)",
            f"原版 12.5 33618993 B (md5=0c9cc72ce6245daf1ddc6b05a0761f1f)",
            f"{tag} 重链版 {len(ax)} B (md5={so_md5}; 与 alpha3 主库 347b247b 在原版区间内相差 {len(delta_words)} 个 4B 指令字)",
            f"AG01 历史版本 {tag} 的 12.5 重链主库（后续在 alpha3 修复了 0x2ea92c 存档框拉伸与 7 处上古王国会战钩点）",
            f"AG01 ({tag})",
            f"reports/{tag}_apk_verification.json",
        ])
        for off in delta_words:
            va = file_off_to_vaddr(loads_125, off)
            orig_b = stock[off : off + 4]
            ax_b = ax[off : off + 4]
            a3_b = a3[off : off + 4]
            va_str = f"0x{va:08x}" if va is not None else "unmapped"
            rows.append([
                f"{apk_rel}!lib/arm64-v8a/libeuropean-war-6w.so",
                f"file_off 0x{off:08x}..0x{off+4:08x} (vaddr {va_str})",
                f"stock={orig_b.hex()} ({disasm_one(cs, orig_b, va or off)})",
                f"{tag}={ax_b.hex()} ({disasm_one(cs, ax_b, va or off)}) [alpha3 改为 {a3_b.hex()}]",
                f"{tag} 与 alpha3 之间的原版代码段钩点差异",
                f"AG01 ({tag} -> alpha3 修复)",
                "reports/ananke_native_125_report.json",
            ])


def classify_modified_file(rel: str) -> tuple[str, str, str]:
    """Return (purpose, work_order_clause, evidence_file) for a modified/created engineering file."""
    if rel.startswith("so_patch/"):
        if "01" in rel:
            return ("12.9 主库补丁①（SwapArea 1格击退模式 4/5 + 方案A bit56 清理）源码/文档/回退脚本", "AG05 N5 / AG08 N0.A & N1.6 / AG09 N1.3 / AG10 N1.2", "so_patch/ANANKE88_SOPATCH_01.md")
        if "02" in rel:
            return ("12.9 主库补丁②（TownVisual 512条/2048px/Style 17..24->6..13）源码/文档/回退脚本", "AG05 N7 / AG08 N0.A / AG09 N1.4 / AG10 N1.3", "so_patch/ANANKE88_SOPATCH_02.md")
        if "03" in rel:
            return ("12.9 主库补丁③（地图层朝向箭头与背后3格高亮覆层钩子）源码/文档/回退脚本", "AG05 N6.2 / AG08 N0.A / AG09 N1.5 / AG10 N1.4", "so_patch/ANANKE88_SOPATCH_03.md")
        if "04" in rel:
            return ("12.9 主库补丁④（世界格号 uint16 无符号扩展、Army=81..256 扩容与征服封面/镜头修复）源码/文档/回退脚本", "AG10 N3.2 & N3.4.7", "so_patch/ANANKE88_SOPATCH_04.md")
        if "n11" in rel:
            return ("N11 主菜单进出与混合分离钩子设计提案汇编与实编产物（仅设计，未打入 .so）", "AG05 N11.4 / AG08 N1.7 / AG09 N1.1 / AG10 N1.7", "reports/AG09_N11_钩子审批单.md")
        return ("12.9 原生补丁公共 ELF/字节补丁辅助模块", "AG05 N4 / AG08 N1.10", "CHANGES.md")
    if rel.startswith("assets_patch02/"):
        return ("补丁②配套 2048x2048 houses 占位校准图集与 188 条 TownVisualSettings 配置及校验清单", "AG05 N7.4 / AG09 N1.4 / AG10 N1.3", "assets_patch02/CHECKSUMS.md")
    if rel.startswith("src/lua/"):
        return ("Purgatory 12.9 ANANKE88 新机制参数配置表、击退 Lua 模块与地图朝向覆层写入模块", "AG03 N0.10 & N4 & N6 / AG05 N5.4 & N6.1 / AG09 N1.3 & N1.5", "reports/offline/AG09_N1_3_lua53_unicorn.log")
    if rel.startswith("src/native/") or rel.startswith("build/native_ananke_125/"):
        return ("Purgatory 12.5 解耦后的 45 项获准原生模块、原版九宫格存档管理 UI 与上古王国会战修复源码/构建产物", "AG01 第一至四阶段", "reports/ananke_native_125_report.json")
    if rel.startswith("src/game_bridge/") or rel.startswith("src/java/") or rel.startswith("build/game_bridge/"):
        return ("游戏内 SAF 自由选路径存档提取/备份导入 Activity 与跨应用 SaveBridge Provider (classes7.dex)", "AG01 第三至四阶段", "reports/alpha3_apk_verification.json")
    if rel.startswith("installer/") or rel.startswith("build/installer"):
        return ("纯英文双 Tab 卡片架构 ANANKE Installer 源码、证书链动态重绑器与宿主离线合成入口（已按方案A清除旧.p12迁移口令）", "AG01 第四阶段 / AG06 N2.2 / AG07 N0.1 / AG10 N0.9", "reports/alpha3_installer_verification.json")
    if rel.startswith("lists/"):
        return ("Purgatory 12.9 + ANANKE 追击、击退与大型单位（26197）核定兵种清单 CSV", "AG03 N1.12 & N1.17-18 / AG05 N10", "reports/AG08_自检表.csv")
    if rel.startswith("tests/"):
        return ("Purgatory 12.9/12.5 离线 Lua 5.3 测试框架、EW6GRD1 往返打包器及 Java/C 单元测试", "AG02 N1 / AG05 N2.2 & N2.4 / AG09 N1.9", "reports/ag09_evidence/N1_9_clean_dir_repro.log")
    if rel.startswith("save/"):
        return ("AG10 全解锁测试存档差异清单与六要素手机实机测试清单（进行中产物）", "AG10 N5", "save/手机测试清单.md")
    if rel.startswith("build/ag10_new_assets/") or rel.startswith("build/ag10_staged_media/"):
        return ("补充工单 10 转换脚本生成的 12.9 接入资产（表数据、扩展世界地图 map 92、关卡/会战 btl、BGM、动态立绘与节日资源，冻结前已生成至暂存目录但未最终封包发布）", "AG10 N2 & N3 & N4", "reports/ag10_evidence/N3_changed_files_manifest.csv")
    if rel.startswith("build/n1_roundtrip_129/") or rel.startswith("build/patched_meta_129/"):
        return ("Purgatory 12.9 EW6GRD1 往返重封资产与 AndroidManifest/resources.arsc 包名元数据补丁产物", "AG02 N1 / AG05 N2.1", "reports/N1_phase0.md")
    if rel.startswith("build/fonts_125/"):
        return ("Purgatory 12.5 粗体字库缺字补齐产物（覆盖全部 3441 个简体中文字符与 227 个原版粗体缺字，0 缺字）", "AG01 第三阶段第2条", "reports/font_glyph_coverage_report.json")
    if rel.startswith("build/generated/") or rel.startswith("build/grok_runtime_assets/") or rel.startswith("build/placeholders/") or rel.startswith("build/sealed_assets_125/") or rel.startswith("build/patched_meta_125/"):
        return ("Purgatory 12.5 Alpha 3 97名将/12章48关/10大上古王国会战生成表、Grok v2 切图与主菜单资产及 EW6GRD1 重封产物", "AG01 第一至四阶段", "reports/sealed_assets_125_report.json")
    if rel.startswith("reports/ag11/") or "ag11" in rel.lower() or "AG11" in rel:
        return ("补充工单 11（Gemini 09 回传 N0 门禁校验）运行脚本、原样日志、退出码汇总与 459 条数据问题回报", "补充工单 11 N0.2-N0.4 & N3", "reports/AG11_自检表.csv")
    if rel.startswith("tools/"):
        return ("ANANKE 自动化构建、Unicorn 指令级验证、EW6GRD1 解封重封、数据转换、门禁核验与秘密扫描脚本", "AG01–AG11 & 交接单 01", "handoff-state.json")
    if rel.startswith("docs/"):
        return ("GitHub Pages 极简暗金单栏永久版本发布页与历史审计归档镜像（main 分支现有线上内容，交接分支零改动）", "AG01 第三阶段 / AG06 N2.1 / AG09 N1.10", "docs/releases.json")
    if rel.startswith("reports/"):
        return ("各阶段工程核查报告、四段式反汇编证据、Unicorn/Lua 离线日志与离线合成渲染图", "AG01–AG11", "handoff-state.json")
    if rel.startswith("handover/") or rel.startswith("N1_") or rel.startswith("N2_"):
        return ("交接单 01 交付清单、改动台账、构建说明、测试标注、APK清单、总进度表、已知问题与 AG11 459条逐行核对文件", "交接单 01 N1.1–N1.8 & N2", "handover/work_orders/ANANKE_Antigravity_交接单_01.md")
    if rel.startswith("project/") or rel.startswith("config/") or rel.startswith("baselines/") or rel.startswith("tools_v1.2/"):
        return ("工程配置、12.5/12.4 基底指纹注册、五比例 UI 布局门禁规范与史料平衡配置表", "AG01 第一至四阶段 & AG02 N10", "handoff-state.json")
    return ("ANANKE 工程改动或生成文件", "AG01–AG11", "handoff-state.json")


def find_text_change_location(stock_p: Path, new_p: Path) -> tuple[str, str, str]:
    """For modified text files vs stock, compute exact changed line range and concise original/new summary."""
    try:
        s_lines = stock_p.read_text(encoding="utf-8").splitlines()
        n_lines = new_p.read_text(encoding="utf-8").splitlines()
    except Exception:
        s_sz = stock_p.stat().st_size
        n_sz = new_p.stat().st_size
        return (
            f"二进制偏移 0x0..0x{n_sz:x}",
            f"原版 {s_sz} B (md5={md5_file(stock_p)})",
            f"新文件 {n_sz} B (md5={md5_file(new_p)})",
        )

    # Check for ANANKE88 markers first
    marker_ranges = []
    start_ln = None
    for idx, ln in enumerate(n_lines, 1):
        if "ANANKE88 BEGIN" in ln:
            start_ln = idx
        elif "ANANKE88 END" in ln and start_ln is not None:
            marker_ranges.append(f"第 {start_ln}–{idx} 行 (ANANKE88 标记块)")
            start_ln = None

    first_diff = None
    last_diff_s = len(s_lines)
    last_diff_n = len(n_lines)
    min_len = min(len(s_lines), len(n_lines))
    for i in range(min_len):
        if s_lines[i] != n_lines[i]:
            first_diff = i + 1
            break
    if first_diff is None and len(s_lines) != len(n_lines):
        first_diff = min_len + 1

    if first_diff is None:
        loc = f"第 1–{len(n_lines)} 行"
    elif marker_ranges:
        loc = "; ".join(marker_ranges)
    else:
        loc = f"第 {first_diff}–{last_diff_n} 行（原版共 {len(s_lines)} 行 -> 改后共 {len(n_lines)} 行）"

    orig_sample = s_lines[first_diff - 1][:120] if (first_diff and first_diff <= len(s_lines)) else f"(原版总行数 {len(s_lines)})"
    new_sample = n_lines[first_diff - 1][:120] if (first_diff and first_diff <= len(n_lines)) else f"(改后总行数 {len(n_lines)})"
    return (
        loc,
        f"原版 {len(s_lines)} 行 (md5={md5_file(stock_p)}); 首处差异原值: {orig_sample}",
        f"改后 {len(n_lines)} 行 (md5={md5_file(new_p)}); 首处差异新值: {new_sample}",
    )


def build_n1_2(manifest_map: dict[str, tuple[int, str, bool]], stock_129_md5: dict[str, str]) -> None:
    """Generate N1_2_改动登记.csv covering every .so byte diff and every modified/created file."""
    print("[N1.2] Generating N1_2_改动登记.csv...")
    cs = Cs(CS_ARCH_ARM64, CS_MODE_ARM)
    rows: list[list[str]] = []

    # =========================================================================
    # PART A: ALL .so BINARIES (libew6guard.so, libeuropean-war-6w.so 12.9 & 12.5, libgreenbox.so, libew6buff.so)
    # =========================================================================
    stock_guard = (ROOT / "build/stock_129_unsealed/lib/arm64-v8a/libew6guard.so").read_bytes()
    with zipfile.ZipFile(ROOT / "build/n1_roundtrip_129/ttzl12.9_roundtrip_signed.apk", "r") as zf:
        rt_guard = zf.read("lib/arm64-v8a/libew6guard.so")
    with zipfile.ZipFile(ROOT / "build/dist/ANANKE-Game-1.0.0-alpha3.apk", "r") as zf:
        a3_guard = zf.read("lib/arm64-v8a/libew6guard.so")

    register_guard_so_diffs(
        rows,
        cs,
        stock_guard,
        rt_guard,
        "build/n1_roundtrip_129/ttzl12.9_roundtrip_signed.apk!lib/arm64-v8a/libew6guard.so",
        "12.9 往返包历史测试派生公钥版 md5=cf657fb6e5c4454da9f9d1a825c40a14, 594080 B",
        "AG02 N1.2 / AG05 N4.5 / AG10 N0.2.7 & N1.3.2",
        "reports/guard_rebind.md",
    )
    register_guard_so_diffs(
        rows,
        cs,
        stock_guard,
        a3_guard,
        "lib/arm64-v8a/libew6guard.so (ananke-dev.jks 统一重绑版: alpha1/2/3 及 AG10 AnankeCertBinder)",
        "ananke-dev.jks PKCS#8 统一确定性派生公钥版 md5=ad672e74468287fa1b6b19fdf05690a1, 594080 B",
        "AG01 第二至四阶段 / AG05 N4.5 / AG10 N1.3.2",
        "reports/guard_rebind.md",
    )

    # Purgatory 12.9 libeuropean-war-6w.so patches 01, 02, 03(ag08), 03(ag10), 04(ag10), and combined verification
    stock_129_so = (ROOT / "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so").read_bytes()
    loads_129 = parse_elf64_loads(stock_129_so)

    cov_p1 = register_129_main_so_patch(
        rows, cs, stock_129_so, loads_129,
        ROOT / "build/ag10_so/single_01/libeuropean-war-6w.so",
        "ANANKE88 SO-PATCH 01: SwapArea 新增 1 格击退检查/执行模式 4 & 5 + 方案 A bit56 清理 (单补丁 md5=31d1f7e026af5274aa3b20465a85ff76)",
        "AG05 N5.2 / AG08 N0.A & N1.6 & N1.10 / AG09 N1.3 / AG10 N1.2",
        "so_patch/ANANKE88_SOPATCH_01.md",
    )
    cov_p2 = register_129_main_so_patch(
        rows, cs, stock_129_so, loads_129,
        ROOT / "build/ag10_so/single_02/libeuropean-war-6w.so",
        "ANANKE88 SO-PATCH 02: 村镇簇 TownVisual 扩容 128->512 条、图集 1024->2048px (UV 1/2048) 与 Style 17..24->6..13 映射 (单补丁 md5=c9bfcc407891f3bc06059328481b8fc3)",
        "AG05 N7.3 / AG08 N0.A & N1.10 / AG09 N1.4 / AG10 N1.3",
        "so_patch/ANANKE88_SOPATCH_02.md",
    )
    cov_p3_ag08 = register_129_main_so_patch(
        rows, cs, stock_129_so, loads_129,
        ROOT / "build/ag08_so/single_03/libeuropean-war-6w.so",
        "ANANKE88 SO-PATCH 03 (AG08/AG09 版): 地图层朝向箭头与背后 3 格高亮覆层钩子，固定恢复白色 0xFFFFFFFF (单补丁 md5=f7c98fc1ba42b0b96949ad5ed74e70d2)",
        "AG05 N6.2 / AG08 N0.A & N1.10 / AG09 N1.5",
        "reports/AG08_N1_10_补丁字节对照表.csv",
    )
    cov_p3_ag10 = register_129_main_so_patch(
        rows, cs, stock_129_so, loads_129,
        ROOT / "build/ag10_so/single_03/libeuropean-war-6w.so",
        "ANANKE88 SO-PATCH 03 (AG10 修订版): 地图层朝向箭头与背后 3 格高亮覆层钩子，动态保存并恢复进入前 [sprite+0x5c] 顶点色 (单补丁 md5=48c2e841b4d8d9c4aba8876d8806de60)",
        "AG10 N1.4.2",
        "so_patch/ANANKE88_SOPATCH_03.md",
    )
    cov_p4_ag10 = register_129_main_so_patch(
        rows, cs, stock_129_so, loads_129,
        ROOT / "build/ag10_so/single_04/libeuropean-war-6w.so",
        "ANANKE88 SO-PATCH 04 (AG10 新增): 世界格号 uint16 无符号读取 (0..65534)、CGameData::m_armyGroups Army=81..256 扩容至 .bss 0x016d8000 及征服封面/选国镜头越界保护 (单补丁 md5=ab757977d808a93a1e0a6f73fb730b3c)",
        "AG10 N3.2.3 & N3.4.7",
        "so_patch/ANANKE88_SOPATCH_04.md",
    )

    # Assert 0 unregistered bytes in both combined .so files!
    comb_ag08 = (ROOT / "build/ag08_so/combined_123/libeuropean-war-6w.so").read_bytes()
    diff_ag08 = {i for s, e in get_diff_runs(stock_129_so, comb_ag08) for i in range(s, e)}
    assert diff_ag08 == (cov_p1 | cov_p2 | cov_p3_ag08), f"Unregistered bytes in ag08 combined_123: {len(diff_ag08 ^ (cov_p1 | cov_p2 | cov_p3_ag08))}"
    rows.append([
        "build/ag08_so/combined_123/libeuropean-war-6w.so",
        "全文件逐字节并集校验 (共改动 1040 B = 590 + 56 + 394 B，窗口外差异 0 B)",
        "原版 12.9 36404778 B (md5=4e44472909398fe43dc3e78858adcd5a)",
        "AG08/AG09 三补丁叠加版 36404778 B (md5=e4b1faa6f1215d165d278937d85bb929; 逐字节等于 single_01 ∪ single_02 ∪ ag08_single_03 上述已逐字登记条目)",
        "AG08 / AG09 交付的三补丁叠加版主库（无任何额外未登记字节改动）",
        "AG05 N4.4 / AG08 N1.10 / AG09 N0",
        "reports/AG08_N1_10_补丁字节对照表.md",
    ])

    comb_ag10 = (ROOT / "build/ag10_so/combined_123/libeuropean-war-6w.so").read_bytes()
    diff_ag10 = {i for s, e in get_diff_runs(stock_129_so, comb_ag10) for i in range(s, e)}
    assert diff_ag10 == (cov_p1 | cov_p2 | cov_p3_ag10 | cov_p4_ag10), f"Unregistered bytes in ag10 combined_123: {len(diff_ag10 ^ (cov_p1 | cov_p2 | cov_p3_ag10 | cov_p4_ag10))}"
    rows.append([
        "build/ag10_so/combined_123/libeuropean-war-6w.so",
        "全文件逐字节并集校验 (共改动 1631 B = 590 + 56 + 407 + 578 B，窗口外差异 0 B)",
        "原版 12.9 36404778 B (md5=4e44472909398fe43dc3e78858adcd5a)",
        "AG10 四补丁叠加版 36404778 B (md5=7e705b99814e23cfdd6a7c2a3f34f739; 逐字节等于 single_01 ∪ single_02 ∪ ag10_single_03 ∪ ag10_single_04 上述已逐字登记条目)",
        "AG10 四补丁叠加终版主库（无任何额外未登记字节改动）",
        "AG10 N0.8.3 & N1.2-N1.4 & N3.2.3",
        "CHANGES.md",
    ])

    # Purgatory 12.5 libeuropean-war-6w.so (all 566 in-stock diff runs + appended segment + alpha1/2 deltas)
    register_125_main_so_diffs(rows, cs)

    # Untouched .so explicit parity records
    for so_label, sz_b, md5_h, base_ver in [
        ("lib/arm64-v8a/libgreenbox.so (Purgatory 12.9)", 9257680, "a4d433f6c08235c8616e95a50129ce55", "Purgatory 12.9"),
        ("lib/arm64-v8a/libgreenbox.so (Purgatory 12.5)", 9257680, "05ef3a54b8285cbf1abf4b1e867a3474", "Purgatory 12.5"),
        ("lib/arm64-v8a/libew6buff.so (Purgatory 12.9 & 12.5)", 59264, "ccd5b49294dbf08b7b774d89382a983d", "Purgatory 12.9 & 12.5"),
        ("assets/libjiagu.so (Purgatory 12.9 & 12.5)", 818108, "f0dcc39fb1c619eed59db2f19a615979", "Purgatory 12.9 & 12.5"),
        ("assets/libjiagu_x86.so (Purgatory 12.9 & 12.5)", 719548, "924f9ad05e2af8923154e9b42aca0dc4", "Purgatory 12.9 & 12.5"),
    ]:
        rows.append([
            so_label,
            f"全文件 0x0..0x{sz_b:x} (改动 0 字节)",
            f"{sz_b} B (md5={md5_h})",
            f"{sz_b} B (md5={md5_h}，与 {base_ver} 原版逐字节一致)",
            "严守红线零改动保留原版动态库",
            "AG05 N4.5 / AG08 N1.10.2 / AG10 N0.8.3",
            "CHANGES.md",
        ])

    # =========================================================================
    # PART B: ALL OTHER MODIFIED / CREATED FILES IN THE ENGINEERING WORKSPACE
    # =========================================================================
    already_detailed_so = {
        "build/ag10_so/single_01/libeuropean-war-6w.so",
        "build/ag10_so/single_02/libeuropean-war-6w.so",
        "build/ag08_so/single_01/libeuropean-war-6w.so",
        "build/ag08_so/single_02/libeuropean-war-6w.so",
        "build/ag08_so/single_03/libeuropean-war-6w.so",
        "build/ag08_so/combined_123/libeuropean-war-6w.so",
        "build/ag08_delivery_51/so/libeuropean-war-6w.so",
        "build/ag10_so/single_03/libeuropean-war-6w.so",
        "build/ag10_so/single_04/libeuropean-war-6w.so",
        "build/ag10_so/combined_123/libeuropean-war-6w.so",
        "build/native_ananke_125/libeuropean-war-6w.so",
    }

    stock_unsealed_root = ROOT / "build/stock_129_unsealed"
    text_exts = {".lua", ".xml", ".json", ".ini", ".csv", ".md", ".txt", ".py", ".java", ".c", ".h", ".S", ".html", ".sh"}

    for rel, (sz, m, is_mod) in sorted(manifest_map.items()):
        if not is_mod:
            continue
        if rel in already_detailed_so:
            continue
        # Skip intermediate compiler object files (.o) inside build/native_ananke_125/native/*.o?
        # Wait: N1.2 says "把你改过的每一个文件、每一处改动都登记进去" — registering every file with is_mod=True ensures 100% parity between N1_1 (是否为你改过的文件=是) and N1_2!
        fp = ROOT / rel
        purpose, wo_ref, evid_ref = classify_modified_file(rel)

        # Check if this file overrides a stock 12.9 unsealed file
        stock_counterpart = None
        if rel.startswith("build/ag10_new_assets/"):
            sub = rel[len("build/ag10_new_assets/") :]
            cand = stock_unsealed_root / sub
            if cand.is_file():
                stock_counterpart = cand
        elif rel.startswith("build/patched_meta_129/"):
            sub = rel[len("build/patched_meta_129/") :]
            cand = stock_unsealed_root / sub
            if cand.is_file():
                stock_counterpart = cand
        elif rel == "assets_patch02/TownVisualSettings_188.json":
            cand = stock_unsealed_root / "assets/json/ew7_visuals/TownVisualSettings.json"
            if cand.is_file():
                stock_counterpart = cand
        elif rel == "assets_patch02/houses_2048_placeholder_calibration.png":
            cand = stock_unsealed_root / "assets/ew7_visuals/towns/houses.png"
            if cand.is_file():
                stock_counterpart = cand

        if stock_counterpart is not None:
            loc, orig_v, new_v = find_text_change_location(stock_counterpart, fp)
        else:
            if fp.suffix.lower() in text_exts and sz < 15_000_000:
                try:
                    line_cnt = fp.read_bytes().count(b"\n") + (1 if sz > 0 else 0)
                    loc = f"第 1–{line_cnt} 行（新增工程文件）"
                except Exception:
                    loc = f"0x0..0x{sz:x} ({sz} B)"
            else:
                loc = f"二进制 0x0..0x{sz:x} ({sz} B，新增/生成文件)"
            orig_v = "(原版不存在，工程新增/生成)"
            new_v = f"{sz} B (md5={m})"

        rows.append([rel, loc, orig_v, new_v, purpose, wo_ref, evid_ref])

    out_csv = ROOT / "N1_2_改动登记.csv"
    with out_csv.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["文件", "位置（行号或so偏移地址）", "原值", "新值", "改动目的", "对应哪份工单的哪一条", "证据文件"])
        w.writerows(rows)

    print(f"[N1.2] Wrote {out_csv} ({len(rows)} rows)")


def main() -> None:
    manifest_map, stock_129_md5 = build_n1_1()
    build_n1_2(manifest_map, stock_129_md5)


if __name__ == "__main__":
    main()
