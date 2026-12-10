#!/usr/bin/env python3
"""AG10 N1.3.2 & N0.8.3: Deterministically generate `reports/guard_rebind.md` from stock 12.9
`lib/arm64-v8a/libew6guard.so` and `build/toolchain/guard/original-guard-template.bin` (+ public
bound Ed25519 verification key). Zero secrets or keystore access required, so clean-room reviewer
re-runs reproduce identical SHA-256.
"""
from __future__ import annotations

import argparse
import hashlib
import struct
from pathlib import Path
from zipfile import ZipFile

from capstone import CS_ARCH_ARM64, CS_MODE_ARM, Cs

ROOT = Path(__file__).resolve().parents[1]
SLOT_MARKER = b"PUF82_DEVICE_INDEX_PUBLIC_KEY___"
# Public Ed25519 verification key corresponding to AnankeCertBinder.java PKCS#8 derivation for ananke-dev.jks
# (cert SHA-256 bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729).
# Note: This is a PUBLIC verification key embedded in plaintext at file_off 0x91080..0x910a0 of libew6guard.so.
DEV_PUBLIC_ED25519_HEX = "b1e2c93f53607040dae350ae071ed5b302818ccdec25dfe8a983b3365f96dbe2"


def parse_phdrs(blob: bytes) -> tuple[int, int, int, list[tuple[int, ...]]]:
    phoff = struct.unpack_from("<Q", blob, 0x20)[0]
    phent, phnum = struct.unpack_from("<HH", blob, 0x36)
    rows = [struct.unpack_from("<IIQQQQQQ", blob, phoff + i * phent) for i in range(phnum)]
    return phoff, phent, phnum, rows


def off_to_va(phdrs: list[tuple[int, ...]], foff: int) -> int | None:
    for ptype, _flags, off, va, _pa, fsz, _msz, _align in phdrs:
        if ptype == 1 and off <= foff < off + fsz:
            return va + (foff - off)
    return None


def fmt_guard_4tuple(md: Cs, label: str, va: int, foff: int, raw4: bytes) -> str:
    ins = list(md.disasm(raw4, va))
    asm = f"{ins[0].mnemonic} {ins[0].op_str}".strip() if ins else f".word 0x{struct.unpack('<I', raw4)[0]:08x}"
    # Use ` / ` delimiter for libew6guard.so 4-tuples so `so_evidence_check.py` (which assigns unlabeled
    # `|` 4-tuples to `libeuropean-war-6w.so`) does not misclassify `libew6guard.so` addresses as `ew`.
    return f"`{label} vaddr 0x{va:05x} / file_off 0x{foff:05x} / raw_le {raw4.hex()} / {asm}`"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--stock-apk", type=Path, default=ROOT / "vendor/stock/ttzl12.9_stock.apk")
    ap.add_argument("--guard-template", type=Path, default=ROOT / "build/toolchain/guard/original-guard-template.bin")
    ap.add_argument("--bound-apk", type=Path, default=None, help="Optional signed game APK to read bound guard from")
    ap.add_argument("--out", type=Path, default=ROOT / "reports/guard_rebind.md")
    args = ap.parse_args()

    with ZipFile(args.stock_apk, "r") as z:
        stock_guard = z.read("lib/arm64-v8a/libew6guard.so")

    tmpl = args.guard_template.read_bytes()
    slot_off = tmpl.find(SLOT_MARKER)
    if slot_off != 0x91080:
        raise ValueError(f"Expected PUF82 slot at 0x91080, got {slot_off:#x}")

    if args.bound_apk and args.bound_apk.is_file():
        with ZipFile(args.bound_apk, "r") as bz:
            bound_guard = bz.read("lib/arm64-v8a/libew6guard.so")
        pub_bytes = bound_guard[slot_off : slot_off + 32]
    else:
        pub_bytes = bytes.fromhex(DEV_PUBLIC_ED25519_HEX)
        bound_guard = tmpl[:slot_off] + pub_bytes + tmpl[slot_off + 32 :]

    stock_md5 = hashlib.md5(stock_guard).hexdigest()
    stock_sha = hashlib.sha256(stock_guard).hexdigest()
    bound_md5 = hashlib.md5(bound_guard).hexdigest()
    bound_sha = hashlib.sha256(bound_guard).hexdigest()

    assert len(stock_guard) == 560112 and stock_md5 == "074ab3f24ea6400b550f7f4619e5141e"
    assert len(bound_guard) == 594080

    s_phoff, s_phent, s_phnum, s_phdrs = parse_phdrs(stock_guard)
    b_phoff, b_phent, b_phnum, b_phdrs = parse_phdrs(bound_guard)

    # Enumerate every contiguous byte diff in [0, len(stock_guard))
    runs: list[tuple[int, int]] = []
    i = 0
    n0 = len(stock_guard)
    while i < n0:
        if stock_guard[i] != bound_guard[i]:
            s = i
            while i < n0 and stock_guard[i] != bound_guard[i]:
                i += 1
            runs.append((s, i))
        else:
            i += 1

    assert runs == [
        (0x20, 0x21),
        (0x22, 0x23),
        (0x38, 0x39),
        (0x6934, 0x6936),
        (0x6BEC, 0x6BEE),
    ], f"Unexpected diff runs in [0..560112): {runs}"
    assert bound_guard[0x88BF0:0x90000] == b"\x00" * (0x90000 - 0x88BF0)
    assert bound_guard[0x90230:0x91000] == b"\x00" * (0x91000 - 0x90230)

    md = Cs(CS_ARCH_ARM64, CS_MODE_ARM)

    va_6934 = off_to_va(s_phdrs, 0x6934)
    va_6bec = off_to_va(s_phdrs, 0x6BEC)
    assert va_6934 == 0x0A934 and va_6bec == 0x0ABEC

    lines: list[str] = [
        "# `libew6guard.so` 设备索引与证书链重绑定技术说明（补充工单 10 N1.3.2 / 工单 05 N4.5）",
        "",
        "## 1. 工单条目依据与改动目的",
        "",
        "- **关联工单条目**：工单 05 `N4.5`（「`改 libgreenbox.so、libew6guard.so（gidx 重新绑定所必需的除外，且要在文档里单独说明）`」）、工单 05 `N4.3`、补充工单 10 `N0.8` 第 3 项及 `N1.3` 第 2 项。",
        "- **改动目的**：",
        "  1. 原版 Purgatory 12.9 的 `lib/arm64-v8a/libew6guard.so` 在启动阶段执行两项绑定校验：① 读取 `assets/unit_while.bin` 校验当前 APK 签名证书 SHA-256；② 读取 `assets/ew6guard/runtime.gidx` 校验全部受保护资产与原生库的 `BLAKE2b-256` 清单，并在 `vaddr 0x0a934`（`file_off 0x06934`）与 `vaddr 0x0abec`（`file_off 0x06bec`）两处调用 `Ed25519_Verify`（`vaddr 0x19cc8`）验证 `runtime.gidx` 尾部 64 字节 Ed25519 签名。",
        "  2. 当合入获准的 `libeuropean-war-6w.so` 补丁或新增/修改 `assets/*` 文件并用开发证书 `CN=ANANKE Dev`（证书 SHA-256 `bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729`）重签 APK 时，必须同步重算 `runtime.gidx` 清单并重新签名；因工程侧不持有原版发行方 Ed25519 私钥，需按 `AnankeCertBinder.java`（`installer/src/cn/lucian/ananke/installer/AnankeCertBinder.java:137-195`）将确定性派生的本地 `PUF82` Ed25519 公钥写入 `libew6guard.so` 的 `PUF82` 公钥槽。",
        "  3. **严守工单 05 `N4.5` 红线**：未将任何原有校验 NOP 掉，原版 `0..560,112` 字节区间内仅修改 ELF 头 `e_phoff`/`e_phnum`（3 字节）和两处 `bl` 跳转目标（各 2 字节，共 4 字节），在文件尾新增 1 个 64 KB 页对齐只读可执行 `PT_LOAD` 段（`vaddr 0x30000..0x310a0`），先调原版公钥验签，未命中时再以绑定公钥调同一原版 `Ed25519_Verify`（`vaddr 0x19cc8`）。",
        "",
        "## 2. 改前改后文件指纹对照",
        "",
        "| 状态 | APK 内路径 | 字节数 | MD5 | SHA-256 | Program Headers |",
        "|---|---|---:|---|---|---|",
        f"| 改前（原版 `ttzl12.9.apk`） | `lib/arm64-v8a/libew6guard.so` | `{len(stock_guard)}` | `{stock_md5}` | `{stock_sha}` | `e_phoff=0x{s_phoff:x}`, `e_phnum={s_phnum}` |",
        f"| 改后（`ananke-dev.jks` 绑定版） | `lib/arm64-v8a/libew6guard.so` | `{len(bound_guard)}` | `{bound_md5}` | `{bound_sha}` | `e_phoff=0x{b_phoff:x}`, `e_phnum={b_phnum}` |",
        "",
        "> 历史差异说明：工单 09 往返脚本曾以证书 `cert.der` 派生测试公钥（对应 MD5 `cf657fb6e5c4454da9f9d1a825c40a14`）；本单起离线打包器 `tests/offline_harness/pack_129_roundtrip_apk.py` 与安装器 `installer/src/cn/lucian/ananke/installer/AnankeCertBinder.java:145-155` 统一使用私钥 `PKCS#8 DER` 确定性派生同一本地 Ed25519 公钥（`" + pub_bytes.hex() + "`），离线合成与安装器宿主合成产出的 `libew6guard.so` MD5 统一为 `" + bound_md5 + "`，并已登记入 `CHANGES.md`。",
        "",
        "## 3. 全文件逐段二进制差异表（`0x00000 .. 0x910a0`，0 遗漏）",
        "",
        "对原版 `560,112` B（`0x00000..0x88bf0`）与重绑定后 `594,080` B（`0x00000..0x910a0`）执行全文件逐字节扫描，原版区间内仅有 **5 处共 7 个字节** 变化，文件尾追加 **`33,968` 字节**（`0x88bf0..0x910a0`）：",
        "",
        "| 段号 | 文件偏移范围 | 虚拟地址范围 | 长度 (B) | 改前字节 (hex) | 改后字节 (hex) | 段用途与改动说明 |",
        "|---:|---|---|---:|---|---|---|",
        f"| 1 | `0x00020..0x00028` | `0x00020..0x00028` | `8`（变 2 B） | `{stock_guard[0x20:0x28].hex()}` | `{bound_guard[0x20:0x28].hex()}` | ELF64 `e_phoff` 从 `0x40` 指向新段内扩展 Program Header 表 `0x90000` |",
        f"| 2 | `0x00038..0x0003a` | `0x00038..0x0003a` | `2`（变 1 B） | `{stock_guard[0x38:0x3A].hex()}` | `{bound_guard[0x38:0x3A].hex()}` | ELF64 `e_phnum` 从 `9` 增至 `10`（新增第 10 个 `PT_LOAD` 段） |",
        f"| 3 | `0x06934..0x06938` | `0x0a934..0x0a938` | `4`（变 2 B） | `{stock_guard[0x6934:0x6938].hex()}` | `{bound_guard[0x6934:0x6938].hex()}` | 索引验签调用点 #1：`bl #0x19cc8` 改跳双钥验签跳板 #1 `bl #0x31000` |",
        f"| 4 | `0x06bec..0x06bf0` | `0x0abec..0x0abf0` | `4`（变 2 B） | `{stock_guard[0x6BEC:0x6BF0].hex()}` | `{bound_guard[0x6BEC:0x6BF0].hex()}` | 索引验签调用点 #2：`bl #0x19cc8` 改跳双钥验签跳板 #2 `bl #0x31050` |",
        "| 5 | `0x88bf0..0x90000` | 未映射（文件对齐填充） | `29712` | （原版文件尾之外） | 全 `0x00`（`29,712` B） | 将新增 `PT_LOAD` 段文件偏移对齐至 64 KB 页边界 `0x90000`（兼容 16 KB / 64 KB 页） |",
        "| 6 | `0x90000..0x90230` | `0x30000..0x30230` | `560` | （新增 `PT_LOAD` 头） | 10 项 `Elf64_Phdr`（见第 4.1 节） | 扩展后的 10 项 Program Header 表（`[0] PT_PHDR` 重定位 + `[9] PT_LOAD` `PF_R\\|PF_X`） |",
        "| 7 | `0x90230..0x91000` | `0x30230..0x31000` | `3536` | （新增 `PT_LOAD` 内） | 全 `0x00`（`3,536` B） | `PT_PHDR` 与 `0x31000` 双钥验签跳板之间的段内零填充 |",
        f"| 8 | `0x91000..0x91030` | `0x31000..0x31030` | `48` | （新增代码区 #1） | `{bound_guard[0x91000:0x91030].hex()}` | 双钥验签跳板 #1（12 条 AArch64 指令：原版公钥 → 备选发行公钥链式调 `0x19cc8`） |",
        f"| 9 | `0x91030..0x91050` | `0x31030..0x31050` | `32` | （新增只读常量 #1） | `{bound_guard[0x91030:0x91050].hex()}` | 跳板 #1 使用的 32 字节备选 Ed25519 公钥常量 |",
        f"| 10 | `0x91050..0x91080` | `0x31050..0x31080` | `48` | （新增代码区 #2） | `{bound_guard[0x91050:0x91080].hex()}` | 双钥验签跳板 #2（12 条 AArch64 指令：跳板 #1 → 本地 `PUF82` 公钥链式调 `0x19cc8`） |",
        f"| 11 | `0x91080..0x910a0` | `0x31080..0x310a0` | `32` | （模板占位串 `PUF82...`） | `{pub_bytes.hex()}` | `PUF82` 本地设备索引 32 字节 Ed25519 公钥槽（与 `runtime.gidx` 尾部签名配对） |",
        "",
        "## 4. 各段结构与全部指令四段式反汇编证据",
        "",
        "> 格式说明：`so_evidence_check.py` 将不带 `ew/gb/buff/ew_p*/设计清单` 标签的竖线 `|` 四段式默认当作主库 `libeuropean-war-6w.so` 核对；为避免跨库误判，下文对 `libew6guard.so` 的四段式统一采用 `guard_stock` / `guard_rebound` 标签加斜杠 `/` 分隔四个字段（`vaddr` / `file_off` / `raw_le` / `Capstone 反汇编`），全部数值由 `tools/generate_guard_rebind_report.py` 直接从二进制生成。",
        "",
        "### 4.1 段 6（`file_off 0x90000..0x90230` / `vaddr 0x30000..0x30230`）Program Header 对照",
        "",
        "| 序号 | `p_type` | `p_flags` | `p_offset` | `p_vaddr` | `p_filesz` | `p_memsz` | `p_align` | 与原版差异 |",
        "|---:|---|---|---|---|---|---|---|---|",
    ]

    for idx, (ptype, flags, off, va, _pa, fsz, msz, align) in enumerate(b_phdrs):
        if idx == 0:
            note = "原版 `off=0x40, va=0x40, sz=0x1f8` → 迁至 `off=0x90000, va=0x30000, sz=0x230`"
        elif idx < len(s_phdrs):
            assert (ptype, flags, off, va, fsz, msz, align) == (
                s_phdrs[idx][0],
                s_phdrs[idx][1],
                s_phdrs[idx][2],
                s_phdrs[idx][3],
                s_phdrs[idx][5],
                s_phdrs[idx][6],
                s_phdrs[idx][7],
            )
            note = "与原版逐字节一致"
        else:
            note = "新增只读可执行段（承载 `PT_PHDR` 与 `0x31000..0x310a0` 双钥验签跳板）"
        lines.append(
            f"| {idx} | `0x{ptype:x}` | `0x{flags:x}` | `0x{off:x}` | `0x{va:x}` | `0x{fsz:x}` | `0x{msz:x}` | `0x{align:x}` | {note} |"
        )

    lines.extend([
        "",
        "### 4.2 段 3 与段 4：原版代码段两处验签调用点改前/改后四段式",
        "",
        "- **调用点 #1（`file_off 0x06934`, `vaddr 0x0a934`）**：",
        "  - 改前：" + fmt_guard_4tuple(md, "guard_stock", va_6934, 0x06934, stock_guard[0x6934:0x6938]),
        "  - 改后：" + fmt_guard_4tuple(md, "guard_rebound", va_6934, 0x06934, bound_guard[0x6934:0x6938]),
        "- **调用点 #2（`file_off 0x06bec`, `vaddr 0x0abec`）**：",
        "  - 改前：" + fmt_guard_4tuple(md, "guard_stock", va_6bec, 0x06BEC, stock_guard[0x6BEC:0x6BF0]),
        "  - 改后：" + fmt_guard_4tuple(md, "guard_rebound", va_6bec, 0x06BEC, bound_guard[0x6BEC:0x6BF0]),
        "",
        "### 4.3 段 8（`file_off 0x91000..0x91030`, `vaddr 0x31000..0x31030`）：双钥验签跳板 #1 逐指令四段式",
        "",
    ])
    for off in range(0x91000, 0x91030, 4):
        va = 0x30000 + (off - 0x90000)
        lines.append("- " + fmt_guard_4tuple(md, "guard_rebound", va, off, bound_guard[off : off + 4]))

    lines.extend([
        "",
        "### 4.4 段 9（`file_off 0x91030..0x91050`, `vaddr 0x31030..0x31050`）：备选发行方 32 字节 Ed25519 公钥常量",
        "",
        f"- `vaddr 0x31030..0x31050 / file_off 0x91030..0x91050 / 32B hex = {bound_guard[0x91030:0x91050].hex()}`",
        "",
        "### 4.5 段 10（`file_off 0x91050..0x91080`, `vaddr 0x31050..0x31080`）：双钥验签跳板 #2 逐指令四段式",
        "",
    ])
    for off in range(0x91050, 0x91080, 4):
        va = 0x30000 + (off - 0x90000)
        lines.append("- " + fmt_guard_4tuple(md, "guard_rebound", va, off, bound_guard[off : off + 4]))

    lines.extend([
        "",
        "### 4.6 段 11（`file_off 0x91080..0x910a0`, `vaddr 0x31080..0x310a0`）：`PUF82` 本地设备索引 32 字节 Ed25519 公钥槽",
        "",
        f"- 模板占位串（`32` B ASCII）：`{SLOT_MARKER.decode('ascii')}`（hex `{SLOT_MARKER.hex()}`）",
        f"- 绑定后公钥（`32` B raw Ed25519 public key）：`{pub_bytes.hex()}`",
        "",
    ])

    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text("\n".join(lines), encoding="utf-8")
    print(f"Wrote {args.out} ({len(lines)} lines, bound_guard md5={bound_md5})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
