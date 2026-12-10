# ANANKE · Antigravity → Codex 全量工程交接总索引（交接单 01）

本目录及仓库根目录承载《ANANKE · Antigravity 交接单 01：把现有工程全部交接给 Codex》的全部文本交付物；所有单文件 `> 100 MB` 的文件、完整解包工程目录归档、历史已出 APK、测试存档及补充工单 11 门禁原始包/解压包统一挂载于同仓库 GitHub Pre-Release **`handover-20261210`**。

## `N1.1` – `N1.8` 及 `N2` 交付物一一对应总表

| 条款 | 交付文件 / 归档位置 | 说明 |
|---|---|---|
| **N1.1 完整工程目录** | `N1_1_工程文件清单.csv`（仓库根目录）<br>Pre-Release `handover-20261210`：`N1_1_full_engineering_129_unpacked.tar.gz*` + `N1_1_full_engineering_125_and_workspace.tar.gz*` | 解包后的全部 `assets`、`dex`、`lua`、`so`、资源及全部工程改动原样打包（覆盖 12.9 与 12.5 全量工程树）；清单严格四列：`路径,字节数,md5,是否为你改过的文件`。 |
| **N1.2 改动登记** | `N1_2_改动登记.csv`（仓库根目录） | 严格七列：`文件,位置（行号或so偏移地址）,原值,新值,改动目的,对应哪份工单的哪一条,证据文件`；**`libew6guard.so`（两个重绑版本）与 12.9 / 12.5 全部 `libeuropean-war-6w.so` 补丁均逐偏移列出地址、原字节与新字节**。 |
| **N1.3 构建与签名流程** | `N1_3_构建说明.md`（仓库根目录） | 从还原工程目录到签好名 APK（证书 SHA-256 `bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729`）的逐条命令与精确工具版本，不含任何私钥或口令。 |
| **N1.4 全部测试与打桩标注** | `handover/N1_4_全部测试清单与打桩手工对象标注.csv`<br>`handover/N1_4_全部测试命令与最新原样输出索引.md`<br>代码：`tools/unicorn_*.py`、`tests/**`、`tools/verify_*.py`<br>最近一次原样输出：`reports/offline/*`、`reports/logs/*`、`reports/ag11/N0_4_脚本运行.log` | 全部 21 组测试的代码路径、运行命令、最近一次原样输出路径，以及逐项标注是否使用了**手工构造对象**或**打桩**（含脚本源码与磁盘旧日志差异标注）。 |
| **N1.5 已出的 APK、存档和开关组合包** | `handover/N1_5_已出APK存档与开关包清单.csv`<br>`handover/N1_5_已出APK存档说明.md`<br>二进制包位于 Pre-Release `handover-20261210` | 出过的每一版 APK、全解锁测试存档与历史审计包的字节数、MD5、SHA-256、签名证书与对应工单；如实标注 4 个开关组合包仅完成构建脚本、冻结前未出二进制包。 |
| **N1.6 总进度表** | `N1_6_进度表.csv`（仓库根目录） | 覆盖 `AG 01` 至 `AG 10` 及 `补充工单 11` 全部条目，**专门逐条单列 AG 09 的 8 项遗留问题现状**；状态严格仅用 `已完成且有证据` / `做了一半` / `未开始`。 |
| **N1.7 已知问题** | `N1_7_已知问题.md`（仓库根目录） | 汇总全部已知 Bug、半成品断点、没把握的边界、底层踩坑与临时绕过方案。 |
| **N1.8 补充工单 11 门禁全部产物** | 分支内：`tools/ag11_run_n0_gate.py`、`reports/ag11/N0_2_文件校验.csv`、`N0_3_脚本MD5校验.csv`、`N0_4_脚本运行.log`、`N0_4_退出码汇总.csv`、`N0_4_失败项原始输出与对应数据行报告.md`、`N3_数据问题回报.csv`（459 条）、`reports/AG11_自检表.csv`<br>逐行核对：`handover/N1_8_459条逐条文件行号原值核对表.csv` + `handover/N1_8_未对应单一行号条目说明.md`<br>Pre-Release `handover-20261210`：`N1_8_ag11_gemini09_raw_51files.tar.gz` + `N1_8_ag11_gemini09_unpacked_8pkgs.tar.gz` + `N1_8_official_reviewer_scripts_and_refs.tar.gz` | 全部产物 0 字节改动原样移交；459 条问题 100% 核对至具体文件、物理行号与原始值，其中 93 条双行联动或整列统计超阈值条目均已单独列出并逐条说明原因。 |
| **N2.4 私钥与口令零残留自查** | `handover/N2_4_自查结果_git_log与Release清单.txt` | `git log -p`、`tools/scan_secrets.py` 与 Pre-Release `handover-20261210` 附件列表全量自查结果（0 密钥、0 口令、0 令牌）。 |
| **N2.5 全量 SHA-256 清单** | `N2_交接包SHA256.csv`（仓库根目录） | 覆盖分支 `handover-ag-to-codex-20261210` 全部受管文件与 Pre-Release `handover-20261210` 全部附件（含分卷与合并整包）的 SHA-256、MD5 与字节数。 |
