#!/usr/bin/env python3
"""AG05 批 1 自检表生成、证据行号门禁校验、安全自扫与补查包打包脚本。

严格执行：
1. N0.B 自检表 6 条规则：结论仅取 {通过, 不通过, 不能, 未查实, 待手机测}；结论为「不能」的核查项如实填「不能」；
   每行证据文件必须位于 ANANKE_AG_05_批1_补查包.zip 内，且行号区间 1 <= start <= end <= 文件实际总行数，0 处 vendor/ 路径。
2. N1.6 / N0.11 上传前秘密与密钥文件扫描：从本机仓库外秘密存储读取全部 4 类新旧口令通过子进程内存环境变量调用
   tools/scan_secrets.py --require-all-env，把 0 命中自扫日志写入包内 reports/ag05_evidence/AG05_batch1_preupload_scan.txt，
   并对最终生成的 build/dist/ANANKE_AG_05_批1_补查包.zip 再次执行递归解包扫描确保 0 命中。
3. 生成包内 SHA256SUMS.txt 与 Release 附件级 build/dist/SHA256SUMS.txt。
"""
from __future__ import annotations

import csv
import hashlib
import io
import json
import os
import re
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VAULT_PATH = Path("/home/antigravity/.android/.ananke_vault.json")
VALID_VERDICTS = {"通过", "不通过", "不能", "未查实", "待手机测"}

SELF_CHECK_ROWS: list[tuple[str, str, str, str, str]] = [
    (
        "N1.1",
        "删除脚本口令默认值并全仓改用环境变量传参（keytool -storepass:env / apksigner --ks-pass env:）",
        "reports/AG05_N1_安全整改.md:14-35; reports/AG05_N1_script.diff:1-120",
        "通过",
        "已清除全部口令默认值与明文命令行参数",
    ),
    (
        "N1.2",
        "用新旧全部口令与密钥头扫描工作树、Git 全历史、全部 Release 嵌套包、Pages 与本机临时目录",
        "reports/ag05_evidence/N1_scan_before.txt:1-45; reports/ag05_evidence/N1_scan_after.txt:1-14",
        "通过",
        "整改后全范围 8429 文件/对象与 15 归档包命中数为 0",
    ),
    (
        "N1.3",
        "重写 Git 历史彻底清除旧口令与历史密钥文件并输出旧→新提交对应表",
        "reports/ag05_evidence/N1_commit_map.csv:1-9; reports/ag05_evidence/N1_git_rewrite_summary.txt:1-21",
        "通过",
        "main 分支与全部标签已强推覆盖且仓库外镜像备份已销毁",
    ),
    (
        "N1.4",
        "删除含旧脚本/密钥的 Release 附件并重传干净包、同步更新 Pages 与草拟 GitHub Support 清缓存申请（不自行发出）",
        "reports/ag05_evidence/N1_release_assets.txt:1-60; reports/AG06_N4_GitHub_Support申请.md:1-58",
        "通过",
        "全部 Release 附件已替换并通过 HTTP 200 + SHA-256 核验；申请信仅存草稿未发出",
    ),
    (
        "N1.5",
        "轮换开发签名库口令且保持证书 SHA-256 恒等于 bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729",
        "reports/ag05_evidence/N1_roundtrip_apksigner_after_rotation.txt:1-30; reports/AG05_N1_安全整改.md:65-90",
        "通过",
        "新口令仅存仓库外 0600 秘密库；往返 APK 证书 SHA-256 完全不变",
    ),
    (
        "N1.6",
        "建立交付前自动化扫描工具 tools/scan_secrets.py 并附本包上传前 0 命中自扫日志",
        "tools/scan_secrets.py:1-120; reports/ag05_evidence/AG05_batch1_preupload_scan.txt:1-14",
        "通过",
        "支持递归解包嵌套 zip/apk/dex 与 4 类口令 + 密钥魔数检测，命中 0 方可上传",
    ),
    (
        "AG06-AG07",
        "按工单 06 与工单 07 方案 A 完成签名密钥历史清理、p12 迁移随机口令设计与 Installer v1.0.0-alpha4 升级验证",
        "reports/AG06_安全处置.md:1-89; reports/AG06_N2_p12迁移口令.md:1-73; reports/ag05_evidence/AG07_offline_upgrade_verify.log:1-36",
        "通过",
        "彻底废止硬编码迁移口令，离线验证 alpha3 -> alpha4 同证书覆盖升级兼容",
    ),
    (
        "N2.1",
        "原版 12.9 与往返 APK 签名证书、包名、versionCode 对比及共存性离线核查",
        "reports/AG05_N2_安装说明.md:12-65; reports/ag05_evidence/N2_1_manifest_and_certs_compare.txt:1-65",
        "通过",
        "同包名 com.easytech.ew7 证书不同不能直接覆盖原版，须先备份再卸载原版安装",
    ),
    (
        "N2.1-手机备份",
        "无 root 手机端卸载原版前通过游戏内本地存档导出/导入或 adb 备份恢复存档实机操作",
        "reports/AG05_N2_安装说明.md:66-92; reports/ag05_evidence/N2_1_save_export_import_disasm.txt:1-80",
        "待手机测",
        "已通过反汇编核实存档路径与 SAF 导出逻辑，实机备份恢复操作归入 N16 手机测试清单",
    ),
    (
        "N2.2",
        "离线框架全部 103 个 Lua_* 桩函数与 2 个回合钩子的逐项依据表（含 RandomNum 0..n-1、CollectAreas d=0 等）",
        "reports/AG05_N2_桩函数依据表.csv:1-106; reports/ag05_evidence/N2_2_3_core_stubs_and_hex_disasm.txt:5-350",
        "通过",
        "103 个桩函数均对应真实 .so 地址与原版 Lua 用法，0 纯推断无依据项",
    ),
    (
        "N2.3",
        "至少 3 张 12.9 真实地图证明 [area+32+dir*8] 六方向按圈连续且 d 与 d+3 反向，并同步更新离线框架方向表",
        "reports/offline/AG05_N2_dir_check.txt:1-75; tools/verify_129_hex_directions.py:1-150; tests/offline_harness/ew6_offline_env.lua:15-24",
        "通过",
        "实测 6 张真实地图 74081 格、439574 对反向边与 437136 对相邻方向全部闭合（顺时针 0=N..5=NW）",
    ),
    (
        "N3.1",
        "脚本枚举 Lua_ChargeArmyGeneral 全部魔数与 op，核查是否存在现成的单位换格/位移/传送 op",
        "reports/AG05_N3_1_位移命令总线.md:1-68; reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt:7-740",
        "不能",
        "全链 8 个魔数 + 默认分支共 73 个 op 均不能位移既有存活单位，确认必须走 N5 SwapArea so 补丁①",
    ),
    (
        "N3.2",
        "原版原生回合结束循环 ew:0x1e9d108 在不加 Lua 补扫时能否无条件覆盖站在非本国格上的本方单位",
        "reports/AG05_N3_2_回合结束钩子.md:1-43; reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt:741-833",
        "不能",
        "0x1e9d108 替换了 0x2047ac 且只扫 [area+0x120]==country 的领土链表，纯靠原生会漏掉站在盟友/外国格上的本方单位",
    ),
    (
        "N3.2-离线幂等",
        "叠加 Lua op 74 移动登记补扫与回合号戳记后，舰船/外国格/被击退/阵亡/重复调用 6 场景离线幂等验证",
        "reports/offline/AG05_N3_2_turn_end_cases.txt:1-11; tests/offline_harness/run_ag05_n3_offline_tests.lua:44-215",
        "通过",
        "无需改 .so，6/6 离线用例全部通过，每回合最多追击一次严格幂等",
    ),
    (
        "N3.3",
        "放开 EW6_MovementTracked79 (ew:0x6f17bc8) 对 op 73/77、TRAP_MOVED、Refuge40、存档体积与原版回归验证",
        "reports/AG05_N3_3_移动门控副作用.md:1-40; reports/offline/AG05_N3_3_movement_gate_regression.txt:1-92",
        "通过",
        "纯 Lua 可放开；op 73/77 与 Refuge40 零副作用，原版回归一致，1000 单位全移动存档仅增 30-137 KB (<3.4%)",
    ),
    (
        "N3.4",
        "查清 gs_greenbox.lua 等模块原生读取硬上限并验证 ANANKE88_config.lua 自动内联与源文件逐字节一致",
        "reports/AG05_N3_4_配置表内联与上限.md:1-50; tools/inline_ananke88_config.py:1-175; reports/offline/AG05_N3_4_inline_verify.txt:1-20",
        "通过",
        "gs_greenbox.lua 原生上限 4 MiB (余量 3.42 MiB)，双遍幂等与反向抽取 SHA-256 逐字节一致",
    ),
    (
        "N3.5",
        "查清对白 Id 全链路存储宽度与格式串上限，核实 7 位对白 Id 2800101–2804809 能否直接使用",
        "reports/AG05_N3_5_七位对白Id.md:1-26; reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt:1141-1360",
        "通过",
        "XML、红黑树键、.btl +0x24 与 dialogue_%d (32B 缓冲) 全链路均为 int32_t 上限 2147483647，可直接使用",
    ),
    (
        "N3.6",
        "在撤离方回合结束钩子中以敌方追击者为攻方调用 op 20 能否通过 ew:0x6f100fc–0x6f10118 一致性检查",
        "reports/AG05_N3_6_op20一致性检查.md:1-51; reports/offline/AG05_N3_6_op20_cases.txt:1-10",
        "通过",
        "仅校验 [[atk_country+0x3e8]+0x150]==[atk_country+0x3e0]，不限当前行动国与撤离距离，5/5 离线用例通过",
    ),
    (
        "N3.7",
        "离线框架验证 26149 城防减伤 distance=0 光环（驻军自身不吃、无驻军空城不生效、野战不生效）",
        "reports/AG05_N3_7_26149城防减伤.md:1-31; reports/offline/AG05_N3_7_26149_aura_cases.txt:1-10",
        "通过",
        "CollectAreas(area,0) 返回 16B 自身格记录，5/5 离线用例全部通过",
    ),
    (
        "N3.8",
        "查清 Lua_CEntityFightAddRanTextAnim 参数编码、上限、0xAABBGGRR 颜色、回退做法及离线记录桩验证",
        "reports/AG05_N3_8_中文飘字.md:1-38; reports/offline/AG05_N3_8_rantext_cases.txt:1-14; reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt:1392-1739",
        "通过",
        "支持最长 511B UTF-8 与小端 0xAABBGGRR 颜色、上浮 1.60s，pcall + 数字飘字回退离线验证通过",
    ),
    (
        "N3.8-手机显示",
        "战场内中文飘字（「击退」「撞击」「追击」「背击」）真机实际字形渲染与颜色视觉核验",
        "reports/AG05_N3_8_中文飘字.md:1-38",
        "待手机测",
        "按 N3.8 规定真机中文显示效果列入批 2 N16 手机测试清单",
    ),
    (
        "N3.9",
        "补齐工单 03 N1 其余薄弱证据（op 21 [0x709d1f0] 行为、Lua_EW6ReadModule 10 编号全表、RandomNum 区间）",
        "reports/AG05_N3_补充.md:1-49; reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt:1046-1140,1375-1391",
        "通过",
        "全部补充项已附包内反汇编文件与精确行号",
    ),
    (
        "N5.3",
        "SwapArea 模式 4/5 插入点、libgreenbox.so 参数门控兼容方案、代码洞 0x8195400 五重证明与结构体偏移表",
        "reports/AG05_N5_so插入点.md:1-131; reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt:1740-1904",
        "通过",
        "批 1 未改 .so；PT_LOAD#309 代码洞 0x8195400 全零且 0 引用，并已给出零改 libgreenbox.so 的穿透写法",
    ),
    (
        "N6.3",
        "核查 0x3cfe68 与 0x3cff2c 地图层绘制函数能否复用及朝向箭头/背后 3 格高亮钩子插入点与坐标换算来源",
        "reports/AG05_N6_覆层复用.md:1-104; reports/ag05_evidence/N6_3_ecsprite_and_map_overlay_disasm.txt:1-556",
        "通过",
        "查实为 ecSprite::SetZ / Render / RenderEx (0x3d002c)，能复用；插入点选在 CEntityMap::Render ew:0x001b9694",
    ),
    (
        "N7.2",
        "核查村镇簇 TownVisual 风格号来源、硬限与两处 1..5 钳位、128->512 堆缓冲区无越界证明、2048² 纹理要求及副本/建造图标回退",
        "reports/AG05_N7_补查.md:1-106; reports/ag05_evidence/N7_2_town_visual_capacity_and_style_disasm.txt:1-717",
        "通过",
        "确认堆分配 operator new(count*56) 无 128 固定数组越界，一并定位 PT_LOAD#310 0x081c47dc 第二处钳位",
    ),
    (
        "N11.2",
        "逐项证明主菜单 14 套循环视频（路线 A）能否在完全不改 libeuropean-war-6w.so 前提下实现",
        "reports/AG05_N11_不改so可行性.md:1-112; reports/offline/AG05_N11_blend_mad_report.txt:1-33; reports/offline/AG05_N11_title_overlay_report.txt:1-21",
        "不能",
        "第 1 步静音/子面板进出无法靠 begin.mp3 判定，第 4 步 CGOverlay 篡改清屏 Alpha 且非分离混合按钮区 MAD=37.994/255",
    ),
    (
        "N11.2-低端机功耗",
        "14 套 H.264 主菜单循环视频在真机与低端机上的硬解回绕平顺度、内存与 CPU 功耗表现",
        "reports/AG05_N11_不改so可行性.md:90-102",
        "待手机测",
        "离线已按帧缓冲公式给出 10.55 MiB 理论解码缓冲，实机硬解表现待钩子获批后进 N16 手机实测",
    ),
    (
        "N11.4",
        "N11.2 存在「不能」项时立即停止写 .so 钩子，交付最小 8 字节进出通知/混合钩子设计报告待 Lucian 回复",
        "reports/AG05_N11_需要so钩子.md:1-48; reports/ag05_evidence/N11_2_menu_audio_gl_save_disasm.txt:1-629",
        "通过",
        "严格未写未批 .so 钩子，已提交最小调用点与字节设计等候审批",
    ),
    (
        "N12.2",
        "查实运行时 Language 写入来源与取值集合、简体中文实载标题贴图地址证据、加载页复用及 4 原版文件规格",
        "reports/AG05_N12_标题加载.md:1-62; reports/ag05_evidence/N12_2_language_and_title_disasm.txt:1-365",
        "通过",
        "ew:0x001dcd38 证实简中写入 tw，主菜单与加载页 (scale=0.5) 均实载 assets/image/tex_title_hd_tw.png (763x351)",
    ),
    (
        "N13.2",
        "原版 44 动态头像四魔数总表、引擎分支、CMP03/04/IDX04 结构、22 个 EW7MESH1 往返 MD5 一致、两份 JSON 差异与静图降级",
        "reports/AG05_N13_格式补查.md:1-235; reports/offline/AG05_N13_mesh1_roundtrip.txt:1-29; reports/ag05_evidence/N13_2_44_mesh_inventory.csv:1-45",
        "通过",
        "22/22 原版 EW7MESH1 结构解析->重序列化 MD5 全数一致，推荐采用 EW7MESH1 推进批 2 三人试点",
    ),
    (
        "N14.1",
        "查实战役横幅 %s 目录来源地址、201–212 落盘与 webp/png 回退顺序、条数无上限依据及全屏剧情页探测机制",
        "reports/AG05_N14_横幅补查.md:1-89; reports/ag05_evidence/N14_1_campaign_banner_disasm.txt:1-714",
        "通过",
        "传统弹窗 %s='bgs' 优先探 .webp；全屏剧情页 0x0176ca20 直调 ecFile::Open 字面探 .png",
    ),
    (
        "N15.1",
        "从 12.9 原版 APK 重新解封全部 layout.xml 记录 SHA-256，说明 +3036 元素来源并用 7ee9ac3b 重做布局对比表",
        "reports/AG05_N15_工单04整改.md:14-68; reports/ag05_evidence/N15_1_layout_diff_report.txt:1-645; reports/ag05_evidence/N15_1_stock_7ee9ac3b_form_main.xml:1-2",
        "通过",
        "两份文件均出自原版 APK（根层 23aa9790 含 12.9 新增 inv126_board/lc_cover_panel），全部 16 个核心控件几何一致",
    ),
    (
        "N15.2",
        "清查纠偏工单 04 中无证据绝对化表述，并按 N0.B 规则与包内证据文件:行号重做工单 04 的 18 行自检表",
        "reports/AG05_N15_工单04整改.md:70-112; reports/ag05_evidence/N15_2_ag04_supplements_disasm.txt:1-697",
        "通过",
        "已全部替换为精确分子/分母或往返实证，18 行重做自检表 0 处 vendor/ 路径且如实区分通过/不能/未查实/待手机测",
    ),
    (
        "N15.2-BILE往返",
        "原版全部 soldier_*.bin 兵种 BILE v4（6 块、24fps）解析 → 重新序列化往返 MD5 一致性验证",
        "reports/AG05_N15_工单04整改.md:75-78; reports/ag05_evidence/N15_2_ag04_supplements_disasm.txt:585-655",
        "未查实",
        "批 1 仅定位读写函数且未跑全量 soldier_*.bin 往返 MD5（属批 2 N15.4 交付范围），严格按 N0.2/N15.2 记为未查实",
    ),
]

PACK_REL_PATHS: list[str] = [
    # Top-level AG05 & AG06 reports / CSVs / diffs
    "reports/AG05_自检表_批1.csv",
    "reports/AG05_N1_安全整改.md",
    "reports/AG05_N1_script.diff",
    "reports/AG05_N2_安装说明.md",
    "reports/AG05_N2_桩函数依据表.csv",
    "reports/AG05_N3_1_位移命令总线.md",
    "reports/AG05_N3_2_回合结束钩子.md",
    "reports/AG05_N3_3_移动门控副作用.md",
    "reports/AG05_N3_4_配置表内联与上限.md",
    "reports/AG05_N3_5_七位对白Id.md",
    "reports/AG05_N3_6_op20一致性检查.md",
    "reports/AG05_N3_7_26149城防减伤.md",
    "reports/AG05_N3_8_中文飘字.md",
    "reports/AG05_N3_补充.md",
    "reports/AG05_N5_so插入点.md",
    "reports/AG05_N6_覆层复用.md",
    "reports/AG05_N7_补查.md",
    "reports/AG05_N11_不改so可行性.md",
    "reports/AG05_N11_需要so钩子.md",
    "reports/AG05_N12_标题加载.md",
    "reports/AG05_N13_格式补查.md",
    "reports/AG05_N14_横幅补查.md",
    "reports/AG05_N15_工单04整改.md",
    "reports/AG06_安全处置.md",
    "reports/AG06_N2_p12迁移口令.md",
    "reports/AG06_N4_GitHub_Support申请.md",
    # Tools & offline harness scripts required by Batch 1 clauses
    "tools/scan_secrets.py",
    "tools/verify_129_hex_directions.py",
    "tools/inline_ananke88_config.py",
    "tools/verify_129_mesh1_roundtrip.py",
    "tools/verify_ag05_n11_offline.py",
    "tools/audit_129_layout_xml.py",
    "tools/generate_ag05_n2_stubs_csv_and_disasm.py",
    "tools/generate_ag05_n3_n5_evidence.py",
    "tools/build_ag05_batch1_selfcheck_and_pack.py",
    "tests/offline_harness/ew6_offline_env.lua",
    "tests/offline_harness/run_ag05_n3_offline_tests.lua",
    "tests/offline_harness/pack_129_roundtrip_apk.py",
]


def collect_all_pack_files() -> list[str]:
    rels = set(PACK_REL_PATHS)
    for p in sorted((ROOT / "reports/ag05_evidence").iterdir()):
        if p.is_file():
            rels.add(str(p.relative_to(ROOT)))
    for p in sorted((ROOT / "reports/offline").iterdir()):
        if p.is_file():
            rels.add(str(p.relative_to(ROOT)))
    return sorted(rels)


def validate_citation_field(cite_str: str, pack_set: set[str], context: str) -> None:
    if "vendor/" in cite_str:
        raise ValueError(f"[{context}] Forbidden external 'vendor/' path in citation: {cite_str}")
    parts = [c.strip() for c in cite_str.split(";") if c.strip()]
    if not parts:
        raise ValueError(f"[{context}] Empty citation!")
    for part in parts:
        m = re.match(r"^([^:]+):(\d+)(?:-(\d+))?(?:,\d+(?:-\d+)?)*$", part)
        if not m:
            raise ValueError(f"[{context}] Citation '{part}' lacks 'file:line' format required by N0.B!")
        rel_file = m.group(1).strip()
        start_ln = int(m.group(2))
        end_ln = int(m.group(3) or m.group(2))
        if rel_file not in pack_set:
            raise ValueError(f"[{context}] Cited file '{rel_file}' is NOT inside ANANKE_AG_05_批1_补查包.zip!")
        full_p = ROOT / rel_file
        if not full_p.is_file():
            raise ValueError(f"[{context}] Cited file '{rel_file}' does not exist on disk!")
        total_lines = len(full_p.read_text(encoding="utf-8", errors="replace").splitlines())
        if not (1 <= start_ln <= end_ln <= total_lines):
            raise ValueError(
                f"[{context}] Invalid line range {start_ln}..{end_ln} for '{rel_file}' (actual lines={total_lines})"
            )


def build_secret_scan_env() -> dict[str, str]:
    if not VAULT_PATH.is_file():
        raise SystemExit(f"ERROR: Out-of-repo vault missing at {VAULT_PATH}")
    vault = json.loads(VAULT_PATH.read_text(encoding="utf-8"))
    env = dict(os.environ)
    for k in ("ANANKE_OLD_KS_PASS", "ANANKE_KS_PASS", "ANANKE_OLD_ZIP_PASS", "ANANKE_OLD_P12_PASS"):
        val = vault.get(k, "")
        if not val:
            raise SystemExit(f"ERROR: Vault missing key {k}")
        env[k] = val
    return env


def main() -> int:
    # 1. Write reports/AG05_自检表_批1.csv
    csv_path = ROOT / "reports/AG05_自检表_批1.csv"
    buf = io.StringIO()
    writer = csv.writer(buf, lineterminator="\n")
    writer.writerow(["条目", "要求", "证据文件:行号", "结论", "备注"])
    for row in SELF_CHECK_ROWS:
        writer.writerow(row)
    csv_path.write_text(buf.getvalue(), encoding="utf-8")
    print(f"[1/5] Wrote {csv_path.relative_to(ROOT)} ({len(SELF_CHECK_ROWS)} rows)")

    # 2. Run pre-upload secret scan across reports/, tools/, tests/offline_harness/ so log is packaged inside zip
    scan_env = build_secret_scan_env()
    pre_scan_log = ROOT / "reports/ag05_evidence/AG05_batch1_preupload_scan.txt"
    cmd_pre = [
        sys.executable,
        str(ROOT / "tools/scan_secrets.py"),
        "--require-all-env",
        "--target", str(ROOT / "reports/ag05_evidence"),
        "--target", str(ROOT / "reports/offline"),
        "--target", str(ROOT / "tools"),
        "--target", str(ROOT / "tests/offline_harness"),
    ]
    for p in sorted((ROOT / "reports").glob("AG05_*")) + sorted((ROOT / "reports").glob("AG06_*")):
        cmd_pre.extend(["--target", str(p)])
    cmd_pre.extend(["--out", str(pre_scan_log)])
    res_pre = subprocess.run(cmd_pre, env=scan_env, capture_output=True, text=True)
    if res_pre.returncode != 0:
        sys.stderr.write(res_pre.stdout + "\n" + res_pre.stderr)
        raise SystemExit("ABORT: Pre-upload secret scan failed!")
    print(f"[2/5] Pre-upload secret scan PASSED (0 hits) -> {pre_scan_log.relative_to(ROOT)}")

    # 3. Validate every row of AG05_自检表_批1.csv AND rebuilt AG04 table in AG05_N15_工单04整改.md
    all_pack_rels = collect_all_pack_files()
    pack_set = set(all_pack_rels)
    verdict_counts: dict[str, int] = {}
    for item_id, req, cite, verdict, note in SELF_CHECK_ROWS:
        if verdict not in VALID_VERDICTS:
            raise ValueError(f"[{item_id}] Invalid verdict '{verdict}' (must be in {VALID_VERDICTS})")
        verdict_counts[verdict] = verdict_counts.get(verdict, 0) + 1
        validate_citation_field(cite, pack_set, f"AG05_自检表_批1:{item_id}")

    # Mandatory N0.B sanity checks: not all "通过", and N3.1 / N3.2 / N11.2 must be "不能"
    by_id = {r[0]: r[3] for r in SELF_CHECK_ROWS}
    for must_cannot in ("N3.1", "N3.2", "N11.2"):
        assert by_id[must_cannot] == "不能", f"{must_cannot} must be '不能' per N0.B!"
    assert by_id["N15.2-BILE往返"] == "未查实", "BILE round-trip must be '未查实' in Batch 1!"

    # Also validate all 18 rows of rebuilt AG04 N12.4 table inside AG05_N15_工单04整改.md!
    n15_md = (ROOT / "reports/AG05_N15_工单04整改.md").read_text(encoding="utf-8")
    ag04_rows_checked = 0
    for ln in n15_md.splitlines():
        if ln.startswith("| `AG04-N1."):
            cols = [c.strip() for c in ln.strip("|").split("|")]
            ag_id = cols[0].strip("`")
            ag_cite = cols[2].replace("`", "")
            ag_verdict = cols[3].replace("*", "").strip()
            if ag_verdict not in VALID_VERDICTS:
                raise ValueError(f"[N15.2 {ag_id}] Invalid verdict '{ag_verdict}'")
            validate_citation_field(ag_cite, pack_set, f"AG05_N15_rebuilt:{ag_id}")
            ag04_rows_checked += 1
    assert ag04_rows_checked == 18, f"Expected 18 rebuilt AG04 rows, got {ag04_rows_checked}"
    print(f"[3/5] Citation & N0.B gate PASSED across {len(SELF_CHECK_ROWS)} Batch-1 rows + {ag04_rows_checked} rebuilt AG04 rows! Verdict distribution: {verdict_counts}")

    # 4. Build SHA256SUMS.txt inside zip & package build/dist/ANANKE_AG_05_批1_补查包.zip
    dist_dir = ROOT / "build/dist"
    dist_dir.mkdir(parents=True, exist_ok=True)
    zip_path = dist_dir / "ANANKE_AG_05_批1_补查包.zip"

    sha_lines: list[str] = []
    for rel in all_pack_rels:
        digest = hashlib.sha256((ROOT / rel).read_bytes()).hexdigest()
        sha_lines.append(f"{digest}  {rel}")
    inner_sha256_bytes = ("\n".join(sha_lines) + "\n").encode("utf-8")

    with zipfile.ZipFile(zip_path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        for rel in all_pack_rels:
            zf.write(ROOT / rel, arcname=rel)
        zf.writestr("SHA256SUMS.txt", inner_sha256_bytes)

    zip_sha256 = hashlib.sha256(zip_path.read_bytes()).hexdigest()
    zip_size = zip_path.stat().st_size
    dist_sha_path = dist_dir / "AG05_批1_SHA256SUMS.txt"
    dist_sha_std_path = dist_dir / "SHA256SUMS.txt"
    release_sha_content = f"{zip_sha256}  ANANKE_AG_05_批1_补查包.zip\n"
    dist_sha_path.write_text(release_sha_content, encoding="utf-8")
    dist_sha_std_path.write_text(release_sha_content, encoding="utf-8")
    print(f"[4/5] Built {zip_path.relative_to(ROOT)} ({zip_size} B, {len(all_pack_rels)+1} entries, sha256={zip_sha256})")

    # 5. Final recursive secret & key-file scan on the built zip archive itself!
    res_zip = subprocess.run(
        [
            sys.executable,
            str(ROOT / "tools/scan_secrets.py"),
            "--require-all-env",
            "--target", str(zip_path),
            "--target", str(dist_sha_std_path),
        ],
        env=scan_env,
        capture_output=True,
        text=True,
    )
    if res_zip.returncode != 0:
        sys.stderr.write(res_zip.stdout + "\n" + res_zip.stderr)
        raise SystemExit("ABORT: Final zip archive secret scan failed!")
    print("[5/5] Final recursive archive scan on ANANKE_AG_05_批1_补查包.zip PASSED (0 key hits, 0 password hits)!")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
