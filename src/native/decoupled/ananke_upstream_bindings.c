/* ANANKE 原版底层外交与补给士气真实接口适配实现。 */
#include "ananke_upstream_bindings.h"

AnankeRelationType ananke_query_stock_relation(const AnankeStockCountryView *a, const AnankeStockCountryView *b) {
    if (!a || !b) return ANANKE_REL_NEUTRAL;
    if (a->country_id == b->country_id) return ANANKE_REL_ALLY;
    if (a->alliance_group_id != 0 && a->alliance_group_id == b->alliance_group_id) {
        return ANANKE_REL_ALLY;
    }
    if (b->country_id < 32u) {
        uint32_t bit = 1u << b->country_id;
        if (a->hostile_mask & bit) return ANANKE_REL_HOSTILE;
        if (a->allied_mask & bit) return ANANKE_REL_ALLY;
    }
    if (a->country_id < 32u) {
        uint32_t bit_a = 1u << a->country_id;
        if (b->hostile_mask & bit_a) return ANANKE_REL_HOSTILE;
        if (b->allied_mask & bit_a) return ANANKE_REL_ALLY;
    }
    return ANANKE_REL_NEUTRAL;
}

int32_t ananke_apply_stock_supply_morale(AnankeStockArmyView *army, int32_t morale_delta, uint8_t commit) {
    if (!army || army->army_uid == 0) return 0;
    if (army->morale_locked) return 2922;

    if (!commit) {
        /* 探测模式：检查是否处于无补给/低补给状态，若已断粮则建议士气惩罚 */
        if (!army->on_supplied_tile && army->supply_level == 0) {
            return 2922;
        }
        return 0;
    }

    int32_t next = army->morale + morale_delta;
    if (next < 0) next = 0;
    if (next > 100) next = 100;
    army->morale = next;
    if (morale_delta < 0 && !army->on_supplied_tile && army->dry_turns < 255u) {
        army->dry_turns++;
    } else if (army->on_supplied_tile) {
        army->dry_turns = 0;
    }
    return 2922;
}

static const AnankeUpstreamApi g_default_upstream_api = {
    .query_relation = ananke_query_stock_relation,
    .apply_supply_morale = ananke_apply_stock_supply_morale,
};

const AnankeUpstreamApi *ananke_upstream_default_api(void) {
    return &g_default_upstream_api;
}
