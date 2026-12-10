# ANANKE Antigravity 工单 06：签名密钥外泄处置

本单处理你在工单 05 N1.2 扫描中报告的密钥文件外泄。工单 05 原文不改：本单与 05 冲突的地方以本单为准，本单没写到的，05 继续有效（含 N0 通用规则和 N0.9 密钥规则）。

文件链接：

- 工单 05：https://drive.google.com/file/d/1gHJESBJ5iDXK-4ZOiLg0hwY1Vn5ZcsHr/view

---

## N0 已定事项

1. **批准删除 Release 附件。** 删掉所有含密钥文件、含口令的附件。
2. **批准强推改写 Git 历史。** 全部分支和标签都要强推。
3. **签名密钥不换。** 继续使用现有的 `ananke-dev` 密钥。证书 SHA-256 必须保持 `bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729`，确保已安装的版本能覆盖安装。工单 05 的 N1.5 只换库口令和私钥口令，不换密钥本身，照做。
4. **以后任何 Release 附件、Pages 文件、交付包里都不得包含密钥文件**（`*.jks`、`*.p12`、`*.keystore`、`*.pem`、`*.seed`），不管是否加密。
5. 本单全部属于批 1，收到就做，不用等回复。做完后照工单 05 继续。

## N1 删除和替换 Release 附件

1. 删除以下附件：
   - `v1.0.0-alpha1`、`v1.0.0-alpha2`、`v1.0.0-alpha3` 三个 Release 里的 `ANANKE-Complete-Project-With-Keystore-*.zip`；
   - `phase0-12.9-reports` 里的 `ANANKE-12.9-Phase0-Reports-And-Evidence.zip`、`ANANKE-12.9-Phase0-Reports-Only.zip`；
   - 扫描中命中口令或密钥文件的其他附件。
2. 重新打包上传，规则如下：
   - 完整工程包改名为 `ANANKE-Complete-Project-*.zip`；
   - 包内不含 `keystore/` 目录，不含 `KEYSTORE_README.txt`，不含任何口令；
   - 外层包不再用固定口令加密，直接用普通 zip；
   - Phase 0 的两个报告包用整改后的脚本重新打包。
3. 每个 Release 的 `SHA256SUMS.txt` 和 Pages 上的下载链接、校验值都要同步更新，新链接逐个验证返回 200、sha256 一致。
4. 删除本机 `build/dist/ANANKE-Complete-Project-With-Keystore-1.0.0-alpha{1,2,3}.zip`。正在使用的 `build/keystore/ananke-dev.jks` 保留，按 N0.3 换口令。

## N2 其他写死的口令

1. **外层工程 zip 的解压口令**：从下面这些文件里全部删除：
   - `tools/package_complete_project.py`
   - `tools/publish_release.py`
   - `docs/index.html`
   - `docs/releases.json`
   
   改完后打包脚本不再加密，Pages 页面不再出现任何口令或「解压密码」字样。
2. **安装器里 .p12 迁移口令字面量**（`AnankeSigningIdentity.java`、`AnankeCertBinder.java`）：先只报告，不改。报告写进 `reports/AG06_N2_p12迁移口令.md`，内容包括：
   - 这两个类的用途；
   - 这个口令保护的是什么；
   - 这个口令泄露后，最坏会造成什么；
   - 删掉或替换这个口令，对已安装玩家的迁移有什么影响；
   - 最小的整改方案。
   
   报告里不准写口令本身。

## N3 改写 Git 历史

1. 照工单 05 的 N1.3 做。替换规则要同时覆盖下面三类：
   - 签名库口令；
   - 外层 zip 的解压口令；
   - 安装器迁移口令。这一类只从历史里删掉明文，不改当前代码的逻辑，当前代码怎么改等 N2.2 的报告批复。
   
   替换规则文件只放在本机临时目录，用完删掉。
2. 强推全部分支和全部标签。标签 `v1.0.0-alpha1/2/3` 和 `phase0-12.9-reports` 改写后要重新指向对应的新提交，对应的 Release 继续挂在新标签上。
3. 交旧提交号和新提交号的对应表，格式同工单 05 的 N1.3。

## N4 GitHub 缓存清理申请

GitHub 可能还保留着已删除的附件、改写前的旧提交和 fork 里的副本。写一份英文申请文字，用来向 GitHub Support 申请清理以下内容：

- 已删除附件的缓存；
- 悬空提交；
- 旧提交号的访问。

申请里要列出仓库名、旧提交号和已删除附件的文件名，**不写口令**。放进 `reports/AG06_N4_GitHub_Support申请.md`。**不要自己发出。**

## N5 防再犯

`tools/scan_secrets.py`（工单 05 的 N1.6）增加两项：

- **按扩展名和文件头检查密钥文件**：包括 `*.jks`、`*.p12`、`*.keystore`、`*.pem`、`*.seed`，以及 JKS/PKCS12 文件头，嵌套 zip 也要检查；
- **口令检查**：三类口令都要检查，口令值从环境变量读入。

命中数必须为 0 才允许上传。

## N6 交付

全部放进工单 05 批 1 的补查包，报告名为 `reports/AG06_安全处置.md`。要交以下内容，缺任何一项本单都不算完成：

1. **Release 附件清单**：每个 Release 删除前和删除后的附件清单（文件名、字节数、sha256），另附 `gh release list` 和 `gh release view <tag>` 的原始输出。
2. **新包检查**：新上传的每个包的中央目录清单，证明不含 `keystore/` 和任何密钥文件。
3. **扫描日志**：
   - `scan_before.txt`、`scan_after.txt`，覆盖工单 05 N1.2 的全部位置，加上 Pages 和三类口令；
   - after 的命中数必须是 0，密钥文件命中数也必须是 0。
4. **对应表和提交数**：`commit_map.csv`，以及强推后 `git ls-remote --tags` 和 `git log --all --oneline | wc -l` 改写前后的数。
5. **签名验证**：换口令后的 `apksigner verify --print-certs` 输出，证书 SHA-256 必须等于 N0.3 里写的值。
6. **报告和申请**：N2.2 的报告，N4 的申请文字。
7. **本地清理**：本机镜像备份和临时规则文件的销毁记录。
8. **自扫日志**：本单全部交付文件的自扫日志，命中数为 0。
9. **不得出现任何口令**：全文、日志、diff 里都不能有。

## N7 自检表

逐项填写 N1–N6，每行都要写证据文件和行号。结论用工单 05 N0.B 的五种写法。
