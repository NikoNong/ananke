#!/usr/bin/env python3
"""AG08 N1.1, N0.2-N0.6 & N1.11:
Builds `reports/AG08_自检表.csv`, runs automated hard gates (exact non-whole-file line ranges,
4-value conclusion enum, zero banned words, all 16 N1.11 items present), runs `tools/scan_secrets.py
--require-all-env` with transient vault secrets in memory, and packages `build/dist/ANANKE_AG_08_Rework.zip`
+ `build/dist/SHA256SUMS.txt`.
"""
from __future__ import annotations

import csv
import hashlib
import json
import os
import re
import subprocess
import sys
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path(__file__).resolve().parents[1]
VAULT_PATH = Path("/home/antigravity/.android/.ananke_vault.json")

ALLOWED_CONCLUSIONS = {"通过", "不能", "未查实", "待手机测"}
BANNED_SUBSTRINGS = ("100%", "完全", "彻底", "零风险", "PT_LOAD#")


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def line_count(path: Path) -> int:
    return len(path.read_text(encoding="utf-8", errors="replace").splitlines())


def build_selfcheck_rows() -> list[tuple[str, str, str, str, str]]:
    """Construct all reworked Batch-1 rows + AG08 rework & authorized .so patch rows.
    Every single citation uses tight supporting line ranges (`start-end`), NEVER `1-total_lines`!
    """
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
            "reports/ag05_evidence/N1_scan_before.txt:1-38; reports/ag05_evidence/N1_scan_after.txt:6-14",
            "通过",
            "整改后扫描 8429 个文件与历史对象、15 个归档包，口令与私钥命中数均为 0",
        ),
        (
            "N1.3",
            "重写 Git 历史清除旧口令与历史密钥文件，输出旧→新提交对应表及 main 实际提交数",
            "reports/ag05_evidence/N1_commit_map.csv:2-9; reports/ag05_evidence/N1_git_rewrite_summary.txt:3-20; reports/ag08_evidence/N1_1_git_rev_list_main.txt:2-14",
            "通过",
            "main 分支与全部标签已强推更新，当前 main 共 10 个提交（最新 6138899），仓外镜像备份已销毁",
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
            "建立交付前自动化扫描工具 tools/scan_secrets.py 并附本返工包上传前 0 命中自扫日志",
            "tools/scan_secrets.py:27-125; reports/ag08_evidence/N0_6_secret_scan_ag08_zip.log:4-14",
            "通过",
            "递归解包嵌套 zip/apk/dex 并检测 4 类口令与密钥魔数，本包自扫命中数为 0",
        ),
        (
            "AG06-AG07",
            "按工单 06 与工单 07 方案 A 完成密钥清理、p12 随机口令迁移及 Installer 1.0.0-alpha3 (versionCode 10004) 覆盖旧 10003 模拟验证",
            "reports/AG06_安全处置.md:41-74; reports/AG06_N2_p12迁移口令.md:15-58; reports/ag08_evidence/AG07_offline_upgrade_verify.log:3-35; reports/ag08_evidence/N1_1_git_rev_list_main.txt:2-14",
            "通过",
            "重建安装包为 versionName 1.0.0-alpha3、versionCode 10004（旧 alpha3 为 10003），apksigner 为 v1=false,v2=true,v3=true；本次在 JVM 模拟数据目录，未调用 PackageManager",
        ),
        (
            "N2.1",
            "原版 12.9 与往返 APK 签名证书、包名、versionCode 对比及共存性离线核查",
            "reports/AG05_N2_安装说明.md:16-62; reports/ag05_evidence/N2_1_manifest_and_certs_compare.txt:3-62",
            "通过",
            "同包名 com.easytech.ew7 因签名证书不同不能直接覆盖原版，须先备份存档再卸载原版安装",
        ),
        (
            "N2.1-手机备份",
            "无 root 手机端卸载原版前通过游戏内本地存档导出/导入或 adb 备份恢复存档及 10003->10004 覆盖保留验证",
            "reports/AG05_N2_安装说明.md:63-90; reports/AG08_N1_9_全解锁测试存档说明.md:26-37",
            "待手机测",
            "离线已核实存档路径与 SAF 导出逻辑，实机覆盖安装与存档恢复列入 N1.9 手机验证清单第 1 项",
        ),
        (
            "N2.2",
            "按工单 08 N1.3 四分类与新增 3 列（偏差说明、N0.2 so 证据、gs_greenbox 行号）重标全部 103 个桩函数依据表",
            "reports/AG08_N2_桩函数依据表.csv:2-42; reports/offline/AG08_N2_stubs_stats.txt:3-18",
            "通过",
            "一致 45 / 有偏差 31 / 简化 27 / 推断 0，合计 103",
        ),
        (
            "N2.3",
            "按工单 08 N1.4 用 ew 0x0179c000 N0.2 反汇编奇偶列推导及 Unicorn 实跑原版构建器喂 3 张 12.9 真实地图逐格比对六方向表",
            "reports/AG08_N1_4_六方向补证.md:11-66; reports/ag08_evidence/N1_4_179c000_disasm.txt:5-86; reports/offline/AG08_N1_4_unicorn_hex_dir.log:7-56",
            "通过",
            "已删除循环论证计数；Unicorn 实跑 ew 0x0179c000 核验 3 张真实地图共 10918 格（65508 个邻格槽位），与离线方向表不一致数为 0",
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
            "reports/AG08_N3_2_补扫方案.md:34-103; reports/ag08_evidence/N1_5_turnend_disasm.txt:241-390; reports/offline/AG08_N1_5_unicorn_turnend.log:6-41",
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
            "reports/AG05_N3_6_op20一致性检查.md:10-48; reports/offline/AG05_N3_6_op20_cases.txt:3-10",
            "通过",
            "仅校验 [[atk_country+0x3e8]+0x150]==[atk_country+0x3e0]，不限当前行动国与撤离距离，5/5 离线用例通过",
        ),
        (
            "N3.7",
            "离线框架验证 26149 城防减伤 distance=0 光环（驻军自身不吃、无驻军空城不生效、野战不生效）",
            "reports/AG05_N3_7_26149城防减伤.md:10-30; reports/offline/AG05_N3_7_26149_aura_cases.txt:3-10",
            "通过",
            "CollectAreas(area,0) 返回 16B 自身格记录，5/5 离线用例通过",
        ),
        (
            "N3.8",
            "查清 Lua_CEntityFightAddRanTextAnim 参数编码、上限、0xAABBGGRR 颜色、回退做法及离线记录桩验证",
            "reports/AG05_N3_8_中文飘字.md:10-37; reports/offline/AG05_N3_8_rantext_cases.txt:3-14; reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt:1395-1560",
            "通过",
            "支持最长 511B UTF-8 与小端 0xAABBGGRR 颜色、上浮 1.60s，pcall + 数字飘字回退离线验证通过",
        ),
        (
            "N3.8-手机显示",
            "战场内中文飘字（「击退」「撞击」「追击」「背击」）真机实际字形渲染与颜色视觉核验",
            "reports/AG08_N1_9_全解锁测试存档说明.md:38-50",
            "待手机测",
            "已按 N1.9 第 2 项写入全解锁测试存档手机验证说明，由 Lucian 在手机上实测",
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
            "reports/AG08_N5_指针标记分析.md:13-147; reports/ag08_evidence/N1_6_swaparea_ptr_tag_disasm.txt:53-150; reports/offline/AG08_Patch01_unicorn_verify.log:8-31",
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
            "按工单 08 N1.7 重交主菜单钩子审批单（勘误 0x1dd3ec/0x16e318 原字节、9 个 glBlendFunc 调用点、dlsym+退化、主菜单对象偏移、JNI 通知、708B 精确汇编清单及 Unicorn 进出验证）",
            "reports/AG08_N11_钩子审批单.md:13-151; so_patch/n11_menu_hook_proposal.S:18-218; reports/ag08_evidence/N1_7_assembled_cave_listing.txt:4-181; reports/offline/AG08_N1_7_unicorn_menu_hook.log:5-18",
            "通过",
            "代码洞实编 708 字节（632B 机器码 + 76B 字符串），Unicorn 内存态跑通 9/9 进出路径且寄存器恢复；按 N0.A 第 4 条仅交审批单，未改交付 .so",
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
            "reports/AG05_N15_工单04整改.md:69-111; reports/ag05_evidence/N15_2_ag04_supplements_disasm.txt:5-140",
            "通过",
            "均已替换为精确分子/分母或往返校验实证，0 处包外 vendor/ 引用",
        ),
        (
            "N15.2-BILE往返",
            "原版全部 soldier_*.bin 兵种 BILE v4（6 块、24fps）解析 → 重新序列化往返 MD5 一致性验证",
            "reports/AG05_N15_工单04整改.md:75-78; reports/ag05_evidence/N15_2_ag04_supplements_disasm.txt:585-655",
            "未查实",
            "批 1 仅定位读写函数尚未跑全量 soldier_*.bin 往返 MD5，按 N0.3 如实记为未查实",
        ),
        (
            "N15-N1.8",
            "查清 data/ui/layout.xml 与 data/layout.xml 被哪些地址引用、查找顺序，以及是否会覆盖 assets/layout.xml (sha256 23aa9790…)",
            "reports/AG08_N1_8_layout覆盖路径.md:7-88; reports/ag08_evidence/N1_8_layout_override_disasm.txt:5-165",
            "通过",
            "0x06f0cc10 先探 data/ui/layout.xml（APK 内不存在）再打开根层 layout.xml（23aa9790），而 data/layout.xml（7ee9ac3b）在 UI 加载链不可达，两者均不会覆盖根层 layout.xml",
        ),
        (
            "SO-PATCH-01",
            "实施已放行 so 补丁①（SwapArea 击退模式 4/5 及方案 A 四项条件），交付字节对照、回退脚本、Unicorn N5.5 + 指针标记 + 1200 例模式 0–3 差分回归",
            "so_patch/ANANKE88_SOPATCH_01.md:7-95; reports/AG08_N1_10_补丁字节对照表.md:18-60; reports/offline/AG08_Patch01_unicorn_verify.log:7-135; reports/offline/N5_case01.txt:2-15",
            "通过",
            "单补丁 MD5 31d1f7e026af5274aa3b20465a85ff76，revert_01.py 还原 MD5 与基线一致；Unicorn T1..T6、N5_case01..18、1200/1200 回归与 L1..L5 均通过",
        ),
        (
            "SO-PATCH-02",
            "实施已放行 so 补丁②（村镇簇 512 条 / 2048px / Style 17..24->6..13），交付字节对照、回退脚本、Unicorn N7.5 + 120 槽 UV/锚点 + 8 张离线合成图 + 1200 例回归",
            "so_patch/ANANKE88_SOPATCH_02.md:7-78; reports/offline/AG08_Patch02_unicorn_verify.log:5-25; reports/offline/AG08_Patch02_120slots_uv_anchor.log:4-60; reports/offline/AG08_Patch02_style_collision_check.log:2-11",
            "通过",
            "单补丁 MD5 c9bfcc407891f3bc06059328481b8fc3，revert_02.py 还原 MD5 与基线一致；68/188/513 条、120 槽 UV、8 张合成图与 1200/1200 回归均通过",
        ),
        (
            "SO-PATCH-03",
            "实施已放行 so 补丁③（地图层朝向箭头与背后 3 格高亮覆层钩子），交付字节对照、回退脚本、Unicorn N6.5 + 6 张离线合成图 + 1100 例空缓冲/关开关回归",
            "so_patch/ANANKE88_SOPATCH_03.md:7-75; reports/offline/AG08_Patch03_unicorn_verify.log:6-23",
            "通过",
            "单补丁 MD5 f7c98fc1ba42b0b96949ad5ed74e70d2，revert_03.py 还原 MD5 与基线一致；6 朝向绘制序列与 Lua rear_cells 逐格一致，1100/1100 回归零差异",
        ),
        (
            "N1.10-基线与重签",
            "交付叠加版 so (①+②+③) 全文件差异边界校验、51 项基线逐项校验值表与 md5sum -c 原始输出、runtime.gidx 重生成验签与 12.9 APK 重签解包校验",
            "reports/AG08_N1_10_51项基线校验表.csv:47-52; reports/ag08_evidence/N1_10_md5sum_c_raw.txt:47-52; reports/ag08_evidence/N1_10_so_md5_and_revert_verify.txt:2-26; reports/ag08_evidence/N1_10_gidx_and_apk_resign.txt:5-39",
            "通过",
            "51 项基线中除 so/libeuropean-war-6w.so 外其余 50 项（含 libgreenbox.so 与 libew6buff.so）零改动；全文件差异均落在登记区间内，gidx Ed25519 与 APK 重签校验通过",
        ),
        (
            "N1.9-真机五项",
            "将 10004 覆盖 10003、中文飘字及补丁①②③真机表现写入下一版全解锁测试存档手机验证说明（注明第 3–5 项仅在对应补丁交付后版本测）",
            "reports/AG08_N1_9_全解锁测试存档说明.md:24-89",
            "待手机测",
            "不交实机截图或录屏；5 项导入步骤、目标剧本、操作与预期表现均已写入全解锁测试存档说明供 Lucian 手机实测",
        ),
    ]


def collect_package_files() -> list[Path]:
    """Collect all 16 N1.11 deliverables + all packaged evidence files cited in AG08_自检表.csv."""
    explicit_rel = [
        # Root tracking docs (工单 05 N4.4)
        "CHANGES.md",
        "KEYS.md",
        # N1.1
        "reports/AG08_自检表.csv",
        "reports/ag08_evidence/AG07_offline_upgrade_verify.log",
        "reports/ag08_evidence/N1_1_git_rev_list_main.txt",
        # N1.2
        "reports/ag08_evidence/N1_2_release_assets_json.txt",
        "reports/ag08_evidence/N1_2_all_sha256sums_fulltext.txt",
        "reports/ag08_evidence/N1_2_download_verify_results.txt",
        # N1.3
        "reports/AG08_N2_桩函数依据表.csv",
        "reports/offline/AG08_N2_stubs_stats.txt",
        "tools/build_ag08_n1_3_stubs_table.py",
        # N1.4
        "reports/AG08_N1_4_六方向补证.md",
        "reports/ag08_evidence/N1_4_179c000_disasm.txt",
        "reports/offline/AG08_N1_4_unicorn_hex_dir.log",
        "tools/unicorn_ag08_n1_4_hex_dir.py",
        # N1.5
        "reports/AG08_N3_2_补扫方案.md",
        "reports/ag08_evidence/N1_5_turnend_disasm.txt",
        "reports/offline/AG08_N1_5_unicorn_turnend.log",
        "tools/unicorn_ag08_n1_5_turnend.py",
        # N1.6
        "reports/AG08_N5_指针标记分析.md",
        "reports/ag08_evidence/N1_6_swaparea_ptr_tag_disasm.txt",
        # N1.7
        "reports/AG08_N11_钩子审批单.md",
        "so_patch/n11_menu_hook_proposal.S",
        "reports/ag08_evidence/N1_7_assembled_cave_listing.txt",
        "reports/offline/AG08_N1_7_unicorn_menu_hook.log",
        "tools/unicorn_ag08_n1_7_menu_hook.py",
        # N1.8 & N1.9
        "reports/AG08_N1_8_layout覆盖路径.md",
        "reports/ag08_evidence/N1_8_layout_override_disasm.txt",
        "reports/AG08_N1_9_全解锁测试存档说明.md",
        # N1.10 & 工单 05 N4.1-N4.4
        "reports/AG08_N1_10_补丁字节对照表.csv",
        "reports/AG08_N1_10_补丁字节对照表.md",
        "reports/AG08_N1_10_51项基线校验表.csv",
        "reports/ag08_evidence/N1_10_md5sum_c_raw.txt",
        "reports/ag08_evidence/N1_10_so_md5_and_revert_verify.txt",
        "reports/ag08_evidence/N1_10_gidx_and_apk_resign.txt",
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
        "tools/unicorn_ew6_helper.py",
        "tools/unicorn_ag08_patch01_swaparea.py",
        "tools/unicorn_ag08_patch02_townvisual.py",
        "tools/unicorn_ag08_patch03_overlay.py",
        "tools/build_ag08_n1_10_deliverables.py",
        "tools/build_ag08_selfcheck_and_pack.py",
        "tools/fix_and_verify_release_sha256sums.py",
        "tools/scan_secrets.py",
        "reports/offline/AG08_Patch01_unicorn_verify.log",
        "reports/offline/AG08_Patch02_unicorn_verify.log",
        "reports/offline/AG08_Patch02_120slots_uv_anchor.log",
        "reports/offline/AG08_Patch02_style_collision_check.log",
        "reports/offline/AG08_Patch03_unicorn_verify.log",
        # Referenced Batch-1 passed reports & evidence cited in AG08_自检表.csv
        "reports/AG05_N1_安全整改.md",
        "reports/AG05_N1_script.diff",
        "reports/AG06_安全处置.md",
        "reports/AG06_N2_p12迁移口令.md",
        "reports/AG06_N4_GitHub_Support申请.md",
        "reports/AG05_N2_安装说明.md",
        "reports/AG05_N3_1_位移命令总线.md",
        "reports/AG05_N3_3_移动门控副作用.md",
        "reports/AG05_N3_4_配置表内联与上限.md",
        "reports/AG05_N3_5_七位对白Id.md",
        "reports/AG05_N3_6_op20一致性检查.md",
        "reports/AG05_N3_7_26149城防减伤.md",
        "reports/AG05_N3_8_中文飘字.md",
        "reports/AG05_N3_补充.md",
        "reports/AG05_N6_覆层复用.md",
        "reports/AG05_N7_补查.md",
        "reports/AG05_N11_不改so可行性.md",
        "reports/AG05_N12_标题加载.md",
        "reports/AG05_N13_格式补查.md",
        "reports/AG05_N14_横幅补查.md",
        "reports/AG05_N15_工单04整改.md",
        "reports/ag05_evidence/N1_scan_before.txt",
        "reports/ag05_evidence/N1_scan_after.txt",
        "reports/ag05_evidence/N1_commit_map.csv",
        "reports/ag05_evidence/N1_git_rewrite_summary.txt",
        "reports/ag05_evidence/N1_roundtrip_apksigner_after_rotation.txt",
        "reports/ag05_evidence/N2_1_manifest_and_certs_compare.txt",
        "reports/ag05_evidence/N3_N5_native_mechanics_disasm.txt",
        "reports/ag05_evidence/N6_3_ecsprite_and_map_overlay_disasm.txt",
        "reports/ag05_evidence/N7_2_town_visual_capacity_and_style_disasm.txt",
        "reports/ag05_evidence/N12_2_language_and_title_disasm.txt",
        "reports/ag05_evidence/N13_2_44_mesh_inventory.csv",
        "reports/ag05_evidence/N14_1_campaign_banner_disasm.txt",
        "reports/ag05_evidence/N15_1_layout_diff_report.txt",
        "reports/ag05_evidence/N15_2_ag04_supplements_disasm.txt",
        "reports/offline/AG05_N3_3_movement_gate_regression.txt",
        "reports/offline/AG05_N3_4_inline_verify.txt",
        "reports/offline/AG05_N3_6_op20_cases.txt",
        "reports/offline/AG05_N3_7_26149_aura_cases.txt",
        "reports/offline/AG05_N3_8_rantext_cases.txt",
        "reports/offline/AG05_N11_blend_mad_report.txt",
        "reports/offline/AG05_N11_title_overlay_report.txt",
        "reports/offline/AG05_N13_mesh1_roundtrip.txt",
    ]
    files: set[Path] = {ROOT / r for r in explicit_rel}
    for p in sorted((ROOT / "reports/offline").glob("N5_case*.txt")):
        files.add(p)
    for p in sorted((ROOT / "reports/offline").glob("AG08_N7_5_town_style_*.png")):
        files.add(p)
    for p in sorted((ROOT / "reports/offline").glob("AG08_N6_5_facing_dir_*.png")):
        files.add(p)
    return sorted(files, key=lambda p: p.relative_to(ROOT).as_posix())


def run_secret_scan_to_log(targets: list[Path], log_out: Path | None = None) -> str:
    vault = json.loads(VAULT_PATH.read_text(encoding="utf-8"))
    env = dict(os.environ)
    for k in ("ANANKE_KS_PASS", "ANANKE_OLD_KS_PASS", "ANANKE_OLD_ZIP_PASS", "ANANKE_OLD_P12_PASS"):
        env[k] = vault[k]
    cmd = ["python3", str(ROOT / "tools/scan_secrets.py"), "--require-all-env"]
    for t in targets:
        cmd.extend(["--target", str(t)])
    if log_out is not None:
        cmd.extend(["--out", str(log_out)])
    proc = subprocess.run(cmd, env=env, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=True)
    for k in ("ANANKE_KS_PASS", "ANANKE_OLD_KS_PASS", "ANANKE_OLD_ZIP_PASS", "ANANKE_OLD_P12_PASS"):
        env.pop(k, None)
    del vault
    return proc.stdout


def enforce_hard_gates(rows: list[tuple[str, str, str, str, str]], pkg_rel_set: set[str]) -> None:
    # Gate 1: Self-check table rows — exact enum, zero banned words, valid packaged files, ZERO whole-file citations!
    cite_re = re.compile(r"^([^:]+):(\d+)-(\d+)$")
    for idx, (item, req, cites_str, verdict, note) in enumerate(rows, start=2):
        assert verdict in ALLOWED_CONCLUSIONS, f"Row {idx} ({item}): invalid verdict {verdict!r}"
        for col_name, text in (("要求", req), ("结论", verdict), ("备注", note)):
            for b in BANNED_SUBSTRINGS:
                assert b not in text, f"Row {idx} ({item}) {col_name} contains banned substring {b!r}: {text}"
        if item == "AG06-AG07":
            assert "alpha4" not in req.lower() and "alpha4" not in note.lower(), "alpha4 still present in AG06-AG07!"
        if item == "N2.3":
            assert "439574" not in note and "439,574" not in note, "Circular 439,574 still in N2.3!"
        parts = [c.strip() for c in cites_str.split(";") if c.strip()]
        assert parts, f"Row {idx} ({item}) has empty citation!"
        for c in parts:
            m = cite_re.match(c)
            assert m, f"Row {idx} ({item}) bad citation syntax (must be file:start-end): {c!r}"
            rel_f, s_str, e_str = m.group(1), m.group(2), m.group(3)
            s_ln, e_ln = int(s_str), int(e_str)
            assert rel_f in pkg_rel_set, f"Row {idx} ({item}) cites unpackaged file: {rel_f}"
            tot = line_count(ROOT / rel_f)
            assert 1 <= s_ln <= e_ln <= tot, (
                f"Row {idx} ({item}) citation {c} out of bounds (file has {tot} lines)"
            )
            assert not (s_ln == 1 and e_ln == tot), (
                f"Row {idx} ({item}) WHOLE-FILE CITATION FORBIDDEN BY N0.2: {c} (total={tot})"
            )

    # Gate 2: Zero banned words across ALL AG08 reports, evidence, SOPATCH docs, CHANGES.md, and KEYS.md
    ag08_check_globs = [
        "CHANGES.md",
        "KEYS.md",
        "reports/AG08_*",
        "reports/AG06_安全处置.md",
        "reports/ag08_evidence/*",
        "reports/offline/AG08_*",
        "reports/offline/N5_*",
        "so_patch/ANANKE88_SOPATCH_*.md",
    ]
    checked_ag08_files = 0
    for g in ag08_check_globs:
        for p in sorted(ROOT.glob(g)):
            if p.is_file() and p.suffix in (".md", ".csv", ".txt", ".log"):
                checked_ag08_files += 1
                txt = p.read_text(encoding="utf-8", errors="replace")
                for b in BANNED_SUBSTRINGS:
                    assert b not in txt, f"BANNED SUBSTRING {b!r} found in {p.relative_to(ROOT)}!"
    print(f"[Hard Gate PASS] {len(rows)} self-check rows (0 whole-file citations) & {checked_ag08_files} AG08 text files (0 banned words).")


def main() -> None:
    scan_log_path = ROOT / "reports/ag08_evidence/N0_6_secret_scan_ag08_zip.log"
    scan_log_path.parent.mkdir(parents=True, exist_ok=True)

    # Step 1: Write reports/AG08_自检表.csv
    rows = build_selfcheck_rows()
    selfcheck_path = ROOT / "reports/AG08_自检表.csv"
    with selfcheck_path.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["条目", "要求", "证据文件:行号", "结论", "备注"])
        for r in rows:
            w.writerow(r)

    # Step 2: Collect package files + run preliminary secret scan on all packaged files to produce N0_6_secret_scan_ag08_zip.log
    base_files = collect_package_files()
    for p in base_files:
        if not p.is_file():
            raise FileNotFoundError(f"Missing required N1.11 deliverable file: {p}")

    # Build preliminary zip to scan the actual archive structure with scan_secrets.py
    dist_dir = ROOT / "build/dist"
    dist_dir.mkdir(parents=True, exist_ok=True)
    zip_path = dist_dir / "ANANKE_AG_08_Rework.zip"
    prelim_zip = dist_dir / "_prelim_ag08.zip"
    with ZipFile(prelim_zip, "w", compression=ZIP_DEFLATED, compresslevel=6) as zf:
        for p in base_files:
            zf.write(p, p.relative_to(ROOT).as_posix())
    run_secret_scan_to_log([prelim_zip], log_out=scan_log_path)
    prelim_zip.unlink()

    all_pkg_files = sorted([*base_files, scan_log_path], key=lambda p: p.relative_to(ROOT).as_posix())
    pkg_rel_set = {p.relative_to(ROOT).as_posix() for p in all_pkg_files}

    # Step 3: Enforce all N0.2 / N0.3 / N1.11 automated hard gates
    enforce_hard_gates(rows, pkg_rel_set)

    # Step 4: Build internal SHA256SUMS.txt (covering every file inside the zip) and seal final ANANKE_AG_08_Rework.zip
    internal_sums_lines: list[str] = []
    manifest_lines = [
        "=== ANANKE AG08 REWORK PACKAGE INTERNAL MANIFEST (SHA-256 & BYTE SIZE) ===",
    ]
    for p in all_pkg_files:
        rel = p.relative_to(ROOT).as_posix()
        data = p.read_bytes()
        d = sha256_bytes(data)
        internal_sums_lines.append(f"{d}  {rel}")
        manifest_lines.append(f"{d}  {len(data):>10}  {rel}")

    if zip_path.exists():
        zip_path.unlink()
    with ZipFile(zip_path, "w", compression=ZIP_DEFLATED, compresslevel=6) as zf:
        for p in all_pkg_files:
            zf.write(p, p.relative_to(ROOT).as_posix())
        zf.writestr("PACKAGE_MANIFEST.txt", "\n".join(manifest_lines) + "\n")
        pkg_man_sha = sha256_bytes(("\n".join(manifest_lines) + "\n").encode("utf-8"))
        internal_sums_lines.append(f"{pkg_man_sha}  PACKAGE_MANIFEST.txt")
        zf.writestr("SHA256SUMS.txt", "\n".join(internal_sums_lines) + "\n")

    zip_bytes = zip_path.read_bytes()
    zip_sha256 = sha256_bytes(zip_bytes)
    zip_size = len(zip_bytes)

    outer_sums = dist_dir / "SHA256SUMS.txt"
    outer_sums.write_text(f"{zip_sha256}  ANANKE_AG_08_Rework.zip\n", encoding="utf-8")

    # Step 5: Final post-seal zero-secret scan on the exact Release assets (`ANANKE_AG_08_Rework.zip` + `SHA256SUMS.txt`)
    final_scan_out = run_secret_scan_to_log([zip_path, outer_sums])
    assert "KeyFileHitsCount: 0" in final_scan_out and "PasswordTotalOccurrences: 0" in final_scan_out

    print("=== ANANKE_AG_08_Rework.zip SEALED & VERIFIED ===")
    print(f"Archive path   : {zip_path}")
    print(f"Archive bytes  : {zip_size}")
    print(f"Archive sha256 : {zip_sha256}")
    print(f"Packaged files : {len(all_pkg_files) + 2} (including internal SHA256SUMS.txt & PACKAGE_MANIFEST.txt)")


if __name__ == "__main__":
    main()
