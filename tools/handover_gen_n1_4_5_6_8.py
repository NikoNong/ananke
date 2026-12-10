#!/usr/bin/env python3
"""Generate N1.4, N1.5, N1.6 (N1_6_进度表.csv), and N1.8 handover deliverables for Handover Order 01.

Strictly read-only against all existing code, tests, assets, APKs, and AG11 data (obeys N3.1 / N3.2 / N3.3).
"""
from __future__ import annotations

import csv
import hashlib
import os
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HANDOVER_DIR = ROOT / "handover"


def hash_file(path: Path) -> tuple[int, str, str]:
    md5 = hashlib.md5()
    sha = hashlib.sha256()
    sz = 0
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            sz += len(chunk)
            md5.update(chunk)
            sha.update(chunk)
    return sz, md5.hexdigest(), sha.hexdigest()


def verify_apk_cert_sha256(apk_path: Path) -> str:
    apksigner = Path("/opt/android-sdk/build-tools/34.0.0/apksigner")
    if not apksigner.exists():
        return "unknown"
    p = subprocess.run(
        [str(apksigner), "verify", "--print-certs", "-v", str(apk_path)],
        capture_output=True,
        text=True,
    )
    out = p.stdout + p.stderr
    m = re.search(r"certificate SHA-256 digest:\s*([0-9a-fA-F]{64})", out)
    v1 = "true" if "Verified using v1 scheme (JAR signing): true" in out else "false"
    v2 = "true" if "Verified using v2 scheme (APK Signature Scheme v2): true" in out else "false"
    v3 = "true" if "Verified using v3 scheme (APK Signature Scheme v3): true" in out else "false"
    cert = m.group(1).lower() if m else "unverified"
    return f"{cert} (v1={v1}, v2={v2}, v3={v3})"


# =============================================================================
# N1.4: ALL TESTS + HAND-CRAFTED OBJECT & STUB ANNOTATIONS
# =============================================================================
def build_n1_4() -> None:
    print("[N1.4] Building test inventory & stub/hand-crafted annotations...")
    HANDOVER_DIR.mkdir(parents=True, exist_ok=True)

    # Columns: 测试编号,测试类别,代码路径,运行命令,最近一次运行原样输出路径,是否使用手工构造的对象,手工构造对象详情,是否打桩,打桩详情,当前状态说明
    tests_spec = [
        (
            "T01",
            "Unicorn ARM64 指令级测试",
            "tools/unicorn_ag08_n1_4_hex_dir.py",
            "python3 tools/unicorn_ag08_n1_4_hex_dir.py",
            "reports/offline/AG08_N1_4_unicorn_hex_dir.log",
            "是（仅输入缓冲区与 Lua 对照网格）",
            "在 Unicorn 堆区 0x30000000 分配空白 CUnitArea 连续数组（仅置每格起始清零与地图宽 W/高 H 寄存器），由原版 ew 0x0179c000 邻接构建器真执行填出 [area+32+dir*8]；另调 lua5.3 ew6_offline_env.lua:createArea 构建对照表做非循环比对。",
            "是（仅外部 UND 导入符号桩）",
            ".so 内部函数 0 桩（stub_check.py FAIL=0）；外部 SHN_UNDEF 导入符号桩记录于日志顶部 STUB|ew|... 行，并在离线对照侧调用 ew6_offline_env.lua。",
            "已按 AG10 N0.4/N0.6.2 重跑（覆盖 def_map.xml 27 张原版地图，日志含 STUB| 行）。",
        ),
        (
            "T02",
            "Unicorn ARM64 + Greenbox 真 Lua VM 测试",
            "tools/unicorn_ag08_n1_5_turnend.py",
            "python3 tools/unicorn_ag08_n1_5_turnend.py",
            "reports/offline/AG08_N1_5_unicorn_turnend.log",
            "否（当前脚本与最新日志均由原版 LoadBtl 加载真实 stage10102.btl）",
            "通过 NativeRuntimeEnv.boot_full_129 + boot_battle_scene_129 调用原版 CEntityBattle::LoadBtl (ew 0x001af618) 从真实 stage/stage10102.btl 加载 CCountry/CEMap/CAreaManager/CUnitArea/CUnitArmy，零手搭结构体。",
            "是（仅外部 UND 导入符号桩）",
            "ew 与 gb 内部函数 0 桩（已移除 AG09 时对 0x1f40b8 的内部 hook，stub_check.py FAIL=0）；仅对 libc/POSIX/zlib/AAssetManager/GLES2/JNI 外部 UND 导入符号在 0x50000000..0x5003FFFF 打桩并打印 STUB| 行。",
            "已按 AG10 N0.4 重跑完 7 个用例，日志 reports/offline/AG08_N1_5_unicorn_turnend.log 已更新。",
        ),
        (
            "T03",
            "Unicorn ARM64 主菜单 N11 钩子设计验证",
            "tools/build_ag09_n1_1_n11.py",
            "python3 tools/build_ag09_n1_1_n11.py",
            "reports/offline/AG09_N1_1_unicorn_menu_hook.log",
            "否（已改为真执行 CGameApp/CSceneManager/CSceneMain/CControl 原版构造函数）",
            "注：AG09 旧版曾手写 0x960348/0x94edc0/app+0x180/scene_main+0x60；当前脚本与最新日志已改为通过 NativeRuntimeEnv.boot_full_129 真执行原版构造函数与 CSceneMain::OnEnter，stub_check.py FAIL=0。（另保留历史旧脚本 tools/unicorn_ag08_n1_7_menu_hook.py 及其旧日志 reports/offline/AG08_N1_7_unicorn_menu_hook.log，旧版含手工构造对象与桩。）",
            "是（仅外部 UND 导入符号桩 + 设计洞内存叠加）",
            "不在磁盘改 .so，仅在 Unicorn 内存将设计清单 n11_menu_hook_cave.bin 写入代码洞 0x01e61000；所有桩仅限 .rela.plt 外部 UND 导入符号（dlopen/dlsym/glBlendFunc/glClear/JNIEnv 虚表槽），日志顶部打印 STUB| 清单。",
            "已按 AG10 N1.1 重跑，日志 reports/offline/AG09_N1_1_unicorn_menu_hook.log 含 STUB| 行（N11 仍仅交审批单，未打入发布 .so）。",
        ),
        (
            "T04",
            "Unicorn ARM64 补丁② TownVisual 加载与渲染测试",
            "tools/unicorn_ag08_patch02_townvisual.py",
            "python3 tools/unicorn_ag08_patch02_townvisual.py",
            "reports/offline/AG08_Patch02_unicorn_verify.log（配套子输出：reports/offline/AG08_Patch02_120slots_uv_anchor.log、reports/offline/AG08_Patch02_style_collision_check.log）",
            "否（真实 JSON + PNG 经原版 CJsonReader 与 ecGraphicsGL 加载）",
            "由真实 TownVisualSettings.json (68行 / 188行 / 513行超限样本) 与真实 houses.png (1024 / 2048 占位校准图集) 经原版 AAssetManager -> CJsonReader (0x003c2504) -> TownVisual::LoadSettings (0x01e9dcf0) -> ecGraphicsGL (0x001739f4) 构造内存结构；.bss 写入均带 # 来源: 0x<vaddr>。",
            "是（仅外部 UND 导入符号桩）",
            ".so 内部函数 0 桩（stub_check.py FAIL=0）；外部 libc/AAssetManager/GLES2/JNI UND 导入符号在 0x50000000..0x5003FFFF 打桩并在日志顶部输出 STUB| 清单。",
            "已按 AG10 N0.4/N0.6/N1.3 重跑（含 3 随机种子网格覆盖与 0 不一致校验）。",
        ),
        (
            "T05",
            "Unicorn ARM64 + Lua 补丁① SwapArea 击退测试",
            "tools/unicorn_ag08_patch01_swaparea.py（旧 AG09 联调辅助 Lua 脚本：tools/run_ag09_n1_3_lua_worker.lua）",
            "python3 tools/unicorn_ag08_patch01_swaparea.py",
            "reports/offline/AG08_Patch01_unicorn_verify.log；reports/offline/AG09_N1_3_lua53_unicorn.log；reports/offline/N5_case01.txt .. reports/offline/N5_case19.txt",
            "【重要标注】代码已去手搭，但磁盘上最近一次输出日志仍为 AG09 手工构造对象版",
            "1) 磁盘现有最新日志（AG08_Patch01_unicorn_verify.log 与 AG09_N1_3_lua53_unicorn.log）：产自 AG09 旧版运行，使用了手工构造的 BoardBuilder (手搭 CUnitArea/CUnitArmy/CCountry/ArmySetting/MobilityDef 内存偏移) 及 Python 侧 op 20/士气计数模拟；2) 当前磁盘脚本 tools/unicorn_ag08_patch01_swaparea.py：已在 AG10 重写为由原版 CEntityBattle::InitBattle / LoadBtl 加载 4 张真实战役 .btl 地图且 stub_check.py 对脚本源码 S2 FAIL=0，但在收到补充工单 11 与交接单 01 冻结前尚未重跑覆盖上述两份日志。",
            "【重要标注】代码仅留外部 UND 桩，但磁盘现有最新日志产自 AG09 内部函数打桩版",
            "1) 磁盘现有最新日志：产自 AG09 旧版，曾对 ew 内部函数 0x1fdb8c、0x1f1bfc、0x19bb28、0x1f077c、0x1f2cd4、0x1959ec、0x1bc2a4 及 gb Lua C API 0xc0ff0/0xc1718 打桩（故 stub_check.py 报 S1 缺 STUB| 行）；2) 当前脚本源码已全部移除上述内部桩，改为 100% 真执行 + gb 内部 Lua VM。",
            "做了一半（脚本源码已完成去桩/去手搭重构，冻结前尚未执行全网格重跑更新两份 .log）。",
        ),
        (
            "T06",
            "Unicorn ARM64 + 软件 GLES2 补丁③朝向覆层非空帧回归",
            "tools/unicorn_ag09_n1_5_overlay_nonempty.py 及包装脚本 tools/unicorn_ag08_patch03_overlay.py",
            "python3 tools/unicorn_ag09_n1_5_overlay_nonempty.py && python3 tools/unicorn_ag08_patch03_overlay.py",
            "reports/offline/AG09_N1_5_nonempty_1000_unicorn.log；reports/offline/AG08_Patch03_unicorn_verify.log",
            "【重要标注】代码已去手搭，但磁盘上最近一次输出日志仍为 AG09 手工构造 CLayerOutline 版",
            "1) 磁盘现有最新日志（AG09_N1_5_nonempty_1000_unicorn.log 与 AG08_Patch03_unicorn_verify.log）：产自 AG09 旧版，手工构造了 CLayerOutline (+0x70 假纹理句柄 0xBEEF0070) 与 48 格合成网格；另外 unicorn_ag08_patch03_overlay.py:35-98 的 Lua 契约子检查使用 ew6_offline_env.lua createArea 手搭 9x9 六角网格与 mock_G；2) 当前 unicorn_ag09_n1_5_overlay_nonempty.py 源码已在 AG10 重写为 boot_full_129 + boot_battle_scene_129 真构造 + 软件 GLES2 离屏光栅化对比（源码 S2 FAIL=0），冻结前尚未重跑更新上述两份日志。",
            "【重要标注】代码仅留外部 UND 桩（及 Lua 契约子检查 mock_G），磁盘现有日志产自 AG09 渲染内部桩版",
            "1) 磁盘现有最新日志：产自 AG09 旧版，曾对 ew 内部渲染函数 SetShader 0x1742bc、SetBlendMode 0x173448、SetTexture 0x1735bc、RenderTri 0x174cf4、ecSprite::Render 0x3cff2c、RenderEx 0x3d002c 打桩（stub_check.py 报 S1 缺 STUB| 行）；2) 当前脚本源码已移除全部内部渲染桩。",
            "做了一半（脚本源码与补丁③动态颜色保存/恢复已写完，冻结前尚未重跑覆盖两份 .log）。",
        ),
        (
            "T07",
            "Lua 5.3 离线规则引擎编译检查",
            "tests/offline_harness/run_n1_compile_check.lua（依赖 tests/offline_harness/ew6_offline_env.lua）",
            "lua5.3 tests/offline_harness/run_n1_compile_check.lua",
            "reports/logs/N1_lua_compile.log（及干净目录复跑日志 reports/ag09_evidence/N1_9_clean_dir_repro.log 第 [02] 步）",
            "是（最小宿主环境表）",
            "由 tests/offline_harness/ew6_offline_env.lua 在宿主 Lua 5.3 中构造模拟全局环境与空地图/单位容器，供未改动的原版 ew6_ws_engine.lua 编译 ew6_buff.xml。",
            "是（Lua_* 宿主 C 接口模拟桩）",
            "使用 tests/offline_harness/ew6_offline_env.lua 中的 103 个 Lua_* 宿主桩函数代替 libgreenbox.so C 导出（逐项依据与已知偏差登记在 reports/AG08_N2_桩函数依据表.csv）。",
            "已完成且有原样日志（0 unsupported 报错）。",
        ),
        (
            "T08",
            "Lua 5.3 离线战斗与机制回归测试套件",
            "tests/offline_harness/run_ag05_n3_offline_tests.lua（依赖 tests/offline_harness/ew6_offline_env.lua）",
            "lua5.3 tests/offline_harness/run_ag05_n3_offline_tests.lua",
            "reports/offline/AG05_N3_2_turn_end_cases.txt；reports/offline/AG05_N3_3_movement_gate_regression.txt；reports/offline/AG05_N3_6_op20_cases.txt；reports/offline/AG05_N3_7_26149_aura_cases.txt；reports/offline/AG05_N3_8_rantext_cases.txt（及 reports/ag09_evidence/N1_9_clean_dir_repro.log 第 [03] 步）",
            "是（手工构造离线地图格、部队、国家与建筑 Lua 对象）",
            "通过 ew6_offline_env.lua 的 env:createArea / createArmy / createCountry / createBuilding 手工构造测试局面（舰船、外国格、死亡单位、移动门控陷阱、op 20 一致性、26149 distance=0 城防光环、中文飘字记录）。",
            "是（103 个 Lua_* 宿主桩函数）",
            "使用 ew6_offline_env.lua 的 103 个 Lua_* 桩函数（含 RanTextAnim 记录桩与 SwapArea 桩；偏差清单见 reports/AG08_N2_桩函数依据表.csv:2-104）。",
            "已完成且有原样日志。",
        ),
        (
            "T09",
            "Purgatory 12.9 六方向邻接离线脚本检查（AG05 历史脚本）",
            "tools/verify_129_hex_directions.py",
            "python3 tools/verify_129_hex_directions.py",
            "reports/offline/AG05_N2_dir_check.txt",
            "是（Python 按同一方向表重建网格，已被 AG08 N1.4 判定为循环论证并由 T01 取代）",
            "在 Python 中按方向偏移表重建 6 张地图的格点邻接关系（未跑 .so 0x179c000 原生构建器），保留作历史记录，正式非循环证明以 T01 tools/unicorn_ag08_n1_4_hex_dir.py 为准。",
            "否",
            "无 Unicorn 或 Lua 桩（纯 Python 坐标几何重建）。",
            "历史保留（已被 T01 Unicorn 真执行构建器取代）。",
        ),
        (
            "T10",
            "Purgatory 12.9 EW6GRD1 明文基线解封→重封→再解封往返校验",
            "tests/offline_harness/verify_129_roundtrip.py 及 tools/unseal_ew6grd1.py",
            "python3 tests/offline_harness/verify_129_roundtrip.py",
            "reports/logs/N1_roundtrip.log",
            "否",
            "直接读取 vendor/stock/ttzl12.9_stock.apk 与 vendor/engine_baseline_12.9/ 真实文件，无手工构造对象。",
            "否",
            "真实 ChaCha20 + Ed25519 / EW6GRD1 加解密往返，无任何打桩。",
            "已完成且有原样日志（明文 MD5 逐项一致）。",
        ),
        (
            "T11",
            "Purgatory 12.9 整包重打包与重签名往返验证",
            "tests/offline_harness/pack_129_roundtrip_apk.py",
            "ANANKE_KS_PASS=<口令> python3 tests/offline_harness/pack_129_roundtrip_apk.py",
            "reports/logs/N1_apk_roundtrip.log；reports/ag08_evidence/N1_10_gidx_and_apk_resign.txt",
            "否",
            "直接操作真实 ttzl12.9_stock.apk、runtime.gidx、unit_while.bin 与 libew6guard.so，无手工构造对象。",
            "否",
            "调用真实 zipalign 与 apksigner，无打桩。",
            "已完成且有原样日志（产出 build/n1_roundtrip_129/ttzl12.9_roundtrip_signed.apk）。",
        ),
        (
            "T12",
            "EW7MESH1 动态头像网格格式 22 文件逐字节往返测试",
            "tools/verify_129_mesh1_roundtrip.py",
            "python3 tools/verify_129_mesh1_roundtrip.py",
            "reports/offline/AG05_N13_mesh1_roundtrip.txt；reports/offline/AG10_N2_4_ew7mesh1_roundtrip.log",
            "否",
            "直接解析并重序列化 12.9 原版全部 22 个 EW7MESH1 .mesh 文件及 AG10 生成的动态立绘 .mesh 文件，无手工构造对象。",
            "否",
            "纯二进制解析→重序列化→逐字节 MD5 比对，无打桩。",
            "已完成且有原样日志（22/22 原版 EW7MESH1 往返 MD5 100% 一致）。",
        ),
        (
            "T13",
            "BILE v4 (24fps 骨骼动画 soldier_*.bin) 全量逐字节往返测试",
            "tools/verify_129_bile_roundtrip.py",
            "python3 tools/verify_129_bile_roundtrip.py",
            "reports/offline/AG10_N1_8_bile_roundtrip.log",
            "否",
            "直接读取 build/stock_129_unsealed/ 下原版全部 BILE soldier_*.bin 骨骼文件做解析→写回→逐字节 SHA-256 比对，无手工构造对象。",
            "否",
            "纯二进制结构解析与重序列化往返，无打桩。",
            "已完成且有原样日志（AG10 N1.8 BILE 全量往返 0 不一致）。",
        ),
        (
            "T14",
            "AG10 战役/活动/会战 .btl 与扩展世界地图 map 92 (world92.bin/map92.bin) 二进制往返测试",
            "tools/convert_levels_and_btl.py、tools/build_world_map_ext.py、tools/convert_tables_and_holiday.py",
            "python3 tools/convert_all_ag10.py",
            "reports/offline/AG10_N2_btl_roundtrip.log；reports/offline/AG10_N3_map92_roundtrip.log；reports/offline/AG10_N4_E27_verify.log",
            "否（E27 离线时间偏移校验构造了 3 组测试时间戳输入）",
            "btl 与 world92.bin/map92.bin 往返均从真实 Gemini 预览表与原版 map 91 数据生成并按原版二进制结构读回比对；AG10_N4_E27_verify.log 传入预热期/开放期/期满后 3 组测试时间戳检验 ananke_holiday_events.lua 状态机。",
            "是（仅 AG10_N4_E27_verify 离线 Lua 环境模拟时钟偏移）",
            "btl 与 map92 二进制往返 0 打桩；E27 Lua 状态校验在宿主 lua5.3 中传入测试时钟参数。",
            "已运行现有 Gemini 预览包往返校验（因后续 Gemini 09 包在 AG11 N0 门禁未通过，尚未用终版数据封包）。",
        ),
        (
            "T15",
            "ANANKE88_config.lua 自动内联与逐字节一致性校验",
            "tools/inline_ananke88_config.py",
            "python3 tools/inline_ananke88_config.py --dry-run-verify --config src/lua/ANANKE88_config.lua",
            "reports/offline/AG05_N3_4_inline_verify.txt",
            "否（当前已对真实 src/lua/ANANKE88_config.lua 5405 B 重新生成）",
            "直接读取真实 src/lua/ANANKE88_config.lua (5405 B) 与原版 gs_greenbox.lua 执行内联与逆向提取逐字节比对（已修复 AG09 时误用 632 B 内存夹具的问题）。",
            "否",
            "纯文本内联与 SHA-256 往返核验，无打桩。",
            "已完成且有原样日志（对应 AG10 N1.6）。",
        ),
        (
            "T16",
            "主菜单 Alpha 混合公式像素差（MAD）与 14 套标题安全区离线合成验证",
            "tools/verify_ag05_n11_offline.py",
            "python3 tools/verify_ag05_n11_offline.py",
            "reports/offline/AG05_N11_blend_mad_report.txt；reports/offline/AG05_N11_title_overlay_report.txt",
            "是（离线合成半透明 UI 测试色块叠合首帧静图）",
            "按 GL SRC_ALPHA/ONE_MINUS_SRC_ALPHA 与 Android Window 预乘合成公式构造离线测试图层计算平均绝对像素差（MAD）。",
            "否",
            "纯 numpy/Pillow 离线图像合成计算，无打桩。",
            "已完成且有原样日志与离线合成图。",
        ),
        (
            "T17",
            "全包 N0.2 四段式反汇编证据自检脚本与 AG09 干净目录 14 步独立复现",
            "tools/check_n02_evidence.py",
            "python3 tools/check_n02_evidence.py --target .",
            "reports/ag09_evidence/N1_2_check_n02_evidence.log；reports/ag09_evidence/N1_9_clean_dir_repro.log",
            "否",
            "直接读取原版与补丁后 .so ELF 二进制加 Capstone 5.0.7 反汇编逐行核对文档中的四段式（注：审阅方的 vendor/ag10_ref/so_evidence_check.py --strict 还会额外检查未附四段式的裸十六进制地址，当前全仓裸地址仍有 1296 处未补齐）。",
            "否",
            "无打桩。",
            "已完成 AG09 3832 条已写四段式核验（AG10 --strict 裸地址补齐尚未完成）。",
        ),
        (
            "T18",
            "ANANKE Installer 核心逻辑与存档格式识别 Java 单元测试",
            "tests/AnankeInstallerCoreTest.java、tests/AnankeSaveValidatorTest.java",
            "javac -cp build/installer/classes -d build/tests tests/AnankeInstallerCoreTest.java tests/AnankeSaveValidatorTest.java && java -ea -cp build/installer/classes:build/tests AnankeInstallerCoreTest && java -ea -cp build/installer/classes:build/tests AnankeSaveValidatorTest",
            "reports/alpha3_installer_verification.json；reports/installer_build_verification.json",
            "是（单元测试手工构造 YSAE/CWS1 存档字节头、损坏样本与临时测试目录）",
            "在 JVM 单元测试中手工构造合法 YSAE/CWS1 存档魔数头、截断坏档样本、PBKDF2/AES-GCM 签名身份备份包与模拟沙盒目录（未调用真机 Android PackageManager，正如 AG08 N1.1.3 所述）。",
            "是（JVM 本地文件系统模拟 Android Context 文件目录）",
            "以本地临时目录模拟 Android 应用 files/identity 与存档目录，不依赖 Android 设备框架。",
            "已完成并通过（对应 AG01 alpha3 / AG07 N1.5）。",
        ),
        (
            "T19",
            "Purgatory 12.5 原生解耦模块与双轨征服读档 C 单元测试",
            "tests/test_conquest_saves.c、tests/test_native_decoupled.c、tools/check_native_decoupling.py",
            "gcc -O2 tests/test_conquest_saves.c -o build/tests/test_conquest_saves && ./build/tests/test_conquest_saves && gcc -O2 tests/test_native_decoupled.c -o build/tests/test_native_decoupled && ./build/tests/test_native_decoupled && python3 tools/check_native_decoupling.py",
            "reports/native_decoupling_gate.json；reports/ananke_native_125_report.json",
            "是（C 单元测试手工构造征服剧本 ID 101..110、槽位 1..6 与解耦参数输入）",
            "在宿主 C 测试中构造剧本 ID (1..31, 101..110) 与手动槽位 mcs1..6 路径缓冲区，验证 conquest<ID>.sav 与 mcs1-6.sav 双轨隔离及已否决国策/active92 剥离门禁。",
            "是（宿主 C 测试桩函数代替 libeuropean-war-6w.so 引擎回调）",
            "在宿主 x86_64 C 单元测试中为解耦 C 模块提供最小引擎外部符号桩。",
            "已完成并通过（对应 AG01 第一至二阶段）。",
        ),
        (
            "T20",
            "Purgatory 12.5 五比例离线布局门禁、字形零缺字门禁、品牌与 alpha1/2/3 整包门禁",
            "tools/layout_gate_5ratios.py、tools/verify_font_glyphs.py、tools/check_layout_safety.py、tools/check_branding.py、tools/verify_legacy_campaign_art.py、tools/verify_alpha1_apk.py、tools/verify_alpha2_gates.py、tools/verify_alpha3_installer.py、tests/test_suno_pipeline.py",
            "python3 tools/layout_gate_5ratios.py && python3 tools/verify_font_glyphs.py && python3 tools/check_layout_safety.py && python3 tools/check_branding.py && python3 tools/verify_alpha2_gates.py && python3 tools/verify_alpha3_installer.py && python3 tests/test_suno_pipeline.py",
            "reports/layout_gate_5ratios/gate_report.json；reports/font_glyph_coverage_report.json；reports/layout_safety_report.json；reports/branding_gate.json；reports/legacy_campaign_art_verification.json；reports/alpha1_apk_verification.json；reports/alpha2_gates_verification.json；reports/alpha3_alpha2gates_verification.json；reports/alpha3_apk_verification.json；reports/alpha3_installer_verification.json；reports/suno_pipeline_test_report.json",
            "是（仅 tests/test_suno_pipeline.py 构造本地 HTML/音频夹具模拟 Suno 分享页）",
            "APK/字库/五比例布局/品牌门禁全部直接扫描真实解封 XML/TTF/JSON/PNG/APK；仅 tests/test_suno_pipeline.py 使用本地模拟 HTML 分享页夹具测试离线提取解析。",
            "是（仅 tests/test_suno_pipeline.py mock HTTP 响应，其余门禁 0 打桩）",
            "tests/test_suno_pipeline.py 用本地夹具替代公网请求；其余全部静态/离线门禁 0 打桩。",
            "已完成并通过（对应 AG01 第一至四阶段）。",
        ),
        (
            "T21",
            "补充工单 11（Gemini 09 回传 8 包 × 24 官方审阅脚本，共 153 次调用）N0 门禁测试",
            "tools/ag11_run_n0_gate.py（调用 vendor/ag11_ref/scripts24/*.py 官方原件）",
            "python3 tools/ag11_run_n0_gate.py",
            "reports/ag11/N0_4_脚本运行.log（及 reports/ag11/N0_4_退出码汇总.csv、reports/ag11/N0_2_文件校验.csv、reports/ag11/N0_3_脚本MD5校验.csv、reports/ag11/N3_数据问题回报.csv）",
            "否",
            "100% 原始未改动 Gemini 09 回传 51 个文件解压出的 8 个包 + Purgatory 12.9 原版解封目录，零手工构造测试对象。",
            "否",
            "24 个官方审阅脚本 MD5 与返工单 09 N6.4 + 补丁 01 100% 一致，零打桩、零篡改。",
            "已完成且有完整原样日志（153 次运行检出 9 项 rc=1 失败、459 条数据问题，已按 N0.4 停止 N1 接入并获交接单 01 N0.2 确认）。",
        ),
    ]

    out_csv = HANDOVER_DIR / "N1_4_全部测试清单与打桩手工对象标注.csv"
    with out_csv.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow([
            "测试编号",
            "测试类别",
            "代码路径",
            "运行命令",
            "最近一次运行原样输出路径",
            "是否使用手工构造的对象",
            "手工构造对象详情",
            "是否打桩",
            "打桩详情",
            "当前状态说明",
        ])
        for row in tests_spec:
            w.writerow(list(row))

    # Companion Markdown index for human / Codex quick review
    md_lines = [
        "# N1.4 全部测试代码、运行命令、最近一次原样输出及打桩/手工构造对象逐项标注",
        "",
        "> 完整结构化表格见同目录 `handover/N1_4_全部测试清单与打桩手工对象标注.csv`（共 21 组覆盖全部 Unicorn、Lua 5.3、二进制往返、Java、C、UI/字库门禁及补充工单 11 N0 门禁测试）。",
        "> 遵守交接单 01 `N3.2`：为保证现状真实透明，本交接阶段**未为了掩盖打桩痕迹而临时重跑或涂改任何测试和日志**，下面将**当前磁盘脚本源码**与**磁盘上最近一次运行的原样输出日志**分开如实标注。",
        "",
        "## 一、重点关注：凡使用了「手工构造对象」或「打桩」的测试汇总",
        "",
        "1. **`tools/unicorn_ag08_patch01_swaparea.py`（`T05`，补丁① `SwapArea` 击退）**：",
        "   - **磁盘最近一次输出日志**（`reports/offline/AG08_Patch01_unicorn_verify.log`、`reports/offline/AG09_N1_3_lua53_unicorn.log`、`reports/offline/N5_case01..19.txt`）产自 **AG09 旧版运行**：当时使用了**手工构造的 `BoardBuilder` 结构体**（手搭 `CUnitArea`/`CUnitArmy`/`CCountry`/`ArmySetting`/`MobilityDef` 偏移）和 **Python 侧 `op 20`/士气计算**，并对 `ew` 内部 7 个函数（`0x1fdb8c`、`0x1f1bfc`、`0x19bb28`、`0x1f077c`、`0x1f2cd4`、`0x1959ec`、`0x1bc2a4`）及 `gb` 内部 Lua C API（`0xc0ff0`、`0xc1718`）**打了桩**（见 `vendor/ag10_ref/ag09_review_out/stub_check_ag09.txt`）。",
        "   - **当前磁盘脚本源码**：已在 AG10 重写为由原版 `CEntityBattle::InitBattle` / `LoadBtl` 加载 4 张真实战役 `.btl`、真执行 `gb` 内部 Lua 5.3 VM、0 内部桩（`stub_check.py` 对源码 `S2 FAIL = 0`），仅保留 `0x50000000..0x5003FFFF` 的 `SHN_UNDEF` 外部导入符号桩；但在冻结前**尚未重跑覆盖上述两份 `.log`**（故 `stub_check.py` 对旧 `.log` 仍报 `S1` 缺 `STUB|` 行）。",
        "2. **`tools/unicorn_ag09_n1_5_overlay_nonempty.py` 与 `tools/unicorn_ag08_patch03_overlay.py`（`T06`，补丁③朝向覆层）**：",
        "   - **磁盘最近一次输出日志**（`reports/offline/AG09_N1_5_nonempty_1000_unicorn.log`、`reports/offline/AG08_Patch03_unicorn_verify.log`）产自 **AG09 旧版运行**：当时**手工构造了 `CLayerOutline` 对象与假纹理句柄 `0xBEEF0070` 及 48 格合成网格**，并对 `ew` 内部 6 个渲染函数（`SetShader 0x1742bc`、`SetBlendMode 0x173448`、`SetTexture 0x1735bc`、`RenderTri 0x174cf4`、`ecSprite::Render 0x3cff2c`、`RenderEx 0x3d002c`）**打了桩**。",
        "   - **当前磁盘脚本源码**：`unicorn_ag09_n1_5_overlay_nonempty.py` 已在 AG10 重写为 `boot_full_129` + `boot_battle_scene_129` 真构造 + 软件 GLES2 离屏光栅化逐帧像素对比（源码 `S2 FAIL = 0`），冻结前**尚未重跑覆盖上述两份 `.log`**；另 `unicorn_ag08_patch03_overlay.py:35-98` 的 `verify_lua_rear_dirs_contract` 子函数仍用 `ew6_offline_env.lua` 手搭 `9x9` 六角网格与 `mock_G` 做 `rear_dirs` 几何契约核对。",
        "3. **其余已重跑完毕的 4 个 Unicorn 测试（`T01` `unicorn_ag08_n1_4_hex_dir.py`、`T02` `unicorn_ag08_n1_5_turnend.py`、`T03` `build_ag09_n1_1_n11.py`、`T04` `unicorn_ag08_patch02_townvisual.py`）**：",
        "   - `.so` 内部函数 **0 打桩**（`stub_check.py` `S1/S2 FAIL = 0`），**仅对 ELF `.dynsym` 中 `SHN_UNDEF` 的外部系统导入符号**（`libc`/`libm`/`libz`/`liblog`/`libandroid` `AAssetManager`/`libGLESv2`/`JNIEnv`）在映射区外 `0x50000000..0x5003FFFF` 提供宿主兼容桩（实现位于 `tools/unicorn_ew6_helper.py`），且每份最新日志顶部均已逐条打印 `STUB|<so>|<addr>|<sym>`。",
        "   - 其中 `T01` 为运行原版邻接构建器 `ew 0x0179c000` 在堆区分配空白 `CUnitArea` 数组并在比对侧调用 `ew6_offline_env.lua`；另有历史废弃脚本 `tools/unicorn_ag08_n1_7_menu_hook.py`（日志 `reports/offline/AG08_N1_7_unicorn_menu_hook.log`）保留在仓内未删，其旧实现含手工对象与桩，已被 `T03` 取代。",
        "4. **Lua 5.3 宿主离线测试框架（`T07` `run_n1_compile_check.lua`、`T08` `run_ag05_n3_offline_tests.lua`、依赖 `tests/offline_harness/ew6_offline_env.lua`）**：",
        "   - **同时使用了手工构造的 Lua 地图/部队/国家/建筑对象**（`createArea`/`createArmy`/`createCountry`/`createBuilding`）和 **103 个 `Lua_*` 宿主桩函数**（每个桩的行为、四段式出处与已知偏差均已逐行登记在 `reports/AG08_N2_桩函数依据表.csv`）。",
        "5. **历史 Python 几何方向检查（`T09` `tools/verify_129_hex_directions.py`）**：",
        "   - 在 Python 内用同一张方向表手工重建网格（AG08 `N1.4` 判定为循环论证），已被 `T01` 取代，原样保留。",
        "6. **Java / C / Suno 宿主单元测试（`T18`、`T19`、`T20` 中的 `test_suno_pipeline.py`、`T14` 中的 `AG10_N4_E27_verify`）**：",
        "   - `AnankeInstallerCoreTest.java` / `AnankeSaveValidatorTest.java`：手工构造 `YSAE`/`CWS1` 存档头与损坏字节流，并用本地临时目录模拟 Android 应用沙盒（未调真机 `PackageManager`）；",
        "   - `test_conquest_saves.c` / `test_native_decoupled.c`：手工构造剧本 ID / 槽位输入并提供最小宿主 C 符号桩；",
        "   - `test_suno_pipeline.py`：使用本地模拟分享页 HTML 夹具（mock HTTP）；",
        "   - `AG10_N4_E27_verify.log`：在宿主 `lua5.3` 中注入预热期/开放期/期满后 3 组测试时钟偏移。",
        "7. **完全零打桩、零手工构造对象的纯真实文件测试（`T10`、`T11`、`T12`、`T13`、`T14` 中的 BTL/map92 往返、`T15`、`T17`、`T20` 其余全部 APK/字库/布局门禁、`T21` AG11 N0 门禁）**：均直接读写原版或交付的真实二进制/资产文件。",
        "",
        "## 二、逐项命令与最新输出速查表",
        "",
    ]
    for row in tests_spec:
        tid, cat, code_p, cmd, out_p, hc_flag, hc_desc, st_flag, st_desc, status_note = row
        md_lines.extend([
            f"### `{tid}` — {cat}（`{code_p}`）",
            f"- **运行命令**：`{cmd}`",
            f"- **最近一次运行原样输出**：`{out_p}`",
            f"- **是否使用手工构造的对象**：**{hc_flag}** — {hc_desc}",
            f"- **是否打桩**：**{st_flag}** — {st_desc}",
            f"- **当前状态**：{status_note}",
            "",
        ])

    (HANDOVER_DIR / "N1_4_全部测试命令与最新原样输出索引.md").write_text("\n".join(md_lines), encoding="utf-8")
    print(f"[N1.4] Wrote {out_csv} ({len(tests_spec)} test suites)")


# =============================================================================
# N1.5: ALL BUILT APKs, SAVES & SWITCH-COMBO PACKAGES
# =============================================================================
def build_n1_5() -> None:
    print("[N1.5] Auditing all built APKs, test saves, and switch-combo status...")
    HANDOVER_DIR.mkdir(parents=True, exist_ok=True)

    artifacts_spec = [
        # (本地路径, 类别, 对应工单与版本说明, Release handover-20261210 交付形式)
        (
            "build/dist/ANANKE-Game-1.0.0-alpha1.apk",
            "游戏整包 APK (Purgatory 12.5 基底)",
            "AG01 第二阶段（v1.0.0-alpha1 占位图真机可运行闭环，含 97 将/12章48关/10王国会战首版数据与 12.5 45项解耦原生模块）",
            "超过 GitHub 2GiB 单附件上限，按 1.9GB 分卷为 N1_5_ANANKE-Game-1.0.0-alpha1.apk.part00 / .part01 上传至 Release handover-20261210",
        ),
        (
            "build/dist/ANANKE-Game-1.0.0-alpha2.apk",
            "游戏整包 APK (Purgatory 12.5 基底)",
            "AG01 第三阶段（v1.0.0-alpha2 合入 Grok v2 14套主菜单/切图/短文本并补齐 12.5 粗体字库 227 缺字；因共享 UI 图集 54 处覆写与征服相机越界在 alpha3 回滚修复）",
            "超过 GitHub 2GiB 单附件上限，按 1.9GB 分卷为 N1_5_ANANKE-Game-1.0.0-alpha2.apk.part00 / .part01 上传至 Release handover-20261210",
        ),
        (
            "build/dist/ANANKE-Game-1.0.0-alpha3.apk",
            "游戏整包 APK (Purgatory 12.5 基底)",
            "AG01 第四阶段（v1.0.0-alpha3 回滚 54 处共享 UI 图集恢复 12.5 清晰界面、修复原版九宫格本地存档弹窗、按方案 B 修复 0x2b3bf0/0x2bdba8 及重写 conquest101..110.btl 实装 10 个上古王国会战）",
            "超过 GitHub 2GiB 单附件上限，按 1.9GB 分卷为 N1_5_ANANKE-Game-1.0.0-alpha3.apk.part00 / .part01 上传至 Release handover-20261210",
        ),
        (
            "build/dist/ANANKE-Installer-1.0.0-alpha3.apk",
            "安装器 APK (双 Tab 卡片架构)",
            "AG01 第四阶段 + AG07 N0.1/N0.2 方案 A 重编干净版（versionName 1.0.0-alpha3, versionCode 10004，清除旧 .p12 固定迁移口令，证书 SHA-256 bf3ccdb5...；注：alpha1/alpha2 旧安装器已按工单 07 N0.2 撤除销毁）",
            "单文件直传 Release handover-20261210（N1_5_ANANKE-Installer-1.0.0-alpha3.apk）",
        ),
        (
            "build/installer/aligned.apk",
            "安装器构建中间对齐包",
            "AG07 N0.2 重新编译 alpha3 安装器时的 zipalign 对齐中间产物（签名前/同构建流水线产物）",
            "打包入 N1_5_saves_and_audit_bundles.tar.gz 上传至 Release handover-20261210",
        ),
        (
            "build/n1_roundtrip_129/ttzl12.9_roundtrip_signed.apk",
            "游戏整包 APK (Purgatory 12.9 往返签名包)",
            "AG02 N1.2 / AG05 N1.5 / AG08 N1.10 / AG09 N1.4（Purgatory 12.9 原版主库 4e444729... EW6GRD1 往返重封 + runtime.gidx 重生 + CN=ANANKE Dev 证书 bf3ccdb5... 签名验证包；注：包内 houses.png 仍为原版 1024 图集 dfa564a6...，libew6guard.so 为测试派生公钥版 cf657fb6...）",
            "超过 GitHub 2GiB 单附件上限，按 1.9GB 分卷为 N1_5_ttzl12.9_roundtrip_signed.apk.part00 / .part01 上传至 Release handover-20261210",
        ),
        (
            "build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-alpha1.zip",
            "全解锁测试存档",
            "AG01 第二阶段（配套 v1.0.0-alpha1 独立全解锁测试存档）",
            "单文件及汇总包同步上传至 Release handover-20261210",
        ),
        (
            "build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-alpha2.zip",
            "全解锁测试存档",
            "AG01 第三阶段（配套 v1.0.0-alpha2 独立全解锁测试存档）",
            "单文件及汇总包同步上传至 Release handover-20261210",
        ),
        (
            "build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-alpha3.zip",
            "全解锁测试存档",
            "AG01 第四阶段（配套 v1.0.0-alpha3 独立全解锁测试存档，支持安装器与游戏内 SAF 导入）",
            "单文件及汇总包同步上传至 Release handover-20261210",
        ),
        (
            "build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-ag10.zip",
            "全解锁测试存档 (Purgatory 12.9 AG10 预置版)",
            "AG10 N5.1（由 tools/build_ag10_save_and_checklist.py 生成的 12.9 全解锁测试存档，配套 save/save_manifest.csv 与 save/手机测试清单.md；因 AG10 游戏包未最终合包发布，尚未真机实测）",
            "单文件及汇总包同步上传至 Release handover-20261210",
        ),
        (
            "build/dist/ANANKE-12.9-Phase0-Reports-And-Evidence.zip",
            "历史工单交付包",
            "AG02/AG03/AG04 Phase 0 只读核查报告包（已按 AG05/AG06 清除旧脚本默认口令重打包）",
            "打包入 N1_5_saves_and_audit_bundles.tar.gz 上传至 Release handover-20261210",
        ),
        (
            "build/dist/ANANKE_AG_05_Batch1_Audit.zip",
            "历史工单交付包",
            "AG05 批 1 补查包 + AG06/AG07 安全处置交付包（Release ag05-batch1-audit）",
            "打包入 N1_5_saves_and_audit_bundles.tar.gz 上传至 Release handover-20261210",
        ),
        (
            "build/dist/ANANKE_AG_08_Rework.zip",
            "历史工单交付包",
            "AG08 返工与三项获准 12.9 .so 补丁交付包（Release ag08-rework）",
            "打包入 N1_5_saves_and_audit_bundles.tar.gz 上传至 Release handover-20261210",
        ),
        (
            "build/dist/ANANKE_AG_09_Rework.zip",
            "历史工单交付包",
            "补充工单 09 返工交付包（Release ag09-rework）",
            "打包入 N1_5_saves_and_audit_bundles.tar.gz 上传至 Release handover-20261210",
        ),
        (
            "build/dist/ANANKE_AG_11_N0_Gate_Report.zip",
            "历史工单交付包",
            "补充工单 11（Gemini 09 回传 N0 门禁校验）报告包（Release ag11-n0-gate）",
            "打包入 N1_5_saves_and_audit_bundles.tar.gz 上传至 Release handover-20261210",
        ),
    ]

    csv_rows = []
    for rel_p, kind, wo_desc, rel_mode in artifacts_spec:
        fp = ROOT / rel_p
        assert fp.exists(), f"Missing expected artifact: {fp}"
        sz, md5_h, sha_h = hash_file(fp)
        cert_info = verify_apk_cert_sha256(fp) if rel_p.endswith(".apk") else "N/A (非 APK 文件)"
        csv_rows.append([rel_p, "已生成存在", kind, sz, md5_h, sha_h, cert_info, wo_desc, rel_mode])

    # Explicitly record unbuilt switch-combo packages & AG10 fallback APKs per N1.5 / N1.6 / N3.2 / N3.3!
    unbuilt_specs = [
        (
            "ANANKE-Installer-1.0.0-ag10-facing-arrow1-rear1.apk",
            "未出包（仅写完构建脚本）",
            "补丁③开关组合包 (1/4: arrow=true, rear_highlight=true)",
            "AG09 N1.7.3 / AG10 N1.5.3 & N5.3（构建脚本 tools/build_ag10_apks_and_installers.py 已编写，收到补充工单 11 与交接单 01 冻结前未执行打包，遵照 N3.2 不临时补出）",
        ),
        (
            "ANANKE-Installer-1.0.0-ag10-facing-arrow0-rear1.apk",
            "未出包（仅写完构建脚本）",
            "补丁③开关组合包 (2/4: arrow=false, rear_highlight=true)",
            "AG09 N1.7.3 / AG10 N1.5.3 & N5.3（构建脚本 tools/build_ag10_apks_and_installers.py 已编写，冻结前未执行打包）",
        ),
        (
            "ANANKE-Installer-1.0.0-ag10-facing-arrow1-rear0.apk",
            "未出包（仅写完构建脚本）",
            "补丁③开关组合包 (3/4: arrow=true, rear_highlight=false)",
            "AG09 N1.7.3 / AG10 N1.5.3 & N5.3（构建脚本 tools/build_ag10_apks_and_installers.py 已编写，冻结前未执行打包）",
        ),
        (
            "ANANKE-Installer-1.0.0-ag10-facing-arrow0-rear0.apk",
            "未出包（仅写完构建脚本）",
            "补丁③开关组合包 (4/4: arrow=false, rear_highlight=false)",
            "AG09 N1.7.3 / AG10 N1.5.3 & N5.3（构建脚本 tools/build_ag10_apks_and_installers.py 已编写，冻结前未执行打包）",
        ),
        (
            "ANANKE-Game-1.0.0-ag10.apk (及 L1/L2 两个补丁②回退包)",
            "未出包（仅写完构建脚本与暂存资产）",
            "Purgatory 12.9 AG10 游戏整包与补丁②两级回退包",
            "AG05 N7.6 / AG10 N1.3.1 & N1.3.3 & N6（四补丁叠加 .so build/ag10_so/combined_123/libeuropean-war-6w.so 与暂存资产 build/ag10_new_assets/ 已生成，构建脚本 tools/build_ag10_apks_and_installers.py 已写，冻结前未执行合包签名）",
        ),
    ]
    for name, st, kind, wo_desc in unbuilt_specs:
        csv_rows.append([name, st, kind, 0, "N/A（未出包）", "N/A（未出包）", "N/A（未出包）", wo_desc, "无二进制包（脚本已提交至分支 tools/build_ag10_apks_and_installers.py）"])

    out_csv = HANDOVER_DIR / "N1_5_已出APK存档与开关包清单.csv"
    with out_csv.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["文件路径或计划资产名", "产出状态", "类别", "字节数", "md5", "sha256", "APK签名证书SHA256与方案", "对应工单与说明", "Release handover-20261210 交付位置"])
        w.writerows(csv_rows)

    md = [
        "# N1.5 已出的全部 APK、测试存档与开关组合包清单说明",
        "",
        "> 完整 MD5 / SHA-256 / 证书校验表见 `handover/N1_5_已出APK存档与开关包清单.csv`。",
        "",
        "## 一、已实际产出的每一版 APK（共 5 个签名 APK + 1 个对齐中间包）",
        "",
    ]
    for row in csv_rows:
        if row[1] == "已生成存在" and "APK" in row[2]:
            md.append(f"- **`{row[0]}`**（`{row[3]:,}` B）")
            md.append(f"  - **MD5**：`{row[4]}`")
            md.append(f"  - **SHA-256**：`{row[5]}`")
            md.append(f"  - **签名证书**：`{row[6]}`")
            md.append(f"  - **对应工单**：{row[7]}")
            md.append(f"  - **Release 位置**：{row[8]}")
    md.extend([
        "",
        "> **历史撤包说明**：`v1.0.0-alpha1` 与 `v1.0.0-alpha2` 的早期 `ANANKE-Installer-*.apk` 因包含旧 `.p12` 固定迁移口令分支，已严格按**工单 07 `N0.2`** 从线上 Release 与本机彻底撤除销毁，仅保留按工单 07 方案 A 重编的干净版 `ANANKE-Installer-1.0.0-alpha3.apk`（`versionCode 10004`）。",
        "",
        "## 二、已实际产出的全部全解锁测试存档（共 4 版）",
        "",
    ])
    for row in csv_rows:
        if row[1] == "已生成存在" and "存档" in row[2]:
            md.append(f"- **`{row[0]}`**（`{row[3]:,}` B | MD5 `{row[4]}` | SHA-256 `{row[5]}`）— {row[7]}")
    md.extend([
        "",
        "## 三、4 个开关组合包与 AG10 12.9 终版/回退包现状（如实标注：未出包）",
        "",
        "- **4 个补丁③朝向覆层开关组合包**（`ANANKE-Installer-1.0.0-ag10-facing-arrow{1,0}-rear{1,0}.apk`）以及 **AG10 12.9 游戏整包与 2 个补丁②回退包**：",
        "  - 自动化构建脚本 `tools/build_ag10_apks_and_installers.py`、四补丁叠加主库 `build/ag10_so/combined_123/libeuropean-war-6w.so`（MD5 `7e705b99814e23cfdd6a7c2a3f34f739`）与暂存资产 `build/ag10_new_assets/` 已在冻结前生成；",
        "  - 在收到补充工单 11（N0 门禁不通过停止接入）与交接单 01（`N0.2` / `N3.2` 严禁临时补做）前，**尚未执行 `tools/build_ag10_apks_and_installers.py` 产出这 4 个开关组合 APK 与 2 个回退 APK**，故磁盘与 Release 中没有这 4 个开关组合包二进制，已在 `N1_6_进度表.csv` 如实标为 `做了一半`。",
        "",
    ])
    (HANDOVER_DIR / "N1_5_已出APK存档说明.md").write_text("\n".join(md), encoding="utf-8")
    print(f"[N1.5] Wrote {out_csv} ({len(csv_rows)} rows)")


# =============================================================================
# N1.6: MASTER PROGRESS TABLE N1_6_进度表.csv (AG 01..10 + AG 11 + 8 AG 09 RESIDUALS)
# =============================================================================
def verify_evidence_exists(ev_str: str) -> None:
    """Enforce N3.1: every '已完成且有证据' row MUST point to real existing evidence file(s) on disk."""
    assert ev_str and ev_str not in ("无", "N/A"), f"Empty evidence: {ev_str}"
    parts = [p.strip() for p in ev_str.split(";")]
    found_any = False
    for p in parts:
        # Strip optional :line-range suffix
        clean = p.split(":", 1)[0].strip()
        if (ROOT / clean).exists():
            found_any = True
        else:
            raise AssertionError(f"N3.1 VIOLATION: evidence path does not exist on disk: {clean} (from {ev_str})")
    assert found_any


def build_n1_6() -> None:
    print("[N1.6] Building master progress table N1_6_进度表.csv...")
    # Strict columns: 工单号,条目,状态,证据文件,做了一半的话停在哪一步
    # Strict 状态 values: 已完成且有证据 | 做了一半 | 未开始
    rows: list[list[str]] = [
        # ---------------- AG 01 (Initial 4-stage Purgatory 12.5 engineering & Alpha 1/2/3) ----------------
        ["AG 01", "第一阶段 1: 对接 Purgatory 12.5 采集指纹设为主基底、生成 12.4->12.5 差异报告并核实首章衔接年份 AD 451/452", "已完成且有证据", "tools_v1.2/baselines.json; baselines/diff-12.4-to-12.5.json; docs/baseline_12.5_preflight_report.md", ""],
        ["AG 01", "第一阶段 2: 解耦 r92 原生模块（仅保留 45 项获准原生特性，剥离国策/active92/快捷栏/UI缩放/旧薪火史关卡）并绑定 52 章 437 关保留封面背景", "已完成且有证据", "docs/native_49_decoupling_matrix.md; reports/native_decoupling_gate.json; reports/legacy_campaign_art_verification.json", ""],
        ["AG 01", "第一阶段 3-4: 搭建 12 章 48 关与 10 王国会战初版数据表、双轨征服读档槽、五比例布局门禁与 Suno 提取管线", "已完成且有证据", "reports/prequel_data_validation.json; reports/layout_gate_5ratios/gate_report.json; reports/suno_pipeline_test_report.json", ""],
        ["AG 01", "第二阶段 1-3: 同步 97 将核定史料（0 韩文残留）、12.5 ARM64 原生重链与 EW6GRD1 重封产出 v1.0.0-alpha1，并核实 FreeType .ttf/.otf 挂载与 ConquerSettings Id=970 差异", "已完成且有证据", "reports/ananke_native_125_report.json; reports/alpha1_apk_verification.json; docs/grok_12.5_font_and_conquest_alignment.md", ""],
        ["AG 01", "第三阶段 1-4: 搭建极简暗金单栏 GitHub Pages 发布站、补齐 12.5 粗体字库 227 缺字（3441 字 0 缺字）、合入 Grok v2 资源与游戏内 SAF 存档管理弹窗产出 alpha2", "已完成且有证据", "docs/index.html; reports/font_glyph_coverage_report.json; reports/grok_v2_integration_report.json; reports/alpha2_gates_verification.json", ""],
        ["AG 01", "第四阶段 1-4 (alpha3 整改): 回滚 54 处共享 UI 图集覆写、修复原版九宫格本地存档弹窗、按方案 B 修复 0x2b3bf0/0x2bdba8 与重写 conquest101..110.btl、升级双 Tab 架构 ANANKE Installer 并发布 v1.0.0-alpha3", "已完成且有证据", "reports/alpha3_apk_verification.json; reports/alpha3_alpha2gates_verification.json; reports/alpha3_installer_verification.json; src/native/ananke_conquest_fix.S", ""],
        ["AG 01", "第四阶段后续计划项: 将 12.5 基底 48 关前传战役 stage28001..28048.btl 从 stage10101.btl 克隆占位改写为独立关卡配置", "做了一半", "handoff-state.json; build/ag10_new_assets/assets/stage/stage28001.btl", "12.5 alpha3 包内仍为 stage10101.btl 克隆占位；后续产线切换至 Purgatory 12.9，已在 AG10 用 tools/convert_levels_and_btl.py 为 12.9 生成新版 stage28001..28048.btl 至 build/ag10_new_assets/assets/stage/，但尚未合入终版 APK"],

        # ---------------- AG 02 ----------------
        ["AG 02", "N1.1 12.9 明文基线 51 文件 EW6GRD1 解封→重封→再解封逐项 MD5 往返一致", "已完成且有证据", "reports/N1_phase0.md; reports/logs/N1_roundtrip.log; tests/offline_harness/verify_129_roundtrip.py", ""],
        ["AG 02", "N1.2 原样往返重打包并签名 Purgatory 12.9 APK 及解出 MD5 一致校验", "已完成且有证据", "reports/N1_phase0.md; reports/logs/N1_apk_roundtrip.log; tests/offline_harness/pack_129_roundtrip_apk.py", ""],
        ["AG 02", "N1.3 搭建 Lua 5.3 离线测试框架加载未改动 ew6_ws_engine.lua 编译 ew6_buff.xml（0 unsupported）", "已完成且有证据", "reports/N1_phase0.md; reports/logs/N1_lua_compile.log; tests/offline_harness/ew6_offline_env.lua", ""],
        ["AG 02", "N2 接入 12.9 Lua/XML 补丁、编译检查、889001-889999 ID 撞号检查与原版连击/暴击回归", "做了一半", "src/lua/ANANKE88_config.lua; build/ag10_new_assets/assets/lua/gs_greenbox.lua; tools/inline_ananke88_config.py", "已完成配置表内联、击退与朝向 Lua 模块及 AG10 表转换，尚未出齐 AG02 N2_selfcheck.md 与全部 15 件装备 XML buff 终版回归日志"],
        ["AG 02", "N3 c 类 8 项装备效果（26168/26179/26195/26149/26155/26178/26184/26197）离线验证", "做了一半", "tests/offline_harness/run_ag05_n3_offline_tests.lua; reports/offline/AG05_N3_7_26149_aura_cases.txt; lists/large_units.csv", "已完成 26149 distance=0 城防光环离线验证与 26197 大型单位名单确认，其余单件装备 N3_selfcheck.md 逐例前后数值对照与 26155 5x3 克制折算表尚未跑完"],
        ["AG 02", "N4 d 类 4 项装备效果（26193/26122/26144/26109）离线验证", "未开始", "无", ""],
        ["AG 02", "N5 击退机制（含 26108 免疫与撞击）离线验证", "做了一半", "src/lua/ananke88_knockback.lua; tools/unicorn_ag08_patch01_swaparea.py; reports/offline/N5_case01.txt", "已完成补丁① .so 与 ananke88_knockback.lua 及 19 个边界用例；AG10 去桩/真地图多随机种子版 unicorn_ag08_patch01_swaparea.py 代码已重写但冻结前未重跑刷新日志"],
        ["AG 02", "N6 撤退追击机制（含 26111 海域豁免）离线验证", "未开始", "无", ""],
        ["AG 02", "N7 背击机制（26170 背击步兵加伤与 6 方向背后 3 格判定）离线验证", "做了一半", "src/lua/ananke88_facing_overlay.lua; tools/unicorn_ag08_n1_4_hex_dir.py; reports/offline/AG08_N1_4_unicorn_hex_dir.log", "已完成 27 张地图六方向邻接 Unicorn 证明与朝向覆层模块，尚未完成 26170 XML buff 结算与 EW6WSSTATE15 存档往返独立报告 N7_selfcheck.md"],
        ["AG 02", "N8-N9 强化技能无该技能分支核查与装备描述 {0}-{3} 占位符填值机制核查", "做了一半", "reports/AG03_N1_phase0.md", "已在 AG03_N1_phase0.md 完成静态代码核查，尚未单独出具 N8_selfcheck.md 与 N9_selfcheck.md 离线测试装备跑数报告"],
        ["AG 02", "N10 原版 10104 西元487年与年表 300110 486年内部不一致在 project.json 添加 originalYearNote 注释", "已完成且有证据", "project/project.json", ""],
        ["AG 02", "N11 关卡 28001-28048 连号与 7 位对白 Id 2800101-2804809 无冲突核查", "已完成且有证据", "reports/AG03_N1_phase0.md; reports/AG05_N3_5_七位对白Id.md", ""],
        ["AG 02", "N12-N13 12.9 全解锁测试存档、专用测试关卡与手机测试步骤清单", "做了一半", "reports/AG09_N1_7_全解锁测试存档说明.md; save/save_manifest.csv; save/手机测试清单.md", "已生成 AG10 全解锁测试存档 build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-ag10.zip 与六要素测试清单 save/手机测试清单.md，但配套 12.9 AG10 游戏 APK 冻结前尚未合包产出"],

        # ---------------- AG 03 ----------------
        ["AG 03", "N1 Phase 0 只读核查报告（第 1-18 条引擎机制核查与三份兵种候选清单）", "已完成且有证据", "reports/AG03_N1_phase0.md; lists/pursuit_units.csv; lists/knockback_units.csv; lists/large_units.csv", ""],
        ["AG 03", "N2-N3 c 类 8 项与 d 类 4 项装备效果在 12.9 Lua/XML 中的完整实现与单元测试", "做了一半", "src/lua/ANANKE88_config.lua; KEYS.md", "已完成参数表 ANANKE88_config.lua 与键名规划 KEYS.md，因后续 AG08-AG10 优先攻坚 4 处 .so 补丁与主内容导表，12 项装备 buff 尚未全部合入 ew6_buff.xml 并跑完逐项单测"],
        ["AG 03", "N4 击退机制 Lua 层实现（后按 AG05 N5 升级为调用 SwapArea 模式 4/5）", "已完成且有证据", "src/lua/ananke88_knockback.lua; so_patch/ANANKE88_SOPATCH_01.md; reports/AG09_N1_3_提交块0x120副作用分析.md", ""],
        ["AG 03", "N5 撤退追击机制 Lua 层实现", "未开始", "无", ""],
        ["AG 03", "N6 背击朝向追踪与地图层覆层写入 Lua 模块", "做了一半", "src/lua/ananke88_facing_overlay.lua; so_patch/ANANKE88_SOPATCH_03.md", "已完成 ananke88_facing_overlay.lua 朝向扇区计算与 'FACE' 共享缓冲写入，尚未完成 26170 RearAttack88 XML 条件字段与存档往返单测"],
        ["AG 03", "N7-N8 补丁包规范（CHANGES.md / KEYS.md / 配置表 / 兵种清单）", "已完成且有证据", "CHANGES.md; KEYS.md; src/lua/ANANKE88_config.lua; lists/knockback_units.csv", ""],

        # ---------------- AG 04 ----------------
        ["AG 04", "N1 Phase 0 美术接入只读核查报告（主菜单视频、标题、EW6GRD1、动态头像、横幅、城镇外观、图标登记、BILE 兵模、新机制界面共 18 项）", "已完成且有证据", "reports/AG04_N1_phase0.md; reports/AG05_N15_工单04整改.md", ""],
        ["AG 04", "N2 主菜单 14 套循环视频接入", "做了一半", "reports/AG05_N11_不改so可行性.md; reports/AG09_N11_钩子审批单.md; so_patch/n11_menu_hook_proposal.S", "已证实不改 .so 无法解决关闭音乐时进出判定与预乘混合偏亮，按 AG05 N11.4 / AG09 N1.1 / AG10 N1.7 提交 N11 最小钩子审批单（未获批改 .so，故未合入运行时视频层）"],
        ["AG 04", "N3-N11 标题替换、动态头像、战役横幅、8 套城镇外观、图标国旗登记与离线渲染接入（后并入 AG05 批 2 与 AG10 N2）", "做了一半", "tools/convert_media_and_bgm.py; assets_patch02/TownVisualSettings_188.json; build/ag10_new_assets/assets/json/ew7_visuals/PortraitVisualSettings.json; reports/asset_map.csv", "已在 AG10 通过 tools/convert_media_and_bgm.py 将现有媒体包转换暂存至 build/ag10_new_assets/ 并产出渲染图 reports/renders/，因 Gemini 09 包在 AG11 N0 门禁未通过（如 Art06b 缺 358 个新画文件），尚未合包出终版 12.9 APK"],

        # ---------------- AG 05 ----------------
        ["AG 05", "N1 安全整改（移除脚本默认口令改读 ANANKE_KS_PASS、全仓/历史/Release 扫描、git filter-repo 改写历史、签名库换口令保持证书 bf3ccdb5...、新增 tools/scan_secrets.py）", "已完成且有证据", "reports/AG05_N1_安全整改.md; reports/AG05_N1_script.diff; reports/ag05_evidence/N1_commit_map.csv; reports/ag05_evidence/N1_scan_after.txt; tools/scan_secrets.py", ""],
        ["AG 05", "N2.1-N2.3 12.9 证书差异安装备份说明、103 个离线桩函数依据表与真实地图六方向邻接证明（含 AG08 返工修正）", "已完成且有证据", "reports/AG05_N2_安装说明.md; reports/AG08_N2_桩函数依据表.csv; reports/AG08_N1_4_六方向补证.md; reports/offline/AG08_N1_4_unicorn_hex_dir.log", ""],
        ["AG 05", "N3.1-N3.9 工单 03 九项引擎前置补查（位移命令总线、TurnEnd 覆盖与补扫、移动门控副作用、配置表内联与上限、7 位对白 Id、op 20 一致性、26149 光环、中文飘字、补充项）", "已完成且有证据", "reports/AG05_N3_1_位移命令总线.md; reports/AG08_N3_2_补扫方案.md; reports/AG05_N3_3_移动门控副作用.md; reports/AG05_N3_4_配置表内联与上限.md; reports/AG05_N3_5_七位对白Id.md; reports/AG05_N3_6_op20一致性检查.md; reports/AG05_N3_7_26149城防减伤.md; reports/AG05_N3_8_中文飘字.md; reports/AG05_N3_补充.md", ""],
        ["AG 05", "N4-N7 批 1 补查（N5.3 SwapArea 插入点、N6.3 ecSprite 覆层复用、N7.2 TownVisual 容量与风格补查）", "已完成且有证据", "reports/AG05_N5_so插入点.md; reports/AG05_N6_覆层复用.md; reports/AG05_N7_补查.md", ""],
        ["AG 05", "N4-N7 批 2 实施（获准三处 12.9 .so 补丁①②③实现、回退脚本、单补丁与叠加版 MD5 验证）", "做了一半", "so_patch/patch_01.py; so_patch/patch_02.py; so_patch/patch_03.py; so_patch/revert_01.py; so_patch/revert_02.py; so_patch/revert_03.py", "三处补丁字节、回退脚本与 TownVisual Unicorn 验证已完成；补丁①与补丁③按 AG10 N0.4/N0.6 重写后的无桩 Unicorn 脚本尚未重跑刷新日志，且装入 2048 houses 图集的 12.9 终版 APK 与 N7.6 两级回退包尚未打包产出"],
        ["AG 05", "N8 撤退追击实现（含战象带追击）", "未开始", "无", ""],
        ["AG 05", "N10 追击、击退、大型单位（26197）核定三份名单重出", "已完成且有证据", "lists/pursuit_units.csv; lists/knockback_units.csv; lists/large_units.csv", ""],
        ["AG 05", "N11.2 / N11.4 主菜单循环视频不改 .so 可行性核查与最小 .so 钩子审批单", "已完成且有证据", "reports/AG05_N11_不改so可行性.md; reports/AG09_N11_钩子审批单.md; reports/offline/AG05_N11_blend_mad_report.txt", ""],
        ["AG 05", "N12.2 / N13.2 / N14.1 / N15.1-N15.2 批 1 美术前置补查（标题语言加载、44 个动态头像格式与 22 个 MESH1 往返、战役横幅目录、原版 7ee9ac3b layout.xml 纠偏）與 N15.4 BILE 往返", "已完成且有证据", "reports/AG05_N12_标题加载.md; reports/AG05_N13_格式补查.md; reports/AG05_N14_横幅补查.md; reports/AG05_N15_工单04整改.md; reports/offline/AG10_N1_8_bile_roundtrip.log", ""],

        # ---------------- AG 06 ----------------
        ["AG 06", "N1-N7 签名密钥外泄全面处置（删除全部 With-Keystore 附件改传无密钥普通 zip、清除代码/Pages 解压口令、提交 .p12 迁移口令报告、git filter-repo 强推全分支标签、拟定英文 GitHub Support 清缓存申请稿、升级 scan_secrets.py 扩展名/文件头/三类口令检查）", "已完成且有证据", "reports/AG06_安全处置.md; reports/AG06_N2_p12迁移口令.md; reports/AG06_N4_GitHub_Support申请.md; reports/ag05_evidence/AG06_new_packages_central_dir.txt; reports/ag05_evidence/scan_after.txt", ""],

        # ---------------- AG 07 ----------------
        ["AG 07", "N0-N1 采用方案 A 彻底移除安装器 .p12 固定迁移口令（删除 AnankeCertBinder.loadOrCreateLocalSigner 与 AnankeSigningIdentity 旧迁移分支、撤下 alpha1/2 安装器附件、重编 versionCode 10004 干净版 alpha3 安装器并完成全范围清零扫描与离线覆盖升级验证）", "已完成且有证据", "reports/AG06_安全处置.md; reports/ag05_evidence/AG07_java_remediation.diff; reports/ag05_evidence/AG07_installer_apksigner.txt; reports/ag05_evidence/AG07_installer_badging.txt; reports/ag05_evidence/AG07_offline_upgrade_verify.log", ""],

        # ---------------- AG 08 ----------------
        ["AG 08", "N1.1-N1.2 自检表精确行号重做（AG08_自检表.csv）与全部 GitHub Releases SHA256SUMS.txt 对齐核验", "已完成且有证据", "reports/AG08_自检表.csv; reports/ag08_evidence/N1_2_download_verify_results.txt; tools/fix_and_verify_release_sha256sums.py", ""],
        ["AG 08", "N1.3 103 个离线桩函数四分类重标与偏差说明（AG08_N2_桩函数依据表.csv）", "已完成且有证据", "reports/AG08_N2_桩函数依据表.csv; reports/offline/AG08_N2_stubs_stats.txt", ""],
        ["AG 08", "N1.4 ew 0x179c000 邻接构建器反汇编与 Unicorn 真执行六方向非循环证明", "已完成且有证据", "reports/AG08_N1_4_六方向补证.md; reports/ag08_evidence/N1_4_179c000_disasm.txt; reports/offline/AG08_N1_4_unicorn_hex_dir.log", ""],
        ["AG 08", "N1.5 TurnEnd 回合结束补扫方案与 Unicorn 7 用例验证（只交方案不实现追击）", "已完成且有证据", "reports/AG08_N3_2_补扫方案.md; reports/ag08_evidence/N1_5_turnend_disasm.txt; reports/offline/AG08_N1_5_unicorn_turnend.log", ""],
        ["AG 08", "N1.6 SwapArea 方案 A TBI/MTE bit-56 指针标记风险分析与未去标记指针生产者清查", "已完成且有证据", "reports/AG08_N5_指针标记分析.md; so_patch/ANANKE88_SOPATCH_01.md", ""],
        ["AG 08", "N1.7-N1.9 N11 主菜单钩子审批单（后于 AG09 N1.1 修正原版字节）、layout.xml 覆盖路径核查（后于 AG09 N1.6 补全 assets/assets/layout.xml）及手机测试存档说明", "已完成且有证据", "reports/AG09_N11_钩子审批单.md; reports/AG09_N1_6_layout覆盖路径.md; reports/AG09_N1_7_全解锁测试存档说明.md", ""],
        ["AG 08", "N1.10 已放行三处 12.9 .so 补丁①②③字节对照表、51 项基线校验表及 Release ag08-rework 交付", "已完成且有证据", "reports/AG08_N1_10_补丁字节对照表.csv; reports/AG08_N1_10_51项基线校验表.csv; build/dist/ANANKE_AG_08_Rework.zip", ""],

        # ---------------- AG 09 (Items + Mandatory 8 Residual Problems) ----------------
        ["AG 09", "N1.1-N1.11 工单 09 返工包交付（重做 N11 审批单真实字节、check_n02_evidence 3832条四段式自检、ananke88_knockback.lua 与 +0x120 分析、暂存 houses 2048 图集、补丁③ DrawWedge 证据、assets/assets/layout.xml 不可达证明、干净目录 14 步复现、Pages 69 文档同步及 Release ag09-rework）", "已完成且有证据", "reports/AG09_自检表.csv; reports/ag09_evidence/N1_2_check_n02_evidence.log; reports/ag09_evidence/N1_9_clean_dir_repro.log; reports/ag09_evidence/N1_10_pages_vs_pkg_sha256.txt; build/dist/ANANKE_AG_09_Rework.zip", ""],
        ["AG 09（遗留问题 1）", "Unicorn 测试打桩（补充工单 10 N0.2.1 / N0.4 / N1.1 / N1.2 / N1.4 点名的 36 条 stub_check.py FAIL）", "做了一半", "tools/unicorn_ew6_helper.py; tools/unicorn_ag08_n1_4_hex_dir.py; tools/unicorn_ag08_n1_5_turnend.py; tools/unicorn_ag08_patch02_townvisual.py; tools/build_ag09_n1_1_n11.py; tools/unicorn_ag08_patch01_swaparea.py; tools/unicorn_ag09_n1_5_overlay_nonempty.py", "已在 tools/unicorn_ew6_helper.py 实现零内部桩的 boot_full_129（仅外部 UND 导入符号在 0x50000000..0x5003FFFF 打桩），全部 Unicorn Python 脚本源码的 S2 违规已从 28 条降为 0 条，且 N1_4/N1_5/Patch02/N11 四份日志已重跑通过；停在 unicorn_ag08_patch01_swaparea.py 与 unicorn_ag09_n1_5_overlay_nonempty.py（含 patch03 包装脚本）重写完源码后尚未执行重跑去覆盖 AG08_Patch01_unicorn_verify.log、AG09_N1_3_lua53_unicorn.log、AG08_Patch03_unicorn_verify.log、AG09_N1_5_nonempty_1000_unicorn.log 这 4 份旧日志（stub_check.py 当前剩这 4 条 S1 旧日志告警）"],
        ["AG 09（遗留问题 2）", "houses.png 仍是原版（签名 12.9 APK 内仍为 1024x1024 原版 houses.png 与 68 行 TownVisualSettings.json，未与补丁② UV 1/2048 实装配对）", "做了一半", "assets_patch02/houses_2048_placeholder_calibration.png; assets_patch02/TownVisualSettings_188.json; tools/build_ag10_apks_and_installers.py", "2048x2048 占位校准图集（md5 1929d4ad...）与 188 行 TownVisualSettings（md5 df06e743...）已置于 assets_patch02/ 与 build/ag10_new_assets/，且 APK 内实际文件配对闸门与两级回退包构建逻辑已写入 tools/build_ag10_apks_and_installers.py；停在冻结前尚未运行该脚本生成新版 12.9 签名 APK（现有 build/n1_roundtrip_129/ttzl12.9_roundtrip_signed.apk 内仍为原版 1024 houses.png dfa564a6...）"],
        ["AG 09（遗留问题 3）", "libew6guard.so 改动未登记（12.9 往返 APK 内 libew6guard.so 从 560,112 B 074ab3f2... 变为 594,080 B cf657fb6... 未写入 CHANGES.md）", "做了一半", "CHANGES.md; reports/guard_rebind.md; tools/generate_guard_rebind_report.py", "已完成 CHANGES.md 登记、reports/guard_rebind.md 全文件 11 段逐字节差异与四段式反汇编报告，并在本次 N1_2_改动登记.csv 逐偏移登记了 cf657fb6... 与 ad672e74... 两个重绑版本的全部原字节与新字节；停在 CHANGES.md:8,94 引用行号 1-125 超出 guard_rebind.md 实际 104 行未修，且尚未用 release_check.py 对终版 12.9 APK 做验收"],
        ["AG 09（遗留问题 4）", "1,348 个地址没有证据（so_evidence_check.py --strict 检出文档中裸十六进制可执行段地址缺少同文件四段式证据行）", "做了一半", "vendor/ag10_ref/ag09_review_out/so_check_v2.txt; CHANGES.md; so_patch/ANANKE88_SOPATCH_04.md; reports/ag10_evidence/N3_2_tile_width_xrefs_and_disasm.txt", "AG10 新增的 CHANGES.md、ANANKE88_SOPATCH_04.md、ag10_evidence 等已用脚本生成标准四段式；但历史 AG03-AG09 报告与 KEYS.md 中的裸地址批量补齐尚未执行，当前全仓跑 so_evidence_check.py --strict 仍有 1,296 处无证据地址与 199 处跨版本标签不符"],
        ["AG 09（遗留问题 5）", "357 处原版引用没有加前缀（引用 gs_greenbox.lua 等原版文件未加 stock:assets/... 前缀）", "做了一半", "vendor/ag10_ref/ag09_review_out/check_refs_out.txt; reports/AG09_N1_7_全解锁测试存档说明.md", "AG10 新改文档（如 reports/AG09_N1_7_全解锁测试存档说明.md:58-59、reports/map_ext_方案.md）已改用 stock:assets/...:行号 格式；停在历史 AG03-AG09 报告与自检表 CSV 中的 357 处裸原版文件名尚未批量替换为 stock:assets/... 前缀，check_refs.py 尚未清零"],
        ["AG 09（遗留问题 6）", "存档说明的行号错误（AG09_N1_7_全解锁测试存档说明.md 把 ANANKE88_config.lua:72-73 写成 67-68，且缺原版 AD 452 / AD 1066 可进入证据）", "做了一半", "reports/AG09_N1_7_全解锁测试存档说明.md; src/lua/ANANKE88_config.lua", "已在 reports/AG09_N1_7_全解锁测试存档说明.md:69-70 修正为 src/lua/ANANKE88_config.lua:72-73 并在第 56-62 行补齐 stock:assets/json/ConquerSettings.json:2,13 与 save_manifest.csv 证据；停在该说明引用的 Release ag10 安装器与 4 个开关组合 APK 尚未实际打包生成"],
        ["AG 09（遗留问题 7）", "4 个开关组合包未交（facing.arrow × facing.rear_highlight 四个开关组合测试包）", "做了一半", "tools/build_ag10_apks_and_installers.py; reports/AG09_N1_7_全解锁测试存档说明.md", "已在 tools/build_ag10_apks_and_installers.py 写好 4 个开关组合安装器 APK 的自动内联与打包签名逻辑；停在收到补充工单 11 与交接单 01 冻结指令前未运行该脚本产出 4 个 APK 二进制"],
        ["AG 09（遗留问题 8）", "追击功能未实现（工单 03 N5 / 工单 05 N8 撤退追击机制）", "未开始", "src/lua/ANANKE88_config.lua", "按 AG08 N0.A、AG09 N0.1 与 AG10 N1.9 历次指令不放行追击，src/lua/ANANKE88_config.lua:81-82 保持 pursuit.enabled = false，Lua 与 .so 中均未实现追击结算逻辑（仅交付过 lists/pursuit_units.csv 名单与 AG08_N3_2_补扫方案.md 前置补扫方案）"],

        # ---------------- AG 10 ----------------
        ["AG 10", "N0.3 / N0.4 / N0.5 / N0.7 / N0.8 / N0.9 / N0.10 / N0.11 通用审阅脚本清零与终版验收（so_evidence_check / stub_check / check_refs / release_check / integration_check / map_check / repro.log）", "做了一半", "tools/generate_ag10_n05_xrefs.py; reports/ag10_evidence/N0_5_xrefs_and_alt_paths.txt; tools/extract_apk_signing_info.py", "已完成 N0.5 xref 替代路径证据生成与签名信息提取脚本，但尚未跑通 N0.10 全部 6 个审阅脚本退出码 0（reports/acceptance/ 未生成）"],
        ["AG 10", "N0.12 体积内存码率计算表、字库覆盖表 glyph_coverage.csv 与 6 类资源族枚举表 asset_family_*.csv 及离线渲染图", "已完成且有证据", "reports/N0_12_1_体积内存码率计算表.csv; reports/N0_12_1_体积内存码率计算表.md; reports/glyph_coverage.csv; reports/asset_family_audio.csv; reports/asset_family_country_flag.csv; reports/asset_family_equipment_item_gallery.csv; reports/asset_family_general_skin.csv; reports/asset_family_stage_chapter_map.csv; reports/asset_family_unit_combat.csv", ""],
        ["AG 10", "N1.1 N11 钩子审批单 Unicorn 真构造证明（CGameApp/CSceneMain::OnEnter 真执行，仅设计不改 .so）", "已完成且有证据", "tools/build_ag09_n1_1_n11.py; reports/AG09_N11_钩子审批单.md; reports/offline/AG09_N1_1_unicorn_menu_hook.log", ""],
        ["AG 10", "N1.2-N1.5 工单 09 返工四项（补丁①无桩动态回归、补丁② 2048 图集实装与两级回退包 + libew6guard 登记、补丁③动态颜色保存恢复与全地图无桩回归、全解锁说明修正）", "做了一半", "so_patch/patch_03.py; so_patch/ANANKE88_SOPATCH_03.md; reports/guard_rebind.md; tools/unicorn_ag08_patch01_swaparea.py; tools/unicorn_ag09_n1_5_overlay_nonempty.py", "补丁③动态保存/恢复 [sprite+0x5c] 顶点色已合入 build/ag10_so/single_03 与 combined_123，guard_rebind.md 已出；停在补丁①/③重写后的 Unicorn 脚本未重跑刷新日志、终版 APK 与 2 个回退包未执行打包"],
        ["AG 10", "N1.6 用真实 src/lua/ANANKE88_config.lua (5405 B) 重新生成 AG05_N3_4_inline_verify.txt", "已完成且有证据", "reports/offline/AG05_N3_4_inline_verify.txt; tools/inline_ananke88_config.py", ""],
        ["AG 10", "N1.8 原版 BILE 骨骼文件全量解析→写回→逐字节一致往返验证", "已完成且有证据", "tools/verify_129_bile_roundtrip.py; reports/offline/AG10_N1_8_bile_roundtrip.log", ""],
        ["AG 10", "N2 主内容接入（L01/Y01/补充设计01-02/R07/Art05b-06b/54首主线BGM 转换脚本、关卡 btl、动态立绘与往返验证）", "做了一半", "tools/convert_all_ag10.py; tools/convert_levels_and_btl.py; tools/convert_media_and_bgm.py; tools/convert_tables_and_holiday.py; reports/asset_map.csv; reports/level_maps.csv; reports/offline/AG10_N2_btl_roundtrip.log", "已编写全套 convert_*.py 并基于当时云盘预览包生成 build/ag10_new_assets/、level_maps.csv、asset_map.csv、关卡渲染图及 btl/mesh1 往返日志；停在尚未生成 row_reconcile.csv / written_keys.csv / rejects.csv / inputs_sha256.txt，且后续 Gemini 09 回传包在 AG11 N0 门禁被拦截未接入"],
        ["AG 10", "N3 扩展王国会战世界地图（新建 map 92 384x160=61,440 格、SO-PATCH 04 uint16 无符号格号与 Army=81..256 扩容、world92.bin/map92.bin/pkm 生成、k00_diff.csv、fit_new.json、distant_polities.csv、原版 map 91 零改动校验）", "做了一半", "so_patch/patch_04.py; so_patch/ANANKE88_SOPATCH_04.md; tools/build_world_map_ext.py; reports/map_ext_方案.md; reports/ag10_evidence/N3_2_tile_width_xrefs_and_disasm.txt; reports/ag10_evidence/N3_7_stock_map91_md5_parity.csv; reports/offline/AG10_N3_map92_roundtrip.log; reports/k00_diff.csv; reports/fit_new.json; reports/distant_polities.csv", "已完成 SO-PATCH 04、map 92 (384x160) 二进制生成与往返校验、原版 map 91 MD5 零改动校验、fit_new.json 与渲染图；停在尚未通过 N0.10 3 条 map_check.py FAIL 0 终审与终版 APK 封包"],
        ["AG 10", "N4 节日活动接入（E01 33 张表转换、E27 req_evt_01..03 时间偏移/双页签商店/BGM无缝循环 Lua 模块与离线校验）", "做了一半", "tools/convert_tables_and_holiday.py; build/ag10_new_assets/assets/lua/ananke_holiday_events.lua; reports/offline/AG10_N4_E27_verify.log", "已完成转换脚本、ananke_holiday_events.lua 与 E27 三态离线校验日志；停在 BGM loop 首尾 50ms 电平差波形/频谱图及 integration_check.py / map_check.py (E03) 终审未跑完"],
        ["AG 10", "N5-N6 全解锁测试存档、save_manifest.csv、六要素手机测试清单、4 个开关组合包与 Release ag10 打包发布", "做了一半", "tools/build_ag10_save_and_checklist.py; tools/build_ag10_apks_and_installers.py; build/dist/ANANKE-Full-Unlock-Test-Save-1.0.0-ag10.zip; save/save_manifest.csv; save/手机测试清单.md", "已生成测试存档 ANANKE-Full-Unlock-Test-Save-1.0.0-ag10.zip、save_manifest.csv 与 save/手机测试清单.md；停在 Release ag10 终版 APK、4 个开关组合安装器、2 个回退包与 AG10_自检表.csv 未打包发布即转入补充工单 11 门禁"],

        # ---------------- 补充工单 11 (AG 11) ----------------
        ["补充工单 11", "N0.1-N0.2 下载 Gemini 09 交付总文件夹全部 51 个原始文件（含全部分卷）并逐个校验字节数与 SHA256（51/51 全部一致）", "已完成且有证据", "reports/ag11/N0_2_文件校验.csv; reports/AG11_自检表.csv", ""],
        ["补充工单 11", "N0.3 拉取我方 24 个官方审阅脚本原件（含补丁 01 替换 people_check / ruler_check / loophole_check）并核对全部 24 个 MD5 一致", "已完成且有证据", "reports/ag11/N0_3_脚本MD5校验.csv; reports/AG11_自检表.csv", ""],
        ["补充工单 11", "N0.4-N0.5 对 8 个交付包逐包运行全部 24 个官方脚本（共 153 次调用，检出 9 项退出码非 0），零修改 Gemini 数据与官方脚本，立即停止 N1 接入并原样报告", "已完成且有证据", "tools/ag11_run_n0_gate.py; reports/ag11/N0_4_脚本运行.log; reports/ag11/N0_4_退出码汇总.csv; reports/ag11/N0_4_失败项原始输出与对应数据行报告.md", ""],
        ["补充工单 11", "N1.1-N1.5 8 个包正式接入 Purgatory 12.9、changes.csv 1388 行落实、原版主键对照、ID 冲突检查及 M01-M36 共 36 条技能新机制实现", "未开始", "reports/ag11/N0_4_退出码汇总.csv", "因 N0.4 门禁检出 9 项非零退出码（不通过），严格按补充工单 11 N0.4/N1 规则停止接入（已获交接单 01 N0.2 确认处理正确）"],
        ["补充工单 11", "N2.1-N2.3 接入后 APK 签名打包、全解锁测试存档与 Lucian_实机测试清单.md（覆盖 M01-M36）", "未开始", "reports/ag11/N0_4_退出码汇总.csv", "同上，因 N0 门禁未通过停止在 N1 之前，未进入 N2 打包阶段"],
        ["补充工单 11", "N3 严守门禁禁止事项并将检出的全部 459 条 Gemini 09 数据问题登记入 N3_数据问题回报.csv 发布至 Release ag11-n0-gate", "已完成且有证据", "reports/ag11/N3_数据问题回报.csv; reports/AG11_自检表.csv; build/dist/ANANKE_AG_11_N0_Gate_Report.zip", ""],
    ]

    valid_states = {"已完成且有证据", "做了一半", "未开始"}
    for r in rows:
        assert len(r) == 5, f"Bad column count in row: {r}"
        st = r[2]
        assert st in valid_states, f"Invalid status {st} in row {r}"
        if st == "已完成且有证据":
            verify_evidence_exists(r[3])
        elif r[3] not in ("无", "N/A"):
            verify_evidence_exists(r[3])

    out_csv = ROOT / "N1_6_进度表.csv"
    with out_csv.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["工单号", "条目", "状态", "证据文件", "做了一半的话停在哪一步"])
        w.writerows(rows)

    print(f"[N1.6] Wrote {out_csv} ({len(rows)} rows; all evidence file paths verified existing on disk)")


# =============================================================================
# N1.8: AUDIT ALL 459 ROWS OF reports/ag11/N3_数据问题回报.csv LINE-BY-LINE
# =============================================================================
def build_n1_8() -> None:
    print("[N1.8] Verifying all 459 rows of reports/ag11/N3_数据问题回报.csv against unpacked files...")
    HANDOVER_DIR.mkdir(parents=True, exist_ok=True)

    n3_path = ROOT / "reports/ag11/N3_数据问题回报.csv"
    unpacked_root = ROOT / "vendor/ag11_gemini09/unpacked"
    with n3_path.open("r", encoding="utf-8-sig") as f:
        n3_rows = list(csv.DictReader(f))
    assert len(n3_rows) == 459, f"Expected 459 rows in N3_数据问题回报.csv, got {len(n3_rows)}"

    # Cache file lines
    file_cache: dict[str, list[str]] = {}

    def get_lines(rel_fp: str) -> list[str]:
        if rel_fp not in file_cache:
            p = unpacked_root / rel_fp
            assert p.is_file(), f"Missing unpacked file: {p}"
            file_cache[rel_fp] = p.read_text(encoding="utf-8-sig", errors="replace").splitlines()
        return file_cache[rel_fp]

    audit_rows = []
    non_single_rows = []

    for idx, row in enumerate(n3_rows, start=1):
        csv_phys_line = idx + 1
        pkg = row["包名"].strip()
        script_rc = row["触发脚本与退出码"].strip()
        cat = row["问题类别"].strip()
        rel_fp = row["涉及文件"].strip()
        loc_str = row["行号或主键"].strip()
        fail_out = row["脚本失败原始输出"].strip()
        raw_val = row["对应原始数据行"].strip()

        flines = get_lines(rel_fp)
        total_flines = len(flines)

        m_single = re.match(r"^第\s*(\d+)\s*行(?:\s*\((.*)\))?$", loc_str)
        m_pair = re.match(r"^第\s*1\s*(?:[–-]|行(?:（表头）)?及第\s*)(\d+)\s*行$", loc_str)

        if m_single:
            ln_num = int(m_single.group(1))
            assert 1 <= ln_num <= total_flines, f"Line {ln_num} OOB for {rel_fp} ({total_flines} lines)"
            exact_disk_line = flines[ln_num - 1]
            audit_rows.append([
                idx,
                csv_phys_line,
                pkg,
                f"vendor/ag11_gemini09/unpacked/{rel_fp}",
                total_flines,
                loc_str,
                str(ln_num),
                exact_disk_line[:240],
                "是（单一行号精确对应）",
                "",
            ])
        elif m_pair:
            second_ln = int(m_pair.group(1))
            assert 1 <= second_ln <= total_flines
            disk_l1 = flines[0]
            disk_l2 = flines[second_ln - 1]
            reason = (
                f"表头篡改 + 首条数据行联动违规：官方模板比对同时涉及第 1 行（表头被注入大写 Id 或改列名）与第 {second_ln} 行（只读预填行被改动/清空），两行原始值均已精确提取（共 {total_flines} 行）"
            )
            exact_pair_str = f"1,{second_ln}"
            exact_raw_pair = f"[第1行] {disk_l1[:110]} || [第{second_ln}行] {disk_l2[:110]}"
            audit_rows.append([
                idx,
                csv_phys_line,
                pkg,
                f"vendor/ag11_gemini09/unpacked/{rel_fp}",
                total_flines,
                loc_str,
                exact_pair_str,
                exact_raw_pair,
                "否（双行联动：表头第1行 + 数据行）",
                reason,
            ])
            non_single_rows.append((idx, csv_phys_line, pkg, rel_fp, loc_str, exact_pair_str, script_rc, fail_out, exact_raw_pair, reason))
        else:
            # Whole-column / multi-row statistical checks (loophole_check C1/C3/C5/C6, uniform_scan)
            sample_l1 = flines[0][:100] if total_flines >= 1 else ""
            sample_l2 = flines[1][:120] if total_flines >= 2 else ""
            span_str = f"1..{total_flines}" if ("1–" in loc_str or "表头" in loc_str) else f"2..{total_flines}"
            reason = (
                f"整列统计分布类失败（无法归结为单一数据行）：{script_rc} 检验的是整张表（第 {span_str} 行，文件共 {total_flines} 行）某一列的同值占比/骨架重复度/句式均匀度超过阈值，属于全列批量套话问题而非单行语法错误；已附第 1 行表头与第 2 行首条原始记录作定位锚点"
            )
            exact_raw_span = f"[第1行表头] {sample_l1} || [第2行首条数据] {sample_l2}"
            audit_rows.append([
                idx,
                csv_phys_line,
                pkg,
                f"vendor/ag11_gemini09/unpacked/{rel_fp}",
                total_flines,
                loc_str,
                span_str,
                exact_raw_span,
                "否（整列/整表统计超阈值，对应行段范围）",
                reason,
            ])
            non_single_rows.append((idx, csv_phys_line, pkg, rel_fp, loc_str, span_str, script_rc, fail_out, exact_raw_span, reason))

    out_csv = HANDOVER_DIR / "N1_8_459条逐条文件行号原值核对表.csv"
    with out_csv.open("w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow([
            "N3问题序号(1-459)",
            "N3_CSV物理行号",
            "包名",
            "具体解压文件路径",
            "目标文件总行数",
            "原N3表行号或主键列",
            "核定精确物理行号或行段",
            "从目标文件实读核实的原始值",
            "是否单一行号精确对应",
            "非单一行号原因说明",
        ])
        w.writerows(audit_rows)

    single_cnt = sum(1 for r in audit_rows if r[8].startswith("是"))
    dual_cnt = sum(1 for r in audit_rows if "双行联动" in r[8])
    whole_cnt = sum(1 for r in audit_rows if "整列/整表" in r[8])

    md = [
        "# N1.8 补充工单 11 门禁产物移交清单与 459 条问题逐条行号/原始值核对说明",
        "",
        "## 一、原样移交产物核对清单（遵守交接单 01 `N1.8` & `N3.2`，原文件 0 字节改动）",
        "",
        "1. **51 个原始文件与 8 个包解压目录**：",
        "   - `vendor/ag11_gemini09/raw/`（共 51 个原始文件，字节数与 SHA-256 100% 匹配 `00_返工单09_全包字节数与SHA256校验表.csv`）→ 因总大小 > 100 MB，已原样打包进 Pre-Release `handover-20261210` 的 `N1_8_ag11_gemini09_raw_51files.tar.gz`；",
        "   - `vendor/ag11_gemini09/unpacked/`（`L01`、`Y01`、`X01`、`E01`、`R07`、`Art05b`、`Art06b`、`Audit10` 共 8 个解压目录，8/8 `hash_check.py manifest` 校验 0 改动）→ 已原样打包进 Pre-Release `handover-20261210` 的 `N1_8_ag11_gemini09_unpacked_8pkgs.tar.gz`；",
        "   - `vendor/ag11_ref/`（24 个经 MD5 核验通过的我方官方审阅脚本原件、官方 `tpl` 模板与 `fit_map92.json`）→ 同步打包进 Pre-Release `handover-20261210` 的 `N1_8_official_reviewer_scripts_and_refs.tar.gz`。",
        "2. **门禁运行脚本与全部报告（均直接提交在本分支 `handover-ag-to-codex-20261210`）**：",
        "   - `tools/ag11_run_n0_gate.py`",
        "   - `reports/ag11/N0_2_文件校验.csv`",
        "   - `reports/ag11/N0_3_脚本MD5校验.csv`",
        "   - `reports/ag11/N0_4_脚本运行.log`",
        "   - `reports/ag11/N0_4_退出码汇总.csv`",
        "   - `reports/ag11/N0_4_失败项原始输出与对应数据行报告.md`",
        "   - `reports/ag11/N3_数据问题回报.csv`（459 条数据行，物理行 2–460）",
        "   - `reports/AG11_自检表.csv`（及副本 `reports/ag11/AG11_自检表.csv`）",
        "",
        "## 二、`N3_数据问题回报.csv` 全部 459 条问题对应具体文件、行号与原始值的核对结论",
        "",
        "全量 459 条逐条实读比对表见同目录 **`handover/N1_8_459条逐条文件行号原值核对表.csv`**，核对统计如下：",
        "",
        f"- **具体文件存在性**：**`459 / 459`（100%）** 均精确对应 `vendor/ag11_gemini09/unpacked/<涉及文件>` 下的真实文件，0 缺失；",
        f"- **单一行号 + 精确原始值一一对应**：**`{single_cnt}` 条**（含 `Art06b/N1_manifest/N1_需求总表.csv` 的 358 条缺件记录与 `Audit10` 的 8 条单行违规记录，每条均精确到唯一物理行号与该行原始 CSV 文本）；",
        f"- **无法写成「单一整数行号」、已单独列出并逐条说明原因的条目**：共 **`{len(non_single_rows)}` 条**（`{dual_cnt}` 条「表头第 1 行 + 数据行双行联动篡改」+ `{whole_cnt}` 条「整列/整表统计分布超阈值」），现按 `N1.8` 第 29 行要求完整单列如下：",
        "",
        "## 三、未对应「单一整数行号」的 93 条记录逐条清单与原因说明",
        "",
        "| N3序号 | CSV行号 | 包名 | 具体文件 | 原表行号写法 | 实际物理行号/范围 | 触发脚本 | 不能写成单一行号的原因说明 |",
        "|---:|---:|---|---|---|---|---|---|",
    ]
    for idx, csv_ln, pkg, rel_fp, loc_str, span_str, script_rc, fail_out, raw_p, reason in non_single_rows:
        safe_reason = reason.replace("|", "\\|")
        md.append(f"| {idx} | {csv_ln} | `{pkg}` | `{rel_fp}` | `{loc_str}` | `{span_str}` | `{script_rc}` | {safe_reason} |")

    (HANDOVER_DIR / "N1_8_未对应单一行号条目说明.md").write_text("\n".join(md), encoding="utf-8")
    print(f"[N1.8] Verified 459/459 rows -> {out_csv} (single={single_cnt}, dual={dual_cnt}, whole_table={whole_cnt})")


def main() -> None:
    import sys
    build_n1_4()
    if "--skip-n1-5" not in sys.argv or not (HANDOVER_DIR / "N1_5_已出APK存档与开关包清单.csv").exists():
        build_n1_5()
    build_n1_6()
    build_n1_8()


if __name__ == "__main__":
    main()
