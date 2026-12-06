/* ANANKE 战役章节封面与具体关卡背景绑定解析器（含原版 52 章 437 关 + 前传 12 章 48 关，显式排除 27401-27964）。 */
#ifndef ANANKE_CAMPAIGN_ART_H
#define ANANKE_CAMPAIGN_ART_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 解析关卡所属章节索引与封面路径，若属于 F034 排除区间则返回 0。 */
int ananke_resolve_chapter_cover(uint32_t stage_id, uint32_t *out_chapter_id, char *out_path, uint32_t buf_size, uint16_t *out_fx_bp, uint16_t *out_fy_bp);

/* 解析关卡背景路径，支持原版保留 437 关与前传 48 关，显式拒绝 27401-27964。 */
const char *ananke_resolve_stage_bg(uint32_t stage_id);

#ifdef __cplusplus
}
#endif

#endif /* ANANKE_CAMPAIGN_ART_H */
