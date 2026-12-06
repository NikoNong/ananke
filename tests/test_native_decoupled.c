/* ANANKE 原生解耦核心模块主机侧自动化单元测试。 */
#include "ananke_upstream_bindings.h"
#include "ananke_turns.h"
#include "ananke_ai_dispatch.h"
#include "ananke_battle_ops.h"
#include "ananke_campaign_art.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    /* 1. 验证原版外交关系与补给士气回调适配器（替代悬空 EW6_CrownlessRelation136 / EW6_RealismSupplyMorale2922） */
    const AnankeUpstreamApi *api = ananke_upstream_default_api();
    AnankeStockCountryView c1 = { .country_id = 1, .alliance_group_id = 10, .hostile_mask = (1u << 2), .allied_mask = (1u << 3) };
    AnankeStockCountryView c2 = { .country_id = 2, .alliance_group_id = 20, .hostile_mask = (1u << 1), .allied_mask = 0 };
    AnankeStockCountryView c3 = { .country_id = 3, .alliance_group_id = 10, .hostile_mask = 0, .allied_mask = (1u << 1) };
    assert(api->query_relation(&c1, &c2) == ANANKE_REL_HOSTILE);
    assert(api->query_relation(&c1, &c3) == ANANKE_REL_ALLY);

    AnankeStockArmyView army = { .army_uid = 5001u, .owner_country_id = 1u, .morale = 80, .supply_level = 0, .on_supplied_tile = 0 };
    assert(api->apply_supply_morale(&army, 0, 0) == 2922);
    assert(api->apply_supply_morale(&army, -12, 1) == 2922);
    assert(army.morale == 68 && army.dry_turns == 1u);

    /* 2. 验证净化回合状态机（剥离国策、active92、薪火史后仍完整触发保留功能边界与耗时诊断） */
    AnankeTurnBus bus;
    ananke_turns_init(&bus);
    assert(ananke_turns_enter(&bus, 1u, ANANKE_TURN_BEFORE_BEGIN, 1u) == 1);
    assert(bus.undo_cleared_on_turn == 1u);
    assert(ananke_turns_leave(&bus, 1u, ANANKE_TURN_ACTIVE, 1u, 0u) == 1);
    assert(ananke_turns_save_allowed(&bus) == 1);
    assert(ananke_turns_enter(&bus, 1u, ANANKE_TURN_BEFORE_END, 1u) == 1);
    assert(ananke_turns_leave(&bus, 1u, ANANKE_TURN_IDLE, 1u, 1450ULL) == 1);
    assert(bus.counters.supply_ticks == 2u && bus.counters.fog_updates == 1u && bus.counters.last_turn_duration_us == 1450ULL);

    /* 3. 验证拟人 AI 调度（绝不执行战法或国策） */
    AnankeAiCountryContext ai_ctx = { .country_id = 3u, .is_human = 0u, .coalition_ready = 1u, .trade_ready = 1u, .tech_branch_ready = 1u, .treasury = 500u };
    AnankeAiStepResult ai_res;
    assert(ananke_ai_dispatch_country_turn(&ai_ctx, &c1, &c3, api, &ai_res) == 1);
    assert(ai_res.legacy_tactics_blocked == 1u && ai_res.legacy_policy_blocked == 1u);
    assert(ai_res.coalition_evaluated == 1u && ai_res.trade_evaluated == 1u && ai_res.tech_evaluated == 1u);

    /* 4. 验证独立军情与移动撤回不可逆事件清除守卫 */
    AnankeMilitaryIntelState intel;
    ananke_intel_init(&intel);
    ananke_intel_toggle(&intel, 1u);
    ananke_intel_focus_unit(&intel, 1u, 5001u);
    assert(intel.intel_panel_open == 1u && intel.intel_focused_army_uid == 5001u);

    AnankeMoveUndoRecord undo;
    ananke_undo_reset(&undo);
    assert(ananke_undo_record_move(&undo, 5001u, 10, 12, 13, 14, 3) == 1);
    uint32_t uid = 0; uint16_t rx = 0, ry = 0;
    assert(ananke_undo_execute(&undo, &uid, &rx, &ry) == 1);
    assert(uid == 5001u && rx == 10 && ry == 12 && undo.can_undo == 0u);
    assert(ananke_undo_record_move(&undo, 5001u, 10, 12, 13, 14, 3) == 1);
    ananke_undo_on_irreversible(&undo, ANANKE_IRREV_COMBAT);
    assert(undo.can_undo == 0u);

    /* 5. 验证 F043 王国会战额外人口上限公式：bonus = min(ceil(base/6), 32) 且读档不重复叠加 */
    assert(ananke_conquest_population_cap(12, 1, 0) == 14);   /* 12 + 2 */
    assert(ananke_conquest_population_cap(13, 1, 0) == 16);   /* 13 + ceil(13/6)=3 */
    assert(ananke_conquest_population_cap(300, 1, 0) == 332); /* 上限 +32 */
    assert(ananke_conquest_population_cap(300, 1, 1) == 300); /* 读档不叠加 */
    assert(ananke_conquest_population_cap(60, 0, 0) == 60);   /* 非单人王国会战不变 */

    /* 6. 验证 F048 编队轮换（保留锁定、避开上一队与同名异版、不选取未拥有将领） */
    AnankeCandidateGeneral pool[] = {
        { .general_id = 59001u, .slug_hash = 1001u, .tactical_score = 99u, .owned = 1u, .locked_in_slot = 0u }, /* 上一队出场，应避开 */
        { .general_id = 59002u, .slug_hash = 1001u, .tactical_score = 98u, .owned = 1u, .locked_in_slot = 0u }, /* 同名异版，应避开 */
        { .general_id = 59003u, .slug_hash = 1003u, .tactical_score = 95u, .owned = 0u, .locked_in_slot = 0u }, /* 未拥有，不得选 */
        { .general_id = 59004u, .slug_hash = 1004u, .tactical_score = 80u, .owned = 1u, .locked_in_slot = 1u }, /* 锁定必留 */
        { .general_id = 59005u, .slug_hash = 1005u, .tactical_score = 92u, .owned = 1u, .locked_in_slot = 0u }, /* 合法最高分 */
    };
    uint32_t prev_ids[] = { 59001u };
    uint32_t prev_slugs[] = { 1001u };
    uint32_t out_sel[2] = {0};
    size_t n_sel = ananke_rotate_recommended_roster(pool, 5, prev_ids, 1, prev_slugs, 1, out_sel, 2);
    assert(n_sel == 2 && out_sel[0] == 59004u && out_sel[1] == 59005u);

    /* 7. 验证战役 52 章 437 关（含 11039）+ 前传 12 章 48 关绑定，且严格拒绝 27401-27964 */
    uint32_t ch = 0; char path[128]; uint16_t fx = 0, fy = 0;
    assert(ananke_resolve_chapter_cover(10001u, &ch, path, sizeof(path), &fx, &fy) == 1 && ch == 0u);
    assert(strcmp(path, "image/campaign2925/chapter_0.webp") == 0);
    assert(ananke_resolve_chapter_cover(28048u, &ch, path, sizeof(path), &fx, &fy) == 1 && ch == 212u);
    assert(strcmp(path, "image/ananke/chapters/ch_212.webp") == 0);
    assert(strcmp(ananke_resolve_stage_bg(10001u), "image/campaign2922/tutorial_10001.png") == 0);
    assert(strcmp(ananke_resolve_stage_bg(11039u), "image/campaign2925/stage_11039.webp") == 0);
    assert(strcmp(ananke_resolve_stage_bg(28001u), "image/ananke/stages/stage_28001.webp") == 0);
    assert(ananke_resolve_chapter_cover(27401u, &ch, path, sizeof(path), &fx, &fy) == 0);
    assert(ananke_resolve_stage_bg(27401u) == NULL);
    assert(ananke_resolve_stage_bg(27964u) == NULL);

    printf("ALL 7 NATIVE DECOUPLED MODULE TESTS PASSED\n");
    return 0;
}
