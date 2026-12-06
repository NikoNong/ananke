/* ANANKE 独立战场核心操作：军情、移动撤回守卫、王国会战额外人口(F043)、编队轮换(F048)、区域纪元追踪。 */
#ifndef ANANKE_BATTLE_OPS_H
#define ANANKE_BATTLE_OPS_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ANANKE_IRREV_NONE = 0,
    ANANKE_IRREV_COMBAT = 1,
    ANANKE_IRREV_REWARD = 2,
    ANANKE_IRREV_SAVE_LOAD = 3,
    ANANKE_IRREV_TURN_END = 4,
} AnankeIrreversibleReason;

typedef struct {
    uint8_t intel_panel_open;
    uint32_t intel_filter_country_id;
    uint32_t intel_focused_army_uid;
} AnankeMilitaryIntelState;

typedef struct {
    uint8_t can_undo;
    uint32_t army_uid;
    uint16_t from_x;
    uint16_t from_y;
    uint16_t to_x;
    uint16_t to_y;
    uint8_t move_points_spent;
} AnankeMoveUndoRecord;

typedef struct {
    uint32_t area_id;
    uint32_t owner_country_id;
    uint32_t epoch_counter;
} AnankeAreaEpochTracker;

typedef struct {
    uint32_t general_id;
    uint32_t slug_hash;       /* 同名异版判定指纹（例如同人不同时代/版本共享同一人物标识） */
    uint32_t tactical_score;
    uint8_t owned;
    uint8_t locked_in_slot;
} AnankeCandidateGeneral;

/* 1. 军情独立入口（完全脱离 active_bind92 与旧快捷抽屉）。 */
void ananke_intel_init(AnankeMilitaryIntelState *st);
void ananke_intel_toggle(AnankeMilitaryIntelState *st, uint8_t open);
void ananke_intel_focus_unit(AnankeMilitaryIntelState *st, uint32_t country_id, uint32_t army_uid);

/* 2. 移动撤回守卫（F003）：战斗、奖励、存读档、换回合边界必须清除撤回栈。 */
void ananke_undo_reset(AnankeMoveUndoRecord *rec);
int ananke_undo_record_move(AnankeMoveUndoRecord *rec, uint32_t army_uid, uint16_t fx, uint16_t fy, uint16_t tx, uint16_t ty, uint8_t mp);
int ananke_undo_execute(AnankeMoveUndoRecord *rec, uint32_t *out_army_uid, uint16_t *out_x, uint16_t *out_y);
void ananke_undo_on_irreversible(AnankeMoveUndoRecord *rec, AnankeIrreversibleReason reason);

/* 3. 王国会战额外人口容量（F043）：单人王国会战 bonus = min(ceil(base/6), 32)，读档不重复叠加。 */
uint32_t ananke_conquest_population_cap(uint32_t base_capacity, uint8_t is_single_player_conquest, uint8_t already_applied_in_save);

/* 4. 配将建议中的编队轮换（F048）：仅从已拥有将领选取，保留锁定槽位，避开上一队与同名版本。 */
size_t ananke_rotate_recommended_roster(
    const AnankeCandidateGeneral *pool,
    size_t pool_len,
    const uint32_t *prev_team_ids,
    size_t prev_team_len,
    const uint32_t *prev_slug_hashes,
    size_t prev_slug_len,
    uint32_t *out_selected_ids,
    size_t max_slots
);

/* 5. 从原 active92.c 抽离的区域纪元追踪（供国家军制等合法模块使用，零战法依赖）。 */
void ananke_area_epoch_on_owner_change(AnankeAreaEpochTracker *tracker, uint32_t new_owner_country_id);

#ifdef __cplusplus
}
#endif

#endif /* ANANKE_BATTLE_OPS_H */
