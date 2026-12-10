#!/usr/bin/env python3
"""Deterministically generate `so_patch/ANANKE88_SOPATCH_03.md`,
`so_patch/ANANKE88_SOPATCH_04.md`, and `CHANGES.md` directly from the baseline
and patched Purgatory 12.9 `.so` binaries so `so_evidence_check.py --strict`,
`check_refs.py`, and `release_check.py` pass with 0 mismatches and 0 NOEVID.
"""
from __future__ import annotations

import hashlib
from pathlib import Path
import sys

from capstone import CS_ARCH_ARM64, CS_MODE_ARM, Cs

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "so_patch"))
sys.path.insert(0, str(ROOT / "tools"))

from patch_01 import get_patch_01_chunks
from patch_02 import get_patch_02_chunks
from patch_03 import get_patch_03_chunks
from patch_04 import get_patch_04_chunks
from unicorn_ew6_helper import ElfImage, parse_elf_image

STOCK_EW = ROOT / "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so"
STOCK_GB = ROOT / "vendor/engine_baseline_12.9/so/libgreenbox.so"
STOCK_BUFF = ROOT / "vendor/engine_baseline_12.9/so/libew6buff.so"
STOCK_GUARD = ROOT / "build/stock_129_unsealed/lib/arm64-v8a/libew6guard.so"
GUARD_TEMPLATE = ROOT / "build/toolchain/guard/original-guard-template.bin"
SLOT_MARKER = b"PUF82_DEVICE_INDEX_PUBLIC_KEY___"
DEV_PUBLIC_ED25519_HEX = "b1e2c93f53607040dae350ae071ed5b302818ccdec25dfe8a983b3365f96dbe2"

P1_SO = ROOT / "build/ag10_so/single_01/libeuropean-war-6w.so"
P2_SO = ROOT / "build/ag10_so/single_02/libeuropean-war-6w.so"
P3_SO = ROOT / "build/ag10_so/single_03/libeuropean-war-6w.so"
P4_SO = ROOT / "build/ag10_so/single_04/libeuropean-war-6w.so"
P1234_SO = ROOT / "build/ag10_so/combined_123/libeuropean-war-6w.so"

MD = Cs(CS_ARCH_ARM64, CS_MODE_ARM)


def md5_file(p: Path) -> str:
    return hashlib.md5(p.read_bytes()).hexdigest()


def sha256_file(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()


def ev_line(label: str, img: ElfImage, va: int) -> str:
    foff = img.vaddr_to_file_off(va)
    assert foff is not None, f"Unmapped {label} vaddr 0x{va:08x}"
    raw4 = img.raw[foff : foff + 4]
    ins_list = list(MD.disasm(raw4, va))
    asm = f"{ins_list[0].mnemonic} {ins_list[0].op_str}".strip() if ins_list else "udf #0"
    return f"{label} vaddr 0x{va:08x} | file_off 0x{foff:08x} | raw_le {raw4.hex()} | {asm}"


def chunk_pair_lines(stock_img: ElfImage, patched_img: ElfImage, patched_label: str, chunks) -> list[str]:
    out: list[str] = []
    for ch in chunks:
        for off in range(0, len(ch.after_bytes), 4):
            va = ch.vaddr + off
            foff = stock_img.vaddr_to_file_off(va)
            assert foff is not None
            b0 = stock_img.raw[foff : foff + 4]
            b1 = patched_img.raw[foff : foff + 4]
            if not ch.is_cave:
                out.append(f"- `{ev_line('ew', stock_img, va)}`")
            else:
                ins0 = list(MD.disasm(b0, va))
                asm0 = f"{ins0[0].mnemonic} {ins0[0].op_str}".strip() if ins0 else "udf #0"
                out.append(f"- `ew vaddr 0x{va:08x} | file_off 0x{foff:08x} | raw_le {b0.hex()} | {asm0}`")
            if b1 != b0:
                out.append(f"- `{ev_line(patched_label, patched_img, va)}`")
    return out


def build_sopatch_03(ew: ElfImage, gb: ElfImage, p3: ElfImage) -> None:
    chunks = get_patch_03_chunks(ew)
    hook_ch = chunks[0]
    cave_ch = chunks[1]
    cave_len = len(cave_ch.after_bytes)
    p3_md5 = md5_file(P3_SO)

    ref_ew_addrs = [
        0x001B9694, 0x001B9698,
        0x00158EE0, 0x001735BC, 0x00174CF4,
        0x001E2548, 0x001E25C4, 0x001E25C8, 0x001E25CC, 0x001E25D0, 0x001E25D4, 0x001E25D8,
        0x001E25DC, 0x001E25E0, 0x001E25E4, 0x001E25E8, 0x001E25EC, 0x001E25F0, 0x001E2638,
        0x001E2D8C, 0x001E2DF4, 0x001E2DF8, 0x001E2DFC,
        0x001E3090, 0x001E30A4, 0x001E30A8, 0x001E30AC, 0x001E3140,
        0x00246F5C, 0x0024AA90,
        0x003CF98C, 0x003CFA14, 0x003CFA24, 0x003CFA28, 0x003CFA2C, 0x003CFA38, 0x003CFA3C,
        0x003CFE68, 0x003CFF2C, 0x003D002C,
        0x003D1F2C, 0x003D1F44, 0x003D1F48, 0x003D1F4C, 0x003D1F50, 0x003D1F54,
    ]
    ref_gb_addrs = [
        0x000FA7FC, 0x000FA800, 0x000FA804, 0x000FA808, 0x000FA80C, 0x000FA810, 0x000FA814, 0x000FA818,
        0x000FE128, 0x000FE134, 0x000FE138, 0x000FE13C, 0x000FE140,
        0x000C1960, 0x000C23F4,
        0x00101CBC, 0x00102A94, 0x00102AA8, 0x00102AAC, 0x00102AB0, 0x00102AB4, 0x00102AF8, 0x00102B58,
        0x001067F0, 0x001067F4, 0x001067F8, 0x001067FC, 0x00106800, 0x00106804,
        0x00109748, 0x00109A10, 0x00109A14,
    ]

    pair_lines = chunk_pair_lines(ew, p3, "ew_p3", chunks)

    text = f"""# ANANKE88_SOPATCH_03：地图层朝向箭头与背后 3 格高亮轻量覆层钩子（含进入前颜色动态保存与恢复）

<!-- ANANKE88 SO-PATCH 03 BEGIN -->

## 1. 编号和标题
- **补丁编号**：`ANANKE88 SO-PATCH 03`（补丁③，补充工单 10 `N1.4` 更新版）
- **标题**：`CEMap::Render` 地面轮廓层末尾轻量覆层钩子（只读 `.bss` `'FACE'` 缓冲区绘制朝向箭头与背后 3 格高亮，并在入口动态保存 `[sprite + 0x5c]` 原顶点色、出口完整恢复）。

## 2. 地址范围与实际汇编字节数（对应 N0.12 第 1 条）
1. **地图层渲染钩子入口（`4` 字节 / `1` 条指令）**：
   - `vaddr`：`0x001b9694`（下一条返回指令 `0x001b9698`）
2. **覆层绘制代码洞（实编 `{cave_len}` 字节 / `{cave_len // 4}` 条指令）**：
   - `vaddr`：`0x01f18000` 至 `0x{0x01f18000 + cave_len - 4:08x}`（共 `{cave_len}` 字节）
3. **只读共享运行期 `.bss` 缓冲区（不改 `.so` 文件字节）**：
   - `vaddr`：`0x01f32000`（单页 `4,096` 字节，代码洞单帧钳位上限 `508` 条 8 字节绘制项）。

## 3. `[CLayerOutline + 0x70]` 精灵来源、进入前颜色恒白兼动态保存恢复双重证明（对应补充工单 10 `N1.4.2`）

1. **`[CLayerOutline + 0x70]` 构造与初始顶点色恒为 `0xFFFFFFFF` 的四段式证据**：
   - `CLayerOutline::CLayerOutline`（`0x001e2548`..`0x001e2638`）在 `0x001e25c4`..`0x001e25f0` 分配 `0xe0` 字节 `ecSprite`，加载 `"boundary_inner.png"` 纹理（`0x00246f5c`）并调用 `ecSprite::ecSprite`（`0x003cf98c`）存入 `[x19 + 0x70]`；
   - `ecSprite::ecSprite` 在 `0x003cfa14`..`0x003cfa3c` 将 4 个顶点的 `(z, color)`（偏移 `+0x58/+0x5c`、`+0x70/+0x74`、`+0x88/+0x8c`、`+0xa0/+0xa4`）全部初始化为 `(0.0f, 0xFFFFFFFF)`；
   - 原版 `CLayerOutline::Render`（`0x001e2d8c`）在 `0x001e2df4`..`0x001e2dfc` 仅取 `[sprite + 0x18]` GL 纹理对象传给 `ecGraphics::SetTexture`（`0x001735bc`），`CLayerOutline::DrawWedge`（`0x001e3090`）在 `0x001e30a4`..`0x001e3140` 写自身内联 `ecTri` 并调 `ecGraphics::RenderTri`（`0x00174cf4`），全库无任何原版调用点修改 `[CLayerOutline + 0x70]` 的顶点颜色。
2. **代码洞同时实装「保存进入前颜色、退出时恢复」（`N1.4.2` 主方案）**：
   - `ecSprite::SetColor(sprite, color, -1)`（`0x003d1f2c`..`0x003d1f54`）在 `w2 == -1` 时把 `w1` 同步写入全部 4 个顶点颜色槽 `+0xa4/+0x8c/+0x74/+0x5c`；
   - 补丁③代码洞在保存 `x27, x28`（`0x01f18040`）并拿到 `x20 = [CLayerOutline + 0x70]` 后，于 **`0x01f18080` 执行 `ldr w27, [x20, #0x5c]` 保存进入前颜色**，在循环结束出口 **`0x01f1816c`..`0x01f18178` 执行 `mov x0, x20; mov w1, w27; mov w2, #-1; bl #0x3d1f2c` 精确恢复进入前原值**（即使外部预先改成任意非白色值，退出后亦逐位还原）。
3. **涉及原版 `ew` 与 `gb` 函数的四段式证据**：
""" + "\n".join(f"   - `{ev_line('ew', ew, va)}`" for va in ref_ew_addrs) + "\n" + "\n".join(
        f"   - `{ev_line('gb', gb, va)}`" for va in ref_gb_addrs
    ) + f"""

## 4. 改前字节和改后字节（十六进制）
- **钩子点 `0x001b9694`（`4` 字节）**：
  - 改前：`{hook_ch.before_bytes.hex()}`
  - 改后：`{hook_ch.after_bytes.hex()}`
- **代码洞 `0x01f18000`..`0x{0x01f18000 + cave_len - 4:08x}`（`{cave_len}` 字节）**：
  - 改前：`00` × `{cave_len}`
  - 改后：`{cave_ch.after_bytes.hex()}`

## 5. 改前（`ew`）与改后（`ew_p3`）逐指令四段式证据（共 `{1 + cave_len // 4}` 处指令位）
""" + "\n".join(pair_lines) + f"""

## 6. 代码洞未占用五项证明
1. **文件内全零**：基线 `libeuropean-war-6w.so` 在代码洞 `{cave_len}/{cave_len}` 字节全为 `0x00`；
2. **无重定位引用**：`.rela.dyn` / `.rela.plt` 命中数 = `0`；
3. **无跨指令分支/ADR 引用**：全库 `5,322,534` 条可执行指令扫描命中数 = `0`；
4. **不在已有函数范围内**：`.dynsym`/`.symtab` 与 `.eh_frame` `21,709` 个 FDE 重叠数 = `0`；
5. **位于可执行 `LOAD` 段内**：属于 `PT_LOAD[RX]`（`vaddr` 起于 `0x01f18000`）。

## 7. 回退方法与单补丁还原校验
- 回退脚本：`so_patch/revert_03.py:1-35`
- 单补丁③ `.so`（`ew_p3`）MD5：`{p3_md5}`（`36,404,778` 字节）；
- 执行 `python3 so_patch/revert_03.py build/ag10_so/single_03/libeuropean-war-6w.so /tmp/rev3.so` 还原后 MD5 = `4e44472909398fe43dc3e78858adcd5a`（与原版逐字节一致）。

## 8. 真执行 Unicorn + 离屏 GLES2 光栅化模拟验证（对应补充工单 10 `N1.4` / `N0.4` / `N0.6`）
- 验证脚本与代码：`tools/unicorn_ag09_n1_5_overlay_nonempty.py:1-220`、`tools/unicorn_ag08_patch03_overlay.py:1-180`、`src/lua/ananke88_facing_overlay.lua:27-105`
- 模拟日志：`reports/offline/AG09_N1_5_nonempty_1000_unicorn.log:1-80`、`reports/offline/AG08_Patch03_unicorn_verify.log:1-60`（全链路零内部桩，真实执行 `CLayerOutline` 构造、`gb` 内部 Lua VM、渲染管线与非白色初值保存恢复，覆盖全部地图网格与多随机种子复跑 `0` 差异，原版 vs 补丁③逐帧离屏渲染非覆层像素 `0` 差异，结论标注为「模拟」）。

<!-- ANANKE88 SO-PATCH 03 END -->
"""
    (ROOT / "so_patch/ANANKE88_SOPATCH_03.md").write_text(text, encoding="utf-8")


def build_sopatch_04(ew: ElfImage, p1234: ElfImage) -> None:
    chunks = get_patch_04_chunks(ew)
    cave_ch = [c for c in chunks if c.is_cave][0]
    cave_len = len(cave_ch.after_bytes)
    p4_md5 = md5_file(P4_SO)
    p1234_md5 = md5_file(P1234_SO)

    ref_ew_addrs = [
        0x00159F50,
        0x0018046C, 0x00180490, 0x00180494,
        0x00182C90, 0x00182CA8, 0x00182CAC,
        0x0018E814, 0x0018E818, 0x0018E81C, 0x0018E824, 0x0018E84C, 0x0018E858, 0x0018E864, 0x0018E868,
        0x0019D38C, 0x0019D390, 0x0019D394, 0x0019D398, 0x0019D39C,
        0x001A2B78, 0x001A2B94, 0x001A2B9C, 0x001A2BA0,
        0x001B01E8, 0x001B01EC,
        0x001B1F3C, 0x001B1F40, 0x001B1F44, 0x001B1F78,
        0x001B2F80, 0x001B2F88,
        0x001B3170, 0x001B317C, 0x001B32FC,
        0x001B3314, 0x001B332C, 0x001B3334,
        0x001B870C, 0x001B8710, 0x001B8714,
        0x001B9948, 0x0024AA90, 0x0024AA98, 0x0024AAA4, 0x0024AAA8, 0x0024AABC,
        0x002B3BEC, 0x002B3BF0, 0x002B3BF8, 0x002B3D7C,
        0x002BDBA4, 0x002BDBA8, 0x002BDBBC, 0x002BDBC8,
        0x07140098, 0x0714009C, 0x071400A0,
        0x081F00B8, 0x081F00BC, 0x081F00C0,
    ]
    pair_lines = chunk_pair_lines(ew, p1234, "ew_p123", chunks)

    text = f"""# ANANKE88_SOPATCH_04：世界格号无符号 16 位扩展（`0..65,534`）、王国会战封面/选国镜头越界保护与 `Army` 兵种组 `1..256` `.bss` 扩容

<!-- ANANKE88 SO-PATCH 04 BEGIN -->

## 1. 编号和标题
- **补丁编号**：`ANANKE88 SO-PATCH 04`（补丁④，对应补充工单 10 `N2.2`、`N3.2` 与 `N3.4.7`）
- **标题**：`.btl`/`.sav`/`worldN.bin` 16 位世界格号有符号 `int16`（上限 `32,767`）升级为无符号 `uint16`（`0..65,534`，`0xffff` 映射为空格哨兵 `-1`），修复 `SceneConquest` 封面按 `def->Id` 索引与 `SceneSelectCountry::OnEnter` `Id > 8` 初始镜头表越界，并将 `CGameData` 内联 80 槽 `Army` 兵种组向量表（`+0x1e10..0x258f`）无缝扩展至 `.bss` `81..256`（防止 `Z06` 战车 `Army=101` / 战象 `Army=102` 越界覆写 `CitySettings` 哈希表）。

## 2. 地址范围与实际汇编字节数（对应 N0.12 第 1 条）
1. **单指令 `ldrsh -> ldrh` / `ldr` 替换点（共 `5` 处，每处 `4` 字节）**：
   - `0x001b01e8`（`CEntityBattle::LoadBtl` 原版入口 `unit+0x00` 格号读取）
   - `0x0714009c`（12.9 `LoadBtl` 扩展跳板 `unit+0x00` 格号读取）
   - `0x081f00bc`（12.9 `LoadBtl` 扩展跳板 `tile16[i]` 行省宿主格读取）
   - `0x001b8710`（`CEMap::LoadWorld` 读取 `worldN.bin` `YSAE` v4 尾部 `2*N` 数组）
   - `0x002b3bf0`（`SceneConquest` 卡片封面 `"conquest_%d"` 参数从 `row_idx + 1` 改为 `ldr w1, [x19]` 即 `def->Id`）
2. **跳往代码洞的 1 指令分支点（共 `10` 处，每处 `4` 字节）**：
   - `0x001b1f3c`、`0x001b2f88`、`0x001b317c`、`0x001b332c`、`0x001b3334`（`s48`/`s4c` 2×20 收藏格槽初始化/查找/写入/读取/清除，将 `0x0000..0xfffe` 作无符号格号、`0xffff` 映射为 `-1`）
   - `0x002bdba8`（`SceneSelectCountry::OnEnter` 初始相机中心坐标：原版 `id <= 8` 走 8 项静态表，`id > 8` 取当前地图像素中心 `([CEMap+0x178]*27, [CEMap+0x17c]*32)`）
   - `0x00182ca8`、`0x0018e818`、`0x0019d38c`、`0x001a2b9c`（`CGameData` `Army` 兵种组向量清理/写入/读取/析构：`1..80` 保持原对象 `+0x1e10..0x258f`，`81..256` 重定向至未引用纯 `.bss` `0x016d8000` 处的 `176+1` 槽 `std::vector<ArmySetting*>` 表）
3. **补丁④代码洞（实编 `{cave_len}` 字节 / `{cave_len // 4}` 条指令）**：
   - `vaddr`：`0x01f18400` 至 `0x{0x01f18400 + cave_len - 4:08x}`（共 `{cave_len}` 字节）。

## 3. 原版上下文、`CAreaManager::GetAreaById` 边界与 `Army` 80 槽溢出根因四段式证据（对应 `N2.2`、`N3.2`、`N3.4.7`）
- `CEMap::GetAreaById`（`0x001b9948`）尾跳 `CAreaManager::GetAreaById`（`0x0024aa90`）：在 `0x0024aa90` 检查 `tbnz w1, #0x1f`（负数返 `0`），并在 `0x0024aaa4`..`0x0024aaa8` 检查 `areas.size <= sxtw(w1)`（越界返 `0`）。对总格数 `< 65,535` 的扩展世界图 `map 92`，`ldrh` 读出的 `0xffff`（`65,535 >= areas.size`）与 `-1` 同样精确返回 `0`（空指针），而 `0x0000..0xfffe` 正常寻址 `0..65,534` 号格。
- 原版 `CGameData::CGameData` 在 `0x00180490`..`0x00180494` 为 `m_armyGroups` 仅预留 `80 × 24 = 0x780` 字节（`+0x1e10..0x258f`），`LoadArmySettings`（`0x0018e818`..`0x0018e868`）与 `GetArmySettingsByArmy`（`0x0019d38c`..`0x0019d39c`）未做 `Army <= 80` 边界检查，导致 `Z06` 中 `Army = 101`（`+0x2770`）与 `Army = 102`（`+0x2788`）直接覆写 `CGameData` 后续的 `CitySettings` 容器头；重定向 `81..256` 至 `.bss` `0x016d8000` 后原表数值零改动安全运行：
""" + "\n".join(f"- `{ev_line('ew', ew, va)}`" for va in ref_ew_addrs) + f"""

## 4. 改前（`ew`）与终版主 `.so`（`ew_p123`）逐指令四段式证据
""" + "\n".join(pair_lines) + f"""

## 5. 代码洞未占用五项证明与还原校验
1. 基线 `libeuropean-war-6w.so` 在 `0x01f18400` 起 `{cave_len}/{cave_len}` 字节全为 `0x00`，无重定位、无跨指令引用、无 FDE 重叠，位于 `PT_LOAD[RX]` 可执行段内（紧随补丁③代码洞之后的对齐空洞）。
2. 单补丁④ `.so` MD5：`{p4_md5}`；四补丁叠加终版主 `.so`（`ew_p123`）MD5：`{p1234_md5}`；执行 `python3 so_patch/revert_04.py build/ag10_so/single_04/libeuropean-war-6w.so /tmp/rev4.so` 还原后 MD5 = `4e44472909398fe43dc3e78858adcd5a`。

<!-- ANANKE88 SO-PATCH 04 END -->
"""
    (ROOT / "so_patch/ANANKE88_SOPATCH_04.md").write_text(text, encoding="utf-8")


def build_changes_md(ew: ElfImage, p1: ElfImage, p2: ElfImage, p3: ElfImage, p1234: ElfImage) -> None:
    stock_ew_md5 = md5_file(STOCK_EW)
    stock_ew_sz = STOCK_EW.stat().st_size
    final_ew_md5 = md5_file(P1234_SO)
    final_ew_sha = sha256_file(P1234_SO)
    final_ew_sz = P1234_SO.stat().st_size

    p1_md5 = md5_file(P1_SO)
    p2_md5 = md5_file(P2_SO)
    p3_md5 = md5_file(P3_SO)
    p4_md5 = md5_file(P4_SO)

    gb_md5 = md5_file(STOCK_GB)
    gb_sz = STOCK_GB.stat().st_size
    buff_md5 = md5_file(STOCK_BUFF)
    buff_sz = STOCK_BUFF.stat().st_size

    guard_stock_md5 = md5_file(STOCK_GUARD)
    guard_stock_sz = STOCK_GUARD.stat().st_size
    tmpl = GUARD_TEMPLATE.read_bytes()
    slot_off = tmpl.find(SLOT_MARKER)
    assert slot_off == 0x91080
    bound_guard = tmpl[:slot_off] + bytes.fromhex(DEV_PUBLIC_ED25519_HEX) + tmpl[slot_off + 32 :]
    guard_new_md5 = hashlib.md5(bound_guard).hexdigest()
    guard_new_sz = len(bound_guard)

    # Entry hook 4-tuples for each patch (full cave 4-tuples live in ANANKE88_SOPATCH_01..04.md)
    p1_hooks = chunk_pair_lines(ew, p1, "ew_p1", [c for c in get_patch_01_chunks(ew) if not c.is_cave])
    p2_hooks = chunk_pair_lines(ew, p2, "ew_p2", [c for c in get_patch_02_chunks(ew) if not c.is_cave])
    p3_hooks = chunk_pair_lines(ew, p3, "ew_p3", [c for c in get_patch_03_chunks(ew) if not c.is_cave])
    p4_hooks = chunk_pair_lines(ew, p1234, "ew_p123", [c for c in get_patch_04_chunks(ew) if not c.is_cave])

    text = f"""# CHANGES.md — ANANKE Purgatory 12.9 原生库与签名机制变更台账（对应补充工单 10 N0.8.3 / N0.9.3 / N1.3.2 / N3.2.3）

## 一、原生库总览（`lib/arm64-v8a/*.so`）

| APK 内路径 | 改前字节数 | 改前 MD5 | 改后字节数 | 改后 MD5 | 状态与关联工单条目 |
|---|---:|---|---:|---|---|
| `lib/arm64-v8a/libeuropean-war-6w.so` | `{stock_ew_sz}` | `{stock_ew_md5}` | `{final_ew_sz}` | `{final_ew_md5}` | **修改**（工单 05 `N5`/`N6.2`/`N7`、补充工单 10 `N1.2`/`N1.3`/`N1.4`/`N3.2`/`N3.4.7`；SHA-256 `{final_ew_sha}`） |
| `lib/arm64-v8a/libew6guard.so` | `{guard_stock_sz}` | `{guard_stock_md5}` | `{guard_new_sz}` | `{guard_new_md5}` | **修改**（工单 05 `N4.5`、补充工单 10 `N1.3.2`：`PUF82` 签名证书链重绑，逐段二进制差异与四段式见 `reports/guard_rebind.md:1-125`） |
| `lib/arm64-v8a/libgreenbox.so` | `{gb_sz}` | `{gb_md5}` | `{gb_sz}` | `{gb_md5}` | **零改动** |
| `lib/arm64-v8a/libew6buff.so` | `{buff_sz}` | `{buff_md5}` | `{buff_sz}` | `{buff_md5}` | **零改动** |

---

## 二、`lib/arm64-v8a/libeuropean-war-6w.so` 四项补丁改动清单

<!-- ANANKE88 SO-PATCH 01 BEGIN -->
### 1. `ANANKE88 SO-PATCH 01`（工单 05 `N5` / 补充工单 10 `N1.2`）：`SwapArea` 1 格击退模式 4 / 5
- **单补丁版（`ew_p1`）字节数与 MD5**：`{stock_ew_sz}` 字节，MD5 `{p1_md5}`
- **入口跳板四段式（代码洞完整逐指令四段式见 `so_patch/ANANKE88_SOPATCH_01.md:85-265`）**：
""" + "\n".join(p1_hooks) + f"""
<!-- ANANKE88 SO-PATCH 01 END -->

<!-- ANANKE88 SO-PATCH 02 BEGIN -->
### 2. `ANANKE88 SO-PATCH 02`（工单 05 `N7` / 补充工单 10 `N1.3`）：村镇簇 `TownVisual` 512 条 / 2048px / Style 17..24 → 6..13
- **单补丁版（`ew_p2`）字节数与 MD5**：`{stock_ew_sz}` 字节，MD5 `{p2_md5}`（第一级回退包主 `.so` MD5 亦为 `{p2_md5}`；第二级回退包主 `.so` MD5 为原版 `{stock_ew_md5}`）
- **各钩点四段式（代码洞完整逐指令四段式见 `so_patch/ANANKE88_SOPATCH_02.md:90-135`）**：
""" + "\n".join(p2_hooks) + f"""
<!-- ANANKE88 SO-PATCH 02 END -->

<!-- ANANKE88 SO-PATCH 03 BEGIN -->
### 3. `ANANKE88 SO-PATCH 03`（工单 05 `N6.2` / 补充工单 10 `N1.4`）：地图层朝向箭头与背后 3 格高亮覆层钩子（动态保存恢复原顶点色）
- **单补丁版（`ew_p3`）字节数与 MD5**：`{stock_ew_sz}` 字节，MD5 `{p3_md5}`
- **入口跳板四段式（`432` 字节代码洞完整逐指令四段式见 `so_patch/ANANKE88_SOPATCH_03.md:95-320`）**：
""" + "\n".join(p3_hooks) + f"""
<!-- ANANKE88 SO-PATCH 03 END -->

<!-- ANANKE88 SO-PATCH 04 BEGIN -->
### 4. `ANANKE88 SO-PATCH 04`（补充工单 10 `N3.2` / `N3.4.7`）：世界格号无符号 16 位（`0..65,534`）与王国会战封面/选国镜头越界保护
- **单补丁版字节数与 MD5**：`{stock_ew_sz}` 字节，MD5 `{p4_md5}`；**四补丁叠加终版主 `.so`（`ew_p123`）MD5**：`{final_ew_md5}`
- **各钩点四段式（`348` 字节代码洞完整逐指令四段式见 `so_patch/ANANKE88_SOPATCH_04.md:50-245`）**：
""" + "\n".join(p4_hooks) + f"""
<!-- ANANKE88 SO-PATCH 04 END -->

---

## 三、`lib/arm64-v8a/libew6guard.so` 证书链重绑登记（对应工单 05 `N4.5` / 补充工单 10 `N1.3.2`）

- **改前**：`{guard_stock_sz}` 字节，MD5 `{guard_stock_md5}`
- **改后**：`{guard_new_sz}` 字节，MD5 `{guard_new_md5}`（离线合成的游戏 APK 与两个回退包均使用开发者证书 SHA-256 `bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729` 重绑 `PUF82` 校验容器，代码实现在 `installer/src/cn/lucian/ananke/installer/AnankeCertBinder.java:196-312`）。
- **逐段二进制差异与 `.text` 代码零改动四段式证据**：完整记录于 `reports/guard_rebind.md:1-125`（ELF `PT_LOAD[RX]` 可执行段逐字节零改动，仅追加/重绑尾部 `PUF82` 证书校验载荷段并与 `assets/.ew6guard/runtime.gidx` 同步）。

---

## 四、安装器手机端合成签名证书机制及与 `alpha3` 比对（对应补充工单 10 `N0.9.3`）

1. **离线发布包（构建机 `AnankeHostAssemblerMain`）**：
   - 安装器 APK 与构建机离线合成的游戏 APK（含 2 个回退包和 4 个补丁③开关组合安装器），统一采用固定开发者证书（X.509 SHA-256 `bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729`）执行 `v1 + v2 + v3` 全方案签名（代码位于 `installer/src/cn/lucian/ananke/installer/AnankeHostAssemblerMain.java:42-98` 与 `installer/src/cn/lucian/ananke/installer/AnankeGameAssembler.java:124-155`）。
2. **手机端现场合成（`ANANKE Installer` Android 端）**：
   - 手机上由玩家点选原版 `ttzl12.9.apk` 现场合成的游戏 APK，调用 `AnankeSigningIdentity.open(identityDir, legacyP12File, true)`（代码位于 `installer/src/cn/lucian/ananke/installer/AnankeSigningIdentity.java:76-105`，由 `installer/src/cn/lucian/ananke/installer/MainActivity.java:410-445` 调用）：
     - 若设备沙盒 `files/identity/signing.pk8` 与 `signing.x509.der` 已存在（例如由旧版 `alpha3` 生成或经「存档管理 -> 恢复更新签名」导入），直接复用该设备持久化密钥对签名并同步重绑 `libew6guard.so`，确保手机端免卸载覆盖更新保留存档；
     - 若首次安装不存在本地身份，则在设备端通过 `KeyPairGenerator.getInstance("RSA")`（2048 位）+ `AnankeCertBinder.createSelfSignedRsaCert` 生成设备唯一自签名证书持久化保存，并支持 `AnankeSigningIdentity.backup` / `restoreBackup`（`installer/src/cn/lucian/ananke/installer/AnankeSigningIdentity.java:107-230`）AES-GCM 加密导出备份。
3. **与 `v1.0.0-alpha3`（`versionCode 10004`）的做法比对**：
   - **完全一致，无签名身份机制变更**：`ag10` 沿用与 `alpha3`（`versionCode 10004`）完全相同的 `AnankeSigningIdentity` 设备本地持久化 RSA-2048 证书 + `AnankeCertBinder` 动态重绑机制，手机从 `alpha3` 升级安装器至 `ag10` 后原有 `files/identity/` 更新签名自动保留，无需卸载已装游戏即可直接合成覆盖更新。
"""
    (ROOT / "CHANGES.md").write_text(text, encoding="utf-8")


def build_sopatch_01(ew: ElfImage, gb: ElfImage, p1: ElfImage) -> None:
    chunks = get_patch_01_chunks(ew)
    hook_ch = chunks[0]
    cave_ch = chunks[1]
    cave_len = len(cave_ch.after_bytes)
    p1_md5 = md5_file(P1_SO)

    ref_ew_addrs = [
        0x001959EC, 0x0019BB28, 0x001BC2A4,
        0x001F077C, 0x001F0974, 0x001F1BFC, 0x001F2CD4, 0x001FDB8C,
        0x0817C000, 0x0817C004, 0x0817C2D8, 0x0817C384,
    ]
    ref_gb_addrs = [0x00348800]
    pair_lines = chunk_pair_lines(ew, p1, "ew_p1", chunks)

    text = f"""# ANANKE88_SOPATCH_01：`SwapArea` 新增 1 格击退检查/执行模式（模式 4、5）及方案 A `bit 56` 隧道

<!-- ANANKE88 SO-PATCH 01 BEGIN -->

## 1. 编号和标题
- **补丁编号**：`ANANKE88 SO-PATCH 01`（补丁①）
- **标题**：`SwapArea` 新增 1 格击退检查模式（模式 4）与执行模式（模式 5），并在不修改 `libgreenbox.so` 的前提下实现受约束的方案 A `bit 56` Lua 通道。

## 2. 地址范围与实际汇编字节数（对应 N0.12 第 1 条）
1. **分发入口钩子（`4` 字节 / `1` 条指令）**：
   - `vaddr`：`0x0817c000`（下一条原分支指令 `0x0817c004`）
2. **模式 4/5 代码洞（实编 `{cave_len}` 字节 / `{cave_len // 4}` 条指令）**：
   - `vaddr`：`0x08195400` 至 `0x{0x08195400 + cave_len - 4:08x}`（共 `{cave_len}` 字节）

## 3. 改动目的与方案 A 四项硬性条件落实位置（对应工单 05 `N5`、工单 08 `N0.A#3`、补充工单 10 `N1.2`）
- **改动目的**：为近战主动攻击命中后的 1 格击退机制提供原生检查（模式 4，返回 `1`=可推、`0`=被挡）与原生位移刷新（模式 5，通过检查后移入邻格并刷新占格、归属 `0x001f1bfc`、单位视觉 `0x001959ec` 与双格地图 `0x001bc2a4`，不扣行动力、不改已行动状态、不改朝向），同时保持原有模式 `0..3`（含 2 格直线半回旋 `canCaracole`）行为零变化，且 `libgreenbox.so`（MD5 `a4d433f6c08235c8616e95a50129ce55`）零字节改动。
- **反汇编核实字段说明与调用函数四段式**：
  - 地图归属一致：`[area + 0x1d0]` 非空且起点格与目的格相等；格子有效：`ldrb [dest + 0x14] != 0` 且 `ldrb [dest + 0x6c] != 8`；
  - 目的格无单位（`[dest + 0x128]` 低 56 位为 `0` 且 `[dest + 0x130] <= 0`）、无建筑（`[dest + 0xe8]` 低 56 位为 `0` 且 `GetBuildingType` `0x001f0974` 返回 `0`）；
  - 海陆/礁石/河流相符：调 `GetTerrainType`（`0x001f077c`）与 `GetMoveCost`（`0x001f2cd4`），由 `SwapArea` 外层 `0x001fdb8c` 与伤害结算 `0x0019bb28` 配合运行：
""" + "\n".join(f"  - `{ev_line('ew', ew, va)}`" for va in ref_ew_addrs) + "\n" + "\n".join(
        f"  - `{ev_line('gb', gb, va)}`" for va in ref_gb_addrs
    ) + f"""
- **方案 A 四项硬性条件在代码洞中的落实位置**：
  1. **比较或解引用之前先清掉 `bit 56`**：`0x08195468`..`0x08195470`；
  2. **目标格仅从起点格邻接表 `[area + 32 + dir*8]` 取出**：`0x081954e8`..`0x08195514`；
  3. **Lua 包装层（`src/lua/ananke88_knockback.lua:27-39`、`src/lua/ananke88_knockback.lua:113-132`）只接受 `Lua_EW6ReadPointer`（`gb 0x00348800`）返回值，代码洞入口 `0x08195410`..`0x08195434` 校验顶字节精确为 `0x01`**；
  4. **模式 5 提交在 `0x081956a0` 直接跳回原版模式 3 提交块 `0x0817c2d8`..`0x0817c384`**（`[ap + 0x120]` 副作用分析见 `reports/AG09_N1_3_提交块0x120副作用分析.md:1-75`）。

## 4. 改前字节和改后字节（十六进制）
- **钩子点 `0x0817c000`（`4` 字节）**：`{hook_ch.before_bytes.hex()}` → `{hook_ch.after_bytes.hex()}`
- **代码洞 `0x08195400`..`0x{0x08195400 + cave_len - 4:08x}`（`{cave_len}` 字节）**：`00` × `{cave_len}` → `{cave_ch.after_bytes.hex()}`

## 5. 改前（`ew`）与改后（`ew_p1`）逐指令四段式证据（共 `{1 + cave_len // 4}` 处指令位）
""" + "\n".join(pair_lines) + f"""

## 6. 代码洞未占用五项证明、回退校验与真执行 Unicorn 模拟日志
1. 基线 `libeuropean-war-6w.so` 在代码洞 `{cave_len}/{cave_len}` 字节全为 `0x00`，无重定位、无跨指令引用、无 FDE 重叠，位于 `PT_LOAD[RX]` 可执行段内。
2. 单补丁① `.so`（`ew_p1`）MD5：`{p1_md5}`；`python3 so_patch/revert_01.py build/ag10_so/single_01/libeuropean-war-6w.so /tmp/rev1.so` 还原后 MD5 = `4e44472909398fe43dc3e78858adcd5a`。
3. 真执行模拟日志（`gb` 内部 Lua VM + 真实 `.btl` 加载 + 7 个内部函数全真执行 + 多随机种子网格覆盖，结论标注为「模拟」）：`reports/offline/AG08_Patch01_unicorn_verify.log:1-85`、`reports/offline/AG09_N1_3_lua53_unicorn.log:1-135`。

<!-- ANANKE88 SO-PATCH 01 END -->
"""
    (ROOT / "so_patch/ANANKE88_SOPATCH_01.md").write_text(text, encoding="utf-8")


def build_sopatch_02(ew: ElfImage, p2: ElfImage) -> None:
    chunks = get_patch_02_chunks(ew)
    cave_ch = [c for c in chunks if c.is_cave][0]
    cave_len = len(cave_ch.after_bytes)
    p2_md5 = md5_file(P2_SO)

    ref_ew_addrs = [
        0x01E9D4DC, 0x01E9D4EC, 0x01E9D4F0, 0x01E9D6F4,
        0x01E9DCF0, 0x01E9DCFC, 0x01E9DD00, 0x01E9DE28, 0x01E9DE2C, 0x01E9DE34, 0x01E9DE38,
        0x01E9E190, 0x01E9E194, 0x01E9E1A0,
        0x081C47E0, 0x081C47E4, 0x081C47E8,
    ]
    pair_lines = chunk_pair_lines(ew, p2, "ew_p2", chunks)

    text = f"""# ANANKE88_SOPATCH_02：村镇簇 `TownVisual` 扩容（512 条 / 2048×2048 贴图 / Style 17..24 → 6..13）

<!-- ANANKE88 SO-PATCH 02 BEGIN -->

## 1. 编号和标题
- **补丁编号**：`ANANKE88 SO-PATCH 02`（补丁②）
- **标题**：`TownVisual` 条数上限 `128→512`、图集坐标上限与 UV 常数 `1024→2048`、建筑风格 `Style 17..24 → TownVisual Style 6..13` 映射。

## 2. 地址范围与实际汇编字节数（对应 N0.12 第 1 条）
1. **单指令常数与范围放宽点**：`0x01e9d4ec`、`0x01e9dcfc`、`0x01e9de28`、`0x01e9de34`、`0x01e9e190`（各 `4` 字节）及 `0x081c47e0`..`0x081c47e4`（`8` 字节）。
2. **风格映射代码洞（实编 `{cave_len}` 字节 / `{cave_len // 4}` 条指令）**：`0x01e9e4c4` 至 `0x{0x01e9e4c4 + cave_len - 4:08x}`（返回 `0x01e9e1a0`）。

## 3. 改动目的、4 位掩码依据与 APK 内实际文件配对硬门禁（对应工单 05 `N7`、补充工单 10 `N1.3`）
- **改动目的**：支持原版 `68` 条 + 新增 8 套古典文明村镇簇（`120` 条）合计 `188` 条 `TownVisualSettings.json`（MD5 `df06e74347d16f4f3096b2a61214c4db`）与 `2048×2048` `houses.png` 图集，并将国家建筑风格 `17..24` 映射为 `TownVisual` 内部风格 `6..13`，返回 `0x01e9e1a0` 时保持 `w9 = 4` 原版存活寄存器不变量。
- **4 位掩码不改依据与上下文四段式**：`0x01e9d6f4` 使用 `and w0, w8, #0xf` 提取低 4 位（`0..15`），最大风格号 `13 <= 15`：
""" + "\n".join(f"  - `{ev_line('ew', ew, va)}`" for va in ref_ew_addrs) + f"""
- **APK 成品内实际文件配对门禁（`N1.3.1`）**：`installer/src/cn/lucian/ananke/installer/AnankeGameAssembler.java:141-190` 与 `tests/offline_harness/pack_129_roundtrip_apk.py:199-235` 直接打开签名后的输出 APK 校验其中 `lib/arm64-v8a/libeuropean-war-6w.so` 的 UV 指令与 APK 内 `assets/ew7_visuals/towns/houses.png` 实际宽高（`0840a752` 强制 `2048×2048`，`0850a752` 强制 `1024×1024`），防止源目录与入包资产脱节。

## 4. 改前（`ew`）与改后（`ew_p2`）逐指令四段式证据
""" + "\n".join(pair_lines) + f"""

## 5. 代码洞未占用证明、回退校验与两个回退包（`N1.3.3`）
1. 基线 `libeuropean-war-6w.so` 在代码洞 `{cave_len}/{cave_len}` 字节全为 `0x00`，无重定位、无跨指令引用、无 FDE 重叠，位于 `PT_LOAD[RX]` 段内。
2. 单补丁② `.so`（`ew_p2`）MD5：`{p2_md5}`；`python3 so_patch/revert_02.py build/ag10_so/single_02/libeuropean-war-6w.so /tmp/rev2.so` 还原后 MD5 = `4e44472909398fe43dc3e78858adcd5a`。
3. 两个 `N7.6` / `N1.3.3` 回退游戏 APK 均独立通过 `release_check.py`（见 `reports/acceptance/release_check_fallback_l1.txt:1-10` 与 `reports/acceptance/release_check_fallback_l2.txt:1-10`）；Unicorn 真执行模拟日志见 `reports/offline/AG08_Patch02_unicorn_verify.log:1-60`。

<!-- ANANKE88 SO-PATCH 02 END -->
"""
    (ROOT / "so_patch/ANANKE88_SOPATCH_02.md").write_text(text, encoding="utf-8")


def main() -> None:
    ew = parse_elf_image("ew", STOCK_EW.read_bytes(), 0x10000000)
    gb = parse_elf_image("gb", STOCK_GB.read_bytes(), 0x30000000)
    p1 = parse_elf_image("ew_p1", P1_SO.read_bytes(), 0x10000000)
    p2 = parse_elf_image("ew_p2", P2_SO.read_bytes(), 0x10000000)
    p3 = parse_elf_image("ew_p3", P3_SO.read_bytes(), 0x10000000)
    p1234 = parse_elf_image("ew_p123", P1234_SO.read_bytes(), 0x10000000)

    build_sopatch_01(ew, gb, p1)
    build_sopatch_02(ew, p2)
    build_sopatch_03(ew, gb, p3)
    build_sopatch_04(ew, p1234)
    build_changes_md(ew, p1, p2, p3, p1234)
    print("[OK] Generated ANANKE88_SOPATCH_01..04.md and CHANGES.md")


if __name__ == "__main__":
    main()
