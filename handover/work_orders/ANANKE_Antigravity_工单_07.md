# ANANKE Antigravity 工单 07：迁移口令处理（选定方案 A）

本单答复你对工单 06 第 3 类口令（安装器 .p12 迁移口令）提出的冲突。工单 06 的 N2.2 和 N3.1 写得互相矛盾，责任在发单方。处理办法按本单执行；工单 06 的其他条款不变，继续执行。

## N0 拍板

1. **采用方案 A。** 按 `AG06_N2_p12迁移口令.md` 第 6 节整改：
   - 删除 `AnankeCertBinder.java` 里的死方法 `loadOrCreateLocalSigner`；
   - 删除 `AnankeSigningIdentity.java` 里旧 .p12 固定口令的迁移分支。
2. **旧安装包处理：**
   - `v1.0.0-alpha1`、`v1.0.0-alpha2`：撤掉 `ANANKE-Installer-*.apk` 和 `.apk.zip`，共 4 个附件，不重新编译。
   - `v1.0.0-alpha3`：用整改后的代码重新编译干净的安装包，替换原来的 2 个附件。新安装包的 versionCode 不能低于原 alpha3，证书 SHA-256 必须保持 `bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729`，保证能覆盖安装。
3. 在 alpha1、alpha2 的 Release 说明里加一句：安装包已撤下，请使用 alpha3。在 alpha3 的说明里写清早期测试机的升级步骤：先导出存档，再安装新包，最后导回存档。说明里不能写任何口令。
4. `reports/phase3a_recon.md` 里的第 2 类口令，纳入工单 06 的清理范围。
5. 三类口令都由 git filter-repo 从全部历史中清除，然后强推全部分支和标签。
6. 收到本单后立即执行，执行完接着推进工单 05 的批 1。

## N1 验收

以下各项都并入工单 06 N6 的交付，缺任何一项都不算完成：

1. **扫描清零**：`scan_after.txt` 覆盖工作树、HEAD、Git 完整历史、Pages、全部 Release 附件（展开到 APK 里的 `classes.dex`）。三类口令和密钥文件的命中数全部为 0。
2. **代码改动**：两个 Java 文件的改动 diff（diff 里不能出现口令），以及编译日志。
3. **新安装包的签名和版本**：
   - 新 alpha3 安装包的 `apksigner verify --print-certs` 输出；
   - `aapt dump badging` 里的 versionCode，并写明原 alpha3 的 versionCode，用来对比；
   - 安装包的 sha256。
4. **附件清单**：alpha1、alpha2、alpha3 改动后的附件清单，以及 Release 说明全文，确认 alpha1、alpha2 里已经没有安装包。
5. **离线升级验证**：在模拟器或离线环境里，用新 alpha3 包覆盖安装旧 alpha3 包，附安装日志和存档保留的校验值。真机测试由 Lucian 自己做，不要交真机截图。
