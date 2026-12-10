#!/usr/bin/env python3
"""AG08 N1.3: Rebuild reports/AG08_N2_桩函数依据表.csv (all 103 stubs in ew6_offline_env.lua)
with strict 4-value 依据类型:
  - so 地址实现一致
  - so 地址 + 已知偏差
  - 简化桩
  - 原版 Lua 用法推断
and 3 new mandatory columns:
  - 偏差说明
  - so 证据 (strict N0.2 4-tuple: vaddr + file_off + raw_le 4 bytes + Capstone disasm)
  - Lua 用法证据 (exact gs_greenbox.lua line numbers + companion Lua script lines when applicable)
Outputs:
  - reports/AG08_N2_桩函数依据表.csv
  - reports/offline/AG08_N2_stubs_stats.txt
"""
from __future__ import annotations

import csv
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from unicorn_ew6_helper import format_n02_line, parse_elf_image

EW_PATH = ROOT / "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so"
GB_PATH = ROOT / "vendor/engine_baseline_12.9/so/libgreenbox.so"
GS_LUA_PATH = ROOT / "vendor/engine_baseline_12.9/assets/lua/gs_greenbox.lua"
OTHER_LUA_PATHS = [
    ("stock:assets/lua/ew6_state.lua", ROOT / "vendor/engine_baseline_12.9/assets/lua/ew6_state.lua"),
    ("stock:assets/lua/ew6_queries.lua", ROOT / "vendor/engine_baseline_12.9/assets/lua/ew6_queries.lua"),
    ("stock:assets/lua/ew6_common_rules.lua", ROOT / "vendor/engine_baseline_12.9/assets/lua/ew6_common_rules.lua"),
    ("stock:assets/lua/ew6_ws_engine.lua", ROOT / "vendor/engine_baseline_12.9/assets/lua/ew6_ws_engine.lua"),
    ("stock:assets/lua/ew6_greenbox.lua", ROOT / "vendor/engine_baseline_12.9/assets/lua/ew6_greenbox.lua"),
]
ENV_LUA_PATH = ROOT / "tests/offline_harness/ew6_offline_env.lua"

ALLOWED_TYPES = {
    "so 地址实现一致",
    "so 地址 + 已知偏差",
    "简化桩",
    "原版 Lua 用法推断",
}


def find_lua_usage(func_name: str, gs_lines: list[str], other_luas: list[tuple[str, list[str]]]) -> str:
    pat = re.compile(r"\b" + re.escape(func_name) + r"\b")
    gs_hits = [i for i, ln in enumerate(gs_lines, 1) if pat.search(ln)]
    parts: list[str] = []
    if gs_hits:
        shown = ",".join(str(x) for x in gs_hits[:6])
        if len(gs_hits) > 6:
            parts.append(f"stock:assets/lua/gs_greenbox.lua:{shown}（共 {len(gs_hits)} 行）")
        else:
            parts.append(f"stock:assets/lua/gs_greenbox.lua:{shown}")
    else:
        parts.append("stock:assets/lua/gs_greenbox.lua（未直接调用）")

    for label, lines in other_luas:
        hits = [i for i, ln in enumerate(lines, 1) if pat.search(ln)]
        if hits:
            shown = ",".join(str(x) for x in hits[:4])
            if len(hits) > 4:
                parts.append(f"{label}:{shown}（共 {len(hits)} 行）")
            else:
                parts.append(f"{label}:{shown}")
    return "; ".join(parts)


def find_env_line(func_name: str, env_lines: list[str]) -> int:
    pat = re.compile(r"\bG\." + re.escape(func_name) + r"\s*=")
    for i, ln in enumerate(env_lines, 1):
        if pat.search(ln):
            return i
    raise KeyError(f"Stub {func_name} not found in ew6_offline_env.lua")


# Per-stub audit specification:
# (func_name, behavior_desc, basis_type, deviation_desc, bin_tag, key_vaddrs, test_dep)
STUB_SPECS: list[tuple[str, str, str, str, str, list[int], str]] = [
    ("Lua_EW6ReadCommonRules", "读取 assets/lua/ew6_common_rules.lua 明文返回给规则加载器", "so 地址实现一致",
     "无偏差（与 gb 0x32c800 读取明文规则文件返回 Lua 字符串行为一致）", "gb", [0x32C800, 0x32C630], "是"),
    ("Lua_EW6DefaultCommonRules", "读取内置回退副本 ew6_common_rules.lua 明文", "so 地址实现一致",
     "无偏差（12.9 基线内置回退副本与 assets/lua/ew6_common_rules.lua 内容一致）", "gb", [0x32CC00, 0x32C654], "否"),
    ("Lua_EW6ReadEngineRules", "读取 assets/lua/ew6_ws_engine.lua 明文（上限 131072 B）", "so 地址实现一致",
     "无偏差（与 gb 0x368800 读取 ew6_ws_engine.lua 返回字符串一致）", "gb", [0x368800, 0x368850], "是"),
    ("Lua_EW6DefaultEngineRules", "读取内置回退副本 ew6_ws_engine.lua 明文", "so 地址实现一致",
     "无偏差（12.9 基线内置回退副本与 assets/lua/ew6_ws_engine.lua 内容一致）", "gb", [0x368C00, 0x368650], "否"),
    ("Lua_EW6ReadModule", "按模块编号读取固定文件：0->ew6_buff.xml，1->ew6_state.lua，2->ew6_queries.lua，其余返 nil", "so 地址 + 已知偏差",
     "真实 gb 0x83a000 还支持军团剧本 JSON 模块号 21/22/23/31/32；离线桩仅实现核心模块 0/1/2，其余返 nil", "gb", [0x83A000, 0x83941C], "是"),
    ("Lua_EW6ArchiveVersion", "返回存档桥版本号常量 615 (0x267)", "so 地址实现一致",
     "无偏差（gb 0x33dec4 固定返回整数 0x267 = 615）", "gb", [0x33DEC4, 0x33DED0], "是"),
    ("Lua_EW6NativeAdapterVersion", "返回原生适配器版本号常量 682 (0x2aa)", "so 地址实现一致",
     "无偏差（gb 0x394a44 固定 mov x1, #0x2aa = 682 并压栈返回）", "gb", [0x394A40, 0x394A44], "是"),
    ("Lua_LoadELFMemoryBase", "返回虚拟 ELF 基址表 env.elf_bases[name]", "简化桩",
     "真实 gb 0x109748 解析 /proc/self/maps 返回真实进程基址；离线环境无 Android 进程映射，用固定虚拟基址表模拟", "gb", [0x1067F0, 0x1067FC], "否"),
    ("Lua_EW6ReadPointer", "读取 [p + off] 处 64 位指针（含 [area+32+dir*8] 六邻格）", "so 地址 + 已知偏差",
     "真实 gb 0x348800 校验 p>=0x10000、0<=off<=0x1000、8 字节对齐并清高 8 位 (& 0xffffffffffffff)；桩未做越界/对齐拒绝与高 8 位掩码", "gb", [0x348800, 0x348858, 0x34885C], "是"),
    ("Lua_ReadPointerOperation_uint8t", "读取 [p + off] 处 8 位无符号整数", "so 地址 + 已知偏差",
     "真实 gb 0x10207c 从连续字节内存做 ldrb；离线桩按独立表 mem_u8[p+off] 读取，不与 mem_u16/u32/u64 共享底层字节视图", "gb", [0x10207C, 0x102084], "是"),
    ("Lua_ReadPointerOperation_uint16t", "读取 [p + off] 处 16 位无符号整数", "so 地址 + 已知偏差",
     "真实 gb 0x101f34 从连续内存做 ldrh（如 army+68 当前 HP 为 uint16）；离线桩读 mem_u16，与 createArmy 写的 mem_u32 未共享字节视图", "gb", [0x101F34, 0x101F3C], "否"),
    ("Lua_ReadPointerOperation_uint32t", "读取 [p + off] 处 32 位无符号整数", "so 地址 + 已知偏差",
     "真实 gb 0x101dec 从连续内存做 ldr w0；离线桩读独立表 mem_u32[p+off]，与 u8/u16/u64 表未共享字节数组", "gb", [0x101DEC, 0x101DF4], "是"),
    ("Lua_ReadPointerOperation_uint64t", "读取 [p + off] 处 64 位无符号整数", "so 地址 + 已知偏差",
     "真实 gb 0x101b5c 执行 ldr x8,[x0,w1,sxtw] 后强制 and x0,x8,#0xffffffffffffff 截留低 56 位；桩未清高 8 位", "gb", [0x101B5C, 0x101B60], "否"),
    ("Lua_WritePointerOperation_uint8t", "写入 [p + off] 处 8 位无符号整数", "so 地址 + 已知偏差",
     "真实 gb 0x102384 写原生结构体字节；桩仅写 mem_u8[p+off]，写 army+240 时未反向同步 Lua 对象字段 u.active", "gb", [0x102384, 0x1023A8], "否"),
    ("Lua_WritePointerOperation_uint16t", "写入 [p + off] 处 16 位无符号整数", "so 地址 + 已知偏差",
     "真实 gb 0x102704 写原生内存（如 stock:assets/lua/gs_greenbox.lua:7923 写 army+68 扣血）；桩仅写 mem_u16[p+off]，未反向同步 u.hp", "gb", [0x102704, 0x102728], "否"),
    ("Lua_WritePointerOperation_uint32t", "写入 [p + off] 处 32 位无符号整数", "so 地址 + 已知偏差",
     "真实 gb 0x102a84 写原生 32 位内存；桩仅写 mem_u32[p+off]，未反向同步 u.hp / u.morale 等高层字段", "gb", [0x102A84, 0x102AA8], "否"),
    ("Lua_EW6BufferBytes", "返回长度为 n 的全零字节串", "简化桩",
     "真实 gb 0x33dc00 读取 [ptr & 0xffffffffffffff] 起 n 字节真实进程内存（0<=n<=4MiB）；离线桩简化为返回 string.rep('\\0', n)", "gb", [0x33DC00, 0x33DC54], "是"),
    ("Lua_EW6Trace", "记录诊断事件 (a,b,c,d) 到 env.logs", "so 地址实现一致",
     "无偏差（gb 0x34cc00 为诊断跟踪接收器，不影响游戏状态，返回值一致）", "gb", [0x34CC00, 0x34CC7C], "否"),
    ("Lua_ObtainphysicalCEntityMapParmy", "返回当前战场 CEntityMap* 指针 env.map_ptr", "so 地址实现一致",
     "无偏差（单战场环境下与 gb 0x1032f8 -> 0x344700 读取当前 CEntityFight->map 指针并清高 8 位一致）", "gb", [0x1032F8, 0x344700], "是"),
    ("Lua_ObtainphysicalCurCountryParmy", "返回当前行动国指针 env.cur_country", "so 地址 + 已知偏差",
     "真实 gb 0x344600 当传入非空 army_ptr 时读取 [[army+0xd0]+0x1e0] 取所属战场当前行动国，桩忽略入参直接返 env.cur_country", "gb", [0x103328, 0x344600, 0x344604], "是"),
    ("Lua_GetCurrentBattleGameRound", "返回当前战场回合号 env.round", "so 地址实现一致",
     "无偏差（与 gb 0x10373c 读取战场当前回合整数返回一致）", "gb", [0x10373C, 0x103740], "是"),
    ("Lua_GetGameGlobalFlag", "按字符串键读取全局标志 env.global_flags[k] or 0", "so 地址实现一致",
     "无偏差（与 gb 0x103798 -> CGameApp::GetIntVar 未命中返 0、命中返整数值一致）", "gb", [0x103798, 0x10379C], "否"),
    ("Lua_GetValueui32Luaglobal", "返回全局共享块指针（离线桩按表或返 0）", "简化桩",
     "真实 gb 0x103358 返回 [gb:0x292678] 共享内存块首地址（无参）；离线桩简化为键值读取/默认返 0 以跳过旧槽复位", "gb", [0x103358, 0x103364], "否"),
    ("Lua_SetValueui32Luaglobal", "记录全局共享槽写入 env.luaglobal_u32[k]=v", "简化桩",
     "真实 gb 0x106290 写入共享内存块偏移；离线桩用 Lua 表键值近似模拟初始化握手", "gb", [0x106290, 0x106294], "否"),
    ("Lua_SetValueInstancePtr", "顶层初始化握手空桩", "简化桩",
     "真实 gb 0x106184 保存原生实例指针到 libgreenbox 全局槽；离线无需原生全局槽，简化为空操作", "gb", [0x106184, 0x106194], "否"),
    ("Lua_SetValueSecurelink", "顶层初始化握手空桩", "简化桩",
     "真实 gb 0x106280 将 libeuropean-war-6w.so 基址写入 [gb:0x292660]；离线无需跨 so 函数表绑定，简化为空操作", "gb", [0x106280, 0x106194], "否"),
    ("Lua_LoadJsonFileInit", "JSON 配置初始化握手空桩", "简化桩",
     "真实 gb 0x106318 / 0x354600 初始化 gs_Initdata JSON 缓存；离线环境不读该缓存，简化为空操作", "gb", [0x106318, 0x106294], "否"),
    ("Lua_SetLuaFCheckSum", "脚本校验和登记握手空桩", "简化桩",
     "真实 gb 0x106628 -> 0x111234 写入脚本校验值；离线无校验器读取该槽，简化为空操作", "gb", [0x106628, 0x106640], "否"),
    ("Lua_EnableSaveGame", "开启存档标记握手空桩", "简化桩",
     "真实 gb 0x106120 置存档启用标志位；离线往返直接调 EW6_WSArchiveEvent，简化为空操作", "gb", [0x106120, 0x106124], "否"),
    ("Lua_SetCloudSGame", "云存档标记握手空桩", "简化桩",
     "真实 gb 0x1065a0 -> 0x111228 置云存档标志；离线不涉及云存档，简化为空操作", "gb", [0x1065A0, 0x1065B8], "否"),
    ("Lua_SetWatermark", "水印设置握手空桩", "简化桩",
     "真实 gb 0x1064d0 -> 0x1122cc 设置界面水印状态；离线无 UI 渲染，简化为空操作", "gb", [0x1064D0, 0x1064E8], "否"),
    ("Lua_RandomNum", "单参整数随机：n<=1 返 0，n>1 返回 0..n-1（支持 rng_queue 确定性注入）", "so 地址实现一致",
     "无偏差（ew 0x36b764..0x36b76c 在 n>=1 时对随机字取模返回 0..n-1，与离线桩返回区间一致）", "ew", [0x36B740, 0x36B764], "是"),
    ("Lua_EW6BattleFile", "战役伴随文件读写接口（离线简化返 0）", "简化桩",
     "真实 ew 0x7c69fac 在特定剧本 (BattleIdent 6981..6986) 读写伴随文件；离线测试不跑吕宋剧本伴随文件，简化返 0", "ew", [0x7C69FAC, 0x7C69FC8], "否"),
    ("Lua_GetCurCountryMaterial", "读取国家物资值", "so 地址 + 已知偏差",
     "真实 gb 0x103560 -> 0x103dec 接收第 1 参数 country_ptr 读取该国物资；当前桩忽略参数直接读 env.cur_country", "gb", [0x103560, 0x103DEC], "否"),
    ("Lua_GetCurCountryIndustry", "读取国家工业值", "so 地址 + 已知偏差",
     "真实 gb 0x103560 -> 0x103df0 接收第 1 参数 country_ptr 读取该国工业；当前桩忽略参数直接读 env.cur_country", "gb", [0x103560, 0x103DF0], "否"),
    ("Lua_GetCurCountryKnowledge", "读取国家科技值", "so 地址 + 已知偏差",
     "真实 gb 0x103560 -> 0x103df4 接收第 1 参数 country_ptr 读取该国科技；当前桩忽略参数直接读 env.cur_country", "gb", [0x103560, 0x103DF4], "否"),
    ("Lua_SetCurCountryMaterial", "设置国家物资值", "so 地址 + 已知偏差",
     "真实 gb 0x1055e4 -> 0x1055e0 为双参数 (country_ptr, delta_or_val) 调 ew 0x1fcee0；当前桩写为单参 (v) 改 env.cur_country", "gb", [0x1055E0, 0x1055E4], "否"),
    ("Lua_SetCurCountryIndustry", "设置国家工业值", "so 地址 + 已知偏差",
     "真实 gb 0x1055e4 -> 0x105708 为双参数 (country_ptr, delta_or_val) 调 ew 0x1fcf40；当前桩写为单参 (v) 改 env.cur_country", "gb", [0x105708, 0x1055E4], "否"),
    ("Lua_SetCurCountryKnowledge", "设置国家科技值", "so 地址 + 已知偏差",
     "真实 gb 0x1055e4 -> 0x10570c 为双参数 (country_ptr, delta_or_val) 调 ew 0x1fcfa0；当前桩写为单参 (v) 改 env.cur_country", "gb", [0x10570C, 0x1055E4], "否"),
    ("Lua_CEntityCountryGetAllArmyHGeneral", "检查当前国是否有指定 general_id 在场（简化返 0）", "简化桩",
     "真实 gb 0x10f268 遍历当前行动国 +0x50 领土格链表检查在场将领 ID；离线桩未实现该遍历，固定返 0", "gb", [0x1035F4, 0x10F268], "否"),
    ("Lua_CEntityCountryGetArmyAllGeneralNum", "统计所属国在场存活带将部队数", "so 地址 + 已知偏差",
     "真实 gb 0x10f2e0 第 1 参数接收 army_ptr（读 [[army+0xd0]+0x1e0] 取当前国并遍历 +0x50 领土链表），桩误按 country_ptr 查表", "gb", [0x10F2E0, 0x10F2E8], "否"),
    ("Lua_CUnitAreaGetArmyptr", "返回格子占格部队指针 [area + 0x128]", "so 地址实现一致",
     "无偏差（与 gb 0x103340 -> 0x10ecf4 读取格子主占格 army_ptr 并在无兵时返 0 一致）", "gb", [0x103340, 0x103348], "是"),
    ("Lua_GetAreaptrbyArmyptr", "返回部队当前所在格指针 [army + 0xd0]", "so 地址实现一致",
     "无偏差（与 gb 0x1032b0 -> 0x10eb34 执行 ldr x0,[x0,#0xd0] 并清高 8 位一致）", "gb", [0x1032B0, 0x10EB34], "是"),
    ("Lua_CUintAreaGetTerrainType", "返回格子基础地形类型（0 平原/1 海/9 河/11 礁石等）", "so 地址实现一致",
     "无偏差（与 gb 0x103e74 -> ew 0x1f077c 读取格子基础地形编号返回一致）", "gb", [0x103E74, 0x103E78], "是"),
    ("Lua_CUintAreaGetUpperTerrainType", "返回格子上层装饰/复合地形类型", "so 地址实现一致",
     "无偏差（与 gb 0x103f0c 读取格子上层地形编号返回一致）", "gb", [0x103F0C, 0x103E78], "是"),
    ("Lua_CUnitAreaGetBuildingType", "返回格子建筑类型（0 无/3 港口/6-8 要塞/9 城市）", "so 地址实现一致",
     "无偏差（与 gb 0x1038e8 -> ew 0x1f0974 无建筑返 0、有建筑返配置 Type 一致）", "gb", [0x1038E8, 0x103560], "是"),
    ("Lua_CUnitAreaGetBuildingLevel", "返回格子建筑等级", "so 地址实现一致",
     "无偏差（与 gb 0x1038e4 无建筑返 0、有建筑返等级整数一致）", "gb", [0x1038E4, 0x10319C], "否"),
    ("Lua_CUnitAreaGetBuildingptr", "返回格子建筑对象指针 [area + 0xe8]", "so 地址实现一致",
     "无偏差（与 gb 0x1032e0 -> 0x10ecec 读取 [area+0xe8] 并清高 8 位一致）", "gb", [0x1032E0, 0x1032E8], "是"),
    ("Lua_CheckMyArmyByMyArea", "检查部队与格子归属关系（当前桩误作双参判占格）", "so 地址 + 已知偏差",
     "真实 gb 0x103bc0 -> 0x10ef4c 仅收 1 个参数 (army_ptr)，判 [[army+0xd0]+0x120] == [army+0x28]（本国领土）；桩误写成 (area,army) 判 a.army_ptr==army", "gb", [0x103BC0, 0x103560], "否"),
    ("Lua_CUnitGetDoubleArmyDistance", "计算两支部队所在格的六边形网格距离", "so 地址实现一致",
     "无偏差（轴坐标六边形距离公式与 gb 0x103ca8 -> 0x10b46c 计算结果一致）", "gb", [0x103CA8, 0x103CAC], "是"),
    ("Lua_EW6CollectAreas", "以 centerArea 为中心收集距离 <= range 的 <I8I4I4 字节串（distance=0 返 16B 单格）", "so 地址 + 已知偏差",
     "distance=0 返回 16B {center,0,0} 与 gb 0x83f228 一致；但 range>=1 时真实 so 按 6 邻格指针做连通 BFS 排序，桩遍历 env.areas 哈希表按轴距离过滤（顺序与断格连通性不同）", "gb", [0x83F134, 0x83F228, 0x83F2B4], "是"),
    ("Lua_GetFriendCountWithinRange", "统计范围内同阵营存活友军数", "so 地址 + 已知偏差",
     "真实 gb 0x1038fc -> 0x103a84 -> 0x10bb88 接收 3 参数 (area_ptr, country_ptr, range)；当前桩写成 2 参数 (army_ptr, range)", "gb", [0x1038FC, 0x103A84], "否"),
    ("Lua_GetEnemyCountWithinRange", "统计范围内敌对阵营存活部队数", "so 地址 + 已知偏差",
     "真实 gb 0x1038fc -> 0x1038f8 -> 0x10b850 接收 3 参数 (area_ptr, country_ptr, range)；当前桩写成 2 参数 (army_ptr, range)", "gb", [0x1038F8, 0x1038FC], "否"),
    ("Lua_wai_CUnitAreaCheckPincer", "检查格子部队是否处于被夹击状态（简化桩恒返 0）", "简化桩",
     "真实 gb 0x104078 -> 0x11024c -> ew 0x1f25a4 检查对向邻格敌军夹击；离线桩未模拟夹击几何，恒返 0", "gb", [0x104078, 0x103560], "否"),
    ("Lua_wai_CUnitAreaCheckEncirclement", "检查格子部队是否处于被包围状态（简化桩恒返 0）", "简化桩",
     "真实 gb 0x104074 -> 0x110234 -> ew 0x1f26b0 检查周围敌军包围；离线桩未模拟包围判定，恒返 0", "gb", [0x104074, 0x103560], "否"),
    ("Lua_CUnitArmyGetArmyType", "读取部队兵种大类 [[army+8]+0x60]", "so 地址实现一致",
     "无偏差（与 gb 0x1038f4 -> 0x10ec68 读取配置表 +0x60 Type 字段一致）", "gb", [0x1038F4, 0x103560], "是"),
    ("Lua_CUnitArmyGetArmyArmy", "读取部队细分兵种号 [[army+8]+0x58]", "so 地址实现一致",
     "无偏差（与 gb 0x103ca4 -> 0x10ec9c 读取配置表 +0x58 Army 字段一致）", "gb", [0x103CA4, 0x103560], "是"),
    ("Lua_CUnitArmyGetArmyLevel", "读取部队军衔等级", "so 地址实现一致",
     "无偏差（与 gb 0x103ca0 -> 0x10ec90 返回部队当前军衔等级整数一致）", "gb", [0x103CA0, 0x103560], "否"),
    ("Lua_CUnitArmyGetAttack", "读取部队面板攻击力", "so 地址 + 已知偏差",
     "真实 gb 0x103df8 -> 0x10fff4 -> ew 0x1f74dc 综合基础攻击、军衔成长、将领加成与状态修正；桩仅返回基础 cfg.attack", "gb", [0x103DF8, 0x103560], "是"),
    ("Lua_CUnitArmyGetDefense", "读取部队面板防御力（含入海运输船防御切换）", "so 地址 + 已知偏差",
     "桩已对齐 ew 0x1f7888 海格切换 transport_cfg.defense 的主分支，但未叠加原生军衔成长与原生攻防槽修正", "gb", [0x103DFC, 0x103560], "是"),
    ("Lua_CUnitArmyGetGeneral", "读取部队挂载将领指针 [army + 0x30]", "so 地址实现一致",
     "无偏差（与 gb 0x103190 执行 ldr x8,[x0,#0x30] 并清高 8 位一致）", "gb", [0x103190, 0x103194], "是"),
    ("Lua_CUnitArmyGetGeneralID", "读取部队挂载将领配置 ID（无将领返 0）", "so 地址实现一致",
     "无偏差（与 gb 0x1038f0 -> 0x10ec74 -> 0x10ec08 无将返 0、有将返配置 ID 一致）", "gb", [0x1038F0, 0x10319C], "是"),
    ("Lua_CUnitArmyGetMaxAttackRange", "读取部队基础最大射程", "so 地址实现一致",
     "无偏差（与 gb 0x10384c -> 0x10f058 读取兵种配置最大射程一致）", "gb", [0x10384C, 0x103850], "是"),
    ("Lua_CUnitArmyGetMovement", "读取部队当前剩余行动力", "so 地址实现一致",
     "无偏差（与 gb 0x103738 读取部队当前行动力整数一致）", "gb", [0x103738, 0x103560], "是"),
    ("Lua_CUnitArmyGetStrength", "读取部队当前生命值 HP [army + 0x44]", "so 地址实现一致",
     "无偏差（与 gb 0x103a88 读取部队当前兵力值返回一致）", "gb", [0x103A88, 0x103A8C], "是"),
    ("Lua_CUnitArmyGetStrengthMax", "读取部队最大生命值 MaxHP [army + 0x48]", "so 地址实现一致",
     "无偏差（与 gb 0x103b20 读取部队最大兵力值返回一致）", "gb", [0x103B20, 0x103A8C], "是"),
    ("Lua_GetStrengthCurrentPercent", "返回当前兵力百分比 floor(hp * 100 / max_hp)", "so 地址实现一致",
     "无偏差（整数乘 100 整除 max_hp 与 gb 0x103bc4 -> 0x10eacc 一致）", "gb", [0x103BC4, 0x10EACC], "是"),
    ("Lua_CurrentLossStrength", "返回已损失兵力 max_hp - hp", "so 地址实现一致",
     "无偏差（与 gb 0x103bc8 -> 0x10eaac 计算 max_hp - hp 一致）", "gb", [0x103BC8, 0x10EAAC], "否"),
    ("Lua_CUnitArmyRecStrengthNum", "按固定数值增减兵力并钳位 [0, max_hp]", "so 地址 + 已知偏差",
     "回血钳位 [0, max_hp] 与 gb 0x104e94 -> 0x110cf4 一致，但扣至 0 时桩未模拟原生死亡清占格 ([area+0x128]=0)", "gb", [0x104E94, 0x104AB4], "是"),
    ("Lua_CUnitArmyRecStrengthPresent", "按最大兵力百分比回复兵力", "so 地址实现一致",
     "无偏差（按 floor(max_hp * pct / 100) 回复并钳位 max_hp，与 gb 0x104d50 -> 0x110bc4 一致）", "gb", [0x104D50, 0x104D54], "是"),
    ("Lua_CUnitArmyGetMoralePn", "读取部队士气阶段编号", "so 地址 + 已知偏差",
     "真实 gb 0x103bbc -> 0x10ed10 对原生士气值 [army+0x64] (-3..+1) 执行 add w0, w8, #3 返回 0..4（正常=3）；当前桩直接返回 u.morale 少了 +3", "gb", [0x103BBC, 0x10ED10], "是"),
    ("Lua_CUnitArmyArmySetMorale", "设置部队士气阶段 [army + 0x64]", "so 地址 + 已知偏差",
     "真实 gb 0x104bdc -> ew 0x1e72240 接收 3 参数 (army_ptr, stage, rounds) 同步写士气持续回合；当前桩仅处理前 2 参数写 stage", "gb", [0x104BDC, 0x104BE0], "是"),
    ("Lua_CUnitArmyGetArmyAddMorale", "增减部队士气数值", "so 地址 + 已知偏差",
     "真实 gb 0x105054 -> ew 0x1e72268 修改士气并按阈值触发士气阶段跃迁；当前桩仅修改 morale_val 未联动更新 morale 阶段", "gb", [0x105054, 0x104BE0], "是"),
    ("Lua_CUnitArmySetArmyActive", "设置部队可行动状态 [army + 240]", "so 地址实现一致",
     "无偏差（与 gb 0x105710 -> 0x110adc 写入可行动布尔字节一致）", "gb", [0x105710, 0x105728], "是"),
    ("Lua_CUnitArmySetAttackEffect", "设置原生攻击增减益槽（简化空桩）", "简化桩",
     "真实 gb 0x105048 写原生攻击状态槽与回合数；离线框架无原生回合状态机消费该槽，简化为空桩", "gb", [0x105048, 0x104BE0], "否"),
    ("Lua_CUnitArmySetDefenseEffect", "设置原生防御增减益槽（简化空桩）", "简化桩",
     "真实 gb 0x10504c 写原生防御状态槽与回合数；离线框架简化为空桩", "gb", [0x10504C, 0x104BE0], "否"),
    ("Lua_CUnitArmySetDecStrengthRound", "设置原生持续掉血状态（简化空桩）", "简化桩",
     "真实 gb 0x104e98 -> 0x10b0d8 写原生每回合掉血状态；离线框架简化为空桩", "gb", [0x104E98, 0x104E9C], "否"),
    ("Lua_CUnitArmySetMovementEffect", "修改部队行动力修正", "so 地址 + 已知偏差",
     "真实 gb 0x105050 写入原生行动力修正槽 [army+0x7c]（独立于当前剩余移动力 +0x4c）；桩直接累加到 u.movement", "gb", [0x105050, 0x104AB4], "否"),
    ("Lua_CUnitArmy_IsInSea", "判断部队当前是否处于海格 ([[army+0xd0]+0x6c] == 1)", "so 地址实现一致",
     "无偏差（与 gb 0x103b24 读取所在格 +0x6c 海格标志位判等 1 一致）", "gb", [0x103B24, 0x103B28], "是"),
    ("Lua_CUnitBuildingAddCityStrengthfactor", "修改建筑城防系数（简化空桩）", "简化桩",
     "真实 gb 0x105868 -> 0x111858 修改建筑城防系数；离线桩未模拟城防耐久体，简化为空桩", "gb", [0x105868, 0x104080], "否"),
    ("Lua_CausedFire", "触发格子/部队原生起火状态（简化空桩）", "简化桩",
     "真实 gb 0x10439c -> 0x10b230 设置原生地形/单位起火；离线桩简化为空桩（新灼烧走 Lua burn65）", "gb", [0x10439C, 0x1043A0], "否"),
    ("Lua_IgnoreTerrainMovement", "查询原生无视地形消耗标志（简化恒返 0）", "简化桩",
     "真实 gb 0x1041c0 -> 0x10d278 检查原生地形消耗豁免位；离线桩简化恒返 0", "gb", [0x1041C0, 0x1041D8], "否"),
    ("Lua_waiGetGeneralFindBuff", "在将领技能槽查找 buff_id（支持 0x40000000+id）并返回记录指针", "so 地址实现一致",
     "无偏差（与 gb 0x103178 -> 0x327200 匹配技能 ID 返回记录结构指针 [+0=id,+28=val]、未命中返 0 一致）", "gb", [0x103178, 0x327200], "是"),
    ("Lua_CUnitArmyoGenFindBuff", "0x40000000 能力握手返 604，其余在部队与将领槽查找 buff_id", "so 地址实现一致",
     "无偏差（与 gb 0x102fc4 -> 0x327000 握手返 604 及部队/将领技能查找行为一致）", "gb", [0x102FC4, 0x327000], "是"),
    ("Lua_CUnitGeneralFindEquipmentBuff", "在将领装备槽查找 buff_id（支持 0x40000000+id）并返回记录指针", "so 地址实现一致",
     "无偏差（与 gb 0x103298 -> 0x327400 查找装备附带 Buff 返回记录指针、未命中返 0 一致）", "gb", [0x103298, 0x327400], "是"),
    ("Lua_CUnitCountryFindTechBuffByArmy", "在部队所属国科技表查找 buff_id 并返回记录指针", "so 地址实现一致",
     "无偏差（与 gb 0x103544 -> 0x327800 按 army->country 查找科技 Buff 返回记录指针一致）", "gb", [0x103544, 0x327800], "否"),
    ("Lua_CUnitArmyFindWonderBuffByArmy", "在部队奇观加成表查找 buff_id 并返回记录指针", "so 地址实现一致",
     "无偏差（与 gb 0x1033d8 -> 0x327600 查找奇观 Buff 返回记录指针一致）", "gb", [0x1033D8, 0x327600], "否"),
    ("Lua_EW6ExtraSources", "返回额外装备/形态 Buff 源二进制包（简化返空头 E6S1\\0\\0\\0\\0）", "简化桩",
     "真实 gb 0x81a000 -> ew 0x1c31088 打包扩展装备槽与变身形态附加源记录；离线直接挂 equip_buffs，桩仅返回 8B 空包头", "gb", [0x81A000, 0x81A04C], "否"),
    ("Lua_EW6CollectEffectIds", "收集部队全部生效 Buff ID 返回 E6I1 + <I4 紧凑字节包", "so 地址实现一致",
     "无偏差（汇总部队、将领、装备、科技、奇观去重 Buff ID 并以 E6I1 头 + uint32 小端序列返回，与 gb 0x6b983c 协议一致）", "gb", [0x6B983C, 0x6BC01C], "是"),
    ("Lua_EW6CooperationIds", "返回协同将领 ID 列表（简化返空串）", "简化桩",
     "真实 gb 0x71a000 -> ew 0x1b41e3c 查询协同阵列；离线未构造协同阵列，简化返空串", "gb", [0x71A000, 0x71A41C], "否"),
    ("Lua_EW6ActiveCatalog", "返回主动技目录（mode=1 返 0，其余返空串）", "简化桩",
     "真实 gb 0x38c800 -> ew 0x17e8000 导出原生主动技目录；离线桩简化返空目录", "gb", [0x38C800, 0x38CA2C], "否"),
    ("Lua_EW6JsonGetJsonValueById", "按 ID 读取 gs_Initdata.json 数值（简化恒返 0）", "简化桩",
     "真实 gb 0x103f14 -> 0xf7e24 查询初始化 JSON 键值；离线桩简化恒返 0", "gb", [0x103F14, 0x103C0C], "否"),
    ("Lua_EW6CommitContext", "返回当前交战提交上下文 (token, army, enemy, 614/621)", "so 地址实现一致",
     "无偏差（返回 4 元组 token, stripped_army, stripped_enemy, adapter_cap>=614，与 gb 0x335668..0x3356a0 一致）", "gb", [0x335600, 0x33567C, 0x33569C], "是"),
    ("Lua_EW6CommitOutcome", "返回交战统计快照（简化恒返 0）", "简化桩",
     "真实 gb 0x356000 返回多字段交战伤害/暴击/反击统计快照；离线桩未模拟原生交战结算器，简化返 0", "gb", [0x356000, 0x356078], "否"),
    ("Lua_EW6NormalDamage", "估算普通攻击基础伤害", "so 地址 + 已知偏差",
     "真实 gb 0x7dc000 接收 5 参数 (fight, atk, atk_area, def_area, def) 调原生公式（非法时返 -1）；当前桩仅收 2 参数 (atk, def) 用简化攻防比估算且非法返 0", "gb", [0x7DC000, 0x7DC1AC], "是"),
    ("Lua_EW6AreaDamage", "范围溅射伤害提交接口（简化恒返 0）", "简化桩",
     "真实 gb 0x361000 调用原生范围伤害结算；离线桩简化返 0", "gb", [0x361000, 0x3610F0], "否"),
    ("Lua_EW6SwapArea", "原生换位与推进：模式 0/1 友军换位，模式 2/3 直线 2 格半回旋退避（另留 swap_allow_1hex 调试开关）", "so 地址 + 已知偏差",
     "模式 0-3 核心几何/禁海礁/禁城与 ew 0x1ddf0e0、0x817c000 一致，但桩对模式 2/3 省略了 ew 0x817c2a8 GetMoveCost<0 地形通行检查且尚未接入补丁① bit56 隧道", "ew", [0x01DDF0DC, 0x0817C000, 0x0817C164], "是"),
    ("Lua_ChargeArmyGeneral", "带魔数命令总线（实现 7 个魔数的核心 op 子集）", "so 地址 + 已知偏差",
     "真实 ew 0x6f10048..0x6f10078 要求 0x45364135 的 op 20/21/1000+ 第 3 参数必须是 uint32 地块下标 [area+8] 且 op 20 校验 [0x709d1f0]==attacker（ew 0x6f100fc）；当前桩宽容接受了 area_ptr 且未强校验 op 21 先置槽", "ew", [0x01F61B4, 0x06F10048, 0x06F10074], "是"),
    ("Lua_CEntityFightAddBuffEffectAnim", "记录战场特效播放事件 (map, area, anim_name) 到 env.logs", "so 地址实现一致",
     "无偏差（参数签名 (map_ptr, area_ptr, effect_name) 与 gb 0x1052a0 -> ew 0x1dfa04 一致，离线无渲染器故记录调用参数）", "gb", [0x1052A0, 0x1052A4], "是"),
    ("Lua_CEntityFightAddBuffAnim", "记录 Buff 动画事件 (map, area, val) 到 env.logs", "so 地址实现一致",
     "无偏差（参数签名 (map_ptr, area_ptr, anim_id) 与 gb 0x10512c 一致，离线记录调用参数）", "gb", [0x10512C, 0x105130], "否"),
    ("Lua_CEntityFightAddDymnaicTextAnim", "记录数字增减血飘字事件 (map, area, num) 到 env.logs", "so 地址实现一致",
     "无偏差（参数签名 (map_ptr, area_ptr, signed_int) 与 gb 0x10541c -> ew 0x1dfa04 一致，离线记录调用参数）", "gb", [0x10541C, 0x105130], "是"),
    ("Lua_CEntityFightAddRanTextAnim", "记录自定义 UTF-8 文本飘字事件 (map, area, color, text) 到 env.logs", "so 地址实现一致",
     "无偏差（4 参数 (map_ptr, area_ptr, color_u32, utf8_text) 与 gb 0x105420 -> 0x112054 -> ew 0x1f42700 一致，离线记录文本字节/颜色/位置）", "gb", [0x105420, 0x112054], "是"),
    ("Lua_CSoundRaiseSoundWav", "记录音效播放事件 (wav_name) 到 env.logs", "so 地址实现一致",
     "无偏差（单字符串参数签名与 gb 0x105058 一致，离线记录音效名）", "gb", [0x105058, 0x10379C], "否"),
]


def main() -> None:
    assert len(STUB_SPECS) == 103, f"Expected 103 stubs, got {len(STUB_SPECS)}"
    ew = parse_elf_image("ew", EW_PATH.read_bytes(), 0)
    gb = parse_elf_image("gb", GB_PATH.read_bytes(), 0)
    gs_lines = GS_LUA_PATH.read_text(encoding="utf-8", errors="replace").splitlines()
    other_luas = [
        (name, path.read_text(encoding="utf-8", errors="replace").splitlines())
        for name, path in OTHER_LUA_PATHS
    ]
    env_lines = ENV_LUA_PATH.read_text(encoding="utf-8", errors="replace").splitlines()

    # Cross-check exact set of 103 G.Lua_* assignments in ew6_offline_env.lua
    env_funcs = re.findall(r"\bG\.(Lua_[A-Za-z0-9_]+)\s*=", "\n".join(env_lines))
    assert len(env_funcs) == 103, f"ew6_offline_env.lua has {len(env_funcs)} G.Lua_* stubs"
    spec_names = [s[0] for s in STUB_SPECS]
    assert spec_names == env_funcs, f"Mismatch vs ew6_offline_env.lua order: {set(spec_names) ^ set(env_funcs)}"

    out_csv = ROOT / "reports/AG08_N2_桩函数依据表.csv"
    counts: Counter[str] = Counter()

    rows: list[list[str]] = []
    for idx, (fname, behavior, btype, dev_desc, bin_tag, vaddrs, test_dep) in enumerate(STUB_SPECS, 1):
        assert btype in ALLOWED_TYPES, f"Invalid basis type: {btype}"
        counts[btype] += 1
        img = gb if bin_tag == "gb" else ew
        n02_items = [f"{bin_tag} {format_n02_line(img, va)}" for va in vaddrs]
        so_evidence = " ; ".join(n02_items)
        lua_usage = find_lua_usage(fname, gs_lines, other_luas)
        env_ln = find_env_line(fname, env_lines)
        origin = f"tests/offline_harness/ew6_offline_env.lua:{env_ln}"
        rows.append([
            str(idx),
            fname,
            behavior,
            btype,
            origin,
            test_dep,
            dev_desc,
            so_evidence,
            lua_usage,
        ])

    with out_csv.open("w", encoding="utf-8", newline="") as f:
        writer = csv.writer(f)
        writer.writerow([
            "序号",
            "函数名",
            "桩的行为",
            "依据类型",
            "离线桩位置",
            "测试用例是否依赖它",
            "偏差说明",
            "so 证据",
            "Lua 用法证据",
        ])
        writer.writerows(rows)

    a = counts["so 地址实现一致"]
    b = counts["so 地址 + 已知偏差"]
    c = counts["简化桩"]
    d = counts["原版 Lua 用法推断"]
    total = a + b + c + d
    assert total == 103

    summary_line = f"一致 {a} / 有偏差 {b} / 简化 {c} / 推断 {d}，合计 {total}"
    stats_lines = [
        "=== AG08 N1.3 (N2.2 REWORK): 103 STUB FUNCTIONS BASIS CLASSIFICATION STATS ===",
        f"CSV File                 : reports/AG08_N2_桩函数依据表.csv ({len(rows) + 1} lines including header)",
        f"Source Harness           : tests/offline_harness/ew6_offline_env.lua (103 G.Lua_* stubs verified)",
        f"so 地址实现一致          : {a}",
        f"so 地址 + 已知偏差       : {b}",
        f"简化桩                   : {c}",
        f"原版 Lua 用法推断        : {d}",
        f"合计                     : {total}",
        f"自检表 N2.2 标准计数格式 : {summary_line}",
        "",
        "--- 明细抽检：工单 08 N1.3 点名核对的已知偏差与简化桩 ---",
    ]
    spot_names = {
        "Lua_CUnitArmyGetMoralePn",
        "Lua_CheckMyArmyByMyArea",
        "Lua_EW6NormalDamage",
        "Lua_CEntityCountryGetArmyAllGeneralNum",
        "Lua_ChargeArmyGeneral",
        "Lua_wai_CUnitAreaCheckPincer",
        "Lua_wai_CUnitAreaCheckEncirclement",
        "Lua_CUnitArmySetAttackEffect",
    }
    for r in rows:
        if r[1] in spot_names:
            stats_lines.append(f"  [{r[0]:>3s}] {r[1]} -> {r[3]} | 偏差说明: {r[6]}")

    out_stats = ROOT / "reports/offline/AG08_N2_stubs_stats.txt"
    out_stats.write_text("\n".join(stats_lines) + "\n", encoding="utf-8")
    print("\n".join(stats_lines))


if __name__ == "__main__":
    main()
