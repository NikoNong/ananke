---
trigger: manual
description: "ANANKE 1.0.0 安装工具与游戏正式包发布前验收清单"
---
# ANANKE 发布前验收门禁

1. `python3 project/tools/check_scope.py project/migration/feature_manifest.json --require-complete` 校验通过。
2. 包名与显示名确认为 `cn.lucian.ananke.installer`（`ANANKE Installer`）与 `cn.lucian.ananke.game`（`ANANKE`），版本 `1.0.0`，签名链完整可重现。
3. 前传 12 章 48 关逐关结算解锁正常，`CH12_M04`（AD 450）通关后无缝衔接原版首章。
4. 五种屏幕比例（`16:9, 20:9, 4:3, 3:2, 16:10`）全部通过真渲染与交互检查。
