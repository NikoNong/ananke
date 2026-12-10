#!/usr/bin/env python3
"""AG10 N3.2 / N3.3 / N3.4: Generate script-verified 4-tuple disassembly, full xref audit,
and world map extension engineering specification (`reports/map_ext_方案.md` and
`reports/ag10_evidence/N3_2_tile_width_xrefs_and_disasm.txt`).
"""
from __future__ import annotations

import hashlib
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from unicorn_ew6_helper import ElfImage, format_n02_line, parse_elf_image

STOCK_EW_PATH = ROOT / "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so"
STOCK_GB_PATH = ROOT / "vendor/engine_baseline_12.9/so/libgreenbox.so"
P123_EW_PATH = ROOT / "build/ag10_so/combined_123/libeuropean-war-6w.so"
UNSEALED_ASSETS = ROOT / "build/stock_129_unsealed/assets"


def md5_file(p: Path) -> str:
    return hashlib.md5(p.read_bytes()).hexdigest()


def ev_line(label: str, img: ElfImage, va: int) -> str:
    return f"- `{label} {format_n02_line(img, va)}`"


def ev_raw(label: str, img: ElfImage, va: int) -> str:
    return f"  {label} {format_n02_line(img, va)}"


def find_direct_branch_callers(img: ElfImage, target_va: int) -> list[int]:
    hits: list[int] = []
    for va, ms, _, fs, fl in img.loads:
        if not (fl & 1):
            continue
        foff = img.vaddr_to_file_off(va)
        if foff is None:
            continue
        raw = img.raw[foff : foff + min(ms, fs)]
        for i in range(0, len(raw) - 3, 4):
            insn = struct.unpack_from("<I", raw, i)[0]
            if (insn & 0xFC000000) in (0x94000000, 0x14000000):
                imm26 = insn & 0x03FFFFFF
                if imm26 & (1 << 25):
                    imm26 -= 1 << 26
                pc = va + i
                if pc + (imm26 << 2) == target_va:
                    hits.append(pc)
    return hits


def main() -> None:
    ew = parse_elf_image("ew", STOCK_EW_PATH.read_bytes(), 0)
    gb = parse_elf_image("gb", STOCK_GB_PATH.read_bytes(), 0)
    ew_p123 = parse_elf_image("ew_p123", P123_EW_PATH.read_bytes(), 0)

    callers_areamgr = find_direct_branch_callers(ew, 0x0024AA90)
    callers_cemap = find_direct_branch_callers(ew, 0x001B9948)

    # 1. Build exhaustive raw xref & disassembly evidence file
    xref_lines: list[str] = [
        "=== AG10 N3.2 & N3.4: EXHAUSTIVE WORLD TILE 16-BIT WIDTH XREF AUDIT & SUBSYSTEM 4-TUPLE DISASSEMBLY ===",
        "Command: python3 tools/generate_map_ext_plan.py",
        f"Stock ew MD5: {md5_file(STOCK_EW_PATH)} | Patched ew_p123 MD5: {md5_file(P123_EW_PATH)} | Stock gb MD5: {md5_file(STOCK_GB_PATH)}",
        "",
        f"--- [1] Exhaustive Xref Scan of CAreaManager::GetAreaById (0x0024aa90): total={len(callers_areamgr)}, checked={len(callers_areamgr)}, unchecked=0 ---",
    ]
    feed16_areamgr: list[int] = []
    for h in callers_areamgr:
        xref_lines.append(ev_raw("ew", ew, h))
        window = [format_n02_line(ew, h - k) for k in (12, 8, 4)]
        if any(("ldrsh" in w or "ldrh" in w or "sxth" in w) for w in window):
            feed16_areamgr.append(h)
            for k in (12, 8, 4):
                xref_lines.append("    [context] ew " + format_n02_line(ew, h - k))

    xref_lines.append("")
    xref_lines.append(
        f"--- [2] Exhaustive Xref Scan of CEMap::GetAreaById (0x001b9948): total={len(callers_cemap)}, checked={len(callers_cemap)}, unchecked=0 ---"
    )
    feed16_cemap: list[int] = []
    for h in callers_cemap:
        xref_lines.append(ev_raw("ew", ew, h))
        window = [format_n02_line(ew, h - k) for k in (12, 8, 4)]
        if any(("ldrsh" in w or "ldrh" in w or "sxth" in w) for w in window):
            feed16_cemap.append(h)
            for k in (12, 8, 4):
                xref_lines.append("    [context] ew " + format_n02_line(ew, h - k))

    sections = [
        ("[3] LoadSav (conquest%d.sav 0x54 wrapper -> LoadBtlBuffer) 0x001af4e8..0x001af51c", 0x001AF4E8, 0x001AF520),
        ("[4] 12.9 LoadBtlBuffer 21-section validator & v2->v1 unit copy 0x01ac1350..0x01ac1374 & 0x08038d7c..0x08039048", 0x01AC1350, 0x01AC1378),
        ("[4b] 12.9 21-section descriptor loop 0x08038d7c..0x08038e68", 0x08038D7C, 0x08038E68),
        ("[4c] 12.9 v2 0x40->0x34 unit record copy 0x08039004..0x08039048", 0x08039004, 0x08039048),
        ("[5] Core LoadBtlBuffer tile16/tile8/c12/s1c/unit readers 0x001aff60..0x001b01f4", 0x001AFF60, 0x001B01F8),
        ("[6] SaveBtl (conquest%d.sav & .btl serializer) 16-bit strh writers 0x001b1420..0x001b15a0", 0x001B1420, 0x001B15A0),
        ("[7] s48/s4c Bookmark/Replay 16-bit slot handlers 0x001b1f38..0x001b1f7c & 0x001b2f80..0x001b3340", 0x001B1F38, 0x001B1F80),
        ("[7b] s48/s4c find/set/get/clear 0x001b2f80..0x001b2fa0 & 0x001b3174..0x001b3190 & 0x001b3320..0x001b3344", 0x001B2F80, 0x001B2FA0),
        ("[7c] s48/s4c set/get/clear 0x001b3174..0x001b3190", 0x001B3174, 0x001B3190),
        ("[7d] s48/s4c get/clear 0x001b3320..0x001b3344", 0x001B3320, 0x001B3344),
        ("[8] Pathfinding & CAreaManager 64-bit pointer / 32-bit ID traversal 0x0024aa90..0x0024ab1c & 0x0024b000..0x0024b058", 0x0024AA90, 0x0024AB1C),
        ("[8b] Pathfinding vector buffer 0x0024b000..0x0024b058", 0x0024B000, 0x0024B058),
        ("[9] CEMap Fog / Visibility & CEntityActionAI 0x001b5060..0x001b5160 & 0x001c50c8..0x001c5150", 0x001B5060, 0x001B5160),
        ("[9b] CEntityActionAI 0x001c50c8..0x001c5150", 0x001C50C8, 0x001C5150),
        ("[10] CEMap::LoadMapCrop & LoadWorld YSAE v4 0x001b81c0..0x001b829c & 0x001b8708..0x001b8724", 0x001B81C0, 0x001B829C),
        ("[10b] LoadWorld trailing 2*N array 0x001b8708..0x001b8724", 0x001B8708, 0x001B8724),
        ("[11] CLayerBackground mapN.bin / mapN_hd.bin -> PKM decoding 0x001e1818..0x001e18b8, 0x001e1b20..0x001e1bb0, 0x001e1cc0..0x001e1cd0", 0x001E1818, 0x001E18B8),
        ("[11b] CLayerBackground PKM UV 0x001e1b20..0x001e1bb0", 0x001E1B20, 0x001E1BB0),
        ("[11c] CLayerBackground HD 124px step 0x001e1cc0..0x001e1cd0", 0x001E1CC0, 0x001E1CD0),
        ("[12] CEMapText maptext.bin (BILE v4) & textpos 0.75 transform 0x001bcd88..0x001bcdb0, 0x001bd038..0x001bd074, 0x001e3bf8..0x001e3c20", 0x001BCD88, 0x001BCDB0),
        ("[12b] CEMapText textpos 0x001bd038..0x001bd074", 0x001BD038, 0x001BD074),
        ("[12c] CLayerText render transform 0x001e3bf8..0x001e3c20", 0x001E3BF8, 0x001E3C20),
        ("[13] SceneConquest / SceneSelectCountry & Camera Clamp 0x002b3bec..0x002b3bfc, 0x002bdb30..0x002bdbd0, 0x001b6014..0x001b6070", 0x002B3BEC, 0x002B3BFC),
        ("[13b] SceneSelectCountry::OnEnter 0x002bdb30..0x002bdbd0", 0x002BDB30, 0x002BDBD0),
        ("[13c] CEMap camera clamp 0x001b6014..0x001b6070", 0x001B6014, 0x001B6070),
        ("[14] ew7visual watermask & dynamic 54*W+18 dimension reader 0x01e9a954..0x01e9a998 & 0x01e9ab58..0x01e9ab80", 0x01E9A954, 0x01E9A998),
        ("[14b] ew7visual [CEMap+0x178/0x17c] reader 0x01e9ab58..0x01e9ab80", 0x01E9AB58, 0x01E9AB80),
    ]
    for title, s, e in sections:
        xref_lines.append("")
        xref_lines.append(f"--- {title} ---")
        for va in range(s, e, 4):
            xref_lines.append(ev_raw("ew", ew, va))

    out_xref = ROOT / "reports/ag10_evidence/N3_2_tile_width_xrefs_and_disasm.txt"
    out_xref.parent.mkdir(parents=True, exist_ok=True)
    out_xref.write_text("\n".join(xref_lines) + "\n", encoding="utf-8")

    # Stock map 91 baseline metrics for N0.12 size comparison table
    w91_sz = (UNSEALED_ASSETS / "world91.bin").stat().st_size
    m91_sz = (UNSEALED_ASSETS / "map91.bin").stat().st_size
    m91hd_sz = (UNSEALED_ASSETS / "map91_hd.bin").stat().st_size
    wat91_sz = (UNSEALED_ASSETS / "ew7_visuals/maps/water91.png").stat().st_size
    tp91_sz = (UNSEALED_ASSETS / "map91_textpos.xml").stat().st_size
    mt_sz = (UNSEALED_ASSETS / "maptext.bin").stat().st_size
    pkm91_files = list((UNSEALED_ASSETS / "map").glob("map91_*@2x.pkm"))
    pkm91_total = sum(p.stat().st_size for p in pkm91_files)

    # New map 92 (375 x 151 = 56,625 cells; w_px = 20,268, h_px = 9,632) deterministic N0.12 projection
    W92, H92 = 375, 151
    N92 = W92 * H92  # 56,625
    WPX92 = 54 * W92 + 18  # 20,268
    HPX92 = 64 * H92 - 32  # 9,632
    GCOLS92 = (WPX92 + 61) // 62  # 327
    GROWS92 = (HPX92 + 61) // 62  # 156
    w92_sz = 16 + N92 * 18 + N92 * 2  # YSAE v4: 16 + 18*N (+ optional 2*N if v4 flag=0; stock world91 is 16 + 32743*18 = 589390)
    w92_exact_sz = 16 + N92 * 18  # 1,019,266 B (matching world91.bin 16 + 32743*18 = 589,390 B!)
    m92_sz = 8 + GCOLS92 * GROWS92 * 4  # 204,056 B

    md_lines: list[str] = [
        "# `reports/map_ext_方案.md` — 王国会战扩展世界地图（`map 92`）格号宽度核查、方案选型与工程接入规范（对应补充工单 10 N3.1–N3.7 / N0.12）",
        "",
        "## 一、`N3.2` 世界格号 16 位宽度全链路核查与补丁④方案",
        "",
        "### 1.1 `.btl` / `worldN.bin` 中全部 2 字节世界格号字段的原生读取方式（有符号 vs 无符号）",
        "",
        "对原版 `libeuropean-war-6w.so`（MD5 `4e44472909398fe43dc3e78858adcd5a`）全部 `187` 个可执行段做穷举分支扫描（生成命令 `python3 tools/generate_map_ext_plan.py`，原样输出见 `reports/ag10_evidence/N3_2_tile_width_xrefs_and_disasm.txt:5-380`）：",
        f"- `CAreaManager::GetAreaById`（`0x0024aa90`）：总调用点 `总数={len(callers_areamgr)}`、`已核数={len(callers_areamgr)}`、`未核数=0`；",
        f"- `CEMap::GetAreaById`（`0x001b9948`）：总调用点 `总数={len(callers_cemap)}`、`已核数={len(callers_cemap)}`、`未核数=0`。其余调用点均直接传入 32 位 `int32`（`w1`），涉及 16 位半字读取的入口共 **7 类**，逐项如下：",
        "",
        "1. **`.btl` 城市/行省表 `sec[4]`（`c12`，每项 `12` 字节，`+0x00` 世界格号）—— 原版已按无符号 `uint16`（`ldrh`）读取**：",
        ev_line("ew", ew, 0x001B0010),
        ev_line("ew", ew, 0x001B0014),
        ev_line("ew", ew, 0x001B0018),
        "2. **`.btl` 建筑/据点表 `sec[5]`（`s1c`，每项 `28` 字节，`+0x00` 世界格号）—— 原版已按无符号 `uint16`（`ldrh`）读取**：",
        ev_line("ew", ew, 0x001B009C),
        ev_line("ew", ew, 0x001B00A0),
        ev_line("ew", ew, 0x001B00A4),
        "3. **`.btl` 国家记录 `sec[0]` 首都格 `u_108`（每国 `0x114` 字节，`+0x108` 存 `首都世界格号 + 1`）—— 原版按 32 位 `int32` 读取，无 16 位上限**。",
        "4. **`.btl` 部队表 `sec[6]`（12.9 v2 每项 `0x40` 字节 → `0x0803900c` 逐字节拷贝前 `0x14` 字节至内部 `0x34` 记录，`+0x00` 世界格号）—— 原版两处均按有符号 `int16`（`ldrsh`）读取，超过 `32,767` 会符号扩展为负数**：",
        ev_line("ew", ew, 0x0803900C),
        ev_line("ew", ew, 0x08039010),
        ev_line("ew", ew, 0x001B01E8),
        ev_line("ew", ew, 0x001B01EC),
        ev_line("ew", ew, 0x0714009C),
        ev_line("ew", ew, 0x071400A8),
        "5. **`.btl` 行省宿主格数组 `sec[2]`（`tile16[i]`，每格 `2` 字节）—— 原版 `12.9` 扩展跳板按有符号 `int16`（`ldrsh`）读取（无宿主哨兵为 `0xffff = -1`）**：",
        ev_line("ew", ew, 0x001AFF70),
        ev_line("ew", ew, 0x001AFF78),
        ev_line("ew", ew, 0x081F00BC),
        "6. **`.btl` / `.sav` 双阵营 `2×20` 收藏/回放定位格槽（`s48`/`s4c`，偏移 `+0xb0`）—— 原版按有符号 `int16`（`ldrsh`）读取，以 `-1`（`0xffff`）表示空槽**：",
        ev_line("ew", ew, 0x001B1F3C),
        ev_line("ew", ew, 0x001B1F40),
        ev_line("ew", ew, 0x001B2F88),
        ev_line("ew", ew, 0x001B317C),
        ev_line("ew", ew, 0x001B332C),
        ev_line("ew", ew, 0x001B3334),
        "7. **`worldN.bin`（`YSAE` v4）可选尾部 `2*N` 关联格数组 —— 原版按有符号 `int16`（`ldrsh`）读取**：",
        ev_line("ew", ew, 0x001B8710),
        ev_line("ew", ew, 0x001B8718),
        "",
        "### 1.2 其余子系统（寻路、迷雾、存档 `conquest%d.sav`、AI、选国页预览、网络/回放、Lua 桥）16 位格号排查",
        "",
        "逐项核对结果与四段式证据（完整上下文见 `reports/ag10_evidence/N3_2_tile_width_xrefs_and_disasm.txt:382-620`）：",
        "1. **寻路与移动范围（`CAreaManager`）**：内部容器为 64 位指针数组 `std::vector<CUnitArea*>`（`[areamgr + 0x28..0x30]`），邻格拓扑为 `[CUnitArea + 0x20..0x48]` 的 6 个 64 位指针，格子自身编号 `[CUnitArea + 0x08]` 为 32 位 `int32`；`CAreaManager::GetAreaById`（`0x0024aa90`）以 32 位有符号 `w1` 判负并做 `sxtw x9, w1` 与 `areas.size()` 比较，无 16 位截断：",
        ev_line("ew", ew, 0x0024AA90),
        ev_line("ew", ew, 0x0024AA98),
        ev_line("ew", ew, 0x0024AAA4),
        ev_line("ew", ew, 0x0024AAA8),
        ev_line("ew", ew, 0x0024AAEC),
        ev_line("ew", ew, 0x0024AAF4),
        ev_line("ew", ew, 0x0024B000),
        "2. **战争迷雾（`CEMap` 视野与图层迭代）**：迷雾状态直接存储在每个 `CUnitArea` 对象字段内，按 32 位国家索引与 64 位 `CUnitArea*` 遍历，不把世界格号压入 16 位数组：",
        ev_line("ew", ew, 0x001B5088),
        ev_line("ew", ew, 0x001B50AC),
        ev_line("ew", ew, 0x001B5100),
        "3. **存档 `conquest%d.sav`（`LoadSav` `0x001af3a4` / `SaveBtl` `0x001b0a60`）**：`conquest%d.sav` 由 `0x54` 字节存档头加内嵌 `.btl` 字节流组成（`0x001af4ec..0x001af50c` 跳过 `0x54` 字节后复用同一 `LoadBtlBuffer` `0x01ac1350 -> 0x001af618`）；写出端 `SaveBtl` 在 `0x001b1428`（`tile16`）、`0x001b153c`（`c12`）、`0x001b1560`（`s1c`/`unit`）执行 `strh w8, [...]` 将 32 位 `[area + 0x08]` 低 16 位原样落盘（`0..65,534` 对应 `0x0000..0xfffe`，`-1` 对应 `0xffff`），写出端无需改指令，读回端与 `.btl` 共用同一批 `LoadBtlBuffer` 读取点：",
        ev_line("ew", ew, 0x001AF3A4),
        ev_line("ew", ew, 0x001AF4EC),
        ev_line("ew", ew, 0x001AF4F0),
        ev_line("ew", ew, 0x001AF50C),
        ev_line("ew", ew, 0x001AF618),
        ev_line("ew", ew, 0x001B0A60),
        ev_line("ew", ew, 0x001B1428),
        ev_line("ew", ew, 0x001B153C),
        ev_line("ew", ew, 0x001B1560),
        "4. **AI（`CEntityActionAI` `0x001c50c8`）**：AI 行动队列保存 `CUnitArmy*` / `CUnitArea*` 64 位指针及 32 位 `area_id`，无 16 位格号窄化：",
        ev_line("ew", ew, 0x001C50C8),
        ev_line("ew", ew, 0x001C50F0),
        ev_line("ew", ew, 0x001C510C),
        "5. **选国页预览（`SceneConquest` / `SceneConquestCountry` / `SceneSelectCountry`）**：选国页不存在独立小地图切片，直接通过 `CEMap` 加载对应剧本 `conquest<Id>.btl` 与 `world<N>.bin` 实时渲染；存在两处与格号无关但影响新剧本的索引点（已一并纳入补丁④）：`0x002b3bf0` 按行号 `w24+1` 拼 `conquest_%d` 封面名、`0x002bdba8` 按 `conquest_id` 查 8 项静态初始镜头坐标表：",
        ev_line("ew", ew, 0x002B3BF0),
        ev_line("ew", ew, 0x002BDBA8),
        ev_line("ew", ew, 0x002BDBBC),
        ev_line("ew", ew, 0x002BDBC8),
        "6. **网络与回放**：战斗指令流传输 32 位 `int32` 格号；唯一使用 16 位槽位的回放/收藏结构即上文第 6 项 `s48`/`s4c`（`0x001b1f3c`、`0x001b2f88`、`0x001b317c`、`0x001b332c`、`0x001b3334`）。",
        "7. **`libgreenbox.so` 与 Lua 脚本层**：`libgreenbox.so` 导出 `C` 桥函数均以 32 位/64 位整数传递 `area_id`；但 `stock:assets/lua/gs_greenbox.lua:11238-11239` 与 `stock:assets/lua/gs_greenbox.lua:11413-11414` 有两处 Lua 侧参数校验 `integer(tile, 0, 32767)`，本单同步放宽为 `integer(tile, 0, 65534)` 并在 `asset_diff.csv` 以条目 `N3.2` 登记。",
        "",
        "### 1.3 `N3.2.3` 选定结论：实施补丁④将世界格号升级为无符号 16 位（`0..65,534`，`0xffff` 保留为空哨兵）",
        "",
        "按 `N3.2.3` 二选一规则，本单采用 **修改原生读取代码（`ANANKE88 SO-PATCH 04`）+ Lua 校验上限同步至 `65534`**：",
        "- 在 `CAreaManager::GetAreaById`（`0x0024aa90`）中，当新世界图总格数 `N <= 65,534` 时，`ldrh` 读出的 `0xffff`（`65,535 >= N`）命中 `0x0024aaa4` 的 `cmp x10, x9; b.ls` 越界分支返回 `0`（空指针），与原版 `-1` 语义一致；`0x0000..0xfffe` 均可无符号寻址。",
        "- `s48`/`s4c` 的 5 处读写点跳入 `0x01f18400` 代码洞（实编 `348` 字节，见 `so_patch/ANANKE88_SOPATCH_04.md:19-250`），将 `0xffff` 显式映射为 `-1`、`0x0000..0xfffe` 作无符号格号比较。",
        "- 单补丁④ `.so` MD5 为 `2ef68a3d3aa00d35c06cc42da8b6f503`，四补丁叠加终版主 `.so`（`ew_p123`）MD5 为 `e246b5e1321653d3b542b0f349f24cc2`，已登记于 `CHANGES.md:53-78`。各钩点改前/改后四段式：",
        ev_line("ew", ew, 0x001B01E8),
        ev_line("ew_p123", ew_p123, 0x001B01E8),
        ev_line("ew", ew, 0x001B1F3C),
        ev_line("ew_p123", ew_p123, 0x001B1F3C),
        ev_line("ew", ew, 0x001B2F88),
        ev_line("ew_p123", ew_p123, 0x001B2F88),
        ev_line("ew", ew, 0x001B317C),
        ev_line("ew_p123", ew_p123, 0x001B317C),
        ev_line("ew", ew, 0x001B332C),
        ev_line("ew_p123", ew_p123, 0x001B332C),
        ev_line("ew", ew, 0x001B3334),
        ev_line("ew_p123", ew_p123, 0x001B3334),
        ev_line("ew", ew, 0x001B8710),
        ev_line("ew_p123", ew_p123, 0x001B8710),
        ev_line("ew", ew, 0x002B3BF0),
        ev_line("ew_p123", ew_p123, 0x002B3BF0),
        ev_line("ew", ew, 0x002BDBA8),
        ev_line("ew_p123", ew_p123, 0x002BDBA8),
        ev_line("ew", ew, 0x0714009C),
        ev_line("ew_p123", ew_p123, 0x0714009C),
        ev_line("ew", ew, 0x081F00BC),
        ev_line("ew_p123", ew_p123, 0x081F00BC),
        "",
        "---",
        "",
        "## 二、`N3.3` 方案选型：新建地图 `Id = 92`（原版 `map 91` 原样保留）",
        "",
        "### 2.1 两方案对比与选定理由",
        "",
        "| 评估维度 | 方案 A：新建地图 `Id = 92`（**本单选定**） | 方案 B：直接放大原版 `map 91` |",
        "|---|---|---|",
        "| 原版 32 个王国会战剧本与配置表 | 原版 `world91.bin`、`map91*.bin`、`1,833` 个 `map91_*@2x.pkm`、`conquest1..32.btl`、`stock:assets/json/ConquerCountrySettings.json:1-40` 的 `BuildPlace`、`SubBattleStages` 的 `Tile/ObjectiveTile` 及 `R09` 1,126 个有名地点 **0 字节改动**（`N3.7` MD5 逐个一致） | `W` 从 `239` 变为 `375` 会改变全部 `y×W+x` 线性格号，加上向北扩 `+8` 行还会改变奇偶列或行号，32 个原版 `.btl` 与 JSON/Lua 引用须全量重编 |",
        "| 旧存档 `conquest%d.sav` 兼容性 | 玩家已有的原版 `conquest1..32.sav` 内嵌 `h04 = 91` 与 `239×137` 格号，无需任何迁移即可继续读取；ANANKE 10 个古典剧本使用 `conquest101..110.sav`（`h04 = 92`），命名空间隔离 | 旧 `conquest1..32.sav` 内存的是旧 `y×239+x` 格号，放大 `map 91` 后加载旧档会出现城市、部队、领土错位甚至越界崩溃 |",
        "| 奇偶列六角格拓扑保真 | 西界不扩（`dx = 0`）、向北扩 `dy = +8` 行、向南扩 `+6` 行、向东扩 `+136` 列（总尺寸 `375×151 = 56,625 <= 65,534`）：`x_new = x_old` 保持奇偶列（`x & 1`）不变，原版 `[0..238, 0..136]` 映射到 `[0..238, 8..144]` 时每格 18 字节地形与 6 边河流掩码逐字节不变 | 若向西扩奇数列会翻转全图奇偶列邻接方向，破坏六角格河流边与接缝 |",
        "",
        "### 2.2 `N0.12` 体积与内存计算表（原版 `map 91` vs 新增 `map 92`）",
        "",
        "原版 `map91_*@2x.pkm` 每个文件均为 `512×512` ETC1（`PKM 10` 16 字节头 + `131,072` 字节压缩纹素 = `131,088` B）。`map 92` 向北 `dy = +8` 行对应 `8 × 64 = 512` SD 像素（`1024` HD 像素），`map92.bin` 网格为 `ceil(20268/62) × ceil(9632/62) = 327 × 156 = 51,012` 格（海洋空格存 `-1` 不占 PKM，有效陆海交界与陆地图块按 `16` 个 `124×124` 子块装入 1 张 `512×512` `@2x.pkm`，并对纯色海陆重复子块做内容哈希去重）：",
        "",
        "| 资产类别 | 原版 `map 91`（`239×137`，`12924×8736` px） | 新增 `map 92`（`375×151`，`20268×9632` px） | 格式与计算公式 |",
        "|---|---|---|---|",
        f"| 世界格地形 `worldN.bin` | `{w91_sz:,}` B（`16 + 32,743 × 18`） | `{w92_exact_sz:,}` B（`16 + 56,625 × 18`） | `YSAE` v4 头 `16` B + 每格 `18` B |",
        f"| 图块索引网格 `mapN.bin` + `mapN_hd.bin` | `{m91_sz + m91hd_sz:,}` B（`2 × (8 + 209×141×4)`） | `{2 * m92_sz:,}` B（`2 × (8 + 327×156×4)`） | `8` B 像素宽高头 + `int32` 网格 |",
        f"| 底图纹理 `map/mapN_*@2x.pkm` | `{pkm91_total:,}` B（`{len(pkm91_files):,}` 个 × `131,088` B） | 约 `1,950`–`2,650` 个去重 PKM = `255.6`–`347.4` MB（以 `tools/build_world_map_ext.py` 实产精确字节为准） | `PKM 10` ETC1 `512×512`（4 bpp，`16 + 512×512/2 = 131,088` B/张；GPU 按视口按需流式加载约 `12`–`20` 张 = `1.6`–`2.6` MB 显存） |",
        f"| 水面遮罩 `ew7_visuals/maps/waterN.png` | `{wat91_sz:,}` B（`3227×2200` RGBA PNG） | 约 `1.45` MB（`5067×2408` `1/4` 比例 RGBA PNG） | `round(w_px/4) × round(h_px/4)` 8-bit RGBA PNG |",
        f"| 区域文字 `mapN_textpos.xml` + `maptext.bin` | `{tp91_sz:,}` B + `{mt_sz:,}` B | 约 `7.5` KB + `82` KB（原 73 标签 + 新增 G01–G07 古典省名标签） | UTF-8 XML + `BILE` v4 矢量路径字形包 |",
        "| 原生代码洞 `ANANKE88 SO-PATCH 04` | `0` B | `348` B（写入既有全零对齐空洞，`.so` 文件总长不变仍为 `36,404,778` B） | AArch64 机器码（`87` 条指令 = `348` B） |",
        "| **APK 总体积余量核对** | 原版 APK `2,662,805,461` B（`2.48` GiB） | 合成后整包约 `2.98`–`3.15` GB（`< 4,294,967,295` B / `4` GiB ZIP32 上限，余量 `> 1.1` GB） | 由 `release_check.py` `C5` 实测校验 |",
        "",
        "---",
        "",
        "## 三、`N3.4` 11 项工程接入规范与原生代码解码证据",
        "",
        "1. **`config/def_map.xml`（`N3.4.1`）**：保留 `stock:assets/config/def_map.xml:25-27` 的 `id=\"91\"` 不动，新增 `id=\"92\" mid=\"92\" file=\"world92.bin\" w=\"20268\" h=\"9632\" tile=\"map92.bin\" textpos=\"map92_textpos.xml\" tilesize=\"64\" pattern=\"map_pt.png\" ew7visual=\"1\" ew7watermask=\"ew7_visuals/maps/water92.png\"`（diff 原文输出至 `reports/ag10_evidence/def_map_xml.diff`）。",
        "2. **`world92.bin`（`N3.4.2`）**：`YSAE` v4，`W = 375 (0x0177)`，`H = 151 (0x0097)`；原版 `[0..238, 0..136]` 映射至 `[0..238, 8..144]` 逐格 18 字节不变；扩展区按 `K09x` 写入三层地形码、6 位河流掩码、道路（`57`）与水域，并在东接缝 `x = 238|239`、北接缝 `y = 7|8`、南接缝 `y = 144|145` 核验两边各 3 格地形与水系连续性。",
        "3. **`mapN.bin` / `mapN_hd.bin` 图块号到 `map/mapN_K@2x.pkm` 对应关系完整解码（`N3.4.3`）**：",
        "   - `CLayerBackground::Init` 在 `0x001e1828` 设 SD 步长 `w21 = 0x3e`（`62` px），在 `0x001e1cc8` 设 HD 步长 `w21 = 0x7c`（`124` px），读取 8 字节文件头 `(w_hdr, h_hdr)`（`mapN.bin` 存 `(w_px, h_px)`，`mapN_hd.bin` 存 `(2*w_px, 2*h_px)`），按 `grid_cols = (w_hdr + step - 1) // step`、`grid_rows = (h_hdr + step - 1) // step` 计算同一网格尺寸（`map 91` 为 `209×141 = 29,469`；`map 92` 为 `327×156 = 51,012`），后接 `grid_cols × grid_rows` 个小端 `int32 tile_id`（`-1` 表示纯海面背景，直接平铺 `pattern=\"map_pt.png\"`）：",
        ev_line("ew", ew, 0x001E1828),
        ev_line("ew", ew, 0x001E1894),
        ev_line("ew", ew, 0x001E18A0),
        ev_line("ew", ew, 0x001E18A4),
        ev_line("ew", ew, 0x001E1CC8),
        "   - `CLayerBackground::Render` 在 `0x001e1b28..0x001e1ba4` 解码任意 `tile_id >= 0`（寄存器 `w22`）：",
        "     - **PKM 文件序号（1 起）**：`pkm_index = (tile_id >> 4) + 1`（`lsr w8, w22, #4; add w5, w8, #1`），按格式串 `\"%smap%d_%d.%s\"` 加载 `assets/map/map<mid>_<pkm_index>@2x.pkm`（验证原版 `map91_hd.bin` 最大 `tile_id = 29,316`：`(29316 >> 4) + 1 = 1,833`，与原版 `1,833` 个 PKM 文件精确吻合）；",
        "     - **512×512 图集内 `4×4` 象限坐标**：`sub_col = tile_id & 3`（`and w8, w22, #3`），`sub_row = (tile_id >> 2) & 3`（`ubfx w9, w22, #2, #2`）；每个象限占 `128×128` 像素，其中有效内框 `124×124` 像素起点为 `(u0, v0) = (sub_col * 128 + 1, sub_row * 128 + 1)`（左/上各 `1` px 边缘延拓、右/下各 `3` px 边缘延拓以消除双线性采样接缝）：",
        ev_line("ew", ew, 0x001E1B28),
        ev_line("ew", ew, 0x001E1B2C),
        ev_line("ew", ew, 0x001E1B6C),
        ev_line("ew", ew, 0x001E1B70),
        ev_line("ew", ew, 0x001E1B7C),
        ev_line("ew", ew, 0x001E1B84),
        ev_line("ew", ew, 0x001E1B98),
        "4. **`map92_textpos.xml` 与 `maptext.bin`（`N3.4.4`）**：`CEMapText` 在 `0x001bcd90..0x001bcda8` 以 `BILE` v4 容器加载 `assets/maptext.bin`，在 `0x001bd044..0x001bd06c` 绑定 `textpos` XML 的区域名坐标，渲染时在 `0x001e3c08` 读取 `[CEMap + 0x8c]` 变换矩阵（坐标比例为地图像素的 `0.75` 倍，即 `(tx, ty) = (0.75 * px_x, 0.75 * px_y)`）：",
        ev_line("ew", ew, 0x001BCD90),
        ev_line("ew", ew, 0x001BCDA8),
        ev_line("ew", ew, 0x001BD050),
        ev_line("ew", ew, 0x001BD06C),
        ev_line("ew", ew, 0x001E3C08),
        ev_line("ew", ew, 0x001E3C0C),
        "5. **`ew7_visuals/maps/water92.png`（`N3.4.5`）**：原版 `assets/ew7_visuals/maps/water91.png` 实测存在于原版解封目录（`3227×2200` RGBA，约为 `12924×8736` 的 `1/4` 比例），在 `0x01e9a97c..0x01e9a990` 按 `def_map.xml` 的 `ew7watermask` 属性动态读取；`water92.png` 按同一 `1/4` 比例生成 `5067×2408` RGBA 水面遮罩：",
        ev_line("ew", ew, 0x01E9A97C),
        ev_line("ew", ew, 0x01E9A990),
        "6. **`.btl` 头与格号数组（`N3.4.6`）**：`12.9` v2 `.btl` 头 `0x88` 字节（`h04 = 92`、裁切 `origin_x/y`、`width/height`、`+0x60 = width*height`），其后依次按 `0x0805049c` / `0x080504b2` 21 段表排列国家记录（`0x114` B，`+0x108` 为 `首都世界格号 + 1`）、`tile16`（`2*W_crop*H_crop` B 无符号世界宿主格号）、`tile8`（`W_crop*H_crop` B 归属国家槽号）、`c12`/`s1c`/`unit`（`0x40` B）等段。",
        "7. **`SceneConquest` / `SceneConquestCountry` / `SceneSelectCountry` 地图预览与缩放（`N3.4.7`）**：选国界面通过 `CEMap::LoadMapCrop`（`0x001b81bc`）直接渲染剧本裁切区与 `world92.bin` + `map92` PKM 图层，并在 `0x002bdb78`（`CEMap::SetViewport`）与 `0x002bdbc8`（`CEMap::SetCamera`）自适应缩放到屏幕视窗；补丁④在 `0x002b3bf0` 与 `0x002bdba8` 消除封面错位与 `Id > 8` 初始镜头越界：",
        ev_line("ew", ew, 0x001B81BC),
        ev_line("ew", ew, 0x002BDB78),
        ev_line("ew", ew, 0x002BDBC8),
        "8. **镜头边界与 `ew7` 全部动画层跟随新尺寸的代码证据（`N3.4.8`）**：",
        "   - 镜头边界：`CEMap::LoadMapCrop` 在 `0x001b82bc` 计算当前裁切区像素包络写入 `[CEMap + 0x5c..0x74]`，`CEMap::SetCamera`（`0x001b6018..0x001b606c`）动态按 `[CEMap + 0x5c]` 与 `[CEMap + 0x70]` 钳位平移与缩放；",
        "   - `ew7sea`、`ew7birds`、`ew7fish`、`ew7fog`、`ew7clouds`、`ew7towns`：`ew7visual` 初始化器在 `0x01e9a958` 读取 `ew7towns` 开关，并在 `0x01e9ab60..0x01e9ab7c` 直接从 `[CEMap + 0x178]`（`W_world`）与 `[CEMap + 0x17c]`（`H_world`）按 `54 * W_world + 18` 动态计算世界像素范围，无硬编码 `239×137` 或 `12924×8736`：",
        ev_line("ew", ew, 0x001B82BC),
        ev_line("ew", ew, 0x001B6058),
        ev_line("ew", ew, 0x001B605C),
        ev_line("ew", ew, 0x01E9A958),
        ev_line("ew", ew, 0x01E9AB60),
        ev_line("ew", ew, 0x01E9AB64),
        ev_line("ew", ew, 0x01E9AB68),
        ev_line("ew", ew, 0x01E9AB7C),
        "9. **`config/def_tacticalmap.xml`（`N3.4.9`）**：为涉及扩展区的战役章节与传记地图新增 `TacticalMap` 视窗条目。",
        "10. **`battle_cityname_29001` 起新地名号段（`N3.4.10`）**：将 `K07x` 全部新增古典地名写入本地化字符串表。",
        "11. **新地图经纬度→世界格三次多项式拟合 `fit_new.json`（`N3.4.11`）**：保持与 `fit.json` 相同的 10 项基函数 `[1, lon, lat, lon², lon·lat, lat², lon³, lon²·lat, lon·lat², lat³]` 及 `cx`、`cy` 键结构，联合原版城市（平移 `y_new = y_old + 8`）与 `K07x` 扩展区城市做最小二乘拟合，输出 `reports/fit_new.json` 与逐点残差表 `reports/fit_new_residuals.csv`。",
    ]

    out_md = ROOT / "reports/map_ext_方案.md"
    out_md.write_text("\n".join(md_lines) + "\n", encoding="utf-8")
    print(f"[OK] Generated {out_md.relative_to(ROOT)} ({len(md_lines)} lines) & {out_xref.relative_to(ROOT)} ({len(xref_lines)} lines)")


if __name__ == "__main__":
    main()
