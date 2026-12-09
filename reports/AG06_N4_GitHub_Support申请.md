# AG06 N4：向 GitHub Support 申请清理已删附件缓存与悬空旧提交草稿（请勿自动发出）

> **说明**：本文件仅供仓库所有者（`NikoNong`）登录 GitHub Support 门户（`https://support.github.com/contact` → *Remove data from a repository*）手动提交，工程侧**未发出**此申请，且全文不含任何口令或私钥内容。

---

## Subject

Request to purge unreachable/dangling commits and cached deleted Release assets from `NikoNong/ananke`

---

## Message Body (English)

Hello GitHub Support,

I am the owner of the public repository `https://github.com/NikoNong/ananke`.

We recently remediated an accidental credential/keystore exposure in our repository history and GitHub Release attachments:
1. We rewrote all branches and tags using `git filter-repo` and force-pushed the cleaned history and tags (`main`, `v1.0.0-alpha1`, `v1.0.0-alpha2`, `v1.0.0-alpha3`, and `phase0-12.9-reports`).
2. We deleted the affected Release asset archives via the GitHub Releases API and replaced them with sanitized archives.

Could you please run server-side garbage collection / cache invalidation on `NikoNong/ananke` (and any cached object/CDN layers) to permanently purge:

1. **All unreachable / dangling Git commits and disabling direct access to the following rewritten commit hashes:**
   - `24df82d8920815ef69fa184e22c855871401f841`
   - `0a7a1f1dcb7c5b268b709a6ccc762eae1aeec563`
   - `4dbadb6d654cc15ef93cf0099fe0857f15c2c2a6`
   - `9a53d53b36ff9cebb456ae582f3bc805db6e369a`
   - `42d96d7577edf99a84bd07d20a13d10cd8fed204`
   - `1eb2fd072ef33fc69bd5746abc33784b93a68f47`
   - `6da4e1ba26739a328577f374f3c0bfa782ed94b8`

2. **CDN / S3 / `objects.githubusercontent.com` caches for the following deleted or superseded GitHub Release attachments:**
   - Release `v1.0.0-alpha1`:
     - `ANANKE-Complete-Project-With-Keystore-1.0.0-alpha1.zip`
     - `ANANKE-Installer-1.0.0-alpha1.apk`
     - `ANANKE-Installer-1.0.0-alpha1.apk.zip`
   - Release `v1.0.0-alpha2`:
     - `ANANKE-Complete-Project-With-Keystore-1.0.0-alpha2.zip`
     - `ANANKE-Installer-1.0.0-alpha2.apk`
     - `ANANKE-Installer-1.0.0-alpha2.apk.zip`
   - Release `v1.0.0-alpha3`:
     - `ANANKE-Complete-Project-With-Keystore-1.0.0-alpha3.zip`
     - Prior `ANANKE-Installer-1.0.0-alpha3.apk` (SHA-256 `53fc9f5b72dc769262bf80e71981920042f911303f2640c164628d186f09e126`, replaced by a newly uploaded sanitized build)
     - Prior `ANANKE-Installer-1.0.0-alpha3.apk.zip` (SHA-256 `61f338ca48441e947879cb910d19e5191a85d3c62dfed9d9fa9df93a3245f2c2`, replaced by a newly uploaded sanitized build)
   - Release `phase0-12.9-reports`:
     - `ANANKE-12.9-Phase0-Reports-And-Evidence.zip` (prior asset SHA-256 `67538d6181b0499d5dc1be3b6f5cdb7db0a007620e0991798bea77b836086aa5`, replaced by a newly uploaded sanitized build)
     - `ANANKE-12.9-Phase0-Reports-Only.zip` (prior asset SHA-256 `54cb04975116ae8c0f4ccc6a92d0106763792375ea494ea669e4235941ef37d3`, replaced by a newly uploaded sanitized build)

3. If there are any pull requests, caches, or fork object references retaining the unreachable commits listed above, please advise or clear the cached views on `github.com/NikoNong/ananke`.

I confirm that I have backed up our repository locally and understand that purging unreachable Git objects and cached release assets is permanent and irreversible.

Thank you very much for your assistance.

Best regards,  
NikoNong
