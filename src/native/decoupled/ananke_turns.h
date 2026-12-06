/* ANANKE 解耦净化回合状态机：彻底剥离国策、旧主动战法与旧薪火史，保留已确认保留项回合钩子与耗时诊断。 */
#ifndef ANANKE_TURNS_H
#define ANANKE_TURNS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ANANKE_TURN_IDLE = 0,
    ANANKE_TURN_BEFORE_BEGIN = 1,
    ANANKE_TURN_ACTIVE = 2,
    ANANKE_TURN_BEFORE_END = 3,
} AnankeTurnPhase;

typedef struct {
    uint32_t supply_ticks;
    uint32_t fog_updates;
    uint32_t diplomacy_ticks;
    uint32_t ai_dispatches;
    uint32_t faction_ops_ticks;
    uint64_t last_turn_duration_us;
} AnankeTurnCounters;

typedef struct {
    uint32_t active_owner_country;
    AnankeTurnPhase phase;
    uint32_t turn_seq;
    uint8_t fault;
    uint8_t undo_cleared_on_turn;
    AnankeTurnCounters counters;
} AnankeTurnBus;

void ananke_turns_init(AnankeTurnBus *bus);
int ananke_turns_enter(AnankeTurnBus *bus, uint32_t country_id, AnankeTurnPhase phase, uint8_t is_human);
int ananke_turns_leave(AnankeTurnBus *bus, uint32_t country_id, AnankeTurnPhase phase, uint8_t is_human, uint64_t elapsed_us);
int ananke_turns_save_allowed(const AnankeTurnBus *bus);

#ifdef __cplusplus
}
#endif

#endif /* ANANKE_TURNS_H */
