/* ANANKE 独立战场核心操作实现。 */
#include "ananke_battle_ops.h"
#include <string.h>

void ananke_intel_init(AnankeMilitaryIntelState *st) {
    if (!st) return;
    memset(st, 0, sizeof(*st));
}

void ananke_intel_toggle(AnankeMilitaryIntelState *st, uint8_t open) {
    if (!st) return;
    st->intel_panel_open = open ? 1u : 0u;
}

void ananke_intel_focus_unit(AnankeMilitaryIntelState *st, uint32_t country_id, uint32_t army_uid) {
    if (!st) return;
    st->intel_filter_country_id = country_id;
    st->intel_focused_army_uid = army_uid;
}

void ananke_undo_reset(AnankeMoveUndoRecord *rec) {
    if (!rec) return;
    memset(rec, 0, sizeof(*rec));
}

int ananke_undo_record_move(
    AnankeMoveUndoRecord *rec,
    uint32_t army_uid,
    uint16_t fx,
    uint16_t fy,
    uint16_t tx,
    uint16_t ty,
    uint8_t mp
) {
    if (!rec || army_uid == 0 || (fx == tx && fy == ty)) return 0;
    rec->can_undo = 1u;
    rec->army_uid = army_uid;
    rec->from_x = fx;
    rec->from_y = fy;
    rec->to_x = tx;
    rec->to_y = ty;
    rec->move_points_spent = mp;
    return 1;
}

int ananke_undo_execute(AnankeMoveUndoRecord *rec, uint32_t *out_army_uid, uint16_t *out_x, uint16_t *out_y) {
    if (!rec || !rec->can_undo) return 0;
    if (out_army_uid) *out_army_uid = rec->army_uid;
    if (out_x) *out_x = rec->from_x;
    if (out_y) *out_y = rec->from_y;
    ananke_undo_reset(rec);
    return 1;
}

void ananke_undo_on_irreversible(AnankeMoveUndoRecord *rec, AnankeIrreversibleReason reason) {
    if (!rec || reason == ANANKE_IRREV_NONE) return;
    ananke_undo_reset(rec);
}

uint32_t ananke_conquest_population_cap(
    uint32_t base_capacity,
    uint8_t is_single_player_conquest,
    uint8_t already_applied_in_save
) {
    if (!is_single_player_conquest || already_applied_in_save || base_capacity == 0) {
        return base_capacity;
    }
    uint32_t bonus = (base_capacity + 5u) / 6u; /* ceil(base_capacity / 6) */
    if (bonus > 32u) bonus = 32u;
    return base_capacity + bonus;
}

static int contains_u32(const uint32_t *arr, size_t len, uint32_t v) {
    if (!arr || v == 0) return 0;
    for (size_t i = 0; i < len; i++) {
        if (arr[i] == v) return 1;
    }
    return 0;
}

size_t ananke_rotate_recommended_roster(
    const AnankeCandidateGeneral *pool,
    size_t pool_len,
    const uint32_t *prev_team_ids,
    size_t prev_team_len,
    const uint32_t *prev_slug_hashes,
    size_t prev_slug_len,
    uint32_t *out_selected_ids,
    size_t max_slots
) {
    if (!pool || !out_selected_ids || max_slots == 0) return 0;
    size_t picked = 0;

    /* 1. 先保留已手动锁定的槽位将领（必须实际拥有） */
    for (size_t i = 0; i < pool_len && picked < max_slots; i++) {
        if (pool[i].owned && pool[i].locked_in_slot) {
            out_selected_ids[picked++] = pool[i].general_id;
        }
    }

    /* 2. 优先挑选非上一队且非同名版本的已拥有将领（按分数降序线性选） */
    while (picked < max_slots) {
        int best_idx = -1;
        uint32_t best_score = 0;
        for (size_t i = 0; i < pool_len; i++) {
            const AnankeCandidateGeneral *g = &pool[i];
            if (!g->owned) continue;
            if (contains_u32(out_selected_ids, picked, g->general_id)) continue;
            if (contains_u32(prev_team_ids, prev_team_len, g->general_id)) continue;
            if (contains_u32(prev_slug_hashes, prev_slug_len, g->slug_hash)) continue;
            if (best_idx < 0 || g->tactical_score > best_score) {
                best_idx = (int)i;
                best_score = g->tactical_score;
            }
        }
        if (best_idx < 0) break;
        out_selected_ids[picked++] = pool[best_idx].general_id;
    }

    return picked;
}

void ananke_area_epoch_on_owner_change(AnankeAreaEpochTracker *tracker, uint32_t new_owner_country_id) {
    if (!tracker) return;
    if (tracker->owner_country_id != new_owner_country_id) {
        tracker->owner_country_id = new_owner_country_id;
        tracker->epoch_counter++;
    }
}
