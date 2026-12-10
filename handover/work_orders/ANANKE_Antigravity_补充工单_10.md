# ANANKE Antigravity 补充工单 10：工单 09 返工、主内容接入、扩图、节日接入（一次交齐）

本单针对你交的工单 09 返工包（Release `ag09-rework`，`ANANKE_AG_09_Rework.zip` sha256 `af4a4d79…5685`），并把下一批全部工程一次派齐。全部内容放进一个 Release `ag10`，一个包 `ANANKE_AG_10.zip`。

工单 08、09 里已经通过、本单没有点名的项，不用重做，但要满足本单 N0（N0 对以后每个 Release 都生效）。

## 文件链接

**审阅脚本（本单提供，不准改；审阅用同一版本复跑）**

| 文件 | 用途 | 链接 |
|---|---|---|
| `so_evidence_check.py` | 四段式证据核对（N0.3） | https://drive.google.com/file/d/10s5g9_mulcqo7duR_sdzyk9x3lzW0dYV/view |
| `stub_check.py` | unicorn 桩和手写对象核对（N0.2） | https://drive.google.com/file/d/1z2HkRLlWZvzXGr9CsSGA57-KUy1n7Ptv/view |
| `check_refs.py` | 「文件:行号」引用核对（N0.7） | https://drive.google.com/file/d/1HtPkgMNRgjpUQ4Q5rmeR3j5_enyh_rWQ/view |
| `release_check.py` | 签名、原生库、补丁②配对、资产差异表、体积（N0.8、N0.9） | https://drive.google.com/file/d/1IJYSTKWodZ5k9Z2H04rPmirJ8pvXfwRd/view |
| `integration_check.py` | Gemini 表和美术音频接入核对（N2、N4） | https://drive.google.com/file/d/1qokLYperABidcsgBBUI8zv5suS0yR725/view |
| `map_check.py` | 关卡和剧本裁切核对（N3） | https://drive.google.com/file/d/1lPxETXpfMgt05GnQopvJqi6IsskrUHuc/view |
| `fit.json` | map 91 经纬度→世界格拟合 | https://drive.google.com/file/d/1zycJmXGAy8R6C-6bFD-jJ9_vJTRfuzmP/view |
| `ref_sites.csv` | 正史 48 关审阅坐标 | https://drive.google.com/file/d/1EpaB2D5nqXpvMYO5nmvCtSh-mweJlEou/view |
| `AG10_审阅复跑输出_AG09.zip` | 审阅在你 09 包上跑上面脚本的原样输出、14 步复现日志 | https://drive.google.com/file/d/1Z_LIHjHnNYcs_0McVMtolhyXIAMfMrPv/view |

**扩图证据**

| 文件 | 链接 |
|---|---|
| `audit.csv`（缺口 G01–G07） | https://drive.google.com/file/d/1_72RByIuOv-ludTs4SZB8D9Fmxjgi_FA/view |
| `extent_evidence.md`（第 1、5 节：格式和触点） | https://drive.google.com/file/d/1wenjdRvREtSUADzAXvTX8I8CTANxYsQw/view |
| `eastern_precedent.md`（原版远方政权先例） | https://drive.google.com/file/d/15BHa0gFw9HTb4K4Xq47-h1daXLL2OR6v/view |
| `orig_campaign_crops.csv`（原版 32 剧本裁切） | https://drive.google.com/file/d/1DXBdgT2N1dWJETGkbWlbBVT0Sgezvx8-/view |
| `lv_crop_check.csv`（现关卡裁切问题） | https://drive.google.com/file/d/1WVf_d3BUyG90eYA9Dt6alIWNghgMcM6V/view |

**工单和输入**

| 文件 | 链接 |
|---|---|
| 工单 09 | https://drive.google.com/file/d/115aS2FWLj_5W6XXlQUTHAdwbld0LF396/view |
| 工单 08 | https://drive.google.com/file/d/1dGuU-CcdYPaKbT7194FOHihOt8IfZiFn/view |
| 工单 05（N4.5、N7.6） | https://drive.google.com/file/d/1gHJESBJ5iDXK-4ZOiLg0hwY1Vn5ZcsHr/view |
| Gemini 返工单 08（Gemini 交什么、表结构） | https://drive.google.com/file/d/1kpqsPhTe9npCucuHrGz5mjXUMkcTnHgB/view |
| Gemini 交付总文件夹 | https://drive.google.com/drive/folders/17Ra8uEPxzY7rYl7UaD6ZK1nR5lPfve-W |
| 主线 BGM 54 首 WAV 和 `ANANKE_BGM_选曲表.csv` | https://drive.google.com/drive/folders/1QkAGQ7NrSrREBP6YOa06B02OQxIja6sB |

N2、N4 的接入输入只有一个来源：Gemini 返工单 08 的回传包（Lucian 转给你，落在上面的 Gemini 交付总文件夹）。表结构见 Gemini 返工单 08 N6.1；转换脚本可以先拿该文件夹里现有版本写和测，交付里的生成物必须由 08 回传包生成，`reports/inputs_sha256.txt` 列出每个输入文件的 sha256。

原版基线：工单 04 Phase 0 包的 `libeuropean-war-6w.so`（md5 `4e44472909398fe43dc3e78858adcd5a`）、`libgreenbox.so`、`libew6buff.so`，原版 APK `ttzl12.9.apk`。

---

## N0 通用硬规则

### N0.1 完成的定义
一项算完成，必须同时满足：
1. 交付清单（N6）里该项对应的文件都在包里；
2. N0.10 的全部审阅脚本在终版包上退出码 0，原样输出放在 `reports/acceptance/`；
3. 自检表该项写「通过」，证据写「文件:行号」。

拿不出证据的项一律算没做。不能真机测试的内容，交工程侧证据（日志、校验值、差异、离线渲染）加 N5 的测试存档和手机测试清单，不交真机截图或录屏。

### N0.2 禁止事项（每条都是已经抓到过的写法）
1. **自证。** 下面的写法都不算证据：
   - 用 RET 或 Python 替换被测 so 内部的函数。工单 09 抓到：`tools/unicorn_ag08_patch01_swaparea.py:213-249` 把 0x1fdb8c、0x1f1bfc（正是要验证的函数，桩里自己写 [ap+0x120]）、0x19bb28、0x1f077c、0x1f2cd4、0x1959ec、0x1bc2a4 换成 RET 加 Python；`unicorn_ag09_n1_5_overlay_nonempty.py` 把 SetShader 0x1742bc、SetBlendMode 0x173448、SetTexture 0x1735bc、RenderTri 0x174cf4、ecSprite::Render 0x3cff2c、RenderEx 0x3d002c 换成桩；`unicorn_ag08_n1_5_turnend.py:142,148` 挂钩 0x1f40b8。
   - 用 Python 重写游戏逻辑。工单 09 抓到：ChargeArmyGeneral 伤害、op 20 预览在 `unicorn_ag08_patch01_swaparea.py:1082-1100` 用 Python 算，ADD_MORALE 是 Python 计数器。
   - 按假设偏移手写对象或全局变量。工单 09 抓到：`build_ag09_n1_1_n11.py:290-292` 手写 0x960348/0x960330/0x960328，`:478` 手写 0x94edc0，`:492` 手写 app+0x180，`:507` 手写 scene_main+0x60；`unicorn_ag08_patch01_swaparea.py:395-461` 手搭 area/army/country/cfg 对象；overlay 回归手搭 CLayerOutline 和假纹理 0xBEEF0070。
   - 打桩 greenbox 内部静态链接的 Lua C API。工单 09 抓到：0xc0ff0、0xc1718。
2. **伪造字节。** 工单 08 N11 审批单 14 条四段式字节和 so 不符（例：glBlendFunc PLT 0x15ae20 写成 `60bc03b0`，实际 `903c00f0`）。
3. **无证据的绝对化。** 工单 04 写「EW7MESH1 100% 破译、引擎唯一使用」，实际 44 个 .mesh 里另有 22 个是 EW7CMP03/EW7CMP04/EW7IDX04；BILE 写「100% 破译」，没有往返证据。
4. **结论和原样输出矛盾。** 工单 07 `AG07_offline_upgrade_verify.log` 写「v1+v2+v3 MATCH」，`AG07_installer_apksigner.txt` 第 2 行 v1 为 false。工单 09 `N1_10_gidx_and_apk_resign.txt` 写「1024 图集 REJECTED as required」，同一日志里签名的 APK（sha256 `1bcc1172…`，replaced=4）只换了主 so、libew6guard.so、unit_while.bin、runtime.gidx，houses.png 仍是原版 1024×1024（md5 `dfa564a64b0e7ace2db838245bfd7bec`），TownVisualSettings.json 仍是原版（md5 `d986b7a6c6e7c401e3a45acc97c1bb68`）。
5. **用无效用例凑数。** 工单 08 的 1100 例回归全是空帧或禁用帧。
6. **交付的证据不是声明的命令产生的。** 工单 09 包里的 `AG05_N3_4_inline_verify.txt` 来自内存测试夹具（632 B，sha256 `4d6c999a…`），复现日志写的是用真实 `src/lua/ANANKE88_config.lua` 生成；用复现命令重跑，config 是 5405 B（sha256 `8f9795d5…`），得到的是另一份文件。
7. **未登记的改动。** 工单 09 的 APK 把 libew6guard.so 从 560,112 B（md5 `074ab3f2…`）改成 594,080 B（md5 `cf657fb6…`），CHANGES.md 没写。
8. 不准写「以后再补」「发布后再测」来关闭一项；不准用「等」「若干」「部分」代替完整清单；不准查都没查就写「引擎不支持」，也不准查都没查就假定没问题。

### N0.3 四段式证据
1. 包内 .md/.txt/.csv/.S/.log 里出现的每个 so 地址（落在可执行段内），都要有一条四段式证据行「标签 vaddr | file_off | raw_le | 反汇编」，由脚本从 so 生成。工单 09 包有 1348 处地址没有证据（见 `AG10_审阅复跑输出_AG09.zip` 的 `so_check_v2.txt` 里 NOEVID 行），本单要求 0。
2. 标签：`ew`、`gb`、`buff`、`ew_p1`/`ew_p2`/`ew_p3`/`ew_p123`（补丁后 so，名字和 `--patched` 登记一致）、`设计清单`（未写入 so 的代码洞汇编产物，配 `--design <bin>@<vaddr>`）。只有补丁窗口内的地址能标补丁后 so。
3. 你自己的核对脚本和 `so_evidence_check.py` 结论不一致时，按 `so_evidence_check.py` 的结论算。

### N0.4 unicorn 和离线验证
1. 只准给目标 so 的**导入符号**打桩（`readelf --dyn-syms` 里 UND 的符号，桩地址在 .plt 或 so 映射区外）。每个 unicorn 脚本运行时在日志里逐个打印 `STUB|<so>|<桩地址>|<符号名>`，没有桩写 `STUB|NONE`。
2. 被测逻辑必须执行原版或补丁后 so 的函数本体，调用链上的 so 内部函数一律真执行。
3. 需要游戏对象和全局状态时，由原版 so 的构造函数、初始化函数真执行得到，或者从真实存档、真实资源加载得到。写 so 数据段的每一行 `mem_write` 末尾注释 `# 来源: 0x<产生这个值的函数 vaddr>`，并在报告里给该函数的四段式证据。偏移必须是常量，不准用变量或循环偏移写 so 映射区。
4. 需要 Lua 时，用 greenbox 内部的 Lua 虚拟机真执行（Lua 状态由 gb 自己的 luaL_newstate 创建），不准打桩 gb 内部的 Lua C API。
5. 模拟环境（JVM、unicorn、lua5.3 子进程）得到的结论标「模拟」，不写「通过」。

**合格标准：** `stub_check.py` 输出「FAIL 条数 0」。工单 09 包的结果是 36 条 FAIL（`stub_check_ag09.txt`）。

### N0.5 「做不到」「100%」「未查实」
1. 写「做不到」「不支持」「不能」「必须改 so」「引擎上限」的地方，附：相关函数全部 xref（工具原样输出）、至少 3 条替代路径各自失败的四段式证据、结论所在「文件:行号」。工单 09 自检表 N3.1、N3.2、N11.2 三行写了「不能」，按本条补齐或改结论。
2. 写「全部」「完整」「100%」「零风险」的地方，附覆盖计数：总数、已核数、未核数和枚举命令的原样输出。
3. 自检表里本单必做项的「未查实」为 0。工单 09 的 N15.2-BILE 往返写了「未查实」，本单做完（N1.8）。

### N0.6 回归用例和地图覆盖
1. 回归用例由随机种子在参数网格上生成，附覆盖矩阵（每格不少于 10 例，无空格）；日志写种子。审阅换种子复跑，结果全部一致。空帧、禁用帧、重复输入不计数。
2. 涉及地图的离线验证跑全部地图：原版 `config/def_map.xml` 的 27 个地图 Id（1、2、3、4、5、6、7、8、9、10、11、12、13、14、15、16、17、21、31、32、41、42、43、44、90、91、101）加本单全部新地图（新世界图和全部新建专用战场图）。日志开头打印从 def_map.xml 解析出的 Id 清单，逐图写格数和不一致数。

### N0.7 引用
1. 引用写「文件:起-止」，文件在包里，止行不超过文件行数，范围不是 1 到末行。
2. 引用原版游戏文件写成 `stock:<APK 内完整路径>:行号`（例 `stock:assets/lua/gs_greenbox.lua:120-121`）。工单 09 包里 357 处原版文件引用没有这个前缀，在包里找不到：gs_greenbox.lua 216、ew6_greenbox.lua 71、image_ui_hd2.xml 21、global_data.xml 19、ew6_state.lua 13、zh_TW.lproj/locstrings.xml 11、battleres_hd.xml 4、ew6_queries.lua 2（逐条见 `check_refs_out.txt`）。

**合格标准：** `check_refs.py` 末行「违规 0」。

### N0.8 改了什么都要登记
1. `asset_diff.csv`（表头 `路径,原md5,新md5,类型,工单条目`）由脚本对比原版 APK 和新游戏 APK 的全部条目生成，每条写工单条目号。
2. json、xml、lua、文本表逐键比对：原版已有的键，值和行数不变；只有工单写明的条目能改，写工单条目号。
3. `CHANGES.md` 登记每个改过的原生库：文件名、改前改后字节数和 md5、改动的工单条目、改动点清单（四段式）。

### N0.9 签名、版本号和结论提取
1. 版本号、versionCode、签名结论由脚本从 `aapt dump badging`、`apksigner verify --print-certs -v` 的原样输出提取，附提取脚本，不准手写。
2. 安装器 APK 和离线合成的游戏 APK，v1、v2、v3 证书 SHA-256 都必须是 `bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729`。签名密钥不换；文档、日志、脚本里不准出现密码。
3. 手机上由安装器合成的游戏 APK 用什么证书签名，写明安装器里对应代码的「文件:行号」，和 alpha3 的做法比对；有变化就登记进 CHANGES.md。

### N0.10 交付前必跑的审阅脚本（缺一不算交）
在终版包（`ANANKE_AG_10.zip` 解压目录 `$PKG`）上跑下面每条命令，原样输出存到 `reports/acceptance/<脚本名>.txt`，末尾附退出码，每条都要是 0：

```
# 四段式
python3 so_evidence_check.py --ew <原版主so> --gb <原版libgreenbox.so> --buff <原版libew6buff.so> \
  --patched ew_p1=<补丁①后so> --patched ew_p2=<补丁②后so> --patched ew_p3=<补丁③后so> --patched ew_p123=<终版主so> \
  --design <每个代码洞汇编产物.bin>@<起始vaddr>（每个代码洞一条） --strict $PKG
#   末行「总条数 N 不符 0；无证据地址 0」

# 桩和手写对象
python3 stub_check.py --so ew=<原版主so> --so gb=<原版libgreenbox.so> --so buff=<原版libew6buff.so> --base-var <脚本里主so基址变量名>=ew $PKG
#   末行「FAIL 条数 0」

# 引用
python3 check_refs.py $PKG --stock-root <原版APK全量解封目录>
#   末行「违规 0」

# 发布包
python3 release_check.py --stock ttzl12.9.apk --apk <离线合成的游戏APK> --installer <安装器APK> \
  --asset-diff $PKG/asset_diff.csv --changes $PKG/CHANGES.md --expect-ew-md5 <CHANGES.md 登记的终版主so md5>
#   末行「FAIL 项 0」

# 接入（N2、N4 的全部 Gemini 包和媒体目录一次给全）
python3 integration_check.py \
  --deliver <L01/deliver> --deliver <Y01/deliver> --deliver <补充设计01/deliver> --deliver <补充设计02/deliver> \
  --deliver <R07/deliver> --deliver <E01 节日/deliver> \
  --media A05b=<Art05b 目录> --media A06b=<Art06b 目录> --media FA02=<节日美术02 目录> --media R07=<R07 美术和音效目录> \
  --media A01x=<扩展区底图目录> --media evtaudio=<节日音频目录> --media bgm=<主线 BGM 54 首目录> \
  --reports $PKG/reports --unsealed <新游戏APK全量解封目录> --asset-diff $PKG/asset_diff.csv \
  --levels <L01_关卡总表.csv> --levels <E03_活动关卡总表.csv> --levels <X19h_会战总表.csv> --conquest <K00_剧本地图范围.csv>
#   末行「FAIL 项 0」

# 裁切（扩图后的新 fit）
python3 map_check.py <L01/deliver> --fit <新fit.json> --ref ref_sites.csv --mapw <新宽> --maph <新高> --extid <新地图Id>
python3 map_check.py <E01/deliver> --fit <新fit.json> --table E03_活动关卡总表.csv --mapw <新宽> --maph <新高> --extid <新地图Id>
python3 map_check.py <补充设计/deliver> --fit <新fit.json> --table X19h_会战总表.csv --mapw <新宽> --maph <新高> --extid <新地图Id>
#   每条末行「合计 FAIL 0」，没有 EXT 行
```

脚本报 FAIL 的地方，改你的交付，不改脚本。Gemini 数据本身的问题写进 `reports/rejects.csv`（拒收原因写清字段和取值），由审阅转 Gemini。

### N0.11 复现和发布一致
1. `reports/repro.log` 从干净目录重跑全部生成步骤，末尾列出每个输出文件的 sha256。审阅在自己机器上复跑，sha256 逐个一致。
2. 自扫日志写被扫 zip 的 sha256 和字节数，和 Release 资产一致；`SHA256SUMS.txt` 逐行写 Release 资产名和 sha256，和实际上传的一致。
3. Pages 文档和包内同名文件的 sha256 对比输出附上，不一致 0 条。

### N0.12 体积、性能、字库、资源族
1. 涉及体积、内存、码率的结论，附计算表（文件、分辨率、帧数、码率、纹理格式 → 字节数），和原版同类资源对比。代码长度写汇编产物实际字节数。
2. 字库：脚本统计全部新文本用到的字符和每个字库的覆盖，`reports/glyph_coverage.csv` 缺字 0 行；缺字补字形。
3. 资源族：每接入一类新 Id，用脚本在原版全部资产名和 so、lua 字符串里枚举这类 Id 的全部命名模式（主图、建造界面图标、小头像、@2x、`area_building_<id>_<style>.png`、CMP/IDX 是已知的几种；全集由脚本枚举），附原样输出；`reports/asset_family_<类>.csv` 每个模式写「已提供」「回退到哪张」或「不需要（理由）」，无空行；「已提供」的模式各交一张离线渲染图。

---

## N1 工单 09 返工

### N1.1 N11 钩子审批单的 unicorn 证明
**问题：** 字节和链路推导已核对通过（readelf GOT：glBlendFunc 0x8edb78、dlopen 0x8f1940、dlsym 0x8f2468；[x19+0x188] MotionSystem、[x19+0x180] SceneManager）。但 `tools/build_ag09_n1_1_n11.py` 的 CGameApp 只经过 CVarMap 构造函数 0x368a88，没走 CGameApp 自己的构造；`:492` 手写 app+0x180，`:507` 手写 scene_main+0x60（绕过 CSceneMain::OnEnter 0x254104），`:290-292`、`:478` 手写 ew 全局，`:627-628` 用变量偏移 RW_STATE_BASE 写映射区。

**要做：** 按 N0.4 重做：CGameApp 由它自己的构造函数真执行；scene_main+0x60 由 CSceneMain::OnEnter 0x254104 真执行写入；0x960348、0x960330、0x960328、0x94edc0 由各自的初始化函数写入，或注明来源函数。

**合格标准：** `stub_check.py` 对 `build_ag09_n1_1_n11.py` 0 条 FAIL；重做后 unicorn 日志里菜单钩子的命中结论和审批单一致；`so_evidence_check.py` 对审批单 0 不符。

### N1.2 补丁①击退的动态证据
**问题：** Lua 模块 `src/lua/ananke88_knockback.lua`、lua5.3 子进程、0x348800 反例、+0x120 静态分析都已通过（提交块 0x817c2d8..0x817c350 与原版正常移动 0x1f1454/0x1f14d4 对得上）。动态证据无效：见 N0.2 第 1 条列出的 7 个内部函数桩、gb Lua C API 桩、Python 伤害和士气、手搭对象。

**要做：**
1. 重写 `unicorn_ag08_patch01_swaparea.py`：0x1fdb8c、0x1f1bfc、0x19bb28、0x1f077c、0x1f2cd4、0x1959ec、0x1bc2a4 全部真执行。
2. 地图、格、部队、国家、配置对象，从真实存档或真实资源经原版加载函数得到（写加载函数 vaddr）。
3. Lua 侧用 gb 内部 Lua VM 真执行 `ananke88_knockback.lua`。
4. 伤害（op 1001 起）、op 20 预览、士气变化读 so 执行后的内存，不准用 Python 计算。
5. 用例按 N0.6 生成：6 个朝向 × 撞击/击退 × 目标格（空地、友军、敌军、障碍、地图边缘、河流边）× 免疫装备 26108 有/无 × 至少 3 张真实地图，每格 ≥10 例。

**合格标准：** `stub_check.py` 对该脚本 0 条 FAIL，日志只有导入符号桩；每例日志写 [ap+0x120] 前后值、伤害、士气，都从 so 内存读出；换种子复跑 0 不一致。

### N1.3 补丁②和 houses 图集配对；libew6guard.so 登记
**问题：** 资产已在包里，md5 和文档一致（houses 2048×2048 RGBA md5 `1929d4ad…`，TownVisualSettings 188 条 md5 `df06e743…`），配对闸门代码在 `pack_129_roundtrip_apk.py:199-227,265-266`。但签名的 APK 没装这两个文件（见 N0.2 第 4 条），补丁② UV 1/2048 配了原版 1024 图集；libew6guard.so 改了没登记。

**要做：**
1. 所有带补丁②的 APK 同时装 2048 图集和 188 条 TownVisualSettings；闸门在打包时检查 APK 里的实际文件（不是检查源目录）。
2. libew6guard.so：在 CHANGES.md 登记，并交 `reports/guard_rebind.md`：改动的工单条目（工单 05 N4.5）、逐段二进制差异（偏移、长度、改前改后字节）、每段的四段式、改动目的。
3. 交工单 05 N7.6 回退包：原 so + 原 houses.png（1024²）+ 原 TownVisualSettings；第一级回退包去掉新增 120 行，保留 2048 图和补丁。每个回退包都过 `release_check.py`。

**合格标准：** 终版游戏 APK 和两个回退包，`release_check.py` C2、C3 都 PASS。

### N1.4 补丁③朝向覆层的回归和颜色
**问题：** 字节、精灵来源、Lua 写接口（gb 0x109a10，`ananke88_facing_overlay.lua:27-105`）通过。1200 例非空帧回归无效：6 个渲染函数打桩、手搭 CLayerOutline 和假纹理、48 格合成网格、只有一个种子 20261210、没有覆盖矩阵。代码洞把颜色恢复成常量 0xFFFFFFFF，没有保存原值，也没证明原值恒为白色。

**要做：**
1. 回归按 N0.4、N0.6 重做：渲染函数真执行；CLayerOutline 和纹理由原版创建流程得到；地图用真实地图（N0.6 第 2 条全部地图）；网格：6 个朝向 × 箭头开关 × 高亮开关 × 缓冲区（非空、边界、满载）× 地图。
2. 颜色：改为保存进入前的颜色、退出时恢复；或者交证据证明全部调用路径上进入时颜色恒为 0xFFFFFFFF（列出全部调用者 xref，每条路径的四段式）。

**合格标准：** `stub_check.py` 对该脚本 0 条 FAIL；覆盖矩阵无空格；换种子复跑 0 不一致；补丁③前后逐帧离线渲染对比，非覆层像素 0 差异。

### N1.5 全解锁说明的错误
1. `AG09_N1_7_全解锁测试存档说明.md:112` 写开关在 `ANANKE88_config.lua:67-68`，实际 `facing.arrow`、`facing.rear_highlight` 在第 72–73 行。改正，并用 `check_refs.py` 能核对的格式写。
2. 验证项用原版剧本「AD 452 上帝之城」「AD 1066」核村镇风格：给出这两个剧本在 ANANKE 包里仍可进入的证据（ConquerSettings 的「文件:行号」和测试存档里的解锁项）。
3. 说明里「等发布后测」的 4 个开关组合包和测试存档，本单出（见 N5）。

### N1.6 inline_verify 证据
`AG05_N3_4_inline_verify.txt` 用复现日志里的命令对真实 config 重新生成，替换包里的文件；`repro.log` 写这条命令和输出 sha256。

### N1.7 N11 菜单钩子
本单只交 N1.1 重做后的审批单，不实现钩子。

### N1.8 BILE 往返
工单 09 自检表 N15.2-BILE 往返写「未查实」。做完：全部 BILE 文件解析 → 写回 → 逐字节一致，日志写文件数、一致数、不一致数和每个文件的 sha256。

### N1.9 追击
`pursuit.enabled=false` 后面没有逻辑。本单不做追击；文档、自检表不准写追击已实现。

---

## N2 主内容接入（Gemini 返工单 08 回传包）

### N2.1 接入规则（全部表适用）
1. 游戏数据只能由包内 `tools/convert_*.py` 从 Gemini 的 csv 生成，不准手改生成物。
2. `reports/row_reconcile.csv`（表名,处理方式,输入行数,写入行数,拒收行数,说明）覆盖每个 deliver 目录里的每个 csv；处理方式只有「接入」「不进游戏」；「不进游戏」说明列写理由。
3. `reports/written_keys.csv`（表名,源键,目标文件,目标键）：源键是该表第一列；目标是二进制文件时，目标键写 `off=0x<偏移>;hex=<字节>`。
4. `reports/rejects.csv`（表名,源键,原因）。拒收只准三种原因：字段不支持、取值越界、Id 冲突，写清字段和取值。文本超长写进 rejects，附显示上限的四段式或原版同字段最大长度，不准截断。
5. 数值一律照 csv，不准改。
6. 全部二进制产物（btl、worldN.bin、mapN.bin、mapN_hd.bin、maptext.bin）做往返：生成 → 原版解析逻辑读回 → 和 csv 逐字段比对，0 不一致。
7. `reports/asset_map.csv`（源文件,源md5,APK路径,APK内md5,处理）覆盖每个媒体目录的每个文件；处理写「原样」或「转码」（转码写目标格式和参数）。
8. 每个 Gemini 包的 allow.csv、bibliography.csv、id_crosscheck.csv、changes.csv 一并读入：id_crosscheck 里的 Id 和游戏现有 Id 冲突的，写进 rejects。

### N2.2 范围（每一项都接，不准挑）
| Gemini 包 | 接入内容 |
|---|---|
| L01 关卡与剧情 | L01–L12 全部表（含新增列：史实纬度、史实经度、真实范围东西(km)、真实范围南北(km)、比例尺(km/格)、范围出处、我方/敌方统帅名、统帅出处摘句、数量依据、原文摘句）；L04b 战场地形要素表；L08b 兵力换算表；K00–K13；K09x、K07x、K10x、A01x 和底图 PNG（N3） |
| Y01 养成 | 全部 Y 表（含 Y1 生年、卒年、生卒出处列；Y12a、Y13a、Y14a） |
| 补充设计 01、02 | 全部 X、Z 表（含 Z06 ArmySettings、Z09 CountryTechSettings、Z13 AI、Z14 致谢；X19h 会战总表） |
| R07 返工 07 | 国徽三尺寸 256/46/40；N11 音效 13 个 wav；Z 表相关行 |
| Art05b、Art06b | 全部美术件；动态头像分层件（59029、汉尼拔皮肤） |
| 主线 BGM | 54 首入选 WAV（`ANANKE_BGM_选曲表.csv` 的「入选文件」列）；曲目用途按 AG 仓库 `project/music/suno_cards.json` 的 id、purpose 对应到 BgmPackSettings |

### N2.3 关卡地图
1. 每关按 L01 的「地图来源」生成 btl：沿用原版地图的，按裁切原点、宽、高裁切；新建专用战场图的（宽 ≤46、高 ≤41，0.1–1.0 km/格），参照原版 map 2、3、4、6、8、9、10 的结构新建 worldN.bin、mapN.bin、def_map.xml 条目、底图，逐格写 L04 地形。
2. `reports/level_maps.csv`（关卡Id,btl路径,地图Id,原点x,原点y,宽,高）由你的 btl 解析脚本从生成的 btl 读出。
3. 每关一张离线渲染图（由生成的 btl 和地图文件渲染，不是手绘），标比例尺和关键地点。

### N2.4 动态立绘和皮肤
59029 和汉尼拔皮肤的分层件按原版动态立绘的结构接入（写原版参照的文件和「stock:路径:行号」），每个动作出离线逐帧渲染。

**N2 合格标准：** `integration_check.py` 末行「FAIL 项 0」（F1–F5 全 PASS）；往返比对 0 不一致；`glyph_coverage.csv` 缺字 0；资源族表无空行；N0.6 全部地图验证 0 不一致。

---

## N3 扩展王国会战世界地图、剧本裁切、远方政权

### N3.1 背景
ANANKE 的剧本和关卡范围超出原版 map 91（239×137 = 32743 格，约西经 11° 到东经 52°、北纬 14° 到 60°）：

| 剧本或关卡 | 超出的范围 |
|---|---|
| C_ANC_04、05 | 到印度河、希帕西斯河 |
| C_ANC_02、03、09 | 波西斯 |
| C_ANC_08、10 | 苏格兰北部 |
| C_ANC_08 | 阿克苏姆以南 |
| 关卡 28024、29406、28025 | 旁遮普、伊朗 |

缺口 G01–G07 见 `audit.csv`。按原版东缘比例尺（每经度约 4.8 格）粗估新图约 375×151（约 5.6 万格）。扩展区的地形、地点、领土、底图由 Gemini 交（K09x、K07x、K10x、A01x），工程接入全部由你做。

### N3.2 格号宽度（先做，交证据）
btl 里存世界格号的字段是 2 字节：s1c/s20/unit 的 tile、tile16 行省宿主格。原版 32743 格刚好在 32767 以内。
1. 在原生库里找出这些字段的全部读取代码，给函数地址和四段式：按有符号还是无符号读。
2. 查清楚有没有别处把格号存成 16 位：寻路、迷雾、存档 `conquest%d.sav`、AI、选国页预览、网络或回放。每处给 xref 原样输出和四段式。
3. 结论二选一：新图格数不超过已证实可用的上限；或者修改读取和存储代码，改动点逐个列出（四段式、补丁前后字节、补丁后 so md5），并登记进 CHANGES.md。

### N3.3 新地图 Id 还是放大 map 91
两个方案自己选：新建一个地图 Id、原版 map 91 原样保留；或者放大 map 91。`reports/map_ext_方案.md` 写选定理由，覆盖：
- 放大 map 91 时，原版 32 个王国会战 btl、ConquerCountrySettings.BuildPlace、SubBattleStages.Tile/ObjectiveTile、R09 地名格都要按 y×W+x 重新编号；
- 旧存档 `conquest%d.sav` 兼容；
- 包体大小（N0.12 计算表）。

### N3.4 接入，逐项交证据
1. `config/def_map.xml`：新增或修改条目（w、h 是像素，原版 map 91：12924 = 54×239+18，8736 = 64×137−32；file、tile、textpos、ew7watermask）。
2. `worldN.bin`：头 `YSAE`、v4、W、H，每格 18 字节，三层地形码、河流边掩码、道路、水域照 K09x 写入；原版范围内的格逐字节不变；接缝两边各 3 格连续。
3. `mapN.bin`、`mapN_hd.bin`：原版是头（像素 w、h）加 int32 图块号网格（209×141 = ceil(w/62)×ceil(h/62)，−1 为空），图块号对应 `map/map91_N@2x.pkm`（1833 个 ETC1 512×512）。先把图块号到 pkm 的对应解码成文档，再把 A01x 底图切块、压 ETC1、接到网格。
4. `map91_textpos.xml`、`maptext.bin`：加新区域标签，核实坐标比例（原版约为像素的 0.75 倍）。
5. `ew7_visuals/maps/water91.png` 水面遮罩：按新图重新生成。
6. btl 头（h04、origin、宽、高）、tile8 和 tile16 数组、国家首都格 u_108。
7. SceneConquest、SceneConquestCountry、SceneSelectCountry 的地图预览和缩放：定位绘制代码（四段式），新图正常显示。
8. 镜头边界和 def_map.xml 里 ew7 的全部动画层（ew7sea、ew7birds、ew7fish、ew7fog、ew7clouds、ew7towns）跟随新尺寸，给出读取尺寸的代码证据。
9. `config/def_tacticalmap.xml`：新地区要在战役章节地图上显示的，加条目。
10. 地名 `battle_cityname_29001` 起的号段接入文本表。
11. 新地图的经纬度→世界格拟合 `fit_new.json`（格式同 `fit.json`：cx、cy 三次多项式各 10 系数），用 K07x 和原版地点拟合，交残差表。

### N3.5 剧本裁切
1. 写脚本：读 K07、K09、K10（含 x 表），取每个剧本全部归属格和地点格的外接框，四边各加 3 格，作为该剧本 btl 的 origin 和宽高。
2. 脚本输出和 Gemini 的 K00 逐剧本对比，差异表 `reports/k00_diff.csv`；有差异的，写进 rejects 转 Gemini，不准自己改 K00。
3. 关卡 28024、28025、29406 用扩展后的地图。

### N3.6 远方政权
R07 的 U_ANC_29、U_ANC_33 Country 为空，扩图后按 Gemini K02、K06a、K10、K11 和文本表补上。全部远方政权行按 `eastern_precedent.md` 的原版做法接入：本土在扩展区的放真实位置；在图外的按 Gemini 表里写的方法（东缘替身 A 或史实前出 B）。`country_desc`、国徽（R07 三尺寸）、首都格、领土格逐项接入，`reports/distant_polities.csv` 逐政权列：剧本、Country Id、位置方法、首都格、领土格数（与 K10 一致）、国徽 APK 路径。

### N3.7 原版不被改动
- 新地图 Id 方案：原版 world91.bin、map91*.bin、全部 pkm、32 个原版王国会战 btl 的 md5 改前改后逐个一致。
- 放大 map 91 方案：交重新编号对照表，32 个原版剧本逐格往返比对 0 不一致。

**N3 交付：** `map_ext_方案.md`（含格号宽度核查）；改动文件清单（路径、改前改后字节数、md5）；def_map.xml diff 原文；离线渲染（扩展后全图 1 张、每个接缝区放大 1 张（两边各 10 格）、每个剧本裁切 1 张、新区域标签叠加 1 张，均由解析后的 worldN.bin 和图块网格渲染）；worldN.bin、mapN.bin、全部新 btl 读出写回逐字节一致的日志；原版 md5 对照表；裁切脚本、输出和 `k00_diff.csv`；`fit_new.json` 和残差表；`distant_polities.csv`。

**N3 合格标准：** N0.10 的 3 条 `map_check.py` 每条「合计 FAIL 0」且无 EXT；`integration_check.py` F5 PASS；N3.7 对照 0 不一致；N0.6 地图覆盖日志含全部 27 个原版地图 Id 和全部新地图。

---

## N4 节日活动接入

### N4.1 输入
Gemini 返工单 08 回传的 E01 节日设计包（E00–E30 及 E18b、E18c，共 33 张表）、节日美术 02（FA02 全部 png）、节日音频（含重做的 E24 BGM：bgm_evt_xmas_01、bgm_evt_souls_01 的 full 和 loop）。

### N4.2 每张表的处理
| 表 | 处理方式 |
|---|---|
| E01、E03、E04、E05、E06、E07、E08、E09、E10、E11、E12、E13、E14、E15、E17、E18、E18b、E18c、E19、E20、E21、E22、E23、E29、E30 | 接入 |
| E24 | 接入（BgmPackSettings 或 E27 req_evt_03 的实现） |
| E27 | 程序侧需求，按 N4.3 实现；row_reconcile 写「接入」，3 行写入 |
| E28 | 全解锁测试项，按 N5 做进测试存档和手机测试清单；row_reconcile 写「接入」，12 行写入（目标文件写测试存档里的文件） |
| E00、E02、E16、E25、E26 | 不进游戏（考据、时间轴、货币核算、美术需求、视频分镜），说明列写这句 |

### N4.3 E27 程序侧需求
| 需求键 | 功能 |
|---|---|
| req_evt_01 | 双活动 7 天预热预告页和上锁倒计时 |
| req_evt_02 | 活动专属货币（itm_evt_*）的双页签兑换商店，期满余币折算金币 |
| req_evt_03 | 活动界面专属 BGM 进入即无缝循环；活动关卡按日梯次解锁 |

每项实现 E27 写的功能，交：实现方式（改了哪些数据表、lua、so，各写「文件:行号」或四段式）、离线验证日志、在 N5 测试清单里的测试项。只用 E27「只用原版机制时的退路方案」实现的，按 N0.5 第 1 条交主方案不可行的证据。

### N4.4 活动时间
E28 第 1 项要求系统时间在开放期内。做法：测试存档或测试包提供时间偏移，让 Lucian 不改手机系统时间就能进开放期、预热期、期满后三种状态；写清开关在哪、怎么切。

**N4 合格标准：** `integration_check.py` 对 E01 包、FA02、节日音频 F1–F5 全 PASS（E03 的 8 关进 `--levels`）；`map_check.py` 对 E03 「合计 FAIL 0」；BGM loop 首尾接缝处离线波形和频谱图各一张，接缝前后 50 ms 电平差写数值。

---

## N5 全解锁测试存档、开关组合包、手机测试清单

1. 一个全解锁测试存档，覆盖本单全部新增内容：L01 全部关卡、10 个 ANANKE 王国会战剧本、关卡 28024、28025、29406、节日 8 关（29301–29304、29311–29314）、全部新将领、皮肤、装备、道具、活动货币和商店、E28 12 项要的预置状态；以及原版剧本「AD 452 上帝之城」「AD 1066」。
2. `save/save_manifest.csv` 由脚本对比新建存档和测试存档生成，逐项列出解锁的章节、关卡、剧本、将领、装备、道具、资源数值。
3. 补丁③ 4 个开关组合测试包（arrow × rear_highlight），资产名写进测试清单。
4. `save/手机测试清单.md`：每项六个要素：安装包资产名、存档资产名、进入路径（逐级菜单名）、关卡或剧本名、要看的画面、通过和不通过各是什么样。范围：E28 全部 12 项；补丁①②③；N2 每类新内容（关卡、王国会战、养成、补充设计、国徽、音效、动态立绘、BGM）；N3 扩展区和远方政权。不准写「检查显示正常」这类泛称。
5. 导入步骤一步一句，只用手机完成。

**合格标准：** manifest 覆盖第 1 条全部内容；测试清单每项六要素齐全；存档和测试包的 sha256 写进 `SHA256SUMS.txt`。

---

## N6 交付清单

Release `ag10` 资产：`ANANKE_AG_10.zip`、`SHA256SUMS.txt`、`AG10_final_zip_secret_scan.log`、安装器 APK、4 个开关组合安装器、2 个回退包（N1.3）、全解锁测试存档。

| 条目 | 文件 | 必须通过的脚本 |
|---|---|---|
| N0.3 | 全部文档的四段式 | `so_evidence_check.py --strict` 不符 0；无证据地址 0 |
| N0.4、N1.1、N1.2、N1.4 | `tools/unicorn_*.py`、`reports/offline/*.log`（含 STUB 行） | `stub_check.py` FAIL 0 |
| N0.7 | 全部文档 | `check_refs.py` 违规 0 |
| N0.8、N0.9、N1.3 | `asset_diff.csv`、`CHANGES.md`、`reports/guard_rebind.md`、`reports/aapt_badging.txt`、`reports/apksigner_out.txt`、提取脚本 | `release_check.py` FAIL 0（终版游戏 APK 和 2 个回退包各跑一次） |
| N0.11 | `reports/repro.log`（含输出 sha256）、自扫日志、Pages 对比输出 | 审阅复跑 sha256 一致 |
| N0.12 | 体积计算表、`glyph_coverage.csv`、`asset_family_*.csv`、渲染图 | 缺字 0、无空行 |
| N1.2 | 击退回归日志、覆盖矩阵、种子 | 换种子 0 不一致 |
| N1.4 | 覆层回归日志、覆盖矩阵、种子、颜色证据、前后渲染对比 | 换种子 0 不一致、非覆层像素 0 差异 |
| N1.5 | 改正的全解锁说明 | `check_refs.py` |
| N1.6 | 重新生成的 `AG05_N3_4_inline_verify.txt` | 复现 sha256 一致 |
| N1.7 | N11 审批单 | `so_evidence_check.py`、`stub_check.py` |
| N1.8 | BILE 往返日志 | 不一致 0 |
| N2 | `tools/convert_*.py`、`row_reconcile.csv`、`written_keys.csv`、`rejects.csv`、`asset_map.csv`、`level_maps.csv`、`inputs_sha256.txt`、往返日志、每关渲染图、动态立绘逐帧渲染 | `integration_check.py` FAIL 0 |
| N3 | N3 交付列出的全部文件 | `map_check.py` 3 条 FAIL 0 无 EXT；`integration_check.py` F5 |
| N4 | E27 实现说明和日志、BGM 接缝图 | `integration_check.py`、`map_check.py`（E03） |
| N5 | 测试存档、`save_manifest.csv`、`手机测试清单.md`、开关组合包 | 六要素齐全 |
| 全部 | `reports/acceptance/*.txt`（N0.10 每条命令原样输出和退出码） | 每条退出码 0 |
| 全部 | 自检表 `AG10_自检表.csv`：本单每个条目一行，结论、证据「文件:行号」 | 必做项「未查实」0 |
