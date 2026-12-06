/* ANANKE 解耦净化回合状态机实现。 */
#include "ananke_turns.h"
#include <string.h>

void ananke_turns_init(AnankeTurnBus *bus) {
    if (!bus) return;
    memset(bus, 0, sizeof(*bus));
    bus->phase = ANANKE_TURN_IDLE;
}

int ananke_turns_enter(AnankeTurnBus *bus, uint32_t country_id, AnankeTurnPhase phase, uint8_t is_human) {
    (void)is_human;
    if (!bus || country_id == 0 || bus->fault) return 0;

    if (phase == ANANKE_TURN_BEFORE_BEGIN) {
        if (bus->phase != ANANKE_TURN_IDLE || bus->active_owner_country != 0) {
            bus->fault = 1;
            return 0;
        }
        bus->active_owner_country = country_id;
        bus->phase = ANANKE_TURN_BEFORE_BEGIN;
        bus->turn_seq++;
        bus->undo_cleared_on_turn = 1u; /* F003：换回合边界强制清空移动撤回记录 */
        return 1;
    }

    if (phase == ANANKE_TURN_BEFORE_END) {
        if (bus->phase != ANANKE_TURN_ACTIVE || bus->active_owner_country != country_id) {
            bus->fault = 1;
            return 0;
        }
        bus->phase = ANANKE_TURN_BEFORE_END;
        return 1;
    }

    bus->fault = 1;
    return 0;
}

int ananke_turns_leave(AnankeTurnBus *bus, uint32_t country_id, AnankeTurnPhase phase, uint8_t is_human, uint64_t elapsed_us) {
    if (!bus || country_id == 0 || bus->fault || bus->active_owner_country != country_id) {
        if (bus) bus->fault = 1;
        return 0;
    }

    if (phase == ANANKE_TURN_ACTIVE && bus->phase == ANANKE_TURN_BEFORE_BEGIN) {
        bus->phase = ANANKE_TURN_ACTIVE;
        /* 仅触发已批准的 49 项保留功能边界（彻底剥离国策、active92 战法与旧薪火史） */
        bus->counters.faction_ops_ticks++;
        bus->counters.supply_ticks++;
        bus->counters.fog_updates++;
        bus->counters.diplomacy_ticks++;
        if (!is_human) {
            bus->counters.ai_dispatches++;
        }
        return 1;
    }

    if (phase == ANANKE_TURN_IDLE && bus->phase == ANANKE_TURN_BEFORE_END) {
        bus->counters.supply_ticks++;
        bus->counters.last_turn_duration_us = elapsed_us; /* F036 实际过回合耗时诊断 */
        bus->phase = ANANKE_TURN_IDLE;
        bus->active_owner_country = 0;
        return 1;
    }

    bus->fault = 1;
    return 0;
}

int ananke_turns_save_allowed(const AnankeTurnBus *bus) {
    if (!bus || bus->fault) return 0;
    return bus->phase == ANANKE_TURN_ACTIVE || bus->phase == ANANKE_TURN_IDLE;
}
