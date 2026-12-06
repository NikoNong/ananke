---
trigger: glob
globs: "*.xml, **/*.xml, **/*.c, **/*.inc, **/*.java"
description: "UI 视觉统一、五种屏幕比例自适应与原生 XML 控件防闪退规则"
---
# UI 布局与原生控件安全规则

1. 严禁从 `layout.xml` 直接删除 `libeuropean-war-6w.so` 未做空指针检查的节点（如 `btn_showAd`、`img_ad_switch`），一律采用 `visible="false"` 隐藏。
2. 每次界面改动必须覆盖 `16:9`、`20:9`、`4:3`、`3:2`、`16:10` 五种屏幕比例自动适配检查，并输出真渲染对比图。
3. 王国会战必须完整保留 `conquest<ID>.sav` 时代续战档与 `mcs1.sav`–`mcs6.sav` 六个手动槽位两套独立读档机制。
4. 查将与筛选必须在任命、将领列表、酒馆提供清晰可见的真实入口与筛选能力。
