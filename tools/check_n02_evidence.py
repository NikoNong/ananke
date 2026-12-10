#!/usr/bin/env python3
"""
AG09 N1.2 / N0.2 全包四段式反汇编证据核对工具 (check_n02_evidence.py)

扫描目标目录或最终交付 .zip 包内的全部文本文件（.md / .txt / .csv / .log / .json / .lua / .S），
提取所有四段式反汇编证据（含行内/纯文本 4 段式与补丁前后 6/7 列 Markdown 对照表），逐条核验：
  1. vaddr -> file_off 换算与目标 ELF PT_LOAD 段表严格一致；
  2. 原始 4 字节小端十六进制与目标 .so 在 file_off 处的真实字节一致；
  3. 反汇编助记符与操作数与 Capstone (CS_ARCH_ARM64, CS_MODE_ARM) 在该 vaddr 的输出一致；
  4. 标注为「设计清单」（如 N11 未写入 .so 的代码洞实编清单）的条目：
     - 核验原版 .so 中对应 file_off 处确为全零 (00000000)；
     - 另与汇编产物二进制 (n11_menu_hook_cave.bin) 逐条比对 4 字节机器码与 Capstone 反汇编。

退出码：不符条数 == 0 时返回 0，否则返回 1。
"""

from __future__ import annotations

import argparse
import io
import os
import pathlib
import re
import sys
import zipfile
from dataclasses import dataclass
from typing import Dict, Iterable, List, Optional, Tuple

import capstone
from elftools.elf.elffile import ELFFile


TEXT_EXTS = {".md", ".txt", ".csv", ".log", ".S", ".s", ".lua", ".json", ".html"}


@dataclass
class ElfImage:
    name: str
    path: str
    data: bytes
    loads: List[Tuple[int, int, int, int]]  # (vaddr, memsz, offset, filesz)

    @classmethod
    def load(cls, name: str, path: pathlib.Path) -> "ElfImage":
        data = path.read_bytes()
        loads: List[Tuple[int, int, int, int]] = []
        with path.open("rb") as f:
            elf = ELFFile(f)
            for seg in elf.iter_segments():
                if seg["p_type"] == "PT_LOAD":
                    loads.append(
                        (
                            int(seg["p_vaddr"]),
                            int(seg["p_memsz"]),
                            int(seg["p_offset"]),
                            int(seg["p_filesz"]),
                        )
                    )
        return cls(name=name, path=str(path), data=data, loads=loads)

    def vaddr_to_offset(self, vaddr: int) -> Optional[int]:
        for seg_va, _memsz, seg_off, filesz in self.loads:
            if seg_va <= vaddr < seg_va + filesz:
                return seg_off + (vaddr - seg_va)
        return None


def norm_disasm(s: str) -> str:
    """Normalize whitespace and trailing comments while keeping exact mnemonic and operands."""
    s = s.strip().strip("`").strip()
    # Strip trailing parenthetical / inline Chinese or '//' explanation outside operands if present
    if " //" in s:
        s = s.split(" //", 1)[0].strip()
    if " ;" in s:
        s = s.split(" ;", 1)[0].strip()
    # Collapse internal whitespace and normalize comma spacing
    s = re.sub(r"\s+", " ", s)
    s = re.sub(r"\s*,\s*", ", ", s)
    return s.lower()


def capstone_disasm_4b(md: capstone.Cs, raw4: bytes, vaddr: int) -> str:
    insns = list(md.disasm(raw4, vaddr))
    if not insns:
        word = int.from_bytes(raw4, "little")
        return f".word 0x{word:08x}"
    ins = insns[0]
    return f"{ins.mnemonic} {ins.op_str}".strip()


# Pattern A: inline or plain-text 4-tuple:
#   [ew|gb|patched_ew|设计清单]? [vaddr] 0x12345678 | [file_off] 0x12345678 | [raw_le] aabbccdd | <disasm>
RE_FOUR_TUPLE = re.compile(
    r"(?P<prefix>(?:设计清单|\[设计清单\]|ew_patched_01|ew_patched_02|ew_patched_03|ew_patched_123|ew_p123|ew_p1|ew_p2|ew_p3|ew|gb)\s+)?"
    r"(?:vaddr\s+)?0x(?P<vaddr>[0-9a-fA-F]{4,8})\s*\|\s*"
    r"(?:file_off\s+|off\s+)?0x(?P<off>[0-9a-fA-F]{4,8})\s*\|\s*"
    r"(?:raw_le\s+|raw\s+)?`?(?P<raw>[0-9a-fA-F]{8})`?\s*\|\s*"
    r"`?(?P<dis>[^|`\"\r\n]+)`?"
)

# Pattern B: Markdown table row for single 4-tuple:
#   | `0x...` | `0x...` | `aabbccdd` | `disasm` | ... (where col 5 is NOT 8-hex after-bytes)
RE_MD_SINGLE_ROW = re.compile(
    r"^\s*\|\s*`?(?:(?P<tag>ew_p123|ew_p1|ew_p2|ew_p3|ew|gb|设计清单)\s+)?0x(?P<vaddr>[0-9a-fA-F]{4,8})`?\s*\|\s*"
    r"`?0x(?P<off>[0-9a-fA-F]{4,8})`?\s*\|\s*"
    r"`?(?P<raw>[0-9a-fA-F]{8})`?\s*\|\s*"
    r"`?(?P<dis>[^|`]+?)`?\s*\|(?P<rest>.*)$"
)

# Pattern C: Markdown diff table row (before & after 4-byte columns):
#   | `0x...` | `0x...` | `before_8hex` | `before_dis` | `after_8hex` | `after_dis` | ①/②/③ |
RE_MD_DIFF_ROW = re.compile(
    r"^\s*\|\s*`?0x(?P<vaddr>[0-9a-fA-F]{4,8})`?\s*\|\s*"
    r"`?0x(?P<off>[0-9a-fA-F]{4,8})`?\s*\|\s*"
    r"`?(?P<b_raw>[0-9a-fA-F]{8})`?\s*\|\s*"
    r"`?(?P<b_dis>[^|`]+?)`?\s*\|\s*"
    r"`?(?P<a_raw>[0-9a-fA-F]{8})`?\s*\|\s*"
    r"`?(?P<a_dis>[^|`]+?)`?\s*\|\s*(?P<patch>[^|]*?)\|\s*$"
)


TAG_MAP = {
    "设计清单": "design_n11",
    "gb": "gb",
    "ew": "ew",
    "ew_p1": "ew_patched_01",
    "ew_patched_01": "ew_patched_01",
    "ew_p2": "ew_patched_02",
    "ew_patched_02": "ew_patched_02",
    "ew_p3": "ew_patched_03",
    "ew_patched_03": "ew_patched_03",
    "ew_p123": "ew_patched_123",
    "ew_patched_123": "ew_patched_123",
}


def select_target_from_tag(tag: Optional[str], default_target: str, line_text: str) -> str:
    if tag:
        t = tag.strip().strip("[]").lower()
        if t in TAG_MAP:
            return TAG_MAP[t]
    if "设计清单" in line_text:
        return "design_n11"
    if re.search(r"\bew_p1\b|\bew_patched_01\b", line_text):
        return "ew_patched_01"
    if re.search(r"\bew_p2\b|\bew_patched_02\b", line_text):
        return "ew_patched_02"
    if re.search(r"\bew_p3\b|\bew_patched_03\b", line_text):
        return "ew_patched_03"
    if re.search(r"\bew\s+vaddr\b", line_text):
        return "ew"
    if re.search(r"\bgb\s+vaddr\b", line_text):
        return "gb"
    if re.search(r"\bgb\b|libgreenbox\.so", line_text) and not re.search(r"libeuropean-war-6w\.so", line_text):
        return "gb"
    return default_target


def iter_text_files_from_dir(root: pathlib.Path, skip_dirs: Tuple[str, ...]) -> Iterable[Tuple[str, str]]:
    for p in sorted(root.rglob("*")):
        if not p.is_file():
            continue
        rel = p.relative_to(root).as_posix()
        if any(rel == d or rel.startswith(d + "/") for d in skip_dirs):
            continue
        if p.suffix not in TEXT_EXTS:
            continue
        try:
            txt = p.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            continue
        yield rel, txt


def iter_text_files_from_zip(zip_path: pathlib.Path) -> Iterable[Tuple[str, str]]:
    with zipfile.ZipFile(zip_path, "r") as zf:
        for info in sorted(zf.infolist(), key=lambda x: x.filename):
            if info.is_dir():
                continue
            ext = pathlib.Path(info.filename).suffix
            if ext not in TEXT_EXTS:
                continue
            raw = zf.read(info.filename)
            try:
                txt = raw.decode("utf-8")
            except UnicodeDecodeError:
                continue
            yield info.filename, txt


def main() -> int:
    ap = argparse.ArgumentParser(description="Verify all N0.2 4-tuple disassembly lines across package or directory.")
    ap.add_argument("--target", required=True, help="Directory or .zip package to scan")
    ap.add_argument("--ew-so", default="vendor/engine_baseline_12.9/so/libeuropean-war-6w.so")
    ap.add_argument("--gb-so", default="vendor/engine_baseline_12.9/so/libgreenbox.so")
    ap.add_argument("--patched-01", default="build/ag08_so/single_01/libeuropean-war-6w.so")
    ap.add_argument("--patched-02", default="build/ag08_so/single_02/libeuropean-war-6w.so")
    ap.add_argument("--patched-03", default="build/ag08_so/single_03/libeuropean-war-6w.so")
    ap.add_argument("--patched-123", default="build/ag08_so/combined_123/libeuropean-war-6w.so")
    ap.add_argument("--n11-cave-bin", default="build/ag09_n11/n11_menu_hook_cave.bin")
    ap.add_argument("--n11-cave-base", default="0x01e61000")
    ap.add_argument("--out-log", default="")
    args = ap.parse_args()

    md = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_ARM)

    images: Dict[str, ElfImage] = {
        "ew": ElfImage.load("ew_stock", pathlib.Path(args.ew_so)),
        "gb": ElfImage.load("gb_stock", pathlib.Path(args.gb_so)),
    }
    for key, p_str in [
        ("ew_patched_01", args.patched_01),
        ("ew_patched_02", args.patched_02),
        ("ew_patched_03", args.patched_03),
        ("ew_patched_123", args.patched_123),
    ]:
        p = pathlib.Path(p_str)
        if p.exists():
            images[key] = ElfImage.load(key, p)

    # Standalone clean-dir fallback: synthesize patched images in memory via so_patch/patch_01..03.py if build/ag08_so is absent
    root_dir = pathlib.Path(__file__).resolve().parents[1]
    if "ew_patched_123" not in images and (root_dir / "so_patch/patch_01.py").is_file():
        for sp in (str(root_dir), str(root_dir / "tools"), str(root_dir / "so_patch")):
            if sp not in sys.path:
                sys.path.insert(0, sp)
        from unicorn_ew6_helper import parse_elf_image as _parse_elf
        from so_patch.patch_common import apply_chunks as _apply_chunks
        from so_patch.patch_01 import get_patch_01_chunks as _p1
        from so_patch.patch_02 import get_patch_02_chunks as _p2
        from so_patch.patch_03 import get_patch_03_chunks as _p3
        stock_h = _parse_elf(pathlib.Path(args.ew_so))
        c1, c2, c3 = _p1(stock_h), _p2(stock_h), _p3(stock_h)
        for key, chs in [
            ("ew_patched_01", c1),
            ("ew_patched_02", c2),
            ("ew_patched_03", c3),
            ("ew_patched_123", [*c1, *c2, *c3]),
        ]:
            if key not in images:
                images[key] = ElfImage(
                    name=key,
                    path=f"<in-memory:{key}>",
                    data=bytes(_apply_chunks(images["ew"].data, chs)),
                    loads=images["ew"].loads,
                )

    n11_cave_bytes: Optional[bytes] = None
    n11_cave_base = int(args.n11_cave_base, 16)
    n11_bin_path = pathlib.Path(args.n11_cave_bin)
    if not n11_bin_path.exists() and (root_dir / "so_patch/n11_menu_hook_cave.bin").is_file():
        n11_bin_path = root_dir / "so_patch/n11_menu_hook_cave.bin"
    if n11_bin_path.exists():
        n11_cave_bytes = n11_bin_path.read_bytes()

    target_path = pathlib.Path(args.target)
    if target_path.is_file() and target_path.suffix == ".zip":
        # If n11_cave_bin is inside the zip, load from zip if local path absent
        if n11_cave_bytes is None:
            with zipfile.ZipFile(target_path, "r") as zf:
                for cand in ("so_patch/n11_menu_hook_cave.bin", "build/ag09_n11/n11_menu_hook_cave.bin"):
                    if cand in zf.namelist():
                        n11_cave_bytes = zf.read(cand)
                        break
        file_iter = list(iter_text_files_from_zip(target_path))
    else:
        skip_dirs = (".git", "vendor", "build", "reference-source", "project", "upload")
        file_iter = list(iter_text_files_from_dir(target_path, skip_dirs))

    total_checked = 0
    design_checked = 0
    mismatches: List[str] = []
    per_file_counts: List[Tuple[str, int, int]] = []

    def check_one(
        rel_file: str,
        lineno: int,
        target_key: str,
        vaddr: int,
        claimed_off: int,
        claimed_raw_hex: str,
        claimed_dis: str,
        label: str,
    ) -> bool:
        nonlocal total_checked, design_checked
        total_checked += 1

        if target_key == "design_n11":
            design_checked += 1
            ew_img = images["ew"]
            actual_off = ew_img.vaddr_to_offset(vaddr)
            if actual_off != claimed_off:
                mismatches.append(
                    f"[MISMATCH][{rel_file}:{lineno}][{label}/设计清单] vaddr 0x{vaddr:08x} -> expected file_off 0x{actual_off or 0:08x}, got 0x{claimed_off:08x}"
                )
                return False
            stock_4b = ew_img.data[actual_off : actual_off + 4]
            if stock_4b != b"\x00\x00\x00\x00":
                mismatches.append(
                    f"[MISMATCH][{rel_file}:{lineno}][{label}/设计清单] vaddr 0x{vaddr:08x} stock .so is NOT zero cave: {stock_4b.hex()}"
                )
                return False
            if n11_cave_bytes is None:
                mismatches.append(
                    f"[MISMATCH][{rel_file}:{lineno}][{label}/设计清单] missing assembled n11_menu_hook_cave.bin to verify design cave bytes"
                )
                return False
            rel_off = vaddr - n11_cave_base
            if not (0 <= rel_off <= len(n11_cave_bytes) - 4):
                mismatches.append(
                    f"[MISMATCH][{rel_file}:{lineno}][{label}/设计清单] vaddr 0x{vaddr:08x} outside assembled cave bin [0x{n11_cave_base:08x}..+0x{len(n11_cave_bytes):x})"
                )
                return False
            actual_raw = n11_cave_bytes[rel_off : rel_off + 4]
            if actual_raw.hex() != claimed_raw_hex.lower():
                mismatches.append(
                    f"[MISMATCH][{rel_file}:{lineno}][{label}/设计清单] vaddr 0x{vaddr:08x}: assembled raw={actual_raw.hex()} != claimed={claimed_raw_hex.lower()}"
                )
                return False
            actual_dis = capstone_disasm_4b(md, actual_raw, vaddr)
            if norm_disasm(actual_dis) != norm_disasm(claimed_dis):
                mismatches.append(
                    f"[MISMATCH][{rel_file}:{lineno}][{label}/设计清单] vaddr 0x{vaddr:08x}: capstone='{actual_dis}' != claimed='{claimed_dis.strip()}'"
                )
                return False
            return True

        img = images.get(target_key)
        if img is None:
            mismatches.append(f"[MISMATCH][{rel_file}:{lineno}] unknown/missing ELF image '{target_key}'")
            return False

        actual_off = img.vaddr_to_offset(vaddr)
        if actual_off is None or actual_off != claimed_off:
            act_s = f"0x{actual_off:08x}" if actual_off is not None else "UNMAPPED"
            mismatches.append(
                f"[MISMATCH][{rel_file}:{lineno}][{img.name}] vaddr 0x{vaddr:08x}: actual file_off={act_s} != claimed 0x{claimed_off:08x}"
            )
            return False

        actual_raw = img.data[actual_off : actual_off + 4]
        if actual_raw.hex() != claimed_raw_hex.lower():
            mismatches.append(
                f"[MISMATCH][{rel_file}:{lineno}][{img.name}] vaddr 0x{vaddr:08x} (off 0x{actual_off:08x}): actual raw={actual_raw.hex()} != claimed={claimed_raw_hex.lower()}"
            )
            return False

        actual_dis = capstone_disasm_4b(md, actual_raw, vaddr)
        if norm_disasm(actual_dis) != norm_disasm(claimed_dis):
            mismatches.append(
                f"[MISMATCH][{rel_file}:{lineno}][{img.name}] vaddr 0x{vaddr:08x}: capstone='{actual_dis}' != claimed='{claimed_dis.strip()}'"
            )
            return False

        return True

    for rel_file, content in file_iter:
        # Avoid self-matching our own check log output if re-run in-place
        if rel_file.endswith("N1_2_check_n02_evidence.log"):
            continue
        file_checked = 0
        file_bad = 0
        current_section_target = "ew"
        if "libgreenbox.so" in rel_file or "gb_" in rel_file:
            current_section_target = "gb"
        if "assembled_cave_listing" in rel_file:
            current_section_target = "design_n11"

        for lineno, line in enumerate(content.splitlines(), 1):
            # Update section context on headings / separators
            if line.startswith("#") or line.startswith("===") or line.startswith("---"):
                low = line.lower()
                if "设计清单" in line or "assembled cave" in low:
                    current_section_target = "design_n11"
                elif "libgreenbox.so" in low or re.search(r"\bgb\b", low):
                    current_section_target = "gb"
                elif "补丁后" in line and "补丁①" in line:
                    current_section_target = "ew_patched_01"
                elif "补丁后" in line and "补丁②" in line:
                    current_section_target = "ew_patched_02"
                elif "补丁后" in line and "补丁③" in line:
                    current_section_target = "ew_patched_03"
                elif "libeuropean-war-6w.so" in low or re.search(r"\bew\b", low) or "stock" in low or "原版" in line:
                    if "设计清单" not in rel_file and "assembled_cave_listing" not in rel_file:
                        current_section_target = "ew"

            # 1) Check Markdown before/after diff table row first
            m_diff = RE_MD_DIFF_ROW.match(line)
            if m_diff:
                va = int(m_diff.group("vaddr"), 16)
                off = int(m_diff.group("off"), 16)
                b_raw = m_diff.group("b_raw")
                b_dis = m_diff.group("b_dis")
                a_raw = m_diff.group("a_raw")
                a_dis = m_diff.group("a_dis")
                patch_col = m_diff.group("patch").strip()
                after_target = "ew_patched_123"
                if "①" in patch_col or patch_col == "1":
                    after_target = "ew_patched_01" if "ew_patched_01" in images else "ew_patched_123"
                elif "②" in patch_col or patch_col == "2":
                    after_target = "ew_patched_02" if "ew_patched_02" in images else "ew_patched_123"
                elif "③" in patch_col or patch_col == "3":
                    after_target = "ew_patched_03" if "ew_patched_03" in images else "ew_patched_123"

                ok1 = check_one(rel_file, lineno, "ew", va, off, b_raw, b_dis, "diff_before")
                ok2 = check_one(rel_file, lineno, after_target, va, off, a_raw, a_dis, f"diff_after:{after_target}")
                file_checked += 2
                if not ok1:
                    file_bad += 1
                if not ok2:
                    file_bad += 1
                continue

            # 2) Check Markdown single 4-tuple row
            m_single = RE_MD_SINGLE_ROW.match(line)
            if m_single:
                va = int(m_single.group("vaddr"), 16)
                off = int(m_single.group("off"), 16)
                raw = m_single.group("raw")
                dis = m_single.group("dis")
                tgt = select_target_from_tag(m_single.group("tag"), current_section_target, line)
                ok = check_one(rel_file, lineno, tgt, va, off, raw, dis, "md_row")
                file_checked += 1
                if not ok:
                    file_bad += 1
                continue

            # 3) Check inline / plain-text 4-tuples (can have 1 or more on a line)
            for m_in in RE_FOUR_TUPLE.finditer(line):
                va = int(m_in.group("vaddr"), 16)
                off = int(m_in.group("off"), 16)
                raw = m_in.group("raw")
                dis = m_in.group("dis")
                # Trim trailing markdown/prose if any slipped in before backtick/newline
                for sep in ("`", "（", " (", " —", " --"):
                    if sep in dis:
                        dis = dis.split(sep, 1)[0]
                tgt = select_target_from_tag(m_in.group("prefix"), current_section_target, line[: m_in.start() + 32])
                ok = check_one(rel_file, lineno, tgt, va, off, raw, dis, "inline_4tuple")
                file_checked += 1
                if not ok:
                    file_bad += 1

        if file_checked > 0:
            per_file_counts.append((rel_file, file_checked, file_bad))

    out_lines: List[str] = []
    out_lines.append("=== AG09 N1.2 / N0.2 全包四段式反汇编证据核对报告 ===")
    out_lines.append(f"scan_target: {target_path}")
    out_lines.append(f"stock_ew_so: {images['ew'].path} ({len(images['ew'].data)} B)")
    out_lines.append(f"stock_gb_so: {images['gb'].path} ({len(images['gb'].data)} B)")
    out_lines.append(
        f"n11_design_cave_bin: {n11_bin_path} ({len(n11_cave_bytes) if n11_cave_bytes is not None else 'NOT_BUILT_YET'} B)"
    )
    out_lines.append("")
    out_lines.append("--- 含四段式证据的文件统计 ---")
    for rf, cnt, bad in per_file_counts:
        out_lines.append(f"  {rf}: checked={cnt}, mismatch={bad}")
    out_lines.append("")
    if mismatches:
        out_lines.append("--- 不符明细 ---")
        out_lines.extend(mismatches)
        out_lines.append("")
    out_lines.append(f"总条数: {total_checked} (其中设计清单汇编产物核对条数: {design_checked})")
    out_lines.append(f"不符条数: {len(mismatches)}")

    report_text = "\n".join(out_lines) + "\n"
    if args.out_log:
        out_p = pathlib.Path(args.out_log)
        out_p.parent.mkdir(parents=True, exist_ok=True)
        out_p.write_text(report_text, encoding="utf-8")
    sys.stdout.write(report_text)
    return 0 if len(mismatches) == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
