/* ANANKE 战役章节封面与具体关卡背景绑定解析器实现。 */
#include "ananke_campaign_art.h"
#include "../generated/ananke_campaign_art_tables.h"
#include <stdio.h>

static int is_excluded_raven_stage(uint32_t stage_id) {
    return stage_id >= 27401u && stage_id <= 27964u;
}

int ananke_resolve_chapter_cover(
    uint32_t stage_id,
    uint32_t *out_chapter_id,
    char *out_path,
    uint32_t buf_size,
    uint16_t *out_fx_bp,
    uint16_t *out_fy_bp
) {
    if (is_excluded_raven_stage(stage_id)) return 0;

    size_t lo = 0;
    size_t hi = sizeof(ananke_stage_chapter_rows) / sizeof(ananke_stage_chapter_rows[0]);
    uint32_t chapter_id = 0;
    int found = 0;

    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2u;
        uint32_t cur = ananke_stage_chapter_rows[mid].stage_id;
        if (cur == stage_id) {
            chapter_id = ananke_stage_chapter_rows[mid].chapter_id;
            found = 1;
            break;
        }
        if (cur < stage_id) lo = mid + 1u;
        else hi = mid;
    }
    if (!found) return 0;

    if (out_chapter_id) *out_chapter_id = chapter_id;
    if (out_fx_bp) *out_fx_bp = 5000u;
    if (out_fy_bp) *out_fy_bp = 5000u;

    size_t f_count = sizeof(ananke_chapter_focus_rows) / sizeof(ananke_chapter_focus_rows[0]);
    for (size_t i = 0; i < f_count; i++) {
        if (ananke_chapter_focus_rows[i].chapter_id == chapter_id) {
            if (out_fx_bp) *out_fx_bp = ananke_chapter_focus_rows[i].focus_x_bp;
            if (out_fy_bp) *out_fy_bp = ananke_chapter_focus_rows[i].focus_y_bp;
            break;
        }
    }

    if (out_path && buf_size > 0) {
        if (chapter_id >= 201u && chapter_id <= 212u) {
            snprintf(out_path, buf_size, "image/ananke/chapters/ch_%u.webp", chapter_id);
        } else if (chapter_id <= 51u) {
            snprintf(out_path, buf_size, "image/campaign2925/chapter_%u.webp", chapter_id);
        } else {
            return 0;
        }
    }
    return 1;
}

const char *ananke_resolve_stage_bg(uint32_t stage_id) {
    if (is_excluded_raven_stage(stage_id)) return NULL;

    size_t lo = 0;
    size_t hi = sizeof(ananke_stage_asset_rows) / sizeof(ananke_stage_asset_rows[0]);
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2u;
        uint32_t cur = ananke_stage_asset_rows[mid].stage_id;
        if (cur == stage_id) {
            return ananke_stage_asset_rows[mid].asset_path;
        }
        if (cur < stage_id) lo = mid + 1u;
        else hi = mid;
    }
    return NULL;
}
