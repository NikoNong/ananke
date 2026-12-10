# ANANKE Antigravity 工单 02 — N1 打包流水线与离线测试框架（Phase 0）

- **阶段状态**：Phase 0（未改任何受跟踪工程文件，未接入任何功能补丁；纯 12.9 原版未改动原样往返 + Lua 5.3 离线框架验通）
- **验证环境**：
  - 操作系统：Linux x86_64（Ubuntu 24.04）
  - Lua 版本：`Lua 5.3.6 Copyright (C) 1994-2020 Lua.org, PUC-Rio`
  - Android Build Tools：`35.0.0`（`zipalign` / `apksigner`）
  - 12.9 原版包：`vendor/stock/ttzl12.9_stock.apk`（SHA-256 `77310eaf1ad0aa94ada14bbf73760936c783b7577569b03ab73304e68b1dc7c6`）
  - 引擎基线包：`vendor/engine_baseline_12.9/`（SHA-256 `482c7fa41000f187b3c84998cd340688578d08282b8b3fef866aa4d9458ef2a2`，`md5sum -c MD5SUMS.txt` **51/51 OK**）

---

## 0. 离线测试框架与 N1 产物清单（`sha256sum`）

| 文件路径 | 用途 | 字节/行数 | `sha256sum` |
|---|---|---|---|
| `tests/offline_harness/verify_129_roundtrip.py` | Step 1：12.9 原版 `EW6GRD1` 读出→重封→解封→MD5 逐项比对脚本 | 174 行 | `751593b72fbb7e482a5416a146ab9a3111bddd35a85ecc9901b82dbb6c19d420` |
| `tests/offline_harness/pack_129_roundtrip_apk.py` | Step 2：原样往返 12.9 文件 ZIP32 直通重打包 + 守卫绑定 + 16KB 对齐 + 签名 + 解包核验脚本 | 436 行 | `43580509e603c2b3f165db480713d02a64249cb3358aa0b49a4bfcce5dfc6657` |
| `tests/offline_harness/ew6_offline_env.lua` | Step 3：Purgatory 12.9 离线测试框架核心（103 个 `Lua_*` 桩函数 + 六边形地图/单位/国家/建筑/内存对象模型） | 752 行 | `36c54eb1b86ae0bf377da6c7eeab40c30d46c07ecfde9cea6f1228b65202c989` |
| `tests/offline_harness/run_n1_compile_check.lua` | Step 3：Lua 5.3 未改动 `ew6_ws_engine.lua` + `ew6_buff.xml` 独立编译与完整 `gs_greenbox.lua` 运行时冒烟脚本 | 116 行 | `54c444c59ce7655e4cf2188efb76adc194f7a2ce5303c37af8268cbf6ce8e980` |
| `build/n1_roundtrip_129/ttzl12.9_roundtrip_signed.apk` | Step 2 产出：不做任何业务修改的 12.9 原样往返签名 APK | 2,662,251,294 B | `a83870de8018f593aa3d09c0c10fc45f42490b2833592df2cc8431ed07aaa008` |
| `reports/logs/N1_roundtrip.log` | Step 1 完整运行日志 | 61 行 | `141b8fe2f939d9424eea8b1e397b1e99c2c31cf03108ce94248ff30770be9b2d` |
| `reports/logs/N1_apk_roundtrip.log` | Step 2 完整运行日志 | 82 行 | `d4a18f9a66732b887f654b084d1aff819032c1aa67d374fcd8593aacf081d13a` |
| `reports/logs/N1_lua_compile.log` | Step 3 完整运行日志 | 12 行 | `f550b65a5878819073407cd1883b8ba1c853e49d2b1447bec2a0098a21c5bc99` |

---

## Step 1：12.9 `EW6GRD1` 原样往返 MD5 核验

### 说明与兼容性实证
- 核对确认 `ttzl12.9_stock.apk` 内的 `lib/arm64-v8a/libew6guard.so`（560,112 B，SHA-256 `d2e54eea2817eca95dd30307600c151ce715d8fa8985f8b838694f5da33175cc`）与原 12.5 字节级完全一致，`assets/unit_while.bin`（136 B，SHA-256 `b2ae7b09de1f44aefa1a6ef48bcb709326d3e8fefceba70654627d8bd42a8433`）与 `assets/ew6guard/runtime.gidx`（`EW6GIDX1`，22,407 条）结构完全一致。
- 引擎基线包 `MD5SUMS.txt` 共 51 项：`46` 个 `assets/*`（12.9 原包内全部为 `EW6GRD1` 封装）、`3` 个 `so/*`（对应 `lib/arm64-v8a/*.so`）、`2` 个核查分析文档（`ANANKE_新效果类型引擎核查.md`、`actions.json`，非 APK 内资产）。
- `verify_129_roundtrip.py` 对全部 46 个 `assets/*` 执行：`12.9 APK 原始 EW6GRD1 → 用 12.9 libew6guard.so 密钥/公钥验签解封 → 仅在内存加载发行私钥重封为 EW6GRD1 → 立刻验签解封 → 与基线包逐一比对 MD5`，同时核对 3 个 `.so`。

### 执行命令
```bash
python3 /home/antigravity/tests/offline_harness/verify_129_roundtrip.py | tee /home/antigravity/reports/logs/N1_roundtrip.log
```

### 完整输出（`reports/logs/N1_roundtrip.log` L1–L61）
```text
=== N1 Step 1: Purgatory 12.9 EW6GRD1 Unmodified Round-Trip Verification ===
Stock APK   : /home/antigravity/vendor/stock/ttzl12.9_stock.apk
Baseline Dir: /home/antigravity/vendor/engine_baseline_12.9
Total MD5SUMS.txt entries: 51
12.9 libew6guard.so size=560112, sha256=d2e54eea2817eca95dd30307600c151ce715d8fa8985f8b838694f5da33175cc

STATUS   MD5(baseline)                      MD5(stock_unseal)                  MD5(roundtrip)                      PLAIN_B SEALED_B  PATH
OK       53e68dc791417965d45d284c5ca83b19   53e68dc791417965d45d284c5ca83b19   53e68dc791417965d45d284c5ca83b19      78430    78622  assets/config/def_effectsanim.xml
OK       b4950773477a6b14eab5ebc434a9c683   b4950773477a6b14eab5ebc434a9c683   b4950773477a6b14eab5ebc434a9c683       2227     2419  assets/config/def_terraintype.xml
OK       c8525ad0004c4ea0f1af025ab10ff14a   c8525ad0004c4ea0f1af025ab10ff14a   c8525ad0004c4ea0f1af025ab10ff14a    1048718  1048910  assets/config/ew6_buff.xml
OK       d221901a932fad706f37e9c14bad0bbb   d221901a932fad706f37e9c14bad0bbb   d221901a932fad706f37e9c14bad0bbb      22651    22843  assets/data/ActiveSkillSettings.json
OK       8c7cdd5d9cd664926ebfb09842617534   8c7cdd5d9cd664926ebfb09842617534   8c7cdd5d9cd664926ebfb09842617534     806037   806229  assets/data/ArmySettings.json
OK       02cc7dd616a70c8ed50816c9f308c168   02cc7dd616a70c8ed50816c9f308c168   02cc7dd616a70c8ed50816c9f308c168       1623     1815  assets/data/BuffAdditions58.json
OK       b50b4037e4183e1900a39606565f11e9   b50b4037e4183e1900a39606565f11e9   b50b4037e4183e1900a39606565f11e9       2115     2307  assets/data/BuffDisplayAdditions58.json
OK       6e615c2b87deecd649d40e5ed5024f23   6e615c2b87deecd649d40e5ed5024f23   6e615c2b87deecd649d40e5ed5024f23     555716   555908  assets/data/BuffDisplaySettings.json
OK       23a74bd016d533d6403560f06162425c   23a74bd016d533d6403560f06162425c   23a74bd016d533d6403560f06162425c     621484   621676  assets/data/BuffSettings.json
OK       c73c9324f2a19f1798ee7c29f6933682   c73c9324f2a19f1798ee7c29f6933682   c73c9324f2a19f1798ee7c29f6933682       7081     7273  assets/data/BuildingSettings.json
OK       fda15d18be9de155f3aaca06a73d4224   fda15d18be9de155f3aaca06a73d4224   fda15d18be9de155f3aaca06a73d4224     184662   184854  assets/data/EquipmentSettings.json
OK       790819bea288349be73ff1c8acd922ff   790819bea288349be73ff1c8acd922ff   790819bea288349be73ff1c8acd922ff    3497214  3497406  assets/data/GeneralSettings.json
OK       f513586114a76f2ec8eb58bacd0338bb   f513586114a76f2ec8eb58bacd0338bb   f513586114a76f2ec8eb58bacd0338bb       1874     2066  assets/data/SkillAdditions58.json
OK       006662be4a2f35bf1acf629fd5fc07ad   006662be4a2f35bf1acf629fd5fc07ad   006662be4a2f35bf1acf629fd5fc07ad     684300   684492  assets/data/SkillSettings.json
OK       c8525ad0004c4ea0f1af025ab10ff14a   c8525ad0004c4ea0f1af025ab10ff14a   c8525ad0004c4ea0f1af025ab10ff14a    1048718  1048910  assets/data/ew6_buff.xml
OK       116ade4168a5994675c04dad338d2a0d   116ade4168a5994675c04dad338d2a0d   116ade4168a5994675c04dad338d2a0d      15170    15362  assets/data/ew6_common_rules.json
OK       9d478d40f681eb55e7b374ac2bfb28da   9d478d40f681eb55e7b374ac2bfb28da   9d478d40f681eb55e7b374ac2bfb28da      15020    15212  assets/data/ew6_common_rules.lua
OK       2c10a64ee45c83c03fa6d0bccfac5794   2c10a64ee45c83c03fa6d0bccfac5794   2c10a64ee45c83c03fa6d0bccfac5794     106802   106994  assets/data/ew6_ws_engine.lua
OK       aa390b0ec46daf68081a7da1acbebe23   aa390b0ec46daf68081a7da1acbebe23   aa390b0ec46daf68081a7da1acbebe23     608757   608949  assets/data/gs_greenbox.lua
OK       ff7532d3eb00c22d4c6c458deaf36ddf   ff7532d3eb00c22d4c6c458deaf36ddf   ff7532d3eb00c22d4c6c458deaf36ddf    7127711  7127903  assets/data/stringtable_tw.ini
OK       42516ee15e72143398475f34b0361ca2   42516ee15e72143398475f34b0361ca2   42516ee15e72143398475f34b0361ca2        490      682  assets/json/ArmyMoraleSettings.json
OK       2dfb7ac1740e99e6d89fc00b02809597   2dfb7ac1740e99e6d89fc00b02809597   2dfb7ac1740e99e6d89fc00b02809597     848343   848535  assets/json/ArmySettings.json
OK       0ab188725f4dec8102c454fbc6cf4c81   0ab188725f4dec8102c454fbc6cf4c81   0ab188725f4dec8102c454fbc6cf4c81       7427     7619  assets/json/BuildingSettings.json
OK       a78374643d03fc02538e81e54cf2a211   a78374643d03fc02538e81e54cf2a211   a78374643d03fc02538e81e54cf2a211        950     1142  assets/json/CampaignMajorChapters.json
OK       80ac9a66391ed5a8540b1b0a800d7520   80ac9a66391ed5a8540b1b0a800d7520   80ac9a66391ed5a8540b1b0a800d7520      22970    23162  assets/json/CampaignSettings.json
OK       f3e518e5a9a179112826aa3ddcdbc7db   f3e518e5a9a179112826aa3ddcdbc7db   f3e518e5a9a179112826aa3ddcdbc7db    1283690  1283882  assets/json/ConquerCountrySettings.json
OK       7356470bb8bfee020b91027093815bfd   7356470bb8bfee020b91027093815bfd   7356470bb8bfee020b91027093815bfd    1316418  1316610  assets/json/EquipmentSettings.json
OK       1240da23589e9fb8e3784624a51563d2   1240da23589e9fb8e3784624a51563d2   1240da23589e9fb8e3784624a51563d2    3501801  3501993  assets/json/GeneralSettings.json
OK       3f2179384aa4c001aa64c7855f73ca4f   3f2179384aa4c001aa64c7855f73ca4f   3f2179384aa4c001aa64c7855f73ca4f     684293   684485  assets/json/SkillSettings.json
OK       83e7715f8badab6c14fb4073a69d9241   83e7715f8badab6c14fb4073a69d9241   83e7715f8badab6c14fb4073a69d9241     288004   288196  assets/json/StageSettings.json
OK       e323c4fa7df672591bad8249ee36606e   e323c4fa7df672591bad8249ee36606e   e323c4fa7df672591bad8249ee36606e    7900578  7900770  assets/language/stringtable_tw.ini
OK       5bc995f1f5d9e26b56f3066f3a386753   5bc995f1f5d9e26b56f3066f3a386753   5bc995f1f5d9e26b56f3066f3a386753        257      449  assets/lua/conquer_trade.lua
OK       18f29edb3789eafbc881c24bc1f2a69e   18f29edb3789eafbc881c24bc1f2a69e   18f29edb3789eafbc881c24bc1f2a69e      12237    12429  assets/lua/ew6_common_rules.json
OK       9d478d40f681eb55e7b374ac2bfb28da   9d478d40f681eb55e7b374ac2bfb28da   9d478d40f681eb55e7b374ac2bfb28da      15020    15212  assets/lua/ew6_common_rules.lua
OK       f12420db989a572141d224faaaf63561   f12420db989a572141d224faaaf63561   f12420db989a572141d224faaaf63561     291586   291778  assets/lua/ew6_greenbox.lua
OK       ebb4cab62384b07bbaf3d2d15d7caec8   ebb4cab62384b07bbaf3d2d15d7caec8   ebb4cab62384b07bbaf3d2d15d7caec8      11836    12028  assets/lua/ew6_queries.lua
OK       346e099ffe6f37916bc359dc5cb4ef1d   346e099ffe6f37916bc359dc5cb4ef1d   346e099ffe6f37916bc359dc5cb4ef1d      20920    21112  assets/lua/ew6_state.lua
OK       9f0d17fd2ae3e0e9356cbf2bf7781e4f   9f0d17fd2ae3e0e9356cbf2bf7781e4f   9f0d17fd2ae3e0e9356cbf2bf7781e4f     120762   120954  assets/lua/ew6_ws_engine.lua
OK       0a7fe1d77e07ba1d91602367358bfc78   0a7fe1d77e07ba1d91602367358bfc78   0a7fe1d77e07ba1d91602367358bfc78        335      527  assets/lua/general_info.lua
OK       9814680a9e268d978fddb465bfc65bcd   9814680a9e268d978fddb465bfc65bcd   9814680a9e268d978fddb465bfc65bcd       2583     2775  assets/lua/gs_Initdata.json
OK       c63c36b5025a705d8c7ba201cb0e89ac   c63c36b5025a705d8c7ba201cb0e89ac   c63c36b5025a705d8c7ba201cb0e89ac       1606     1798  assets/lua/gs_Luafuntion.json
OK       aa390b0ec46daf68081a7da1acbebe23   aa390b0ec46daf68081a7da1acbebe23   aa390b0ec46daf68081a7da1acbebe23     608757   608949  assets/lua/gs_greenbox.lua
OK       889e6905beffa2b24f01cc7f6ed11a04   889e6905beffa2b24f01cc7f6ed11a04   889e6905beffa2b24f01cc7f6ed11a04        142      334  assets/lua/gs_initcorps.json
OK       c92614c06924e5ad53d5a62b177777c0   c92614c06924e5ad53d5a62b177777c0   c92614c06924e5ad53d5a62b177777c0       1103     1295  assets/lua/scenario.lua
OK       428bae0800b7f85f65976c8f1954a6a4   428bae0800b7f85f65976c8f1954a6a4   428bae0800b7f85f65976c8f1954a6a4        137      329  assets/lua/test.lua
OK       4ee4d856e3d3d275a4ee149acdce3a4a   4ee4d856e3d3d275a4ee149acdce3a4a   4ee4d856e3d3d275a4ee149acdce3a4a         84      276  assets/lua/util.lua
OK(SO)   4e44472909398fe43dc3e78858adcd5a   4e44472909398fe43dc3e78858adcd5a   (unmodified SO)                    36404778        -  so/libeuropean-war-6w.so
OK(SO)   ccd5b49294dbf08b7b774d89382a983d   ccd5b49294dbf08b7b774d89382a983d   (unmodified SO)                       59264        -  so/libew6buff.so
OK(SO)   a4d433f6c08235c8616e95a50129ce55   a4d433f6c08235c8616e95a50129ce55   (unmodified SO)                     9257680        -  so/libgreenbox.so
DOC      190f8ba0a50cc9c7fc7a39257ed5db32   (analysis doc, not in APK)         -                                     31367        -  ANANKE_新效果类型引擎核查.md
DOC      ec1f2f13c5bc8d3ebdd83258d2eefe4f   (analysis doc, not in APK)         -                                     13488        -  actions.json

SUMMARY: assets_roundtrip=46/46 OK, so_match=3/3 OK, docs_not_in_apk=2
```

---

## Step 2：原样往返 12.9 无改动重打包、签名与解包 MD5 核验

### 工程记录（2.5 GB APK 踩坑与修复）
- 首次用 Python 标准 `zipfile.ZipFile` 重打包时，因 Python 内置 `ZIP64_LIMIT = 2 GiB - 1`，输出在超过 2 GiB 后自动插入 ZIP64 扩展记录，导致 Android `zipalign` 拒绝打开。
- 已在 `tests/offline_harness/pack_129_roundtrip_apk.py` 改为**纯 ZIP32 原始压缩字节直通写入器**（支持标准 32 位无符号偏移至 4 GiB、零重压缩损耗、原生 `.so` 按 16 KiB 预对齐），再经 `zipalign -P 16 -f 4` 与 `apksigner sign` 完成 v1/v2/v3 签名，并同步按 `AnankeCertBinder` 契约绑定 `libew6guard.so`、`assets/unit_while.bin` 与 `assets/ew6guard/runtime.gidx`。

### 执行命令
```bash
python3 /home/antigravity/tests/offline_harness/pack_129_roundtrip_apk.py > /home/antigravity/reports/logs/N1_apk_roundtrip.log 2>&1; echo "EXIT=$?" >> /home/antigravity/reports/logs/N1_apk_roundtrip.log
```

### 完整输出（`reports/logs/N1_apk_roundtrip.log` L1–L82）
```text
=== N1 Step 2: Purgatory 12.9 Unmodified Round-Trip APK Build & Verify ===
Stock APK      : /home/antigravity/vendor/stock/ttzl12.9_stock.apk
Roundtrip files: 46 assets/*
Output APK     : /home/antigravity/build/n1_roundtrip_129/ttzl12.9_roundtrip_signed.apk
Repack complete: copied=22359, replaced=49, stripped_old_meta=3
zipalign -c -P 16 4 : OK
Signed APK size     : 2662251294 bytes
Signed APK sha256sum: a83870de8018f593aa3d09c0c10fc45f42490b2833592df2cc8431ed07aaa008
--- apksigner verify --verbose --print-certs ---
Verifies
Verified using v1 scheme (JAR signing): true
Verified using v2 scheme (APK Signature Scheme v2): true
Verified using v3 scheme (APK Signature Scheme v3): true
Verified using v3.1 scheme (APK Signature Scheme v3.1): false
Verified using v4 scheme (APK Signature Scheme v4): false
Verified for SourceStamp: false
Number of signers: 1
Signer #1 certificate DN: CN=ANANKE Dev, OU=Engineering, O=ANANKE, L=Unknown, ST=Unknown, C=XX
Signer #1 certificate SHA-256 digest: bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729
Signer #1 certificate SHA-1 digest: 4a495df5aedbe430e03a208ab8bdf925e7b6cddd
Signer #1 certificate MD5 digest: d31ba0b84718b62b46fe7719685ca57f
Signer #1 key algorithm: RSA
Signer #1 key size (bits): 2048
Signer #1 public key SHA-256 digest: 8c946dbbed477ecbd0f8e6c911fa8357782048efbe30bd265f0066119341a8e4
Signer #1 public key SHA-1 digest: 87ed89a6e38b6c3a6eed17ba7af453111135d77b
Signer #1 public key MD5 digest: b688e2a7fd9f777f9c3c0e4546acb933
--- Post-pack extraction & EW6GRD1 unseal MD5 verification ---
runtime.gidx Ed25519 verify: OK (1756001 bytes, entries=22407)
STATUS   MD5(baseline)                      MD5(from_signed_apk)                PLAIN_B  PATH
OK       53e68dc791417965d45d284c5ca83b19   53e68dc791417965d45d284c5ca83b19      78430  assets/config/def_effectsanim.xml
OK       b4950773477a6b14eab5ebc434a9c683   b4950773477a6b14eab5ebc434a9c683       2227  assets/config/def_terraintype.xml
OK       c8525ad0004c4ea0f1af025ab10ff14a   c8525ad0004c4ea0f1af025ab10ff14a    1048718  assets/config/ew6_buff.xml
OK       d221901a932fad706f37e9c14bad0bbb   d221901a932fad706f37e9c14bad0bbb      22651  assets/data/ActiveSkillSettings.json
OK       8c7cdd5d9cd664926ebfb09842617534   8c7cdd5d9cd664926ebfb09842617534     806037  assets/data/ArmySettings.json
OK       02cc7dd616a70c8ed50816c9f308c168   02cc7dd616a70c8ed50816c9f308c168       1623  assets/data/BuffAdditions58.json
OK       b50b4037e4183e1900a39606565f11e9   b50b4037e4183e1900a39606565f11e9       2115  assets/data/BuffDisplayAdditions58.json
OK       6e615c2b87deecd649d40e5ed5024f23   6e615c2b87deecd649d40e5ed5024f23     555716  assets/data/BuffDisplaySettings.json
OK       23a74bd016d533d6403560f06162425c   23a74bd016d533d6403560f06162425c     621484  assets/data/BuffSettings.json
OK       c73c9324f2a19f1798ee7c29f6933682   c73c9324f2a19f1798ee7c29f6933682       7081  assets/data/BuildingSettings.json
OK       fda15d18be9de155f3aaca06a73d4224   fda15d18be9de155f3aaca06a73d4224     184662  assets/data/EquipmentSettings.json
OK       790819bea288349be73ff1c8acd922ff   790819bea288349be73ff1c8acd922ff    3497214  assets/data/GeneralSettings.json
OK       f513586114a76f2ec8eb58bacd0338bb   f513586114a76f2ec8eb58bacd0338bb       1874  assets/data/SkillAdditions58.json
OK       006662be4a2f35bf1acf629fd5fc07ad   006662be4a2f35bf1acf629fd5fc07ad     684300  assets/data/SkillSettings.json
OK       c8525ad0004c4ea0f1af025ab10ff14a   c8525ad0004c4ea0f1af025ab10ff14a    1048718  assets/data/ew6_buff.xml
OK       116ade4168a5994675c04dad338d2a0d   116ade4168a5994675c04dad338d2a0d      15170  assets/data/ew6_common_rules.json
OK       9d478d40f681eb55e7b374ac2bfb28da   9d478d40f681eb55e7b374ac2bfb28da      15020  assets/data/ew6_common_rules.lua
OK       2c10a64ee45c83c03fa6d0bccfac5794   2c10a64ee45c83c03fa6d0bccfac5794     106802  assets/data/ew6_ws_engine.lua
OK       aa390b0ec46daf68081a7da1acbebe23   aa390b0ec46daf68081a7da1acbebe23     608757  assets/data/gs_greenbox.lua
OK       ff7532d3eb00c22d4c6c458deaf36ddf   ff7532d3eb00c22d4c6c458deaf36ddf    7127711  assets/data/stringtable_tw.ini
OK       42516ee15e72143398475f34b0361ca2   42516ee15e72143398475f34b0361ca2        490  assets/json/ArmyMoraleSettings.json
OK       2dfb7ac1740e99e6d89fc00b02809597   2dfb7ac1740e99e6d89fc00b02809597     848343  assets/json/ArmySettings.json
OK       0ab188725f4dec8102c454fbc6cf4c81   0ab188725f4dec8102c454fbc6cf4c81       7427  assets/json/BuildingSettings.json
OK       a78374643d03fc02538e81e54cf2a211   a78374643d03fc02538e81e54cf2a211        950  assets/json/CampaignMajorChapters.json
OK       80ac9a66391ed5a8540b1b0a800d7520   80ac9a66391ed5a8540b1b0a800d7520      22970  assets/json/CampaignSettings.json
OK       f3e518e5a9a179112826aa3ddcdbc7db   f3e518e5a9a179112826aa3ddcdbc7db    1283690  assets/json/ConquerCountrySettings.json
OK       7356470bb8bfee020b91027093815bfd   7356470bb8bfee020b91027093815bfd    1316418  assets/json/EquipmentSettings.json
OK       1240da23589e9fb8e3784624a51563d2   1240da23589e9fb8e3784624a51563d2    3501801  assets/json/GeneralSettings.json
OK       3f2179384aa4c001aa64c7855f73ca4f   3f2179384aa4c001aa64c7855f73ca4f     684293  assets/json/SkillSettings.json
OK       83e7715f8badab6c14fb4073a69d9241   83e7715f8badab6c14fb4073a69d9241     288004  assets/json/StageSettings.json
OK       e323c4fa7df672591bad8249ee36606e   e323c4fa7df672591bad8249ee36606e    7900578  assets/language/stringtable_tw.ini
OK       5bc995f1f5d9e26b56f3066f3a386753   5bc995f1f5d9e26b56f3066f3a386753        257  assets/lua/conquer_trade.lua
OK       18f29edb3789eafbc881c24bc1f2a69e   18f29edb3789eafbc881c24bc1f2a69e      12237  assets/lua/ew6_common_rules.json
OK       9d478d40f681eb55e7b374ac2bfb28da   9d478d40f681eb55e7b374ac2bfb28da      15020  assets/lua/ew6_common_rules.lua
OK       f12420db989a572141d224faaaf63561   f12420db989a572141d224faaaf63561     291586  assets/lua/ew6_greenbox.lua
OK       ebb4cab62384b07bbaf3d2d15d7caec8   ebb4cab62384b07bbaf3d2d15d7caec8      11836  assets/lua/ew6_queries.lua
OK       346e099ffe6f37916bc359dc5cb4ef1d   346e099ffe6f37916bc359dc5cb4ef1d      20920  assets/lua/ew6_state.lua
OK       9f0d17fd2ae3e0e9356cbf2bf7781e4f   9f0d17fd2ae3e0e9356cbf2bf7781e4f     120762  assets/lua/ew6_ws_engine.lua
OK       0a7fe1d77e07ba1d91602367358bfc78   0a7fe1d77e07ba1d91602367358bfc78        335  assets/lua/general_info.lua
OK       9814680a9e268d978fddb465bfc65bcd   9814680a9e268d978fddb465bfc65bcd       2583  assets/lua/gs_Initdata.json
OK       c63c36b5025a705d8c7ba201cb0e89ac   c63c36b5025a705d8c7ba201cb0e89ac       1606  assets/lua/gs_Luafuntion.json
OK       aa390b0ec46daf68081a7da1acbebe23   aa390b0ec46daf68081a7da1acbebe23     608757  assets/lua/gs_greenbox.lua
OK       889e6905beffa2b24f01cc7f6ed11a04   889e6905beffa2b24f01cc7f6ed11a04        142  assets/lua/gs_initcorps.json
OK       c92614c06924e5ad53d5a62b177777c0   c92614c06924e5ad53d5a62b177777c0       1103  assets/lua/scenario.lua
OK       428bae0800b7f85f65976c8f1954a6a4   428bae0800b7f85f65976c8f1954a6a4        137  assets/lua/test.lua
OK       4ee4d856e3d3d275a4ee149acdce3a4a   4ee4d856e3d3d275a4ee149acdce3a4a         84  assets/lua/util.lua
OK(SO)   4e44472909398fe43dc3e78858adcd5a   4e44472909398fe43dc3e78858adcd5a   36404778  so/libeuropean-war-6w.so
OK(SO)   ccd5b49294dbf08b7b774d89382a983d   ccd5b49294dbf08b7b774d89382a983d      59264  so/libew6buff.so
OK(SO)   a4d433f6c08235c8616e95a50129ce55   a4d433f6c08235c8616e95a50129ce55    9257680  so/libgreenbox.so

SUMMARY: signed_apk_assets=46/46 OK, signed_apk_so=3/3 OK
EXIT=0
```

---

## Step 3：Lua 5.3 离线测试框架搭建与原版编译验收

### 执行命令
```bash
lua5.3 /home/antigravity/tests/offline_harness/run_n1_compile_check.lua | tee /home/antigravity/reports/logs/N1_lua_compile.log
```

### 完整输出（`reports/logs/N1_lua_compile.log` L1–L11）
```text
=== N1 Step 3: Lua 5.3 Offline Engine Compilation & Harness Smoke Check ===
Lua runtime      : Lua 5.3
Baseline assets  : vendor/engine_baseline_12.9/assets
ew6_ws_engine.lua: 120762 bytes (limit=131072, headroom=10310)
ew6_buff.xml     : 1048718 bytes
Compiler versions: version=624 feature=627 nativeQuery=628 nativeHooks=682 activeState=631
STANDALONE_COMPILE_STATUS: OK (rules=4884, defs=3647, unsupported_errors=0)
V6_LUA_RULES_STATUS: engine=external xml=configured common=external version=6 engine_err=nil xml_err=nil
HARNESS_SMOKE: unit1(20203+buff70039 solo) crit_rate=15 crit_dmg=15 | unit2(inf+buff11103) native_critical=15 | dmg=0 resist=0
HARNESS_SMOKE_COUNTER: unit1(with adjacent ally) crit_rate=0 crit_dmg=0
N1_STEP3_RESULT: PASS (0 unsupported errors, full gs_greenbox.lua stack verified)
```

### 离线框架设计说明与全部 103 个 `Lua_*` 桩函数依据表

`tests/offline_harness/ew6_offline_env.lua` 在纯 Lua 5.3 环境中构造 8 字节对齐的虚拟地址空间（`0x10010000+`，满足 `gs_greenbox.lua` 内所有 `ptr >= 65536 and ptr % 8 == 0` 断言），按原生结构体偏移维护 `Area`（六边形 6 邻格 `+32+dir*8`、海格标记 `+108`、建筑 `+232`、部队 `+296`、占格标志 `+304`、地图号 `+464`）、`Army`（兵种配置 `+8`、运输船配置 `+32`、国家 `+40`、将领 `+48`、当前/最大兵力 `+68/+72`、士气 `+100`、所在格 `+208`、行动状态 `+240`）、`Country`（阵营 `+32`）、`ArmyCfg`（Id `+0`、Army `+88`、Type `+96`、AttackMode `+100`、DefenseMode `+104`、Attack `+136`、Defense `+144`）、`General` 与 `Building`（城防体 `+216`）。全部 102 个被原版 5 份 Lua 引用的 `Lua_*` 接口（外加 `Lua_CEntityFightAddRanTextAnim` 共 103 个）桩实现与依据如下：

| 类别 | 桩函数清单 | 返回值/行为约定 | 原版 `.so` / Lua 实证依据 |
|---|---|---|---|
| **1. 资源与规则加载（5 个）** | `Lua_EW6ReadCommonRules`、`Lua_EW6DefaultCommonRules`、`Lua_EW6ReadEngineRules`、`Lua_EW6DefaultEngineRules`、`Lua_EW6ReadModule` | 按基线路径返回明文源码字符串（`id=0` `ew6_buff.xml`，`1` `ew6_state.lua`，`2` `ew6_queries.lua`） | `gb:0x32c800`、`gb:0x368800`、`gb:0x839400`；`gs_greenbox.lua:83–129, 1169–1179` |
| **2. 版本与虚拟内存读写（12 个）** | `Lua_EW6ArchiveVersion`、`Lua_EW6NativeAdapterVersion`、`Lua_LoadELFMemoryBase`、`Lua_EW6ReadPointer`、`Lua_ReadPointerOperation_uint8t/16t/32t/64t`、`Lua_WritePointerOperation_uint8t/16t/32t`、`Lua_EW6BufferBytes`、`Lua_EW6Trace` | 存档版本返回 `615`、适配器版本返回 `682`；读写按字节宽操作虚拟内存表；Trace 记入事件日志 | `gb:0x33dec4`（`#615`）、`ew6_state.lua:304`、`gs_greenbox.lua:32, 3135` |
| **3. 战场全局、回合与随机（14 个）** | `Lua_ObtainphysicalCEntityMapParmy`、`Lua_ObtainphysicalCurCountryParmy`、`Lua_GetCurrentBattleGameRound`、`Lua_GetGameGlobalFlag`、`Lua_GetValueui32Luaglobal`、`Lua_SetValueui32Luaglobal`、`Lua_SetValueInstancePtr`、`Lua_SetValueSecurelink`、`Lua_LoadJsonFileInit`、`Lua_SetLuaFCheckSum`、`Lua_EnableSaveGame`、`Lua_SetCloudSGame`、`Lua_SetWatermark`、`Lua_RandomNum`、`Lua_EW6BattleFile` | 返回虚拟地图/当前国家/回合号；`Lua_RandomNum(n)` 支持确定性队列或固定种子 LCG（便于 0/100/20 次复现） | `gs_greenbox.lua:565, 663–670, 750, 1554, 10499` |
| **4. 国家资源与统计（8 个）** | `Lua_Get/SetCurCountryMaterial`、`Lua_Get/SetCurCountryIndustry`、`Lua_Get/SetCurCountryKnowledge`、`Lua_CEntityCountryGetAllArmyHGeneral`、`Lua_CEntityCountryGetArmyAllGeneralNum` | 读写当前国家三维资源，统计存活带将部队数 | `gs_greenbox.lua:2072, 2161, 2543, 2757` |
| **5. 地图格与邻域遍历（14 个）** | `Lua_CUnitAreaGetArmyptr`、`Lua_GetAreaptrbyArmyptr`、`Lua_CUintAreaGetTerrainType`、`Lua_CUintAreaGetUpperTerrainType`、`Lua_CUnitAreaGetBuildingType`、`Lua_CUnitAreaGetBuildingLevel`、`Lua_CUnitAreaGetBuildingptr`、`Lua_CheckMyArmyByMyArea`、`Lua_CUnitGetDoubleArmyDistance`、`Lua_EW6CollectAreas`、`Lua_GetFriendCountWithinRange`、`Lua_GetEnemyCountWithinRange`、`Lua_wai_CUnitAreaCheckPincer`、`Lua_wai_CUnitAreaCheckEncirclement` | 按六边形轴坐标精确计算距离；`Lua_EW6CollectAreas(center, range)` 按 `<I8I4I4` 打包 `(area_ptr, dist, 0)` | `ew:0x1f0774/0x1f077c/0x1f0974/0x1f106c`；`gs_greenbox.lua:392–397, 493–498, 2434, 2533` |
| **6. 部队属性与状态（24 个）** | `Lua_CUnitArmyGetArmyType/Army/Level/Attack/Defense/General/GeneralID/MaxAttackRange/Movement/Strength/StrengthMax/MoralePn`、`Lua_GetStrengthCurrentPercent`、`Lua_CurrentLossStrength`、`Lua_CUnitArmyRecStrengthNum/Present`、`Lua_CUnitArmyArmySetMorale`、`Lua_CUnitArmyGetArmyAddMorale`、`Lua_CUnitArmySetArmyActive`、`Lua_CUnitArmySetAttack/Defense/DecStrength/MovementEffect`、`Lua_CUnitArmy_IsInSea`、`Lua_CUnitBuildingAddCityStrengthfactor`、`Lua_CausedFire`、`Lua_IgnoreTerrainMovement` | 同步维护对象字段与虚拟内存偏移（如 `GetDefense` 在海格且带运输船配置时忠实返回运输船防御 `5`） | `ew:0x1f7888`（登船防御切换）、`gs_greenbox.lua:78, 142, 400, 1433, 1508, 1733–1884, 2143–2682` |
| **7. Buff / 装备 / 科技 / 奇观源（10 个）** | `Lua_waiGetGeneralFindBuff`、`Lua_CUnitArmyoGenFindBuff`、`Lua_CUnitGeneralFindEquipmentBuff`、`Lua_CUnitCountryFindTechBuffByArmy`、`Lua_CUnitArmyFindWonderBuffByArmy`、`Lua_EW6ExtraSources`、`Lua_EW6CollectEffectIds`、`Lua_EW6CooperationIds`、`Lua_EW6ActiveCatalog`、`Lua_EW6JsonGetJsonValueById` | `FindBuff(army, 0x40000000, 1)` 返回能力握手值 `604`；`CollectEffectIds` 返回 `'E6I1' .. <u32>...`；`ExtraSources` 返回 `'E6S1\0\0\0\0'` | `gs_greenbox.lua:208–264, 3790, 3993`；`ew6_queries.lua:67` |
| **8. 战斗上下文、移动与伤害提交（6 个）** | `Lua_EW6CommitContext`、`Lua_EW6CommitOutcome`、`Lua_EW6NormalDamage`、`Lua_EW6AreaDamage`、`Lua_EW6SwapArea`、`Lua_ChargeArmyGeneral` | `SwapArea` 忠实还原 `ew:0x1ddf0dc`（mode 0/1 互换）与 `ew:0x817c000`（mode 2/3 默认严格检查 2 格直线且禁海/禁城）；`ChargeArmyGeneral` 支持 `0x45364135`（op 12/20/`1000+amount`）与 `0x8000699f`（V2 装备 op 193/200/201） | `ew:0x1ddf0dc`、`ew:0x817c000`、`ew:0x6f0ff98`；`gs_greenbox.lua:134, 502, 1973, 8094` |
| **9. 动画、飘字与音效（5 个）** | `Lua_CEntityFightAddBuffEffectAnim`、`Lua_CEntityFightAddBuffAnim`、`Lua_CEntityFightAddDymnaicTextAnim`、`Lua_CEntityFightAddRanTextAnim`、`Lua_CSoundRaiseSoundWav` | 全部记录入 `env.logs` 供离线用例断言飘字文本、伤害数字与动画名 | `gb:0x105130`、`gb:0x105424` → `ew:0x1dfa04`；`gs_greenbox.lua:733–735, 2903, 12856` |

---

## N1 逐项自检表

| 用例号 | 验证类别 | 操作或输入 | 预期 | 实际 | 日志行号 | 结果文件 | 结论 |
|---|---|---|---|---|---|---|---|
| N1-01 | 离线 | `verify_129_roundtrip.py` 对基线包全部 46 个 `assets/*` 执行 12.9 `EW6GRD1` 读出→重封→再解封比对，并核对 3 个 `.so` | 46/46 资产与 3/3 `.so` MD5 与 `MD5SUMS.txt` 100% 一致 | `assets_roundtrip=46/46 OK, so_match=3/3 OK` | `reports/logs/N1_roundtrip.log` L7–L60 | `reports/logs/N1_roundtrip.log` | 通过 |
| N1-02 | 离线 | `pack_129_roundtrip_apk.py` 将未改动往返文件打入 12.9 APK、16KB 对齐、v1/v2/v3 签名后重新解出验签比对 MD5 | `zipalign -c -P 16 4` OK、`apksigner verify` OK、`runtime.gidx` 验签 OK、解出 46/46 资产与 3/3 `.so` MD5 全一致 | `APK sha256=a83870de...aaa008`，对齐/签名/索引验签全部 OK，`signed_apk_assets=46/46 OK, signed_apk_so=3/3 OK` | `reports/logs/N1_apk_roundtrip.log` L5–L81 | `reports/logs/N1_apk_roundtrip.log` | 通过 |
| N1-03 | 离线 | `lua5.3 run_n1_compile_check.lua` 加载未改动 `ew6_ws_engine.lua` 编译 `ew6_buff.xml`，并启动完整 `gs_greenbox.lua` 运行时做原版 buff `70039`/`11103` 冒烟 | 0 个 `unsupported` 报错，完整编译通过，原版规则正/反例断言全部通过 | `rules=4884, defs=3647, unsupported_errors=0`，`V6_LUA_RULES_STATUS` external+configured，`70039` 孤立=15/邻友=0、`11103`=15 | `reports/logs/N1_lua_compile.log` L6–L11 | `reports/logs/N1_lua_compile.log` | 通过 |
