#!/usr/bin/env python3
"""AG09 Master Self-Check, Clean-Dir Standalone Reproduction (N1.9), Full-Package N0.2 Gate (N1.2),
Pages SHA-256 Sync & Verification (N1.10.2), Package Sealer, and Final-Zip Secret Scan (N1.10.1).

Rules enforced:
1. Three .so patches untouched: single MD5s 31d1f7e0..., c9bfcc40..., f7c98fc1...; combined e4b1faa6f1215d165d278937d85bb929.
2. All 4-tuple disassembly lines across the entire final zip verified by tools/check_n02_evidence.py with mismatch count == 0.
3. All citations in AG09_自检表.csv and packaged markdown/CSV files exist in package, in-bounds, and non-whole-file.
4. Zero banned substrings ('100%', '完全', '彻底', '零风险', 'PT_LOAD#'); conclusions strictly in {'通过','不能','未查实','待手机测'}.
5. Clean-directory standalone reproduction (/tmp/ag09_clean_repro) with ONLY vendor/engine_baseline_12.9 + stock APK.
6. Pages docs/phase0/** synced byte-for-byte with packaged counterparts (mismatch count == 0).
7. Secret scan executed directly on the EXACT FINAL build/dist/ANANKE_AG_09_Rework.zip -> build/dist/AG09_final_zip_secret_scan.log.
"""
from __future__ import annotations

import csv
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path(__file__).resolve().parents[1]
VAULT_PATH = Path("/home/antigravity/.android/.ananke_vault.json")

ALLOWED_CONCLUSIONS = {"通过", "不能", "未查实", "待手机测"}
BANNED_SUBSTRINGS = ("100%", "完全", "彻底", "零风险", "PT_LOAD#")

EXPECTED_MD5 = {
    "vendor/engine_baseline_12.9/so/libeuropean-war-6w.so": "4e44472909398fe43dc3e78858adcd5a",
    "vendor/engine_baseline_12.9/so/libgreenbox.so": "a4d433f6c08235c8616e95a50129ce55",
    "build/ag08_so/single_01/libeuropean-war-6w.so": "31d1f7e026af5274aa3b20465a85ff76",
    "build/ag08_so/single_02/libeuropean-war-6w.so": "c9bfcc407891f3bc06059328481b8fc3",
    "build/ag08_so/single_03/libeuropean-war-6w.so": "f7c98fc1ba42b0b96949ad5ed74e70d2",
    "build/ag08_so/combined_123/libeuropean-war-6w.so": "e4b1faa6f1215d165d278937d85bb929",
}

EXCLUDE_REPORTS = {
    "reports/AG05_自检表_批1.csv",
    "reports/AG05_N11_需要so钩子.md",
    "reports/AG05_N2_桩函数依据表.csv",
    "reports/AG05_N3_2_回合结束钩子.md",
    "reports/AG08_N11_钩子审批单.md",
    "reports/AG08_N1_8_layout覆盖路径.md",
    "reports/AG08_N1_9_全解锁测试存档说明.md",
    "reports/AG08_自检表.csv",
    "reports/ag08_evidence/N1_7_assembled_cave_listing.txt",
    "reports/ag08_evidence/N0_6_secret_scan_ag08_zip.log",
    "reports/offline/AG08_N1_7_unicorn_menu_hook.log",
}


def md5_file(p: Path) -> str:
    return hashlib.md5(p.read_bytes()).hexdigest()


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def line_count(p: Path) -> int:
    return len(p.read_text(encoding="utf-8", errors="replace").splitlines())


def verify_untouched_so_md5s() -> None:
    for rel, exp in EXPECTED_MD5.items():
        p = ROOT / rel
        if not p.is_file():
            raise FileNotFoundError(f"Missing expected .so binary: {p}")
        got = md5_file(p)
        if got != exp:
            raise RuntimeError(f"MD5 mismatch on {rel}: expected {exp}, got {got}")
    print("[Gate 0 PASS] Stock and 3-patch .so MD5s verified untouched.")


def build_selfcheck_rows() -> list[tuple[str, str, str, str, str]]:
    return [
        (
            "N1.1",
            "删除脚本口令默认值并全仓改用环境变量传参（keytool -storepass:env 与 apksigner --ks-pass env:）",
            "reports/AG05_N1_安全整改.md:35-49; reports/AG05_N1_script.diff:12-68",
            "通过",
            "已删除口令默认值与命令行明文口令参数，统一通过环境变量读取",
        ),
        (
            "N1.2",
            "用新旧全部口令与密钥魔数扫描工作树、Git 全历史、全部 Release 嵌套包、Pages 与本机目录",
            "reports/ag05_evidence/N1_scan_before.txt:2-38; reports/ag05_evidence/N1_scan_after.txt:3-9",
            "通过",
            "整改后扫描 8429 个文件与历史对象、15 个归档包，口令与私钥命中数均为 0",
        ),
        (
            "N1.3",
            "重写 Git 历史清除旧口令与历史密钥文件，输出旧→新提交对应表及带采集时刻与当时 HEAD 哈希的 git rev-list 输出",
            "reports/ag05_evidence/N1_commit_map.csv:2-9; reports/ag05_evidence/N1_git_rewrite_summary.txt:3-20; reports/ag09_evidence/N1_8_git_rev_list.txt:2-19",
            "通过",
            "按工单 09 N1.8.1 补齐采集时刻与当时 HEAD 哈希快照（采集时 main 共 11 个提交，HEAD e7514a6）；仓外镜像备份已销毁",
        ),
        (
            "N1.4",
            "替换含旧脚本或密钥的 Release 附件并对齐全部 Release 的 SHA256SUMS.txt，草拟 GitHub Support 清缓存申请（不自行发出）",
            "reports/ag08_evidence/N1_2_release_assets_json.txt:2-14; reports/ag08_evidence/N1_2_all_sha256sums_fulltext.txt:2-20; reports/ag08_evidence/N1_2_download_verify_results.txt:4-40; reports/AG06_N4_GitHub_Support申请.md:7-48",
            "通过",
            "全部既有 Release 的 SHA256SUMS.txt 与实际资产名逐字一致，逐个下载校验均为一致；Support 申请仅存草稿未发出",
        ),
        (
            "N1.5",
            "轮换开发签名库口令并保持证书 SHA-256 等于 bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729",
            "reports/ag05_evidence/N1_roundtrip_apksigner_after_rotation.txt:12-34; reports/AG05_N1_安全整改.md:62-78",
            "通过",
            "新口令仅存仓库外 0600 秘密存储；轮换后重签往返 APK 的证书 SHA-256 保持一致",
        ),
        (
            "N1.6",
            "建立交付前自动化扫描工具 tools/scan_secrets.py 并对最终上传 zip 执行自扫（记录最终 zip 的字节数与 SHA-256，命中为 0）",
            "tools/scan_secrets.py:27-125; tools/scan_secrets.py:379-400; reports/ag09_evidence/N1_10_preseal_pkg_secret_scan.log:2-18",
            "通过",
            "封包后另对最终上传的 ANANKE_AG_09_Rework.zip 实扫输出 Release 同名资产 AG09_final_zip_secret_scan.log（字节数与 SHA-256 与 Release 资产一致，命中为 0）",
        ),
        (
            "AG06-AG07",
            "按工单 06 与工单 07 方案 A 完成密钥清理、p12 随机口令迁移及 Installer 1.0.0-alpha3 (versionCode 10004) 覆盖旧 10003 模拟验证",
            "reports/AG06_安全处置.md:41-74; reports/AG06_N2_p12迁移口令.md:15-58; reports/ag08_evidence/AG07_offline_upgrade_verify.log:3-35; reports/ag09_evidence/N1_8_git_rev_list.txt:2-19",
            "通过",
            "重建安装包为 versionName 1.0.0-alpha3、versionCode 10004（旧 alpha3 为 10003），apksigner 为 v1=false,v2=true,v3=true；本次在 JVM 模拟数据目录，未调用 PackageManager",
        ),
        (
            "N2.1",
            "原版 12.9 与往返 APK 签名证书、包名、versionCode 对比及共存性离线核查",
            "reports/AG05_N2_安装说明.md:16-62; reports/ag05_evidence/N2_1_manifest_and_certs_compare.txt:3-62",
            "通过",
            "同包名因签名证书不同不能直接覆盖原版，须先备份存档再卸载原版安装",
        ),
        (
            "N2.1-手机备份",
            "无 root 手机端卸载原版前通过游戏内本地存档导出/导入恢复存档及 10003->10004 覆盖保留验证",
            "reports/AG05_N2_安装说明.md:63-90; reports/AG09_N1_7_全解锁测试存档说明.md:25-44",
            "待手机测",
            "已按工单 09 N1.7 写明具体 Release 安装包文件名与手机操作步骤，列入手机验证说明第 1 项",
        ),
        (
            "N2.2",
            "按工单 08 N1.3 四分类与新增 3 列（偏差说明、N0.2 so 证据、gs_greenbox 行号）重标全部 103 个桩函数依据表",
            "reports/AG08_N2_桩函数依据表.csv:2-104; reports/offline/AG08_N2_stubs_stats.txt:3-18",
            "通过",
            "按工单 09 N1.8.1 引用 CSV 全部数据行 2-104；一致 45 / 有偏差 31 / 简化 27 / 推断 0，合计 103",
        ),
        (
            "N2.3",
            "按工单 08 N1.4 用 ew 0x0179c000 N0.2 反汇编奇偶列推导及 Unicorn 实跑原版构建器喂 3 张 12.9 真实地图逐格比对六方向表",
            "reports/AG08_N1_4_六方向补证.md:11-66; reports/ag08_evidence/N1_4_179c000_disasm.txt:5-86; reports/offline/AG08_N1_4_unicorn_hex_dir.log:8-56",
            "通过",
            "Unicorn 实跑 ew 0x0179c000 核验 3 张真实地图共 10918 格（65508 个邻格槽位），与离线方向表不一致数为 0",
        ),
        (
            "N3.1",
            "脚本枚举 Lua_ChargeArmyGeneral 全部魔数与 op，核查是否存在现成的单位换格/位移/传送 op",
            "reports/AG05_N3_1_位移命令总线.md:11-65; reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt:10-210",
            "不能",
            "全链 8 个魔数与默认分支共 73 个 op 均不能位移既有存活单位，作为实施 N5 SwapArea so 补丁①的依据",
        ),
        (
            "N3.2",
            "原生 CCountry::TurnEnd (ew 0x00204714) 在 0x01e9d108 领土循环结束后是否存在 Lua 回调，及不补扫能否覆盖非本国格单位",
            "reports/AG08_N3_2_补扫方案.md:13-33; reports/ag08_evidence/N1_5_turnend_disasm.txt:5-73",
            "不能",
            "原生循环结束后直达 ret 无任何 Lua 回调，且 0x01e9d108 仅遍历 [area+0x120]==country 领土格，会漏掉站在外国格或盟友格的本方单位",
        ),
        (
            "N3.2-补扫方案",
            "按工单 08 N1.5 给出替代触发点、全图 [map+0x1e0]->[+0x28..+0x30] 未移动异国/盟友格单位遍历、ew 0x06f17bc8 门控退化及 Unicorn 跑 0x01e9d108 叠加补扫 7 用例",
            "reports/AG08_N3_2_补扫方案.md:34-103; reports/ag08_evidence/N1_5_turnend_disasm.txt:241-390; reports/offline/AG08_N1_5_unicorn_turnend.log:6-40",
            "通过",
            "Unicorn 跑原版 0x01e9d108 叠加 Lua 全图格向量补扫（在所属国 TurnEnd 结算）7/7 用例通过；按 N0.A 第 2 条仅交方案不实现追击",
        ),
        (
            "N3.3",
            "放开 EW6_MovementTracked79 (ew 0x06f17bc8) 对 op 73/77、TRAP_MOVED、Refuge40、存档体积与原版回归验证",
            "reports/AG05_N3_3_移动门控副作用.md:10-39; reports/offline/AG05_N3_3_movement_gate_regression.txt:3-48",
            "通过",
            "纯 Lua 可放开；op 73/77 与 Refuge40 回归输出一致，1000 单位全移动场景存档增量约 30–137 KB",
        ),
        (
            "N3.4",
            "查清 gs_greenbox.lua 等模块原生读取硬上限并验证 ANANKE88_config.lua 自动内联与源文件逐字节一致",
            "reports/AG05_N3_4_配置表内联与上限.md:11-48; reports/offline/AG05_N3_4_inline_verify.txt:3-20",
            "通过",
            "gs_greenbox.lua 原生上限 4 MiB（余量 3.42 MiB），内联后反向抽取与源文件 SHA-256 一致",
        ),
        (
            "N3.5",
            "查清对白 Id 全链路存储宽度与格式串上限，核实 7 位对白 Id 2800101–2804809 能否直接使用",
            "reports/AG05_N3_5_七位对白Id.md:19-26; reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt:1145-1290",
            "通过",
            "XML、红黑树键、.btl +0x24 与 dialogue_%d (32B 缓冲) 均为有符号 32 位整数（上限 2147483647），可直接使用",
        ),
        (
            "N3.6",
            "在撤离方回合结束钩子中以敌方追击者为攻方调用 op 20 能否通过 ew 0x06f100fc..0x06f10118 一致性检查",
            "reports/AG05_N3_6_op20一致性检查.md:10-44; reports/offline/AG05_N3_6_op20_cases.txt:2-10",
            "通过",
            "仅校验 [[atk_country+0x3e8]+0x150]==[atk_country+0x3e0]，不限当前行动国与撤离距离，5/5 离线用例通过",
        ),
        (
            "N3.7",
            "离线框架验证 26149 城防减伤 distance=0 光环（驻军自身不吃、无驻军空城不生效、野战不生效）",
            "reports/AG05_N3_7_26149城防减伤.md:10-28; reports/offline/AG05_N3_7_26149_aura_cases.txt:2-10",
            "通过",
            "CollectAreas(area,0) 返回 16B 自身格记录，5/5 离线用例通过",
        ),
        (
            "N3.8",
            "查清 Lua_CEntityFightAddRanTextAnim 参数编码、上限、0xAABBGGRR 颜色、回退做法及离线记录桩验证",
            "reports/AG05_N3_8_中文飘字.md:10-37; reports/offline/AG05_N3_8_rantext_cases.txt:2-14; reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt:1395-1560",
            "通过",
            "支持最长 511B UTF-8 与小端 0xAABBGGRR 颜色、上浮 1.60s，pcall + 数字飘字回退离线验证通过",
        ),
        (
            "N3.8-手机显示",
            "战场内中文飘字（「击退」「撞击」「追击」「背击」）真机实际字形渲染与 RGB 颜色视觉核验",
            "reports/AG09_N1_7_全解锁测试存档说明.md:46-71; src/lua/ANANKE88_config.lua:17-20",
            "待手机测",
            "已按工单 09 N1.7 写明 4 个飘字的 RGB 十六进制、中文色名、配置表文件:行号与具体关卡 ID（stage 28014 / conquest 106）及待发布资产名",
        ),
        (
            "N3.9",
            "补齐工单 03 N1 其余证据（op 21 [0x709d1f0] 行为、Lua_EW6ReadModule 10 编号全表、RandomNum 区间）",
            "reports/AG05_N3_补充.md:11-48; reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt:1046-1140",
            "通过",
            "补充项均附包内反汇编文件与精确行号",
        ),
        (
            "N5.3-N1.6",
            "按工单 08 N1.6 完成 SwapArea 方案 A/B 的 TBI(0xB4) 与 MTE(bit 59:56) 分析、清位前 x1 追踪、非 0x348800 指针 API 清单与 Unicorn 验证",
            "reports/AG08_N5_指针标记分析.md:15-147; reports/ag08_evidence/N1_6_swaparea_ptr_tag_disasm.txt:53-150; reports/offline/AG08_Patch01_unicorn_verify.log:8-31",
            "通过",
            "查明清 bit 56 前未发现 x1 比较/解引用/落盘，枚举 32 处非 0x348800 指针入口；代码洞位于 vaddr 0x08180000..0x0819ec4d 的 RX 段内，T1..T6 通过",
        ),
        (
            "N6.3",
            "核查 0x003cfe68 与 0x003cff2c 地图层绘制函数能否复用及朝向箭头/背后 3 格高亮钩子插入点与坐标换算来源",
            "reports/AG05_N6_覆层复用.md:15-98; reports/ag05_evidence/N6_3_ecsprite_and_map_overlay_disasm.txt:4-195",
            "通过",
            "查实为 ecSprite::SetZ / Render / RenderEx (0x003d002c)，能复用；插入点为 CEMap::Render ew 0x001b9694",
        ),
        (
            "N7.2",
            "核查村镇簇 TownVisual 风格号来源、硬限与两处 1..5 钳位、128->512 堆缓冲区无越界证明、2048x2048 纹理要求及建造图标回退",
            "reports/AG05_N7_补查.md:11-102; reports/ag05_evidence/N7_2_town_visual_capacity_and_style_disasm.txt:91-310",
            "通过",
            "确认堆分配 operator new(count*56) 无 128 固定数组越界，同时定位 vaddr 0x081c47e0（位于 vaddr 0x081b0000 起的 RX 段内）第二处风格钳位",
        ),
        (
            "N11.2",
            "逐项证明主菜单 14 套循环视频（路线 A）能否在不改 libeuropean-war-6w.so 前提下实现",
            "reports/AG05_N11_不改so可行性.md:12-108; reports/offline/AG05_N11_blend_mad_report.txt:7-32; reports/offline/AG05_N11_title_overlay_report.txt:4-20",
            "不能",
            "静音或子面板进出无法靠 begin.mp3 判定，且 CGOverlay 改写清屏 Alpha、非分离混合按钮区 MAD=37.994/255",
        ),
        (
            "N11.2-低端机功耗",
            "14 套 H.264 主菜单循环视频在真机与低端机上的硬解回绕平顺度、内存与 CPU 功耗表现",
            "reports/AG05_N11_不改so可行性.md:90-102",
            "待手机测",
            "离线已按帧缓冲公式给出 10.55 MiB 解码缓冲估算，实机硬解表现待 N11 钩子获批实装后上手机验证",
        ),
        (
            "N11.4-N1.7",
            "按工单 09 N1.1 第二次重做主菜单钩子审批单（.rela.plt 真实 GOT、0x1dd424+[x19+0x188]/[x19+0x108] 主菜单判定链、虚表槽与 JNI 辅助入口、720B 实编清单及仅桩外部导入的 Unicorn 验证）",
            "reports/AG09_N11_钩子审批单.md:15-178; so_patch/n11_menu_hook_proposal.S:18-268; reports/ag09_evidence/N1_1_n11_assembled_cave_listing.txt:6-169; reports/ag09_evidence/N1_1_readelf_relocs.txt:2-10; reports/offline/AG09_N1_1_unicorn_menu_hook.log:4-38",
            "通过",
            "原 14 处失真字节已按原版 .so 实字节重推；代码洞实编 720B（640B 机器码 + 80B 字符串），Unicorn 实跑原版判定链函数本体（仅桩 19 个外部导入符号）9/9 路径通过；仅交审批单未改 .so",
        ),
        (
            "N12.2",
            "查实运行时 Language 写入来源与取值集合、简体中文实载标题贴图地址证据、加载页复用及 4 原版文件规格",
            "reports/AG05_N12_标题加载.md:14-60; reports/ag05_evidence/N12_2_language_and_title_disasm.txt:10-185",
            "通过",
            "ew 0x001dcd38 证实简中写入 tw，主菜单与加载页 (scale=0.5) 均加载 assets/image/tex_title_hd_tw.png (763x351)",
        ),
        (
            "N13.2",
            "原版 44 动态头像四魔数总表、引擎分支、CMP03/04/IDX04 结构、22 个 EW7MESH1 往返 MD5 一致、两份 JSON 差异与静图降级",
            "reports/AG05_N13_格式补查.md:16-228; reports/offline/AG05_N13_mesh1_roundtrip.txt:7-29; reports/ag05_evidence/N13_2_44_mesh_inventory.csv:2-45",
            "通过",
            "22/22 原版 EW7MESH1 解析后重序列化 MD5 一致，选用 EW7MESH1 路线推进三人试点",
        ),
        (
            "N14.1",
            "查实战役横幅 %s 目录来源地址、201–212 落盘与 webp/png 回退顺序、条数无上限依据及全屏剧情页探测机制",
            "reports/AG05_N14_横幅补查.md:11-86; reports/ag05_evidence/N14_1_campaign_banner_disasm.txt:12-260",
            "通过",
            "传统弹窗 %s='bgs' 优先探 .webp；全屏剧情页 0x0176ca20 直调 ecFile::Open 按字面探 .png",
        ),
        (
            "N15.1",
            "从 12.9 原版 APK 重新解封全部 layout.xml 记录 SHA-256，说明 +3036 元素来源并用 7ee9ac3b 重做布局对比表",
            "reports/AG05_N15_工单04整改.md:15-68; reports/ag05_evidence/N15_1_layout_diff_report.txt:10-120",
            "通过",
            "两份文件均出自原版 APK（根层 23aa9790 含 12.9 新增 inv126_board/lc_cover_panel），16 个核心控件几何一致",
        ),
        (
            "N15.2",
            "清查纠偏工单 04 中无证据绝对化表述，并按 N0.B 规则与包内证据文件:行号重做工单 04 的 18 行自检表",
            "reports/AG05_N15_工单04整改.md:69-112; reports/ag05_evidence/N15_2_ag04_supplements_disasm.txt:5-140",
            "通过",
            "均已替换为精确分子/分母或往返校验实证，0 处包外 vendor/ 引用",
        ),
        (
            "N15.2-BILE往返",
            "原版全部 soldier_*.bin 兵种 BILE v4（6 块、24fps）解析 → 重新序列化往返 MD5 一致性验证",
            "reports/AG05_N15_工单04整改.md:75-78; reports/ag05_evidence/N15_2_ag04_supplements_disasm.txt:585-655",
            "未查实",
            "批 1 仅定位读写函数尚未跑全量 soldier_*.bin 往返 MD5，按 N0.3/N0.4 如实记为未查实",
        ),
        (
            "N15-N1.8",
            "按工单 09 N1.6 补全 APK 内全部 4 份 layout.xml（含 assets/assets/layout.xml 7ee9ac3b…）查找顺序与覆盖路径，勘误不存在的 data/layout.xml",
            "reports/AG09_N1_6_layout覆盖路径.md:7-65; reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt:5-150",
            "通过",
            "原版 APK 内无 assets/data/layout.xml；7ee9ac3b… 实为双层嵌套的 assets/assets/layout.xml（传给 AAssetManager 需为 assets/layout.xml，全二进制 0 引用不会被加载）；0x06f0cc10 先探 data/ui/layout.xml（不存在）后回退打开根层 assets/layout.xml（23aa9790…）",
        ),
        (
            "SO-PATCH-01",
            "按工单 09 N1.3 补齐击退真 Lua 模块（lua5.3 桥接补丁① Unicorn 实跑 L1..L18 含朝向/撞击与 0x348800 指针门禁反例）及 0x0817c2d8 提交块 +0x120/+0xe8 副作用四段式证明",
            "so_patch/ANANKE88_SOPATCH_01.md:7-95; src/lua/ananke88_knockback.lua:80-142; src/lua/ananke88_knockback.lua:206-392; reports/offline/AG09_N1_3_lua53_unicorn.log:6-152; reports/AG09_N1_3_提交块0x120副作用分析.md:14-120; reports/offline/N5_case01.txt:4-19; reports/offline/N5_case19.txt:4-19",
            "通过",
            "单补丁 MD5 31d1f7e026af5274aa3b20465a85ff76 未改动；lua5.3 实跑 20 例（含 3 组非 0x348800 指针拒绝反例）均通过；证实 +0x120 在无建筑野外空格离格清零与原版模式 3 及普通移动一致，省份与建筑归属不丢",
        ),
        (
            "SO-PATCH-02",
            "按工单 09 N1.4 随包交付 houses 2048 占位校准图集与 TownVisualSettings_188.json 校验值、补充 1024 图集防混发打包拦截门禁并展开 replaced=4 明细",
            "so_patch/ANANKE88_SOPATCH_02.md:19-82; assets_patch02/CHECKSUMS.md:4-10; tests/offline_harness/pack_129_roundtrip_apk.py:199-227; reports/ag08_evidence/N1_10_gidx_and_apk_resign.txt:6-34; reports/offline/AG08_Patch02_unicorn_verify.log:5-25",
            "通过",
            "单补丁 MD5 c9bfcc407891f3bc06059328481b8fc3 未改动；校准图集与 188 条 JSON 已入包，pack_129_roundtrip_apk.py 已加 2048px 配对强拦截，replaced=4 四项前后 MD5 与 gidx 条目已展开",
        ),
        (
            "SO-PATCH-03",
            "按工单 09 N1.5 补齐 [CLayerOutline+0x70] boundary_inner.png 来源与原版每帧重设 Z/Color 四段式证明、Lua 写 FACE 接口证明及 1200 例非空帧跨帧回归",
            "so_patch/ANANKE88_SOPATCH_03.md:20-92; reports/ag09_evidence/N1_5_sprite_and_lua_write_disasm.txt:5-182; src/lua/ananke88_facing_overlay.lua:27-105; reports/offline/AG09_N1_5_nonempty_1000_unicorn.log:6-29; reports/offline/AG08_Patch03_unicorn_verify.log:6-23",
            "通过",
            "单补丁 MD5 f7c98fc1ba42b0b96949ad5ed74e70d2 未改动；证实原版 DrawWedge (0x001e3090) 每次调 RenderTri 前均重写顶点 Z=0 与国界 RGBA；1200 例非空帧（7726 次覆层绘制 + 21086 次下一帧原版 RenderTri 比对）参数不一致数为 0",
        ),
        (
            "N1.10-基线与重签",
            "交付叠加版 so (①+②+③) 全文件差异边界校验、51 项基线逐项校验值表与 md5sum -c 原始输出（其余 50 项不变）、展开 replaced=4 的 gidx 验签与 APK 重签校验",
            "reports/AG08_N1_10_51项基线校验表.csv:2-47; reports/AG08_N1_10_51项基线校验表.csv:49-52; reports/ag08_evidence/N1_10_md5sum_c_raw.txt:1-46; reports/ag08_evidence/N1_10_md5sum_c_raw.txt:48-51; reports/ag08_evidence/N1_10_so_md5_and_revert_verify.txt:2-26; reports/ag08_evidence/N1_10_gidx_and_apk_resign.txt:6-58",
            "通过",
            "按工单 09 N1.8.1 引用 md5sum -c 全部 50 个未改动项行段（1-46 与 48-51）；叠加版 MD5 e4b1faa6f1215d165d278937d85bb929 未变，replaced=4 四项前后 MD5 与 gidx 条目已全量展开",
        ),
        (
            "N1.9-真机五项",
            "按工单 09 N1.7 改写手机可直接照做的全解锁测试存档说明（逐项写明安装包与存档资产名、4 飘字 RGB 与色名及配置行号、4 组朝向开关测试包文件名及具体剧本/关卡 ID）",
            "reports/AG09_N1_7_全解锁测试存档说明.md:10-128; src/lua/ANANKE88_config.lua:17-20",
            "待手机测",
            "第 2–5 项已标明等含补丁①②③的版本发布后测及对应资产文件名，全部关卡与征服均写具体 ID/剧本名与手机点击路径",
        ),
        (
            "AG09-N1.2-四段式全包核对",
            "用 tools/check_n02_evidence.py 扫描全包全部文本文件中的四段式反汇编证据（vaddr->file_off、原版/补丁后 4 字节、Capstone 反汇编及设计清单汇编产物比对）",
            "tools/check_n02_evidence.py:44-165; reports/ag09_evidence/N1_2_check_n02_evidence.log:2-30",
            "通过",
            "全包扫描四段式证据与补丁前后对照行（含 N11 设计清单独立比对），不符条数为 0",
        ),
        (
            "AG09-N1.9-干净目录独立复现",
            "随包交付 tools/unseal_ew6grd1.py 与 tests/offline_harness/，在仅额外放入 vendor/engine_baseline_12.9 与原版 APK 的干净目录解压重跑全部 Unicorn 与离线脚本",
            "tools/unseal_ew6grd1.py:60-114; tests/offline_harness/ew6_offline_env.lua:24-118; reports/ag09_evidence/N1_9_clean_dir_repro.log:2-45",
            "通过",
            "日志开头写明干净复现目录及 Python、capstone、unicorn、lua5.3 版本，14 步离线与 Unicorn 脚本全部独立运行通过",
        ),
        (
            "AG09-N1.10-Pages同步对比",
            "同步 Pages (docs/phase0/**) 全部文档与包内同名文件版本，输出逐文件 SHA-256 对比表并确保不一致条数为 0",
            "reports/ag09_evidence/N1_10_pages_vs_pkg_sha256.txt:2-55",
            "通过",
            "docs/phase0/ag05/AG06_安全处置.md 等历史滞后文件已与包内版本同步，Pages 与包内同名文档 SHA-256 不一致条数为 0",
        ),
    ]


def collect_base_package_files() -> list[Path]:
    explicit_rel = [
        "CHANGES.md",
        "KEYS.md",
        # so_patch
        "so_patch/ANANKE88_SOPATCH_01.md",
        "so_patch/ANANKE88_SOPATCH_02.md",
        "so_patch/ANANKE88_SOPATCH_03.md",
        "so_patch/patch_common.py",
        "so_patch/patch_01.py",
        "so_patch/patch_02.py",
        "so_patch/patch_03.py",
        "so_patch/revert_01.py",
        "so_patch/revert_02.py",
        "so_patch/revert_03.py",
        "so_patch/n11_menu_hook_proposal.S",
        "so_patch/n11_menu_hook_cave.bin",
        # src/lua (N1.3 & N1.5)
        "src/lua/ANANKE88_config.lua",
        "src/lua/ananke88_knockback.lua",
        "src/lua/ananke88_facing_overlay.lua",
        # assets_patch02 (N1.4)
        "assets_patch02/CHECKSUMS.md",
        "assets_patch02/houses_2048_placeholder_calibration.png",
        "assets_patch02/TownVisualSettings_188.json",
        # lists
        "lists/knockback_units.csv",
        "lists/large_units.csv",
        "lists/pursuit_units.csv",
        # tests/offline_harness (N1.9.1)
        "tests/offline_harness/ew6_offline_env.lua",
        "tests/offline_harness/pack_129_roundtrip_apk.py",
        "tests/offline_harness/run_ag05_n3_offline_tests.lua",
        "tests/offline_harness/run_n1_compile_check.lua",
        "tests/offline_harness/verify_129_roundtrip.py",
        # tools (N1.2, N1.3, N1.5, N1.9.1, N1.10)
        "tools/unseal_ew6grd1.py",
        "tools/unicorn_ew6_helper.py",
        "tools/check_n02_evidence.py",
        "tools/scan_secrets.py",
        "tools/build_ag09_n1_1_n11.py",
        "tools/run_ag09_n1_3_lua_worker.lua",
        "tools/unicorn_ag08_n1_4_hex_dir.py",
        "tools/unicorn_ag08_n1_5_turnend.py",
        "tools/unicorn_ag08_patch01_swaparea.py",
        "tools/unicorn_ag08_patch02_townvisual.py",
        "tools/unicorn_ag08_patch03_overlay.py",
        "tools/unicorn_ag09_n1_5_overlay_nonempty.py",
        "tools/generate_ag09_disasm_reports.py",
        "tools/build_ag08_n1_3_stubs_table.py",
        "tools/build_ag08_n1_10_deliverables.py",
        "tools/fix_and_verify_release_sha256sums.py",
        "tools/audit_129_layout_xml.py",
        "tools/verify_129_mesh1_roundtrip.py",
        "tools/inline_ananke88_config.py",
        "tools/generate_ag05_n3_n5_evidence.py",
        "tools/apply_ag09_n1_8_hygiene.py",
        "tools/build_ag09_selfcheck_and_pack.py",
    ]
    files: set[Path] = {ROOT / r for r in explicit_rel}

    # Add all active AG05 / AG06 / AG08 / AG09 reports
    for pat in ("reports/AG05_*", "reports/AG06_*", "reports/AG08_*", "reports/AG09_*"):
        for p in sorted(ROOT.glob(pat)):
            if p.is_file() and p.relative_to(ROOT).as_posix() not in EXCLUDE_REPORTS:
                files.add(p)

    # Add all ag05_evidence, active ag08_evidence, and ag09_evidence
    for pat in ("reports/ag05_evidence/*", "reports/ag08_evidence/*", "reports/ag09_evidence/*"):
        for p in sorted(ROOT.glob(pat)):
            if p.is_file() and p.relative_to(ROOT).as_posix() not in EXCLUDE_REPORTS:
                files.add(p)

    # Add all offline logs/cases + composite PNGs (skip 14 individual multi-MB raw set01..14 frames while keeping 14sets_grid.png)
    for p in sorted((ROOT / "reports/offline").glob("*")):
        if not p.is_file():
            continue
        rel = p.relative_to(ROOT).as_posix()
        if rel in EXCLUDE_REPORTS:
            continue
        if re.match(r"^AG05_N11_title_overlay_set\d+\.png$", p.name):
            continue
        files.add(p)

    return sorted(files, key=lambda p: p.relative_to(ROOT).as_posix())


def run_clean_dir_repro(seed_files: list[Path], out_log: Path) -> None:
    """N1.9.2: Unpack packaged files into clean /tmp/ag09_clean_repro, link ONLY
    vendor/engine_baseline_12.9 and vendor/stock/ttzl12.9_stock.apk, and run every
    Unicorn and offline script, recording directory + dependency versions at top.
    """
    clean_dir = Path("/tmp/ag09_clean_repro")
    seed_zip = Path("/tmp/_ag09_repro_seed.zip")
    if clean_dir.exists():
        shutil.rmtree(clean_dir)
    if seed_zip.exists():
        seed_zip.unlink()

    with ZipFile(seed_zip, "w", compression=ZIP_DEFLATED, compresslevel=1) as zf:
        for p in seed_files:
            if p.is_file():
                zf.write(p, p.relative_to(ROOT).as_posix())

    clean_dir.mkdir(parents=True, exist_ok=True)
    with ZipFile(seed_zip, "r") as zf:
        zf.extractall(clean_dir)
    seed_zip.unlink()

    # Link ONLY vendor/engine_baseline_12.9 and vendor/stock/ttzl12.9_stock.apk
    (clean_dir / "vendor/stock").mkdir(parents=True, exist_ok=True)
    os.symlink(ROOT / "vendor/engine_baseline_12.9", clean_dir / "vendor/engine_baseline_12.9")
    os.symlink(ROOT / "vendor/stock/ttzl12.9_stock.apk", clean_dir / "vendor/stock/ttzl12.9_stock.apk")

    import capstone
    import unicorn

    lua_ver = subprocess.check_output(["lua5.3", "-v"], text=True, stderr=subprocess.STDOUT).strip()
    py_ver = sys.version.replace("\n", " ")
    as_ver = subprocess.check_output(["aarch64-linux-gnu-as", "--version"], text=True).splitlines()[0].strip()

    top_entries = sorted(p.name for p in clean_dir.iterdir())
    vendor_entries = [
        "vendor/engine_baseline_12.9 (symlink -> stock 12.9 baseline)",
        "vendor/stock/ttzl12.9_stock.apk (symlink -> stock 12.9 APK)",
    ]

    log_lines = [
        "=== AG09 N1.9 CLEAN-DIRECTORY STANDALONE REPRODUCTION LOG ===",
        f"CleanReproDirectory: {clean_dir}",
        f"TopLevelEntries: {', '.join(top_entries)}",
        f"ExternalInputsMounted: {'; '.join(vendor_entries)}",
        f"PythonVersion: {py_ver}",
        f"CapstoneVersion: {capstone.__version__}",
        f"UnicornVersion: {unicorn.__version__}",
        f"Lua53Version: {lua_ver}",
        f"AArch64BinutilsVersion: {as_ver}",
        "",
    ]

    commands = [
        (
            "01_unseal_ew6grd1_smoke",
            [
                "python3",
                "tools/unseal_ew6grd1.py",
                "--stock",
                "vendor/stock/ttzl12.9_stock.apk",
                "--out",
                "build/clean_unseal_out",
                "--report",
                "build/clean_unseal_report.json",
            ],
        ),
        ("02_lua53_compile_check", ["lua5.3", "tests/offline_harness/run_n1_compile_check.lua"]),
        ("03_lua53_ag05_n3_offline_tests", ["lua5.3", "tests/offline_harness/run_ag05_n3_offline_tests.lua"]),
        ("04_ag09_n1_1_n11_menu_hook_unicorn", ["python3", "tools/build_ag09_n1_1_n11.py"]),
        ("05_ag08_n1_4_hex_dir_unicorn", ["python3", "tools/unicorn_ag08_n1_4_hex_dir.py"]),
        ("06_ag08_n1_5_turnend_unicorn", ["python3", "tools/unicorn_ag08_n1_5_turnend.py"]),
        ("07_build_and_revert_patch01_02_03", [
            "bash",
            "-lc",
            "set -euo pipefail && "
            "python3 so_patch/patch_01.py --out-so build/ag08_so/single_01/libeuropean-war-6w.so && "
            "python3 so_patch/patch_02.py --out-so build/ag08_so/single_02/libeuropean-war-6w.so && "
            "python3 so_patch/patch_03.py --out-so build/ag08_so/single_03/libeuropean-war-6w.so && "
            "python3 so_patch/patch_01.py --out-so build/ag08_so/_c1.so && "
            "python3 so_patch/patch_02.py --in-so build/ag08_so/_c1.so --out-so build/ag08_so/_c12.so && "
            "python3 so_patch/patch_03.py --in-so build/ag08_so/_c12.so --out-so build/ag08_so/combined_123/libeuropean-war-6w.so && "
            "python3 so_patch/revert_01.py build/ag08_so/single_01/libeuropean-war-6w.so build/ag08_so/_rev1.so && "
            "python3 so_patch/revert_02.py build/ag08_so/single_02/libeuropean-war-6w.so build/ag08_so/_rev2.so && "
            "python3 so_patch/revert_03.py build/ag08_so/single_03/libeuropean-war-6w.so build/ag08_so/_rev3.so && "
            "md5sum build/ag08_so/single_01/libeuropean-war-6w.so build/ag08_so/single_02/libeuropean-war-6w.so "
            "build/ag08_so/single_03/libeuropean-war-6w.so build/ag08_so/combined_123/libeuropean-war-6w.so",
        ]),
        ("08_patch01_swaparea_and_lua53_unicorn", ["python3", "tools/unicorn_ag08_patch01_swaparea.py"]),
        ("09_patch02_townvisual_unicorn", ["python3", "tools/unicorn_ag08_patch02_townvisual.py"]),
        ("10_patch03_overlay_unicorn", ["python3", "tools/unicorn_ag08_patch03_overlay.py"]),
        ("11_ag09_n1_5_nonempty_1200_unicorn", ["python3", "tools/unicorn_ag09_n1_5_overlay_nonempty.py"]),
        ("12_verify_129_mesh1_roundtrip", ["python3", "tools/verify_129_mesh1_roundtrip.py"]),
        (
            "13_inline_ananke88_config_verify",
            ["python3", "tools/inline_ananke88_config.py", "--dry-run-verify", "--config", "src/lua/ANANKE88_config.lua"],
        ),
        ("14_check_n02_evidence_clean_dir", ["python3", "tools/check_n02_evidence.py", "--target", "."]),
    ]

    try:
        for step_name, cmd in commands:
            log_lines.append(f"--- [STEP {step_name}] CMD: {' '.join(cmd)} ---")
            proc = subprocess.run(
                cmd,
                cwd=clean_dir,
                text=True,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                check=False,
            )
            # Keep output concise ONLY if huge? N1.9.2 asks for "交付这次运行的完整日志", so include full stdout!
            log_lines.append(f"EXIT_CODE: {proc.returncode}")
            log_lines.extend(proc.stdout.rstrip().splitlines())
            log_lines.append("")
            if proc.returncode != 0:
                out_log.parent.mkdir(parents=True, exist_ok=True)
                out_log.write_text("\n".join(log_lines) + "\n", encoding="utf-8")
                raise RuntimeError(f"Clean-dir repro failed at step {step_name} (see {out_log})")
        log_lines.append("=== ALL 14 CLEAN-DIRECTORY STANDALONE REPRODUCTION STEPS PASSED (EXIT_CODE=0) ===")
    finally:
        if clean_dir.exists():
            shutil.rmtree(clean_dir)

    out_log.parent.mkdir(parents=True, exist_ok=True)
    out_log.write_text("\n".join(log_lines) + "\n", encoding="utf-8")
    print(f"[Gate N1.9 PASS] Clean-dir standalone reproduction completed ({len(log_lines)} lines) -> {out_log.relative_to(ROOT)}")


def run_secret_scan_with_vault(targets: list[Path], out_log: Path | None = None) -> str:
    vault = json.loads(VAULT_PATH.read_text(encoding="utf-8"))
    env = dict(os.environ)
    for k in ("ANANKE_KS_PASS", "ANANKE_OLD_KS_PASS", "ANANKE_OLD_ZIP_PASS", "ANANKE_OLD_P12_PASS"):
        env[k] = vault[k]
    cmd = ["python3", str(ROOT / "tools/scan_secrets.py"), "--require-all-env"]
    for t in targets:
        cmd.extend(["--target", str(t)])
    if out_log is not None:
        cmd.extend(["--out", str(out_log)])
    proc = subprocess.run(cmd, env=env, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=True)
    for k in ("ANANKE_KS_PASS", "ANANKE_OLD_KS_PASS", "ANANKE_OLD_ZIP_PASS", "ANANKE_OLD_P12_PASS"):
        env.pop(k, None)
    del vault
    if "KeyFileHitsCount: 0" not in proc.stdout or "PasswordTotalOccurrences: 0" not in proc.stdout:
        raise RuntimeError(f"Secret scan reported non-zero hits:\n{proc.stdout}")
    return proc.stdout


def sync_pages_and_emit_comparison(stage_dir: Path, out_cmp: Path) -> None:
    """N1.10.2: Sync all same-named files under docs/phase0/** with packaged versions,
    populate docs/phase0/ag09/ with AG09 deliverables, and emit full SHA-256 comparison
    verifying mismatch count == 0.
    """
    # Build map basename -> stage relative path (exclude root SHA256SUMS.txt / PACKAGE_MANIFEST.txt)
    by_basename: dict[str, list[Path]] = {}
    for p in sorted(stage_dir.rglob("*")):
        if p.is_file():
            if p.name in ("SHA256SUMS.txt", "PACKAGE_MANIFEST.txt"):
                continue
            by_basename.setdefault(p.name, []).append(p)

    # 1. Populate docs/phase0/ag09/ with all AG09 key reports, SOPATCH docs, logs, and self-check CSV
    ag09_pages_dir = ROOT / "docs/phase0/ag09"
    if ag09_pages_dir.exists():
        shutil.rmtree(ag09_pages_dir)
    ag09_pages_dir.mkdir(parents=True, exist_ok=True)

    ag09_publish_rels = [
        "CHANGES.md",
        "KEYS.md",
        "assets_patch02/CHECKSUMS.md",
        "so_patch/ANANKE88_SOPATCH_01.md",
        "so_patch/ANANKE88_SOPATCH_02.md",
        "so_patch/ANANKE88_SOPATCH_03.md",
        "so_patch/n11_menu_hook_proposal.S",
        "src/lua/ANANKE88_config.lua",
        "src/lua/ananke88_knockback.lua",
        "src/lua/ananke88_facing_overlay.lua",
        "reports/AG09_自检表.csv",
        "reports/AG09_N11_钩子审批单.md",
        "reports/AG09_N1_3_提交块0x120副作用分析.md",
        "reports/AG09_N1_6_layout覆盖路径.md",
        "reports/AG09_N1_7_全解锁测试存档说明.md",
        "reports/ag09_evidence/N1_1_readelf_relocs.txt",
        "reports/ag09_evidence/N1_1_n11_assembled_cave_listing.txt",
        "reports/ag09_evidence/N1_2_check_n02_evidence.log",
        "reports/ag09_evidence/N1_3_commit_0x120_disasm.txt",
        "reports/ag09_evidence/N1_5_sprite_and_lua_write_disasm.txt",
        "reports/ag09_evidence/N1_6_assets_assets_layout_disasm.txt",
        "reports/ag09_evidence/N1_8_git_rev_list.txt",
        "reports/ag09_evidence/N1_8_stock_lua_excerpts.txt",
        "reports/ag09_evidence/N1_9_clean_dir_repro.log",
        "reports/ag09_evidence/N1_10_preseal_pkg_secret_scan.log",
        "reports/offline/AG09_N1_1_unicorn_menu_hook.log",
        "reports/offline/AG09_N1_3_lua53_unicorn.log",
        "reports/offline/AG09_N1_5_nonempty_1000_unicorn.log",
    ]
    for rel in ag09_publish_rels:
        src = stage_dir / rel
        if not src.is_file():
            raise FileNotFoundError(f"Expected staged file for Pages ag09 missing: {rel}")
        shutil.copyfile(src, ag09_pages_dir / src.name)

    # 2. Sync EVERY existing file under docs/ that shares a basename with any staged package file
    docs_root = ROOT / "docs"
    for dp in sorted(docs_root.rglob("*")):
        if not dp.is_file():
            continue
        if dp.name in ("SHA256SUMS.txt", "PACKAGE_MANIFEST.txt", "index.html", "read.html", "releases.json"):
            continue
        matches = by_basename.get(dp.name)
        if matches:
            if len(matches) > 1:
                # Disambiguate if ever needed; verify all same-basename files in stage have identical content
                shas = {sha256_bytes(m.read_bytes()) for m in matches}
                if len(shas) > 1:
                    raise RuntimeError(f"Ambiguous basename {dp.name} in stage: {[m.as_posix() for m in matches]}")
            shutil.copyfile(matches[0], dp)

    # 3. Scan ALL files under docs/ against same-named files in stage_dir and generate SHA-256 comparison report
    cmp_rows: list[str] = []
    mismatch_count = 0
    compared_count = 0
    for dp in sorted(docs_root.rglob("*")):
        if not dp.is_file():
            continue
        if dp.name in ("SHA256SUMS.txt", "PACKAGE_MANIFEST.txt"):
            continue
        matches = by_basename.get(dp.name)
        if not matches:
            continue
        pkg_p = matches[0]
        d_sha = sha256_bytes(dp.read_bytes())
        p_sha = sha256_bytes(pkg_p.read_bytes())
        status = "MATCH" if d_sha == p_sha else "MISMATCH"
        if status != "MATCH":
            mismatch_count += 1
        compared_count += 1
        d_rel = dp.relative_to(ROOT).as_posix()
        p_rel = pkg_p.relative_to(stage_dir).as_posix()
        cmp_rows.append(f"{status} | pages={d_rel} | pkg={p_rel} | pages_sha256={d_sha} | pkg_sha256={p_sha}")

    if mismatch_count != 0:
        raise RuntimeError(f"Pages vs package SHA-256 mismatch count = {mismatch_count}!")

    out_lines = [
        "=== AG09 N1.10.2 PAGES (docs/) VS PACKAGED FILES SHA-256 COMPARISON ===",
        "Note: Per-directory/per-release SHA256SUMS.txt manifests list assets of their own directory/release.",
        "Every Pages document sharing a filename with a packaged deliverable is compared byte-for-byte below:",
        "",
        *cmp_rows,
        "",
        f"对比文件总条数: {compared_count}",
        f"不一致条数: {mismatch_count}",
    ]
    txt = "\n".join(out_lines) + "\n"
    out_cmp.parent.mkdir(parents=True, exist_ok=True)
    out_cmp.write_text(txt, encoding="utf-8")
    # Copy N1_10_pages_vs_pkg_sha256.txt itself into stage_dir AND docs/phase0/ag09 so it is also identical!
    shutil.copyfile(out_cmp, stage_dir / "reports/ag09_evidence/N1_10_pages_vs_pkg_sha256.txt")
    shutil.copyfile(out_cmp, ag09_pages_dir / "N1_10_pages_vs_pkg_sha256.txt")
    print(f"[Gate N1.10.2 PASS] Pages vs package compared={compared_count}, mismatch={mismatch_count}")


def enforce_final_hard_gates(rows: list[tuple[str, str, str, str, str]], stage_dir: Path) -> None:
    pkg_rel_set = {p.relative_to(stage_dir).as_posix() for p in stage_dir.rglob("*") if p.is_file()}
    cite_re = re.compile(r"^([^:]+):(\d+)-(\d+)$")

    # 1. Self-check table strict check
    for idx, (item, req, cites_str, verdict, note) in enumerate(rows, start=2):
        assert verdict in ALLOWED_CONCLUSIONS, f"Row {idx} ({item}): invalid verdict {verdict!r}"
        for col_name, text in (("要求", req), ("结论", verdict), ("备注", note)):
            for b in BANNED_SUBSTRINGS:
                assert b not in text, f"Row {idx} ({item}) {col_name} contains banned substring {b!r}: {text}"
        parts = [c.strip() for c in cites_str.split(";") if c.strip()]
        assert parts, f"Row {idx} ({item}) has empty citation!"
        for c in parts:
            m = cite_re.match(c)
            assert m, f"Row {idx} ({item}) bad citation syntax (must be file:start-end): {c!r}"
            rel_f, s_str, e_str = m.group(1), m.group(2), m.group(3)
            s_ln, e_ln = int(s_str), int(e_str)
            assert rel_f in pkg_rel_set, f"Row {idx} ({item}) cites unpackaged file: {rel_f}"
            tot = line_count(stage_dir / rel_f)
            assert 1 <= s_ln <= e_ln <= tot, f"Row {idx} ({item}) citation {c} out of bounds (tot={tot})"
            assert not (s_ln == 1 and e_ln == tot), f"Row {idx} ({item}) WHOLE-FILE CITATION FORBIDDEN: {c} (tot={tot})"

    # 2. All packaged .md and .csv files: zero banned words & zero invalid citations
    stock_lua_allow = {"gs_greenbox.lua", "ew6_greenbox.lua", "ew6_state.lua", "ew6_queries.lua"}
    inline_cite_pat = re.compile(
        r"([A-Za-z0-9_./\u4e00-\u9fa5-]+\.(?:md|csv|txt|log|py|lua|S|diff|json|xml|java)):(\d+)(?:-(\d+))?"
    )
    checked_docs = 0
    for p in sorted(stage_dir.rglob("*")):
        if not p.is_file() or p.suffix not in (".md", ".csv"):
            continue
        checked_docs += 1
        rel = p.relative_to(stage_dir).as_posix()
        for idx, ln in enumerate(p.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
            for b in BANNED_SUBSTRINGS:
                assert b not in ln, f"BANNED SUBSTRING {b!r} in packaged {rel}:{idx}: {ln}"
            for m in inline_cite_pat.finditer(ln):
                f_str, s_s, e_s = m.group(1), m.group(2), m.group(3)
                s_i, e_i = int(s_s), int(e_s) if e_s else int(s_s)
                base_name = Path(f_str).name
                cands = [
                    stage_dir / f_str,
                    stage_dir / "reports" / f_str,
                    stage_dir / "reports/ag05_evidence" / f_str,
                    stage_dir / "reports/ag08_evidence" / f_str,
                    stage_dir / "reports/ag09_evidence" / f_str,
                    stage_dir / "reports/offline" / f_str,
                    stage_dir / "so_patch" / f_str,
                    stage_dir / "tools" / f_str,
                    stage_dir / "src/lua" / f_str,
                    stage_dir / "tests/offline_harness" / f_str,
                ]
                if base_name in stock_lua_allow and not f_str.startswith("vendor/"):
                    cands.append(ROOT / "vendor/engine_baseline_12.9/assets/lua" / base_name)
                found = next((c for c in cands if c.is_file()), None)
                assert found is not None, f"MISSING CITED FILE in {rel}:{idx} -> {m.group(0)}"
                tot = line_count(found)
                assert 1 <= s_i <= e_i <= tot, f"OUT OF BOUNDS CITATION (tot={tot}) in {rel}:{idx} -> {m.group(0)}"
                assert not (e_s is not None and s_i == 1 and e_i == tot), (
                    f"WHOLE-FILE CITATION (1-{tot}) in {rel}:{idx} -> {m.group(0)}"
                )

    print(f"[Hard Gates PASS] {len(rows)} self-check rows + {checked_docs} packaged .md/.csv files verified clean.")


def main() -> None:
    import argparse
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--reuse-clean-repro", action="store_true", help="Reuse existing N1_9_clean_dir_repro.log if present")
    args = ap.parse_args()

    verify_untouched_so_md5s()

    # Ensure markdown hygiene is applied BEFORE writing AG09_自检表.csv (which cites Steps 4-6 logs)
    selfcheck_path = ROOT / "reports/AG09_自检表.csv"
    if selfcheck_path.exists():
        selfcheck_path.unlink()
    subprocess.run(["python3", str(ROOT / "tools/apply_ag09_n1_8_hygiene.py")], cwd=ROOT, check=True)

    # Step 1: Write AG09_自检表.csv
    rows = build_selfcheck_rows()
    with selfcheck_path.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["条目", "要求", "证据文件:行号", "结论", "备注"])
        for r in rows:
            w.writerow(r)

    # Step 2: Run N1.9.2 Clean-Directory Standalone Reproduction
    n19_log = ROOT / "reports/ag09_evidence/N1_9_clean_dir_repro.log"
    if args.reuse_clean_repro and n19_log.is_file():
        print(f"[Gate N1.9 REUSED] {n19_log.relative_to(ROOT)} ({line_count(n19_log)} lines)")
    else:
        seed_files = collect_base_package_files()
        run_clean_dir_repro(seed_files, n19_log)
        if selfcheck_path.exists():
            selfcheck_path.unlink()
        subprocess.run(["python3", str(ROOT / "tools/apply_ag09_n1_8_hygiene.py")], cwd=ROOT, check=True)
        with selfcheck_path.open("w", encoding="utf-8", newline="") as f:
            w = csv.writer(f)
            w.writerow(["条目", "要求", "证据文件:行号", "结论", "备注"])
            for r in rows:
                w.writerow(r)

    # Step 3: Stage complete package tree in build/ag09_pkg_stage
    stage_dir = ROOT / "build/ag09_pkg_stage"
    if stage_dir.exists():
        shutil.rmtree(stage_dir)
    stage_dir.mkdir(parents=True, exist_ok=True)

    for p in collect_base_package_files():
        rel = p.relative_to(ROOT)
        dst = stage_dir / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(p, dst)

    # Step 4: Run N1.2 full-package check_n02_evidence.py across stage_dir -> N1_2_check_n02_evidence.log
    n12_log = ROOT / "reports/ag09_evidence/N1_2_check_n02_evidence.log"
    subprocess.run(
        [
            "python3",
            str(ROOT / "tools/check_n02_evidence.py"),
            "--target",
            str(stage_dir),
            "--out-log",
            str(n12_log),
        ],
        cwd=ROOT,
        check=True,
    )
    shutil.copyfile(n12_log, stage_dir / "reports/ag09_evidence/N1_2_check_n02_evidence.log")

    # Step 5: Pre-seal staged package secret scan -> N1_10_preseal_pkg_secret_scan.log
    preseal_log = ROOT / "reports/ag09_evidence/N1_10_preseal_pkg_secret_scan.log"
    raw_preseal = run_secret_scan_with_vault([stage_dir])
    note_header = (
        "# AG09 N1.10 Secret Scan Note:\n"
        "# 1) Below is the recursive pre-seal scan of all staged files inside ANANKE_AG_09_Rework.zip (0 hits).\n"
        "# 2) Because SHA-256 preimage resistance prevents embedding a sealed .zip's own post-seal SHA-256 inside itself,\n"
        "#    the post-seal scan of the exact final uploaded build/dist/ANANKE_AG_09_Rework.zip (recording its exact\n"
        "#    byte size and SHA-256 matching the Release asset) is attached directly to Release `ag09-rework` as\n"
        "#    `AG09_final_zip_secret_scan.log` and mirrored at `docs/ag09_rework/AG09_final_zip_secret_scan.log`.\n\n"
    )
    preseal_log.write_text(note_header + raw_preseal, encoding="utf-8")
    shutil.copyfile(preseal_log, stage_dir / "reports/ag09_evidence/N1_10_preseal_pkg_secret_scan.log")

    # Step 6: Sync Pages (docs/) and emit N1_10_pages_vs_pkg_sha256.txt (mismatch count == 0)
    pages_cmp_log = ROOT / "reports/ag09_evidence/N1_10_pages_vs_pkg_sha256.txt"
    sync_pages_and_emit_comparison(stage_dir, pages_cmp_log)

    # Also copy updated AG09_自检表.csv back to stage_dir & docs/phase0/ag09/ in case line counts were checked
    shutil.copyfile(selfcheck_path, stage_dir / "reports/AG09_自检表.csv")
    shutil.copyfile(selfcheck_path, ROOT / "docs/phase0/ag09/AG09_自检表.csv")
    # Re-emit Pages comparison so AG09_自检表.csv SHA-256 is current
    sync_pages_and_emit_comparison(stage_dir, pages_cmp_log)

    # Step 7: Final hard gates on stage_dir
    enforce_final_hard_gates(rows, stage_dir)

    # Step 8: Seal final build/dist/ANANKE_AG_09_Rework.zip with inner PACKAGE_MANIFEST.txt & inner SHA256SUMS.txt
    dist_dir = ROOT / "build/dist"
    dist_dir.mkdir(parents=True, exist_ok=True)
    zip_path = dist_dir / "ANANKE_AG_09_Rework.zip"
    if zip_path.exists():
        zip_path.unlink()

    all_staged_files = sorted(
        (p for p in stage_dir.rglob("*") if p.is_file()),
        key=lambda p: p.relative_to(stage_dir).as_posix(),
    )
    internal_sums_lines: list[str] = []
    manifest_lines = [
        "=== ANANKE AG09 REWORK PACKAGE INTERNAL MANIFEST (SHA-256 & BYTE SIZE) ===",
    ]
    for p in all_staged_files:
        rel = p.relative_to(stage_dir).as_posix()
        data = p.read_bytes()
        d = sha256_bytes(data)
        internal_sums_lines.append(f"{d}  {rel}")
        manifest_lines.append(f"{d}  {len(data):>10}  {rel}")

    with ZipFile(zip_path, "w", compression=ZIP_DEFLATED, compresslevel=6) as zf:
        for p in all_staged_files:
            zf.write(p, p.relative_to(stage_dir).as_posix())
        man_txt = "\n".join(manifest_lines) + "\n"
        zf.writestr("PACKAGE_MANIFEST.txt", man_txt)
        internal_sums_lines.append(f"{sha256_bytes(man_txt.encode('utf-8'))}  PACKAGE_MANIFEST.txt")
        zf.writestr("SHA256SUMS.txt", "\n".join(internal_sums_lines) + "\n")

    # NEVER MODIFY zip_path AFTER THIS LINE!
    zip_bytes = zip_path.read_bytes()
    zip_sha256 = sha256_bytes(zip_bytes)
    zip_size = len(zip_bytes)

    # Step 9: Post-seal N0.2 disassembly check directly on the sealed .zip!
    proc_n02_zip = subprocess.run(
        ["python3", str(ROOT / "tools/check_n02_evidence.py"), "--target", str(zip_path)],
        cwd=ROOT,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        check=True,
    )
    assert "不符条数: 0" in proc_n02_zip.stdout, f"Sealed zip N0.2 mismatch!\n{proc_n02_zip.stdout}"

    # Step 10 (N1.10.1): Scan the EXACT FINAL UPLOADED build/dist/ANANKE_AG_09_Rework.zip!
    final_zip_scan_log = dist_dir / "AG09_final_zip_secret_scan.log"
    final_scan_out = run_secret_scan_with_vault([zip_path], out_log=final_zip_scan_log)
    expected_meta = f"TargetFile: {zip_path.as_posix()} | TargetSizeBytes: {zip_size} | TargetSHA256: {zip_sha256}"
    assert expected_meta in final_scan_out, f"Missing target meta in final scan log:\n{final_scan_out}"

    scan_log_bytes = final_zip_scan_log.read_bytes()
    scan_log_sha256 = sha256_bytes(scan_log_bytes)

    # Step 11: Outer SHA256SUMS.txt (sorted exact Release asset names excluding SHA256SUMS.txt itself, per AG08 N1.2)
    outer_sums = dist_dir / "SHA256SUMS.txt"
    outer_sums.write_text(
        f"{scan_log_sha256}  AG09_final_zip_secret_scan.log\n"
        f"{zip_sha256}  ANANKE_AG_09_Rework.zip\n",
        encoding="utf-8",
    )

    # Mirror Release assets into docs/ag09_rework/ (matching docs/ag08_rework/ layout) + scan log into docs/phase0/ag09/
    docs_rel_dir = ROOT / "docs/ag09_rework"
    docs_rel_dir.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(zip_path, docs_rel_dir / "ANANKE_AG_09_Rework.zip")
    shutil.copyfile(final_zip_scan_log, docs_rel_dir / "AG09_final_zip_secret_scan.log")
    shutil.copyfile(outer_sums, docs_rel_dir / "SHA256SUMS.txt")
    shutil.copyfile(final_zip_scan_log, ROOT / "docs/phase0/ag09/AG09_final_zip_secret_scan.log")

    # Scan outer assets + docs/ directory for zero secrets as well!
    run_secret_scan_with_vault([outer_sums, ROOT / "docs"])

    print("=== ANANKE_AG_09_Rework.zip SEALED & ALL GATES VERIFIED ===")
    print(f"Archive path        : {zip_path}")
    print(f"Archive bytes       : {zip_size}")
    print(f"Archive sha256      : {zip_sha256}")
    print(f"Final scan log      : {final_zip_scan_log} ({len(scan_log_bytes)} B, sha256={scan_log_sha256})")
    print(f"Packaged file count : {len(all_staged_files) + 2} (including inner PACKAGE_MANIFEST.txt & SHA256SUMS.txt)")


if __name__ == "__main__":
    main()
