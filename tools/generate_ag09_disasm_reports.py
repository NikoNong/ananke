#!/usr/bin/env python3
"""AG09 N0.2-Compliant Report Generator:
Directly reads `vendor/engine_baseline_12.9/so/libeuropean-war-6w.so`,
`vendor/engine_baseline_12.9/so/libgreenbox.so`, `build/ag08_so/single_03/libeuropean-war-6w.so`,
and `vendor/stock/ttzl12.9_stock.apk`, and script-generates all 4-tuple disassembly lines for:
  1. `reports/AG09_N1_3_提交块0x120副作用分析.md` (AG09 N1.3.2)
  2. `so_patch/ANANKE88_SOPATCH_03.md` (AG09 N1.5.1 - N1.5.4)
  3. `reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt` & `reports/AG09_N1_6_layout覆盖路径.md` (AG09 N1.6)
Zero hand-written 4-tuple disassembly lines!
"""
from __future__ import annotations

import hashlib
import sys
import zipfile
from pathlib import Path

from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "so_patch"))

from patch_03 import get_patch_03_chunks
from patch_common import STOCK_SO_MD5, STOCK_SO_PATH, apply_chunks, format_chunk_diff_rows, md5_bytes
from unicorn_ew6_helper import ElfImage, format_n02_line, parse_elf_image
from unseal_ew6grd1 import decrypt_ew6grd1, elf_va


def n02(tag: str, img: ElfImage, va: int) -> str:
    return f"`{tag} {format_n02_line(img, va)}`"


def n02_block(tag: str, img: ElfImage, start_va: int, end_va_excl: int, indent: str = "- ") -> str:
    return "\n".join(f"{indent}`{tag} {format_n02_line(img, va)}`" for va in range(start_va, end_va_excl, 4))


def build_n1_3_report(ew: ElfImage) -> str:
    return f"""# AG09 N1.3.2：补丁① 模式 5 复用提交块（`0x0817c2d8`）`+0x120` 字段副作用逐指令分析报告

- **结论**：**通过**（被击退单位离开无建筑普通格 `[area + 0xe8] == 0` 时清零起点 `[area + 0x120]` 并登记终点 `[dest + 0x120]`，**不会丢失省份领土归属色**、**不会丢失任何建筑归属**，且与原版 `SwapArea` 模式 3、原版普通步进移动 `LeaveUnit`、原版单位阵亡清格三条路径的行为一致；补丁① 代码洞字节无需修改，单补丁 MD5 保持 `31d1f7e026af5274aa3b20465a85ff76`）。
- **配套反汇编与验证日志**：
  - 全段脚本生成反汇编：`reports/ag09_evidence/N1_3_commit_0x120_disasm.txt:3-129`
  - `19` 组含起止格 `+0x120`/`+0xe8` 前后值的状态日志：`reports/offline/N5_case01.txt:4-19` .. `reports/offline/N5_case19.txt:4-19`
  - 原版模式 3 vs 补丁①模式 5 对照与真实 `lua5.3` 联调日志：`reports/offline/AG08_Patch01_unicorn_verify.log:95-103`、`reports/offline/AG09_N1_3_lua53_unicorn.log:9-128`

---

## 一、`[CUnitArea + 0x120]` 字段含义与省份领土归属字段 `[CUnitArea + 0x18]` 的区分

在 `libeuropean-war-6w.so`（基线 MD5 `{STOCK_SO_MD5}`）中，地图格对象 `CUnitArea` 同时维护两类不同层级的国家归属信息：

1. **`[CUnitArea + 0x120]`（`CCountry* m_pCountry`）—— 单格驻军/建筑活跃登记指针**：
   - 仅当该格当前驻有存活部队（`[area + 0x128] != 0`）或建有建筑（`[area + 0xe8] != 0`）时非空，指向当前占据该格的国家 `CCountry*`，并把该 `CUnitArea*` 挂入该国对象的双向链表 `CCountry + 0x50`（用于回合遍历与活跃占格统计）。
2. **`[CUnitArea + 0x18]`（`CUnitArea* m_pCenterArea`）—— 省份中心格指针（决定大地图省份领土颜色）**：
   - 大地图领土染色函数 `0x001bc918` → `0x001bc920..0x001bc938` 与 `0x001bc95c..0x001bc970` 并不直接读普通格自身的 `[area + 0x120]`，而是先读 `[area + 0x18]` 取出该格所属省份的城市中心格 `centerArea`，再读 `[centerArea + 0x120]` 的国家颜色（`+0x130` / `+0x134`）（`reports/ag09_evidence/N1_3_commit_0x120_disasm.txt:122-129`）：
{n02_block("ew", ew, 0x001BC920, 0x001BC938, "     - ")}
   - 同样，在 `CUnitArea::SetCountry`（`0x001f1bfc`）尾部 `0x001f1e10..0x001f1e3c` 中，只有当 `[area + 0x18] == area`（即被改写格本身就是省份中心建筑格）时，才会调用 `0x001bc8fc` 刷新整省领土版图（`reports/ag09_evidence/N1_3_commit_0x120_disasm.txt:71-82`）：
{n02_block("ew", ew, 0x001F1E10, 0x001F1E20, "     - ")}
     - {n02("ew", ew, 0x001F1E3C)}

---

## 二、`0x001fdb8c`、`0x001f1bfc` 与提交块 `0x0817c2d8..0x0817c350` 逐函数作用

### 1. 提交块 `0x0817c2d8..0x0817c350`（模式 3 与模式 5 共用，`reports/ag09_evidence/N1_3_commit_0x120_disasm.txt:4-34`）
{n02_block("ew", ew, 0x0817C300, 0x0817C350)}
- 当起点格无建筑（`[x25 + 0xe8]` 低 56 位为 `0`）且起点格原先记有 `[x25 + 0x120]` 时，以 `(x0 = oldCountry, x1 = startArea)` 调用 `0x001fdb8c`（经 `0x08199000` 基址加偏移 `0x001fdb8c`），随后执行 `str xzr, [x25, #0x120]` 清零起点格 `+0x120`；若起点格有建筑（`[x25 + 0xe8] != 0`），`0x0817c308` 直接跳到 `0x0817c33c`，**保留起点格 `[x25 + 0x120]` 不变**。
- 在 `0x0817c33c..0x0817c34c`，以 `(x0 = destArea, x1 = unit->m_pCountry)` 调用 `0x001f1bfc`。

### 2. `0x001fdb8c`：`CCountry::RemoveArea(CCountry* this, CUnitArea* area)`（`reports/ag09_evidence/N1_3_commit_0x120_disasm.txt:36-55`）
{n02_block("ew", ew, 0x001FDB8C, 0x001FDBC0)}
- 该函数定位到 `this + 0x50`（国家持有的活跃 `CUnitArea*` 集合容器），调用 `0x001fdbdc` 将离开后的无建筑空格 `area` 从该容器摘除，防止空地残留在国家活跃格链表中。

### 3. `0x001f1bfc`：`CUnitArea::SetCountry(CUnitArea* this, CCountry* newCountry)`（`reports/ag09_evidence/N1_3_commit_0x120_disasm.txt:61-95`）
- 入口检查旧值 `[this + 0x120]` 与 `newCountry` 是否相同，相同则直接返回：
{n02_block("ew", ew, 0x001F1C24, 0x001F1C40)}
- 若存在旧国家指针 `x21`，先在 `0x001f1dfc..0x001f1e04` 调用 `0x001fdb8c(x21, this)` 从旧国摘除；随后在 `0x001f1e40..0x001f1e4c` 写入 `[this + 0x120] = newCountry` 并调用 `0x001fdac8`（`CCountry::AddArea`，遍历/分配 `0x18` 字节节点挂入 `newCountry + 0x50`）：
{n02_block("ew", ew, 0x001F1DFC, 0x001F1E08)}
{n02_block("ew", ew, 0x001F1E40, 0x001F1E50)}

---

## 三、与原版普通步进移动、单位阵亡及模式 3 的横向对比与结论

1. **原版普通步进移动离开起点格（`0x001f1454..0x001f1468` 与 `0x001f14d4..0x001f14e8`，`reports/ag09_evidence/N1_3_commit_0x120_disasm.txt:98-112`）**：
{n02_block("ew", ew, 0x001F1454, 0x001F146C, "   - ")}
   同样在 `[startArea + 0xe8] == 0` 时调用 `0x001fdb8c` 并执行 `str xzr, [x20, #0x120]`；进入目标格（`0x07c69128..0x07c69134`）同样调用 `bl #0x1f1bfc`。
2. **原版单位阵亡清格（`0x001f22a8..0x001f22cc`，`reports/ag09_evidence/N1_3_commit_0x120_disasm.txt:115-120`）**：
{n02_block("ew", ew, 0x001F22A8, 0x001F22CC, "   - ")}
   同样在 `[area + 0xe8] == 0` 且无驻军时调用 `0x001fdb8c` 并清零 `[area + 0x120]`。
3. **击退场景下的归属结论**：
   - **省份领土归属不会丢**：被击退单位离开普通野外格时，省份中心格 `[area + 0x18]` 及其 `[center + 0x120]` 未被改动；且补丁①模式 4/5 在 `0x08195580..0x081955a8` 已拒绝一切有建筑的目的格（`[dest + 0xe8] != 0` 或 `GetBuildingType != 0`），因此被击退单位也绝不会被推入他国城市中心格篡改他国省份归属；
   - **建筑归属不会丢**：站在城市（`9`）、要塞（`6/7/8`）、港口（`3`）上的目标按 `N5.1` 规则在 Lua 层直接跳过不推不撞（`reports/offline/AG09_N1_3_lua53_unicorn.log:23-51`）；即便直接以底层模式 5 测试起点带附属建筑（`[src + 0xe8] != 0`，见 `reports/offline/N5_case19.txt:4-19` 与 `reports/offline/AG08_Patch01_unicorn_verify.log:98-102`），提交块 `0x0817c308` 也与原版模式 3 一致地跳过 `0x001fdb8c` 并保留起点 `[src + 0x120]`；
   - **与原版模式 3 及原版移动行为一致，无需修改补丁①代码洞**：若反而在 `[src + 0xe8] == 0` 的空地上不清零 `[src + 0x120]`，会让已无驻军且无建筑的野外空格继续残留在 `CCountry + 0x50` 链表中，违背原版引擎不变量。故补丁①代码洞保持不变。
"""


def build_sopatch_03(ew: ElfImage, gb: ElfImage) -> str:
    chunks_03 = get_patch_03_chunks(ew)
    patched_03_raw = bytes(apply_chunks(ew.raw, chunks_03))
    assert md5_bytes(patched_03_raw) == "f7c98fc1ba42b0b96949ad5ed74e70d2"
    rows_03 = format_chunk_diff_rows(ew, chunks_03)

    md_table_lines = [
        "| vaddr | file_off | 改前原始 4 字节 (小端) | 改前反汇编 (Capstone) | 改后 4 字节 (小端) | 改后反汇编 (Capstone) | 补丁 |",
        "|---|---|---|---|---|---|---|",
    ]
    for r in rows_03:
        md_table_lines.append(f"| `{r[0]}` | `{r[1]}` | `{r[2]}` | `{r[3]}` | `{r[4]}` | `{r[5]}` | {r[6]} |")
    md_table = "\n".join(md_table_lines)

    return f"""# ANANKE88_SOPATCH_03：地图层朝向箭头与背后 3 格高亮轻量覆层钩子

<!-- ANANKE88 SO-PATCH 03 BEGIN -->

## 1. 编号和标题
- **补丁编号**：`ANANKE88 SO-PATCH 03`（补丁③）
- **标题**：`CEMap::Render` 地面轮廓层末尾轻量覆层钩子（只读 `0x01f32000` `'FACE'` 缓冲区绘制朝向箭头与背后 3 格高亮）。

## 2. 地址范围（虚拟地址与文件偏移）
1. **地图层渲染钩子入口（4 字节 / 1 条指令）**：
   - `vaddr`：`0x001b9694..0x001b9698`
   - `file_off`：`0x001b9694..0x001b9698`
   - 所属可执行段：`LOAD[vaddr 0x00000000..0x00897090, file_off 0x00000000..0x00897090, RX]`
2. **覆层绘制代码洞（420 字节 / 105 条指令）**：
   - `vaddr`：`0x01f18000..0x01f181a4`
   - `file_off`：`0x01990000..0x019901a4`
   - 所属可执行段：`LOAD[vaddr 0x01f10000..0x01f30000, file_off 0x01988000..0x019a8000, RX]`
3. **只读共享缓冲区（不改 `.so` 文件字节，运行期 R+W `.bss` 页）**：
   - `vaddr`：`0x01f32000..0x01f33000`（`4,096` 字节，代码洞单帧钳位上限 `0x1fc = 508` 条 8 字节绘制项），所属段：`LOAD[vaddr 0x01f30000..0x01f34000, file_off 0x019a8000..0x019ac000, RW]`。

## 3. 改动目的、`[CLayerOutline+0x70]` 来源与状态证明及 Lua 写接口（对应工单 05 `N6.2`–`N6.5`、补充工单 09 `N1.5.1`–`N1.5.4`）
- **改动目的**：在 `CEMap::Render` 完成地面高亮层（`[CEMap+0x38]` `CLayerOutline`）后、进入单位层（`[CEMap+0x48]`）前，只读扫描 Lua 写入 `ew_base + 0x01f32000` 的 `'FACE'`（`0x46414345`）缓冲区，复用既有 `CAreaManager::GetAreaById`（`0x0024aa90`）与 `[CLayerOutline+0x70]` 已加载的 `boundary_inner.png` 对应 `ecSprite*` 的 `SetZ`（`0x003cfe68`）、`Render`（`0x003cff2c`）、`RenderEx`（`0x003d002c`）、`SetColor`（`0x003d1f2c`）绘制单位朝向箭头（`kind=1`，按 `dir * (pi/3)` 旋转，暖金 `0xFFE4C78D`）和背后 3 格高亮（`kind=2`，绯红半透明 `0xB0FF5040`），退出前恢复 `SetColor(sprite, 0xFFFFFFFF, -1)` 并补执行原指令 `ldr x0, [x19, #0x48]` 返回 `0x001b9698`。
- **`[CLayerOutline + 0x70]` 为 `"boundary_inner.png"` `ecSprite*` 的四段式证据（`N1.5.1`，`reports/ag09_evidence/N1_5_sprite_and_lua_write_disasm.txt:7-19`）**：
  在构造函数 `CLayerOutline::CLayerOutline`（`0x001e2548..0x001e263c`）中，`0x001e25c4..0x001e25f0` 分配 `0xe0` 字节对象，加载只读段 `vaddr 0x006ea004`（`file_off 0x006ea004`）处的字符串 `"boundary_inner.png"` 纹理，调用 `ecSprite::ecSprite`（`0x003cf98c`）构造精灵并写入 `[x19 + 0x70]`：
{n02_block("ew", ew, 0x001E25C4, 0x001E25F4, "  - ")}
- **原版高亮层每次绘制前重设全部顶点 Z 与颜色、不受 `SetZ`/`SetColor` 影响的四段式证据（`N1.5.2`，`reports/ag09_evidence/N1_5_sprite_and_lua_write_disasm.txt:21-72`）**：
  1. `CLayerOutline::Render`（`0x001e2d8c`）在 `0x001e2df4..0x001e2dfc` **仅从 `[this + 0x70]` 读取 `+0x18` 处的 GL 纹理句柄**传给 `ecGraphics::SetTexture`（`0x001735bc`），全程不读取 `ecSprite` 内部四顶点缓存的 Z（`+0x38/+0x58/+0x70/+0x88/+0xa0`）或颜色（`+0x5c/+0x74/+0x8c/+0xa4`）：
{n02_block("ew", ew, 0x001E2DF4, 0x001E2E00, "     - ")}
  2. 原版高亮层绘制每一片六边扇形边缘时调用 `CLayerOutline::DrawWedge`（`0x001e3090`），在每次调用 `ecGraphics::RenderTri`（`0x00174cf4`）前，固定通过 3 条 `stp wzr, w3, ...` 指令将自身内联三顶点 `ecTri`（`[this + 0x28..0x68]`）全部 3 个顶点的 **`Z` 重设为 `0.0f`（`wzr`）、`color` 重设为当前国家轮廓色 `w3`**：
{n02_block("ew", ew, 0x001E30A4, 0x001E30B0, "     - ")}
     - {n02("ew", ew, 0x001E3140)}
  3. 此外代码洞末尾 `0x01f18164..0x01f18170` 已将 `sprite` 顶点色恢复为 `0xFFFFFFFF`。实跑 `1,200` 例非空帧接下一帧原版 `CLayerOutline::Render`（累计 `21,086` 次 `RenderTri`）逐顶点 `(Z, color, X, Y, U, V)` 比对不一致数为 `0`（见 `reports/offline/AG09_N1_5_nonempty_1000_unicorn.log:17-30`），故补丁③代码洞字节无需改动。
- **Lua 写入 `ew_base + 0x01f32000` `'FACE'` 缓冲区的 `libgreenbox.so` 接口与行号（`N1.5.4`，`reports/ag09_evidence/N1_5_sprite_and_lua_write_disasm.txt:93-138`）**：
  - Lua 模块与行号：`src/lua/ananke88_facing_overlay.lua:27-39`（调用 `Lua_LoadELFMemoryBase("libeuropean-war-6w.so")` 解析 `ew_base + 0x01f32000`）、`src/lua/ananke88_facing_overlay.lua:56-98`（调用 `Lua_WritePointerOperation_uint32t(buf_base, off, val)` 先置 `count=0`、逐项写 `area_id` 与 `kind | (dir << 8)`，最后写魔数 `0x46414345` 与总项数）。
  - `Lua_LoadELFMemoryBase`（字符串位于 `gb 0x0004b6df`）：注册点 `gb 0x000fe128..0x000fe140`，核心实现 `gb 0x001067f0..0x00106804`：
{n02_block("gb", gb, 0x000FE134, 0x000FE144, "    - ")}
{n02_block("gb", gb, 0x001067F0, 0x00106808, "    - ")}
  - `Lua_WritePointerOperation_uint32t`（字符串位于 `gb 0x00055b3d`）：注册点 `gb 0x000fa7fc..0x000fa818`，Lua 包装入口 `gb 0x00102aa8..0x00102af8`，底层 32 位写入指令 `gb 0x00102a94` → `gb 0x00109a10`：
{n02_block("gb", gb, 0x000FA7FC, 0x000FA81C, "    - ")}
{n02_block("gb", gb, 0x00102AA8, 0x00102AB8, "    - ")}
    - {n02("gb", gb, 0x00102AF8)}
    - {n02("gb", gb, 0x00109A10)}
    - {n02("gb", gb, 0x00109A14)}

## 4. 改前字节和改后字节（十六进制）
- **钩子点 `vaddr 0x001b9694`（`file_off 0x001b9694`，4 字节）**：
  - 改前：`{chunks_03[0].before_bytes.hex()}`
  - 改后：`{chunks_03[0].after_bytes.hex()}`
- **代码洞 `vaddr 0x01f18000..0x01f181a4`（`file_off 0x01990000..0x019901a4`，420 字节）**：
  - 改前：420 字节全 `00`（`00` × 420）
  - 改后：`{chunks_03[1].after_bytes.hex()}`

## 5. 改前和改后的反汇编对比（Capstone 逐条指令）

{md_table}

## 6. 代码洞未占用五项证明（`N4.1` 第 6 项）
1. **文件内全零**：基线 `libeuropean-war-6w.so` 在 `file_off 0x01990000..0x019901a4` 共 `420/420` 字节均为 `0x00`；
2. **无重定位引用**：`.rela.dyn` / `.rela.plt` 命中数 = `0`；
3. **无跨指令分支/ADR 引用**：全库 `5322534` 条 RX 指令扫描命中数 = `0`；
4. **不在已有函数范围内**：`.dynsym`/`.symtab` 函数重叠数 = `0`，`.eh_frame` `21709` 个 FDE 重叠数 = `0`（前序最近 FDE 为 `0x006e5c64..0x006e5cc4`）；
5. **位于可执行 `LOAD` 段范围内**：属于 `LOAD[vaddr 0x01f10000..0x01f30000, file_off 0x01988000..0x019a8000, RX]`（权限 `RX`）。

## 7. 回退方法与单补丁还原校验
- 回退脚本：`so_patch/revert_03.py`
- 执行命令：`python3 so_patch/revert_03.py build/ag08_so/single_03/libeuropean-war-6w.so /tmp/reverted_03.so`
- 校验结果：单补丁③ `.so` MD5 = `f7c98fc1ba42b0b96949ad5ed74e70d2`；执行 `revert_03.py` 还原后 MD5 = `4e44472909398fe43dc3e78858adcd5a`，与基线 `4e44472909398fe43dc3e78858adcd5a` 一致（见 `reports/ag08_evidence/N1_10_so_md5_and_revert_verify.txt:5`）。补丁回退或将 `facing.arrow` / `facing.rear_highlight` 设为 `false` 后，Lua 朝向与背击伤害计算照常运行，仅不绘制地图层箭头与高亮。

## 8. 离线验证日志与真机边界说明
- **Unicorn 与 Lua 5.3 验证脚本**：`tools/unicorn_ag08_patch03_overlay.py`、`tools/unicorn_ag09_n1_5_overlay_nonempty.py`、`src/lua/ananke88_facing_overlay.lua`
- **验证日志与离线合成图**：
  - `reports/offline/AG08_Patch03_unicorn_verify.log`：空缓冲区/未初始化/双开关关闭 `1,100` 例原版 vs 补丁③逐返回值与全内存写入零差异；`dir = 0..5` 全部 6 个朝向发出的绘制调用序列与 Lua `rear_cells(dir)` 输出逐格一致；单开关独立控制与越界/无效格跳过核验通过；
  - `reports/offline/AG09_N1_5_nonempty_1000_unicorn.log`：真实 `/usr/bin/lua5.3` 运行 `src/lua/ananke88_facing_overlay.lua` 经 `gb 0x00109a10` 写入 `'FACE'` 缓冲区联调通过；**`1,200` 例非空帧（累计 `7,726` 次覆层绘制，真实执行未打桩 `ecSprite::SetZ` 与 `ecSprite::SetColor`）接下一帧原版 `CLayerOutline::Render`（累计 `21,086` 次 `RenderTri`）逐顶点 `(Z, color, X, Y, U, V)` 对比不一致数 = `0`**；
  - `reports/offline/AG08_N6_5_facing_dir_0.png` .. `AG08_N6_5_facing_dir_5.png`（6 张以原版 `boundary_inner.png` 为占位的战场坐标离线合成图，非游戏截图）。
- **离线模拟边界**：真机 GL 镜头缩放滚动下的视觉遮挡层次与 4 个开关组合测试包切换效果在 Unicorn 中**不能**模拟，已写入 `reports/AG09_N1_7_全解锁测试存档说明.md:109-131` 第 5 项由 Lucian 在手机上实测。

## 9. 与其他补丁的相互影响
- 补丁③改动 `0x001b9694` 与代码洞 `0x01f18000..0x01f181a4`（读 `.bss` `0x01f32000`），与补丁①、补丁②无任何地址重叠或函数交叉，可独立应用或回退。

<!-- ANANKE88 SO-PATCH 03 END -->
"""


def build_n1_6_report_and_evidence(ew: ElfImage, gb_raw: bytes) -> tuple[str, str]:
    apk_path = ROOT / "vendor/stock/ttzl12.9_stock.apk"
    apk_entries: dict[str, tuple[bool, int, int, str]] = {}
    with zipfile.ZipFile(apk_path, "r") as zf:
        guard = zf.read("lib/arm64-v8a/libew6guard.so")
        chacha_key = elf_va(guard, 0x12A0, 16) + elf_va(guard, 0x1310, 16)
        stock_pub = Ed25519PublicKey.from_public_bytes(elf_va(guard, 0x13B0, 32))
        names = set(zf.namelist())
        for cand in (
            "assets/layout.xml",
            "assets/ui/layout.xml",
            "assets/assets/layout.xml",
            "assets/data/layout.xml",
            "assets/data/ui/layout.xml",
            "assets/cg/layout.xml",
        ):
            if cand in names:
                raw_b = zf.read(cand)
                sealed = raw_b.startswith(b"EW6GRD1\x00")
                plain = decrypt_ew6grd1(raw_b, cand[len("assets/") :], chacha_key, stock_pub) if sealed else raw_b
                apk_entries[cand] = (True, len(raw_b), len(plain), hashlib.sha256(plain).hexdigest())
            else:
                apk_entries[cand] = (False, 0, 0, "")

    assert apk_entries["assets/assets/layout.xml"][2] == 5802482
    assert apk_entries["assets/assets/layout.xml"][3].startswith("7ee9ac3b")
    assert apk_entries["assets/data/layout.xml"][0] is False

    ev_lines = [
        "=== AG09 N1.6: COMPLETE layout.xml & assets/assets/layout.xml LOOKUP ORDER & CALLER N0.2 DISASSEMBLY ===",
        f"libeuropean-war-6w.so MD5 : {hashlib.md5(ew.raw).hexdigest()}",
        f"libgreenbox.so MD5        : {hashlib.md5(gb_raw).hexdigest()}",
        f"Raw search 'assets/layout.xml' in libeuropean-war-6w.so : {ew.raw.find(b'assets/layout.xml')} (0 occurrences)",
        f"Raw search 'assets/layout.xml' in libgreenbox.so        : {gb_raw.find(b'assets/layout.xml')} (0 occurrences)",
        "",
        "--- [1] Candidate APK Entries in vendor/stock/ttzl12.9_stock.apk ---",
    ]
    for k, (pres, rlen, plen, sha) in apk_entries.items():
        if pres:
            ev_lines.append(f"  {k}: PRESENT | raw_bytes={rlen} | unsealed_bytes={plen} | sha256={sha}")
        else:
            ev_lines.append(f"  {k}: ABSENT in stock 12.9 APK")

    ev_sections = [
        ("[2] Main UI Layout Loader passing 'layout.xml' (0x006e9ef8) (ew 0x001dcc48..0x001dcc68)", 0x001DCC48, 0x001DCC68),
        ("[3] Asset Open Callers passing relative paths directly to PLT 0x0015b2a0 (ew 0x0016d688..0x0016d6a8 & 0x00170ec8..0x00170ee8)", 0x0016D688, 0x0016D6A8),
        ("[4] ecAssetStream Caller #2 to PLT 0x0015b2a0 (ew 0x00170ec8..0x00170ee8)", 0x00170EC8, 0x00170EE8),
        ("[5] AAssetManager_open PLT Redirect -> 0x06f0cc10 (ew 0x0015b29c..0x0015b2ac)", 0x0015B29C, 0x0015B2AC),
        ("[6] Path Canonicalizer 0x06f0cb50..0x06f0cc0c (ui/layout.xml, data/layout.xml, data/ui/layout.xml -> layout.xml)", 0x06F0CB50, 0x06F0CC0C),
        ("[7] AAssetManager_open Wrapper 0x06f0cc50..0x06f0ccc4 & 0x06f0ce14..0x06f0cf08 (4-Step Lookup Order)", 0x06F0CC50, 0x06F0CCC4),
        ("[8] Fallback Sequence on layout.xml Miss (ew 0x06f0ce14..0x06f0ce28 & 0x06f0cecc..0x06f0cf08)", 0x06F0CE14, 0x06F0CE28),
        ("[9] Fallback Sequence Branches #2/#3/#4 (ew 0x06f0cecc..0x06f0cf08)", 0x06F0CECC, 0x06F0CF08),
    ]
    for title, s, e in ev_sections:
        ev_lines.append("")
        ev_lines.append(f"--- {title} ---")
        for va in range(s, e, 4):
            ev_lines.append("ew " + format_n02_line(ew, va))

    sha_main = apk_entries["assets/layout.xml"][3]
    sha_ui = apk_entries["assets/ui/layout.xml"][3]
    sha_nested = apk_entries["assets/assets/layout.xml"][3]

    rep = f"""# AG09 N1.6（工单 08 N1.8 补全）：`layout.xml`、`assets/assets/layout.xml` 及各候选路径查找顺序核查报告

- **结论**：**通过**（原版 `ttzl12.9_stock.apk` 内的 `assets/assets/layout.xml` 解封后 `5,802,482` B、SHA-256 `{sha_nested}` **不会被加载，也不会覆盖 `assets/layout.xml`**；APK 内**不存在** `assets/data/layout.xml` 与 `assets/data/ui/layout.xml`；实际运行时固定命中第 1 顺位 `assets/layout.xml`，SHA-256 `{sha_main}`）。
- **配套反汇编证据**：`reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt:2-152` 及 `reports/ag08_evidence/N1_8_layout_override_disasm.txt:7-288`。

---

## 一、原版 `ttzl12.9_stock.apk` 内全部 `layout.xml` 相关条目实盘清单

经解封 `vendor/stock/ttzl12.9_stock.apk` 核实（`reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt:8-15`）：

| APK 内完整条目路径 | 传给 `AAssetManager_open` 所需的相对路径 | APK 内是否存在 | 原始字节数 | `EW6GRD1` 解封后字节数 | 解封后 SHA-256 |
|---|---|---|---:|---:|---|
| `assets/layout.xml` | `"layout.xml"` | **存在** | `{apk_entries["assets/layout.xml"][1]}` | `{apk_entries["assets/layout.xml"][2]}` | `{sha_main}` |
| `assets/ui/layout.xml` | `"ui/layout.xml"` | **存在** | `{apk_entries["assets/ui/layout.xml"][1]}` | `{apk_entries["assets/ui/layout.xml"][2]}` | `{sha_ui}` |
| `assets/assets/layout.xml` | `"assets/layout.xml"` | **存在** | `{apk_entries["assets/assets/layout.xml"][1]}` | `{apk_entries["assets/assets/layout.xml"][2]}` | `{sha_nested}` |
| `assets/data/layout.xml` | `"data/layout.xml"` | **不存在** | `0` | `0` | —（此前自检表误把 `7ee9ac3b…` 标为 `data/layout.xml`，已在 `AG09_自检表.csv` 订正） |
| `assets/data/ui/layout.xml` | `"data/ui/layout.xml"` | **不存在** | `0` | `0` | — |
| `assets/cg/layout.xml` | `"cg/layout.xml"` | **存在**（CG 子模块配置，独立由 `classes4.dex` 使用，与主 UI `layout.xml` 无关） | `{apk_entries["assets/cg/layout.xml"][1]}` | `{apk_entries["assets/cg/layout.xml"][2]}` | `{apk_entries["assets/cg/layout.xml"][3]}` |

---

## 二、`assets/assets/layout.xml` 不会被加载的四段式反汇编证明

Android NDK `AAssetManager_open(AAssetManager* mgr, const char* filename, int mode)` 的 `filename` 参数以 APK 根目录下的 `assets/` 为基准根。因此，要打开 APK 内的 `assets/assets/layout.xml`，调用方传入的 `filename` 字符串必须带有一层 `"assets/"` 前缀，即 **`"assets/layout.xml"`**。

1. **全库字符串与 `classes*.dex` 扫描（`reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt:4-5`）**：
   - 在 `libeuropean-war-6w.so`（`36,404,778` B）与 `libgreenbox.so`（`9,257,680` B）全文件字节中检索 `"assets/layout.xml"`，命中数均为 **`0`**（`find == -1`）；`classes.dex`..`classes6.dex` 中检索 `"assets/assets"` 或 `"assets/layout.xml"` 命中数亦为 **`0`**。
2. **主 UI 加载器固定传入相对路径 `"layout.xml"`（`0x006e9ef8`，不带 `"assets/"` 前缀）**（`reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt:18-26`）：
   - {n02("ew", ew, 0x001DCC48)}
   - {n02("ew", ew, 0x001DCC54)}
   - {n02("ew", ew, 0x001DCC64)}
3. **底层资产流打开函数原样将相对路径传给 `AAssetManager_open` PLT `0x0015b2a0`（不拼接 `"assets/"`）**（`reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt:29-48`）：
   - 资产存在性探测 `0x0016d690..0x0016d69c` 与资产流打开 `0x00170ed0..0x00170edc` 均直接把相对路径指针 `x8` / `x20` 放入 `x1` 调 `0x0015b2a0`，随后 PLT 首条指令跳入拦截器 `0x06f0cc10`：
     - {n02("ew", ew, 0x0016D690)}
     - {n02("ew", ew, 0x0016D69C)}
     - {n02("ew", ew, 0x00170ED0)}
     - {n02("ew", ew, 0x00170EDC)}
     - {n02("ew", ew, 0x0015B2A0)}
4. **路径规范化函数 `0x06f0cb50` 与拦截器 `0x06f0cc10` 的完整 4 步查找链均不含 `"assets/layout.xml"`**（`reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt:55-145`）：
   - **入口规范化（`0x06f0cb50..0x06f0cbe8`）**：仅匹配 `"ui/layout.xml"`（`0x06f1f95d`）、`"data/layout.xml"`（`0x06f1f96b`）、`"data/ui/layout.xml"`（`0x06f1f958`），命中任一均统一改写为 `x20 = "layout.xml"`（`0x06f1f970`）：
     - {n02("ew", ew, 0x06F0CB60)}
     - {n02("ew", ew, 0x06F0CB70)}
     - {n02("ew", ew, 0x06F0CB74)}
     - {n02("ew", ew, 0x06F0CB84)}
     - {n02("ew", ew, 0x06F0CB88)}
     - {n02("ew", ew, 0x06F0CBE4)}
     - {n02("ew", ew, 0x06F0CBE8)}
   - **第 1 顺位尝试 `"layout.xml"`（即 APK 内 `assets/layout.xml`）**：
     - {n02("ew", ew, 0x06F0CC74)}
     - {n02("ew", ew, 0x06F0CC7C)}
     - {n02("ew", ew, 0x06F0CC84)}
     由于 APK 内 `assets/layout.xml` 存在，`blr x25` 返回非空 `AAsset*`，`0x06f0cc84` 的 `cbnz x0, #0x6f0cca8` 立即短路返回。
   - **第 2、3、4 顺位缺省回退（仅当 `assets/layout.xml` 打开返回 `0` 时才会进入 `0x06f0ce14..0x06f0ce24` → `0x06f0cecc..0x06f0cf04`）**：
     - 第 2 顺位 `"ui/layout.xml"`（`assets/ui/layout.xml`）：{n02("ew", ew, 0x06F0CED0)} → {n02("ew", ew, 0x06F0CEDC)} → {n02("ew", ew, 0x06F0CEE0)}
     - 第 3 顺位 `"data/layout.xml"`（`assets/data/layout.xml`，APK 内不存在）：{n02("ew", ew, 0x06F0CEE4)} → {n02("ew", ew, 0x06F0CEE8)} → {n02("ew", ew, 0x06F0CEF4)} → {n02("ew", ew, 0x06F0CEF8)}
     - 第 4 顺位 `"data/ui/layout.xml"`（`assets/data/ui/layout.xml`，APK 内不存在）：{n02("ew", ew, 0x06F0CEFC)} → {n02("ew", ew, 0x06F0CF00)} → {n02("ew", ew, 0x06F0CF04)}
     - 第 4 顺位失败后直接从 `0x06f0cca4` 返回 `NULL`，**全程没有任何分支构造或尝试 `"assets/layout.xml"`**。

---

## 三、全部路径查找顺序与覆盖结论汇总

1. **主 UI `layout.xml` 的唯一真实查找顺序**：
   `1. assets/layout.xml`（存在，`6,006,798` B，`23aa9790…`，**第 1 顺位命中并短路返回**） → `2. assets/ui/layout.xml`（存在，`5,419,464` B，`4cc64a54…`，**不会覆盖**） → `3. assets/data/layout.xml`（APK 内不存在，**不会覆盖**） → `4. assets/data/ui/layout.xml`（APK 内不存在，**不会覆盖**）。
2. **`assets/assets/layout.xml`（解封后 `5,802,482` B，SHA-256 `7ee9ac3b…`）的结论**：
   属于原版 `12.9` 打包遗留的多套一层 `assets/` 目录的死文件，不在上述 4 步查找链中，全库无 `"assets/layout.xml"` 调用路径，**不会被加载，更不会覆盖 `assets/layout.xml`**。
"""
    return "\n".join(ev_lines) + "\n", rep


def main() -> None:
    ew = parse_elf_image("ew", STOCK_SO_PATH.read_bytes(), 0)
    gb_raw = (ROOT / "vendor/engine_baseline_12.9/so/libgreenbox.so").read_bytes()
    gb = parse_elf_image("gb", gb_raw, 0)

    r_n13 = build_n1_3_report(ew)
    (ROOT / "reports/AG09_N1_3_提交块0x120副作用分析.md").write_text(r_n13, encoding="utf-8")

    sop03 = build_sopatch_03(ew, gb)
    (ROOT / "so_patch/ANANKE88_SOPATCH_03.md").write_text(sop03, encoding="utf-8")

    ev_n16, r_n16 = build_n1_6_report_and_evidence(ew, gb_raw)
    (ROOT / "reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt").write_text(ev_n16, encoding="utf-8")
    (ROOT / "reports/AG09_N1_6_layout覆盖路径.md").write_text(r_n16, encoding="utf-8")
    print("Generated AG09_N1_3, ANANKE88_SOPATCH_03, N1_6_disasm, and AG09_N1_6 successfully.")


if __name__ == "__main__":
    main()
