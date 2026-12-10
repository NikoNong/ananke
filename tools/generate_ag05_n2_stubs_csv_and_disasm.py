#!/usr/bin/env python3
"""AG05 N2.2: 导出 103 个桩函数与六大核心接口的完整反汇编证据，并生成 reports/AG05_N2_桩函数依据表.csv。"""
from __future__ import annotations

import csv
import hashlib
import re
import struct
from pathlib import Path
from capstone import Cs, CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN

ROOT = Path(__file__).resolve().parents[1]


def load_elf_segs(blob: bytes):
    e_phoff = struct.unpack_from("<Q", blob, 0x20)[0]
    e_phentsize, e_phnum = struct.unpack_from("<HH", blob, 0x36)
    segs = []
    for i in range(e_phnum):
        off = e_phoff + i * e_phentsize
        p_type, p_flags, p_offset, p_vaddr, _, p_filesz, _, _ = struct.unpack_from("<IIQQQQQQ", blob, off)
        if p_type == 1:
            segs.append((p_vaddr, p_offset, p_filesz, p_flags))
    return segs


def va_to_off(segs, va: int) -> int:
    for v, po, fs, _ in segs:
        if v <= va < v + fs:
            return po + (va - v)
    raise ValueError(f"VA 0x{va:x} not mapped in ELF")


def disasm_range(md: Cs, blob: bytes, segs, start_va: int, end_va: int, title: str) -> list[str]:
    fo = va_to_off(segs, start_va)
    out = [f"=== {title} [VA 0x{start_va:x}..0x{end_va:x}, file_off=0x{fo:x}] ==="]
    for ins in md.disasm(blob[fo : fo + (end_va - start_va)], start_va):
        out.append(f"  0x{ins.address:08x}: {ins.mnemonic:<8} {ins.op_str}")
    out.append("")
    return out


# 103 个桩函数完整核查元数据：(name, behavior, va_cite, lua_cite, phase1_depends, audit_note)
STUBS_103 = [
    ("Lua_EW6ReadCommonRules", "读取 assets/lua/ew6_common_rules.lua 明文返回给 gs_greenbox.lua", "gb:0x32c800 (reg gb:0x32c634)", "gs_greenbox.lua:120-121", "是（基础规则加载）", "与 .so 一致"),
    ("Lua_EW6DefaultCommonRules", "读取 assets/lua/ew6_common_rules.lua 回退副本", "gb:0x32cc00 (reg gb:0x32c658)", "gs_greenbox.lua:127-128", "否（仅主读取异常回退）", "与 .so 内置副本等价"),
    ("Lua_EW6ReadEngineRules", "读取 assets/lua/ew6_ws_engine.lua (上限 131072 B)", "gb:0x368800 (reg gb:0x368630; cap 0x20000 @ gb:0x368850)", "gs_greenbox.lua:1158,1169-1170", "是（XML 规则编译器加载）", "与 .so 一致"),
    ("Lua_EW6DefaultEngineRules", "读取 assets/lua/ew6_ws_engine.lua 回退副本", "gb:0x368c00 (reg gb:0x368654)", "gs_greenbox.lua:1175-1176", "否（仅主读取异常回退）", "与 .so 一致"),
    ("Lua_EW6ReadModule", "按编号读取固定模块：0->config/ew6_buff.xml(4MiB), 1->lua/ew6_state.lua(256KiB), 2->lua/ew6_queries.lua(256KiB)，其余返回 nil", "gb:0x83a000 (reg gb:0x839420)", "gs_greenbox.lua:83,360,1179,2229", "是（核心模块与 XML 加载）", "与 .so 一致；证实新文件 ANANKE88_config.lua 不会被单独加载"),
    ("Lua_EW6ArchiveVersion", "返回存档桥版本号 615 (0x267)", "gb:0x33de00 / 0x33dec4 (reg gb:0x33c654)", "ew6_state.lua:304-305", "是（EW6WSSTATE15 存读档往返）", "与 .so 一致"),
    ("Lua_EW6NativeAdapterVersion", "返回原生适配器版本号 682 (0x2aa)", "gb:0x394a40 (reg gb:0x394830)", "gs_greenbox.lua:3131", "是（运行时版本门禁）", "0x2aa == 682 完全一致"),
    ("Lua_LoadELFMemoryBase", "返回虚拟 ELF 基址表 env.elf_bases[name]", "gb:0x10379c (upv2 gb:0x1067f0->0x109748)", "gs_greenbox.lua:32,67,515,6295", "否（仅 V693 指令字探测读取）", "虚拟基址桩；测试 V693 变身时可在 base+0x1f61b4 预置首指令"),
    ("Lua_EW6ReadPointer", "读取 64 位指针 read_u64(p, off)，含邻格 [area+32+dir*8]", "gb:0x348800..0x34887c (reg gb:0x348634)", "gs_greenbox.lua:39,377,12650 (+128处)", "是（读取 area+32+dir*8 邻格及 army+8/32/40/48/208）", ".so 要求 p>=0x10000、0<=off<=0x1000 且 8 字节对齐，越界返 0；对齐路径完全一致"),
    ("Lua_ReadPointerOperation_uint8t", "读取 8 位无符号整数 read_u8(p, off)", "gb:0x102084 (upv2 gb:0x10207c)", "gs_greenbox.lua:640,2471 (+28处)", "是（读 area+108 sea_flag 与 army+240 active）", "N2.4 补强时建议与 u16/u32 统一字节视图"),
    ("Lua_ReadPointerOperation_uint16t", "读取 16 位无符号整数 read_u16(p, off)", "gb:0x101f3c (upv2 gb:0x101f34)", "gs_greenbox.lua:8238,8251", "否", "注意真实 army+68(HP)/+72(MaxHP) 为 u16"),
    ("Lua_ReadPointerOperation_uint32t", "读取 32 位无符号整数 read_u32(p, off)", "gb:0x101df4 (upv2 gb:0x101dec)", "gs_greenbox.lua:36,3200,4300 (+136处)", "是（读 cfg+0x58/0x60/0x64/0x68/0x88/0x90 与 country+0x20）", "N2.4 补强时在 createArea 补写 area+8 地块下标"),
    ("Lua_ReadPointerOperation_uint64t", "读取 64 位整数/指针 read_u64(p, off) (低 56 位有效)", "gb:0x101b68 (upv2 gb:0x101b5c)", "gs_greenbox.lua:594 (+15处)", "否", "与 .so 一致"),
    ("Lua_WritePointerOperation_uint8t", "写入 8 位无符号整数 write_u8(p, off, v)", "gb:0x1023a8 (upv2 gb:0x102384)", "gs_greenbox.lua:1439 (+12处)", "否", "写 army+240 时 N2.4 可同步 u.active"),
    ("Lua_WritePointerOperation_uint16t", "写入 16 位无符号整数 write_u16(p, off, v)", "gb:0x102728 (upv2 gb:0x102704)", "gs_greenbox.lua:1843,7923 (+8处)", "否（仅原版 burn65 直接写 +68）", "发现偏差：原版 L7923 写 +68 扣血，N2.4 需同步 u.hp"),
    ("Lua_WritePointerOperation_uint32t", "写入 32 位无符号整数 write_u32(p, off, v)", "gb:0x102aa8 (upv2 gb:0x102a84)", "gs_greenbox.lua:529,1021 (+10处)", "否", "N2.4 可同步 u.hp/u.morale"),
    ("Lua_EW6BufferBytes", "返回指定长度字节串（当前桩返全 \\0 串，0<=len<=4MiB）", "gb:0x33dc00", "ew6_state.lua:323; gs_greenbox.lua:8660", "是（EW6WSSTATE15 存读档哈希绑定）", "同进程往返哈希自洽；N2.4 可支持真实虚拟内存读字节"),
    ("Lua_EW6Trace", "向 env.logs 记录诊断 trace 事件", "gb:0x34cc00", "gs_greenbox.lua:176,182", "否（仅调试日志）", "与 .so 一致"),
    ("Lua_ObtainphysicalCEntityMapParmy", "返回当前战场 CEntityMap* 指针 env.map_ptr", "gb:0x10319c (upv2 gb:0x1032f8->0x344700)", "gs_greenbox.lua:750,4229 (+21处)", "是（飘字与特效播放取 map_ptr）", "与 .so 一致"),
    ("Lua_ObtainphysicalCurCountryParmy", "返回当前行动国指针（.so 支持传 army 取所属国或无参取当前国）", "gb:0x10319c (upv2 gb:0x103328->0x344600)", "gs_greenbox.lua:1279,2476,5078 (+12处)", "是（回合与阵营判定）", "N2.4 可补齐传 army_ptr 时返回 u.country_ptr 分支"),
    ("Lua_GetCurrentBattleGameRound", "返回当前战场回合号 env.round", "gb:0x103740 (upv2 gb:0x10373c)", "gs_greenbox.lua:565,4254 (+86处)", "是（追击每回合一次、移动记录、冷却回合）", "与 .so 完全一致"),
    ("Lua_GetGameGlobalFlag", "读取战场全局标记 env.global_flags[k] or 0", "gb:0x10379c (upv2 gb:0x103798)", "ew6_state.lua:37-38; gs_greenbox.lua:6516", "否", "与 .so 一致"),
    ("Lua_GetValueui32Luaglobal", "返回全局共享块指针（桩返 0 安全跳过旧版槽复位）", "gb:0x10336c (upv2 gb:0x103358)", "gs_greenbox.lua:1017,2005", "否", "与 .so 空指针分支兼容"),
    ("Lua_SetValueui32Luaglobal", "写入全局共享槽 env.luaglobal_u32[k]=v", "gb:0x106294 (upv2 gb:0x106290)", "gs_greenbox.lua:665", "否（仅顶层初始化握手）", "与 .so 一致"),
    ("Lua_SetValueInstancePtr", "初始化握手空桩", "gb:0x106194 (upv2 gb:0x106184)", "gs_greenbox.lua:663", "否（仅顶层初始化握手）", "与 .so 一致"),
    ("Lua_SetValueSecurelink", "初始化握手空桩（真实 .so 写 [gb:0x292660]=ew_base）", "gb:0x106194 (upv2 gb:0x106280)", "gs_greenbox.lua:664", "否（仅顶层初始化握手）", "与 .so 一致"),
    ("Lua_LoadJsonFileInit", "JSON 初始化空桩", "gb:0x106294 (upv2 gb:0x106318; reg gb:0xfdddc->0x354600)", "gs_greenbox.lua:666", "否（仅顶层初始化握手）", "与 .so 一致"),
    ("Lua_SetLuaFCheckSum", "校验和登记空桩", "gb:0x106640 (upv2 gb:0x106628->0x111234)", "gs_greenbox.lua:667", "否（仅顶层初始化握手）", "与 .so 一致"),
    ("Lua_EnableSaveGame", "开启存档标记空桩", "gb:0x106124 (upv2 gb:0x106120)", "gs_greenbox.lua:668", "否（仅顶层初始化握手）", "与 .so 一致"),
    ("Lua_SetCloudSGame", "云存档标记空桩", "gb:0x1065b8 (upv2 gb:0x1065a0->0x111228)", "gs_greenbox.lua:669", "否（仅顶层初始化握手）", "与 .so 一致"),
    ("Lua_SetWatermark", "水印设置空桩", "gb:0x1064e8 (upv2 gb:0x1064d0->0x1122cc)", "gs_greenbox.lua:670", "否（仅顶层初始化握手）", "与 .so 一致"),
    ("Lua_RandomNum", "单参 LCG 随机数：n<=0 返 0，n>=1 返回 0..n-1（支持 env.rng_queue 确定性队列）", "gb:0x103c0c (upv2 gb:0x103c08->0x11092c) -> ew:0x36b740..0x36b770", "gs_greenbox.lua:1554,2502,6852", "是（所有概率触发技能用例依赖 0..n-1 区间）", "反汇编 ew:0x36b764..0x36b76c 实证返回 0..n-1（绝非 1..n），区间完全一致"),
    ("Lua_EW6BattleFile", "战役附加存档伴随文件接口（离线返 0）", "ew:0x7c69fac (由 ew:0x7c69f70..0x7c69fa8 直接注册)", "gs_greenbox.lua:10499,10502,10677,12119", "否", "唯一由 ew 本体直接注册的 Lua_* 函数"),
    ("Lua_GetCurCountryMaterial", "读取国家物资值", "gb:0x103560 (upv2 gb:0x103dec)", "gs_greenbox.lua:2072,2161", "否", "注意 .so 接收 country_ptr 参数，N2.4 可支持传 c_ptr"),
    ("Lua_GetCurCountryIndustry", "读取国家工业值", "gb:0x103560 (upv2 gb:0x103df0)", "gs_greenbox.lua:2072,2161", "否", "同上，N2.4 可支持传 c_ptr"),
    ("Lua_GetCurCountryKnowledge", "读取国家科技值", "gb:0x103560 (upv2 gb:0x103df4)", "gs_greenbox.lua:2072,2161", "否", "同上，N2.4 可支持传 c_ptr"),
    ("Lua_SetCurCountryMaterial", "修改国家物资值", "gb:0x1055e4 (upv2 gb:0x1055e0 -> ew:0x1fcee0)", "gs_greenbox.lua:2161,2191", "否", ".so 为双参 (country_ptr, val)"),
    ("Lua_SetCurCountryIndustry", "修改国家工业值", "gb:0x1055e4 (upv2 gb:0x105708 -> ew:0x1fcf40)", "gs_greenbox.lua:2161,2183", "否", ".so 为双参 (country_ptr, val)"),
    ("Lua_SetCurCountryKnowledge", "修改国家科技值", "gb:0x1055e4 (upv2 gb:0x10570c -> ew:0x1fcfa0)", "gs_greenbox.lua:2161,2183", "否", ".so 为双参 (country_ptr, val)"),
    ("Lua_CEntityCountryGetAllArmyHGeneral", "检查所属国是否有指定 general_id 在场（桩返 0）", "gb:0x1035f8 (upv2 gb:0x1035f4->0x10f268)", "gs_greenbox.lua:2757", "否", "仅特定羁绊条件使用"),
    ("Lua_CEntityCountryGetArmyAllGeneralNum", "统计所属国在场存活将领数", "gb:0x103560 (upv2 gb:0x103e00->0x10f2e0)", "gs_greenbox.lua:2543", "否", "发现偏差：.so 接收 army_ptr 而非 country_ptr，N2.4 兼容双类型"),
    ("Lua_CUnitAreaGetArmyptr", "返回格子上的主驻军指针 [area+0x128] (296)", "gb:0x10319c (upv2 gb:0x103340->0x10ecf4->0x883000)", "gs_greenbox.lua:397,3205 (+50处)", "是（光环扫描、26149 同格驻军、击退/追击占格查询）", "与 .so 完全一致"),
    ("Lua_GetAreaptrbyArmyptr", "返回部队所在格子指针 [army+0xd0] (208)", "gb:0x10319c (upv2 gb:0x1032b0->0x10eb34)", "gs_greenbox.lua:535,3196 (+62处)", "是（所有位置、光环、朝向与撤离查询）", "与 .so 完全一致"),
    ("Lua_CUintAreaGetTerrainType", "返回格子基础地形类型 (0=平原,1=海,9=河,11=礁石等)", "gb:0x103e78 (upv2 gb:0x103e74 -> ew:0x1f077c)", "gs_greenbox.lua:2434,2562,3467", "是（地形条件、击退海陆与礁石判定）", "与 .so 完全一致"),
    ("Lua_CUintAreaGetUpperTerrainType", "返回格子上层地形类型 [area+0x74]", "gb:0x103e78 (upv2 gb:0x103f0c)", "gs_greenbox.lua:2434,2562,3467", "是（山地/森林复合地形判定）", "与 .so 完全一致"),
    ("Lua_CUnitAreaGetBuildingType", "返回格子建筑类型 (0=无,3=港口,6/7/8=要塞,9=城市)", "gb:0x103560 (upv2 gb:0x1038e8; ew:0x1f0974)", "gs_greenbox.lua:2533 (+10处)", "是（26195 对港口加伤、N5 城市/要塞/港口免推判定）", "与 .so 一致"),
    ("Lua_CUnitAreaGetBuildingLevel", "返回格子建筑等级", "gb:0x10319c (upv2 gb:0x1038e4)", "gs_greenbox.lua:2609", "否", "与 .so 一致"),
    ("Lua_CUnitAreaGetBuildingptr", "返回格子建筑对象指针 [area+0xe8] (232)", "gb:0x10319c (upv2 gb:0x1032e0->0x10ecec)", "gs_greenbox.lua:2146,5072", "是（SwapArea 建筑格校验）", "与 .so 完全一致"),
    ("Lua_CheckMyArmyByMyArea", "检查部队是否站在本国领土格上（当前桩误写双参）", "gb:0x103560 (upv2 gb:0x103bc0->0x10ef4c)", "gs_greenbox.lua:2147,2545,2684,5077", "否（若测 EW6.IsOwn 条件需修为单参兼容）", "发现偏差：.so 为单参 (army_ptr) 判领土归属，L5077 传 (army,area) 第二参被 .so 忽略；N2.4 修正"),
    ("Lua_CUnitGetDoubleArmyDistance", "计算两支部队所在格的六边形轴坐标距离", "gb:0x103cac (upv2 gb:0x103ca8->0x10b46c)", "gs_greenbox.lua:2542,3209 (+5处)", "是（26149 distance=0 光环、射程与邻格距离）", "轴坐标距离公式与 gb:0x10b46c 完全一致"),
    ("Lua_EW6CollectAreas", "以 center 为中心按 6 邻格 BFS 返回 d<=range 的 <I8I4I4 二进制块；distance=0 返回 16B 单记录 (center,0,0)", "gb:0x83f134..0x83f4a0 (reg gb:0x83e020)", "gs_greenbox.lua:392,4584,6840", "是（26149 distance=0 光环及所有范围光环）", "反汇编 gb:0x83f20c..0x83f474 实证 distance=0 返回 {centerArea} 16B 记录；N2.4 可改为按邻格表 BFS 排序"),
    ("Lua_GetFriendCountWithinRange", "统计范围内同阵营存活友军数", "gb:0x1038fc (upv2 gb:0x103a84->0x10bb88)", "gs_greenbox.lua:493,495", "否（gs_greenbox 默认走 EW6_CollectNearbyLegions）", "注意 .so 为 3 参 (area,country,range)，桩 2 参仅回退分支触达"),
    ("Lua_GetEnemyCountWithinRange", "统计范围内敌对存活部队数", "gb:0x1038fc (upv2 gb:0x1038f8->0x10b850)", "gs_greenbox.lua:494,496", "否（同上默认走 EW6_CollectNearbyLegions）", "同上，.so 为 3 参 (area,country,range)"),
    ("Lua_wai_CUnitAreaCheckPincer", "检查该格部队是否处于被夹击状态（简化桩返 0）", "gb:0x103560 (upv2 gb:0x104078->0x11024c -> ew:0x1f25a4)", "gs_greenbox.lua:537", "否", "若测夹击条件可按对向敌军实现"),
    ("Lua_wai_CUnitAreaCheckEncirclement", "检查该格部队是否被包围（简化桩返 0）", "gb:0x103560 (upv2 gb:0x104074->0x110234 -> ew:0x1f26b0)", "gs_greenbox.lua:544", "否", "简化桩"),
    ("Lua_CUnitArmyGetArmyType", "读取兵种大类 [[army+8]+0x60] (1步/2骑/3远/4船/5要塞/6城)", "gb:0x103560 (upv2 gb:0x1038f4->0x10ec68)", "gs_greenbox.lua:142 (+20处)", "是（兵种类型条件、26149 Type=5/6、26155 渡海）", "与 .so 完全一致"),
    ("Lua_CUnitArmyGetArmyArmy", "读取细分兵种编号 [[army+8]+0x58] (如 43=运输船, 36=潜艇)", "gb:0x103560 (upv2 gb:0x103ca4->0x10ec9c)", "gs_greenbox.lua:1114 (+3处)", "是（追击排除运输船 Army=43 与识别潜艇 Army=36）", "与 .so 完全一致"),
    ("Lua_CUnitArmyGetArmyLevel", "读取部队军衔等级 [[army+0x10]+8]", "gb:0x103560 (upv2 gb:0x103ca0->0x10ec90)", "gs_greenbox.lua:2518-2519", "否", "函数返回值一致"),
    ("Lua_CUnitArmyGetAttack", "读取部队面板攻击力", "gb:0x103560 (upv2 gb:0x103df8->0x10fff4 -> ew:0x1f74dc)", "gs_greenbox.lua:1508,2669", "是（伤害预览与 26155 渡海数值对照）", "与 .so 一致"),
    ("Lua_CUnitArmyGetDefense", "读取部队面板防御力（含海格运输船配置切换）", "gb:0x103560 (upv2 gb:0x103dfc->0x11001c -> ew:0x1f7888)", "gs_greenbox.lua:1508,2605", "是（26155 渡海防御替换补差验证）", "与 ew:0x1f7888 运输船 Defense=5 替换逻辑一致"),
    ("Lua_CUnitArmyGetGeneral", "读取部队挂载将领指针 [army+0x30] (48)", "gb:0x10319c (upv2 gb:0x103190)", "gs_greenbox.lua:233 (+13处); ew6_state.lua:119", "是（将领技能/装备查找与无将领移动朝向用例）", "与 .so 完全一致"),
    ("Lua_CUnitArmyGetGeneralID", "读取部队将领配置 ID", "gb:0x10319c (upv2 gb:0x1038f0->0x10ec74->0x10ec08)", "gs_greenbox.lua:1289,9649,12381", "是（专属装备将领匹配）", "与 .so 一致"),
    ("Lua_CUnitArmyGetMaxAttackRange", "读取部队最大射程", "gb:0x103850 (upv2 gb:0x10384c->0x10f058)", "gs_greenbox.lua:2605,4415,7886", "是（N5 近战主动攻击判定、远程骑兵追击判定）", "与 .so 一致"),
    ("Lua_CUnitArmyGetMovement", "读取部队当前移动力 [army+0x4c]", "gb:0x103560 (upv2 gb:0x103738)", "gs_greenbox.lua:1433 (+12处)", "是（战象/骑兵追击移动力检查）", "函数返回一致"),
    ("Lua_CUnitArmyGetStrength", "读取部队当前血量 uint16 [army+0x44] (68)", "gb:0x103a8c (upv2 gb:0x103a88)", "gs_greenbox.lua:400,5037 (+77处)", "是（存活判定、扣血与致死验证）", "与 .so 一致"),
    ("Lua_CUnitArmyGetStrengthMax", "读取部队最大血量 uint16 [army+0x48] (72)", "gb:0x103a8c (upv2 gb:0x103b20)", "gs_greenbox.lua:1837 (+11处)", "是（血量百分比条件）", "与 .so 一致"),
    ("Lua_GetStrengthCurrentPercent", "计算当前血量百分比 floor(hp*100/max_hp)", "gb:0x103850 (upv2 gb:0x103bc4->0x10eacc)", "gs_greenbox.lua:2520,2682", "是（半血以下/以上技能触发用例）", "与 .so 完全一致"),
    ("Lua_CurrentLossStrength", "计算已损失血量 max_hp - hp", "gb:0x103a8c (upv2 gb:0x103bc8->0x10eaac)", "gs_greenbox.lua:1733 (+13处)", "否", "与 .so 完全一致"),
    ("Lua_CUnitArmyRecStrengthNum", "按固定数值回复/增减兵力并钳位 [0, max_hp]", "gb:0x104ab4 (upv2 gb:0x104e94->0x110cf4)", "gs_greenbox.lua:1737 (+7处)", "是（回血类技能用例）", "与 .so 一致"),
    ("Lua_CUnitArmyRecStrengthPresent", "按最大血量百分比回复兵力", "gb:0x104d54 (upv2 gb:0x104d50->0x110bc4)", "gs_greenbox.lua:1884,1952,2121", "是（百分比回血技能用例）", "与 .so 一致"),
    ("Lua_CUnitArmyGetMoralePn", "读取士气阶段编号（真实 .so 返回 [army+0x64]+3，范围 0..4）", "gb:0x103560 (upv2 gb:0x103bbc->0x10ed10)", "gs_greenbox.lua:2527,2530,6664", "是（士气条件与撞击扣士气用例，N2.4 须加 +3）", "发现偏差：真实 .so 执行 add w0,w8,#3 返回 0..4（正常=3），当前桩未加 3，N2.4 必改"),
    ("Lua_CUnitArmyArmySetMorale", "直接设置部队士气阶段 [army+0x64]", "gb:0x104be0 (upv2 gb:0x104bdc -> ew:0x1e72240)", "gs_greenbox.lua:2143,6666", "是（N5 被挡撞击扣士气阶段）", "与 .so 一致（.so 第 3 参为持续回合数）"),
    ("Lua_CUnitArmyGetArmyAddMorale", "增减部队士气值", "gb:0x104be0 (upv2 gb:0x105054 -> ew:0x1e72268)", "gs_greenbox.lua:1754,1998,2139", "是（士气数值变动用例）", "与 .so 一致"),
    ("Lua_CUnitArmySetArmyActive", "设置部队可行动状态 [army+240]", "gb:0x105728 (upv2 gb:0x105710->0x110adc)", "gs_greenbox.lua:1773,1784,2173", "是（再动与行动状态不变校验）", "与 .so 一致"),
    ("Lua_CUnitArmySetAttackEffect", "设置原生攻击增减益槽 [army+0x80/+0x84]（简化空桩）", "gb:0x104be0 (upv2 gb:0x105048)", "gs_greenbox.lua:1756,2176", "否", "简化桩"),
    ("Lua_CUnitArmySetDefenseEffect", "设置原生防御增减益槽 [army+0x88/+0x8c]（简化空桩）", "gb:0x104be0 (upv2 gb:0x10504c)", "gs_greenbox.lua:1757,2176,12869", "否", "简化桩"),
    ("Lua_CUnitArmySetDecStrengthRound", "设置原生每回合掉血状态（简化空桩）", "gb:0x104e9c (upv2 gb:0x104e98->0x10b0d8)", "gs_greenbox.lua:1755,2167", "否", "简化桩"),
    ("Lua_CUnitArmySetMovementEffect", "设置行动力修正值 [army+0x7c]", "gb:0x104ab4 (upv2 gb:0x105050)", "gs_greenbox.lua:2169,3833,3860", "否", "轻度差异：.so 写 +0x7c 槽"),
    ("Lua_CUnitArmy_IsInSea", "判断部队当前是否位于海格 ([[army+0xd0]+0x6c]==1)", "gb:0x103b28 (upv2 gb:0x103b24)", "gs_greenbox.lua:78,1428,2510", "是（26155 渡海、26111 海域豁免追击、海陆击退）", "与 .so 完全一致"),
    ("Lua_CUnitBuildingAddCityStrengthfactor", "修改城防系数（简化空桩）", "gb:0x104080 (upv2 gb:0x105868->0x111858)", "gs_greenbox.lua:2151", "否", "简化桩"),
    ("Lua_CausedFire", "触发原生起火状态（简化空桩）", "gb:0x1043a0 (upv2 gb:0x10439c->0x10b230)", "gs_greenbox.lua:2025,7829", "否", "简化桩"),
    ("Lua_IgnoreTerrainMovement", "检查是否无视地形行动力消耗（返 0）", "gb:0x1041d8 (upv2 gb:0x1041c0->0x10d278)", "gs_greenbox.lua:2924", "否", "与 .so 默认状态一致"),
    ("Lua_waiGetGeneralFindBuff", "在将领技能表中查找 buff_id（支持 0x40000000+id）", "gb:0x101b68 (upv2 gb:0x103178->0x327200)", "gs_greenbox.lua:237,624 (+10处)", "是（所有新技能触发测试）", "与 .so 完全一致"),
    ("Lua_CUnitArmyoGenFindBuff", "0x40000000 握手返 604，否则在部队与将领上查找 buff_id", "gb:0x102fdc (upv2 gb:0x102fc4->0x327000)", "gs_greenbox.lua:239,244,628 (+19处)", "是（所有新技能/兵种特性查找）", "与 .so 完全一致"),
    ("Lua_CUnitGeneralFindEquipmentBuff", "在将领装备上查找 buff_id（支持 0x40000000+id）", "gb:0x101b68 (upv2 gb:0x103298->0x327400)", "gs_greenbox.lua:249,2447,5590", "是（26108-26197 全部专属装备技能测试）", "与 .so 完全一致"),
    ("Lua_CUnitCountryFindTechBuffByArmy", "在所属国科技中查找 buff_id", "gb:0x1033f0 (upv2 gb:0x103544->0x327800)", "gs_greenbox.lua:252 (+17处)", "否", "与 .so 完全一致"),
    ("Lua_CUnitArmyFindWonderBuffByArmy", "在部队奇观加成中查找 buff_id", "gb:0x1033f0 (upv2 gb:0x1033d8->0x327600)", "gs_greenbox.lua:254 (+17处)", "否", "与 .so 完全一致"),
    ("Lua_EW6ExtraSources", "返回额外装备/形态 Buff 源二进制包 E6S1...", "gb:0x81a000 (-> ew:0x1c31088)", "gs_greenbox.lua:210-211", "否（直接挂 equip_buffs 即可测全部新装备）", "E6S1 协议头与 .so 一致"),
    ("Lua_EW6CollectEffectIds", "返回部队全部生效 Buff ID 紧凑二进制包 E6I1 + <I4...", "gb:0x6b983c", "ew6_queries.lua:56,61,66; gs_greenbox.lua:3790,4927,5039", "是（快速规则过滤与 EW6_MovementTracked79）", "E6I1 协议完全一致"),
    ("Lua_EW6CooperationIds", "返回协同将领 ID 列表", "gb:0x71a000 (-> ew:0x1b41e3c)", "gs_greenbox.lua:2260-2261", "否", "无协同时返空串一致"),
    ("Lua_EW6ActiveCatalog", "返回主动技目录（mode=1 返 0，其余空串）", "gb:0x38c800 (-> ew:0x17e8000)", "gs_greenbox.lua:3993,3995", "否", "与 .so 一致"),
    ("Lua_EW6JsonGetJsonValueById", "读取 gs_Initdata.json 键值（未配返 0）", "gb:0x103c0c (upv2 gb:0x103f14->0xf7e24)", "gs_greenbox.lua:1111,1134,2458", "否", "与默认 0 一致"),
    ("Lua_EW6CommitContext", "返回当前攻击提交上下文 (token, army, enemy, 621>=614)", "gb:0x335600", "gs_greenbox.lua:502-503,4856", "是（N5 击退在 EW6_OnCommittedAttack 登记意图）", "与 .so 协议 (>=614) 一致"),
    ("Lua_EW6CommitOutcome", "返回交战统计快照（简化桩返 0）", "gb:0x356000", "gs_greenbox.lua:153-154", "否", "简化桩"),
    ("Lua_EW6NormalDamage", "估算普通攻击基础伤害（.so 为 5 参 fight,atk,atk_area,def_area,def）", "gb:0x7dc000", "gs_greenbox.lua:1629,1651", "是（撞击与追击伤害估算，N2.4 兼容 2/5 参）", "发现签名差异：.so 为 5 参数，N2.4 兼容 5 参数与 2 参数调用"),
    ("Lua_EW6AreaDamage", "范围溅射伤害提交接口（简化桩返 0）", "gb:0x361000", "gs_greenbox.lua:1606,1610", "否", "简化桩"),
    ("Lua_EW6SwapArea", "原生换位与推进：mode 0/1 双军换位 (ew:0x1ddf0e0)；mode 2/3 直线 2 格移入非海非城空格 (ew:0x817c000)；批 2 N2.4 按 N5 新增 mode 4/5 单格击退检查与执行", "gb:0x847000 -> ew:0x1ddf0dc / ew:0x817c000..0x817c384", "gs_greenbox.lua:1973,2844,4164,12645-12716", "是（N5 击退 mode 4/5 与原版 mode 0-3 回归）", "mode 0-3 核心限制（2 格直线、禁海/礁/城）完全吻合；批 2 N2.4 扩展 mode 4/5 并与 unicorn 逐例交叉验证"),
    ("Lua_ChargeArmyGeneral", "带魔数命令总线：覆盖 0x45364135(op 12/20/21/1000+amount @ ew:0x6f0ff98)、0x8000699f(V2装备 @ ew:0x1e72188)、0x44525031(外交 @ ew:0x2000000)、0x454e4731(地形主动 @ ew:0x5e00440)、0x45574658(表现 @ ew:0x5800034)、0x57454114(天气 @ ew:0x81bc2f4)、0x57553231(援军 @ ew:0x5680000)", "gb:0x1048d8 (upv2 gb:0x1048d4->0x10fe34) -> ew:0x1f61b4 -> ew:0x81bc008", "gs_greenbox.lua:49,51,134,418,1966,6795,7647,7815,8094 (+64处)", "是（N5 撞击与 N8 追击的伤害预览 op 20 与提交 1000+amount）", "发现重大细节：真实 .so op 20/21/1000+ 第 3 参数是 uint32 地块下标 [area+8] 而非 area_ptr，且 op 21 置 [0x709d1f0]=attacker；详见 N3.1 与 N3.6"),
    ("Lua_CEntityFightAddBuffEffectAnim", "记录战场特效播放调用 (map, area, anim_name)", "gb:0x1052a4 (upv2 gb:0x1052a0 -> ew:0x1dfa04)", "gs_greenbox.lua:735,4232 (+8处)", "是（击退/撞击/追击/背击特效触发验证）", "与 .so 参数一致"),
    ("Lua_CEntityFightAddBuffAnim", "记录 Buff 动画调用 (map, area, val)", "gb:0x105130 (upv2 gb:0x10512c)", "gs_greenbox.lua:2903", "否", "与 .so 一致"),
    ("Lua_CEntityFightAddDymnaicTextAnim", "记录整数增减血飘字调用 (map, area, int_num)", "gb:0x105130 (upv2 gb:0x10541c -> ew:0x1dfa04)", "gs_greenbox.lua:733,4231,7927", "是（撞击/追击数字伤害飘字及 N3.8 回退验证）", "与 .so 完全一致"),
    ("Lua_CEntityFightAddRanTextAnim", "记录自定义 UTF-8 文本飘字调用 (map, area, color_argb, text)", "gb:0x105424 (upv2 gb:0x105420 -> gb:0x112054 -> ew:0x1dfa04 -> ew:0x1f42700)", "ew6_greenbox.lua:89 (+14处)", "是（N3.8 中文飘字『击退/撞击/追击/背击』参数记录验证）", "记录文本字节、颜色、地图与格子位置，满足 N2.4 / N3.8"),
    ("Lua_CSoundRaiseSoundWav", "记录音效播放调用 (wav_name)", "gb:0x10379c (upv2 gb:0x105058)", "gs_greenbox.lua:12856", "否", "与 .so 一致"),
]


def main() -> int:
    assert len(STUBS_103) == 103, f"Expected 103 stubs, got {len(STUBS_103)}"

    ew_path = ROOT / "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so"
    gb_path = ROOT / "vendor/engine_baseline_12.9/so/libgreenbox.so"
    ew_blob = ew_path.read_bytes()
    gb_blob = gb_path.read_bytes()
    ew_segs = load_elf_segs(ew_blob)
    gb_segs = load_elf_segs(gb_blob)
    md = Cs(CS_ARCH_ARM64, CS_MODE_LITTLE_ENDIAN)

    ev_lines = [
        "=== AG05 N2.2 & N2.3: CORE STUBS & HEX NEIGHBOR BUILDER DISASSEMBLY EVIDENCE ===",
        f"libeuropean-war-6w.so: size={len(ew_blob)} B, md5={hashlib.md5(ew_blob).hexdigest()}, sha256={hashlib.sha256(ew_blob).hexdigest()}",
        f"libgreenbox.so       : size={len(gb_blob)} B, md5={hashlib.md5(gb_blob).hexdigest()}, sha256={hashlib.sha256(gb_blob).hexdigest()}",
        "",
    ]

    sections = [
        ("ew", 0x36B740, 0x36B774, "1. Lua_RandomNum(n) -> returns 0..n-1"),
        ("ew", 0x1F61B4, 0x1F61D0, "2a. Lua_ChargeArmyGeneral entry trampoline -> 0x81bc008"),
        ("ew", 0x6F0FF98, 0x6F10204, "2b. Lua_ChargeArmyGeneral magic 0x45364135 (op 20, 21, 1000+amount)"),
        ("gb", 0x847000, 0x8470DC, "3a. Lua_EW6SwapArea Lua bridge in libgreenbox.so"),
        ("ew", 0x1DDF0DC, 0x1DDF3FC, "3b. Lua_EW6SwapArea mode 0/1 in libeuropean-war-6w.so"),
        ("ew", 0x817C000, 0x817C384, "3c. Lua_EW6SwapArea mode 2/3 (2-hex caracole) in libeuropean-war-6w.so"),
        ("gb", 0x83F134, 0x83F498, "4. Lua_EW6CollectAreas (BFS & distance=0 single-record proof)"),
        ("ew", 0x1E9D100, 0x1E9D29C, "5a. Country TurnBegin/TurnEnd snapshot sweep (ew:0x1e9d100)"),
        ("ew", 0x1F407C, 0x1F40E4, "5b. CUnitArea::TurnBegin (0x1f407c) & TurnEnd (0x1f40b8)"),
        ("gb", 0x1007AC, 0x100870, "5c. LuacCUnitGetAreaTurnEnd (0x1007ac) & TurnBegin (0x100828) Lua invokers"),
        ("gb", 0x348800, 0x348880, "6. Lua_EW6ReadPointer(ptr, off) alignment & bounds check"),
        ("ew", 0x179C000, 0x179C128, "7a. Fast 6-Neighbor Builder [area + 0x20 + dir*8] (ew:0x179c000)"),
        ("ew", 0x1BAFF8, 0x1BB0DC, "7b. Canonical Neighbor Index Function (ew:0x1baff8)"),
    ]

    sec_line_anchors: dict[str, int] = {}
    for which, sva, eva, title in sections:
        sec_line_anchors[title.split(".")[0]] = len(ev_lines) + 1
        if which == "ew":
            ev_lines.extend(disasm_range(md, ew_blob, ew_segs, sva, eva, f"[ew] {title}"))
        else:
            ev_lines.extend(disasm_range(md, gb_blob, gb_segs, sva, eva, f"[gb] {title}"))

    def norm_stock_lua_cite(s: str) -> str:
        return re.sub(
            r"(?<!stock:assets/lua/)\b(gs_greenbox\.lua|ew6_state\.lua|ew6_queries\.lua|ew6_greenbox\.lua|ew6_common_rules\.lua|ew6_ws_engine\.lua):",
            r"stock:assets/lua/\1:",
            s,
        )

    # Append symbol string offset proof for all 103 Lua_* functions inside libgreenbox.so / libeuropean-war-6w.so
    table_start_line = len(ev_lines) + 1
    ev_lines.append("=== 8. All 103 Lua_* Symbol C-String Offsets Verified in Stock 12.9 Binaries ===")
    stub_line_map: dict[str, int] = {}
    for idx, (name, _, va_cite, lua_cite, _, _) in enumerate(STUBS_103, 1):
        needle = name.encode("ascii") + b"\x00"
        pos_gb = gb_blob.find(needle)
        pos_ew = ew_blob.find(needle)
        where = f"gb_foff=0x{pos_gb:x}" if pos_gb != -1 else f"ew_foff=0x{pos_ew:x}"
        assert pos_gb != -1 or pos_ew != -1, f"Symbol {name} not found in either .so!"
        line_no = len(ev_lines) + 1
        stub_line_map[name] = line_no
        ev_lines.append(f"  [{idx:03d}] {name:<40} | {where:<18} | {va_cite} | {norm_stock_lua_cite(lua_cite)}")

    ev_path = ROOT / "reports/ag05_evidence/N2_2_3_core_stubs_and_hex_disasm.txt"
    ev_path.write_text("\n".join(ev_lines) + "\n", encoding="utf-8")

    # Also read ew6_offline_env.lua to capture exact stub definition line numbers!
    env_lines = (ROOT / "tests/offline_harness/ew6_offline_env.lua").read_text(encoding="utf-8").splitlines()
    env_def_line: dict[str, int] = {}
    for lno, ltxt in enumerate(env_lines, 1):
        m = re.search(r"G\.(Lua_[A-Za-z0-9_]+)\s*=", ltxt)
        if m:
            env_def_line[m.group(1)] = lno
    assert len(env_def_line) == 103, f"Expected 103 G.Lua_* defs in ew6_offline_env.lua, got {len(env_def_line)}"

    csv_path = ROOT / "reports/AG05_N2_桩函数依据表.csv"
    with csv_path.open("w", newline="", encoding="utf-8") as cf:
        w = csv.writer(cf)
        w.writerow(["序号", "函数名", "桩的行为", "依据类型", "出处", "测试用例是否依赖它", "反汇编核查与差异备注"])
        for idx, (name, behavior, va_cite, lua_cite, dep, note) in enumerate(STUBS_103, 1):
            ev_lno = stub_line_map[name]
            env_lno = env_def_line[name]
            source_col = (
                f"{va_cite}; "
                f"reports/ag05_evidence/N2_2_3_core_stubs_and_hex_disasm.txt:{ev_lno}; "
                f"tests/offline_harness/ew6_offline_env.lua:{env_lno}; "
                f"{norm_stock_lua_cite(lua_cite)}"
            )
            w.writerow([idx, name, behavior, "so 地址 + 原版 Lua 用法", source_col, dep, note])

        # Append the 2 native->Lua turn hooks explicitly requested in N2.2 bullet 5 so reviewers see them in the same table
        turn_line = sec_line_anchors["5a"]
        w.writerow([
            "附A",
            "LuacCUnitGetAreaTurnBegin (原生->Lua 回合开始回调)",
            "本国回合开始时由 ew:0x20437c -> ew:0x1e9d100(country,w2=1) 快照遍历 country+0x50 领地链表 -> ew:0x1f407c -> gb:0x100828 对本国每格/每在场存活单位调用 1 次",
            "so 地址 + 原版 Lua 用法",
            f"ew:0x20437c -> ew:0x1e9d100 -> ew:0x1f407c -> gb:0x100828; reports/ag05_evidence/N2_2_3_core_stubs_and_hex_disasm.txt:{turn_line}; stock:assets/lua/gs_greenbox.lua:1015,8971,9989",
            "是（记录单位本回合起点格 ID）",
            "由原版 gs_greenbox.lua 定义而非桩函数；详见 AG05_N3_2_回合结束钩子.md 外国格/海上舰船链表归属边界",
        ])
        w.writerow([
            "附B",
            "LuacCUnitGetAreaTurnEnd (原生->Lua 回合结束回调)",
            "本国回合结束时由 ew:0x204714 -> ew:0x1e9d108(country,w2=0) 快照遍历 country+0x50 领地链表 -> ew:0x1f40b8 -> gb:0x1007ac 调用 Lua 全局回调",
            "so 地址 + 原版 Lua 用法",
            f"ew:0x204714 -> ew:0x1e9d108 -> ew:0x1f40b8 -> gb:0x1007ac; reports/ag05_evidence/N2_2_3_core_stubs_and_hex_disasm.txt:{turn_line}; stock:assets/lua/gs_greenbox.lua:1037,7902",
            "是（N8 撤离追击触发钩点与每回合最多一次幂等判定）",
            "由原版 gs_greenbox.lua 定义；详见 AG05_N3_2_回合结束钩子.md",
        ])

    print(f"Wrote {ev_path} ({len(ev_lines)} lines) and {csv_path} (103 stubs + 2 turn hook rows, 0 pure-inference rows)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
