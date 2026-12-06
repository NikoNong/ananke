#ifndef CROWNLESS_FACTION_PROFILE2913_H
#define CROWNLESS_FACTION_PROFILE2913_H
#include "receipts92.h"
#define F2913_CITY 1u
#define F2913_FORT 2u
#define F2913_PORT 4u
#define F2913_RECRUIT 1u
#define F2913_REST 2u
#define F2913_CAPTURE 3u
/* Generated immutable configuration; offsets index immutable text/army pools.
 * The actual engine's recruitment gates and original discounts remain authoritative. */
typedef struct {
 R92U id,title_zh,title_en;
 R92U recruit_every,recruit_initial_delay,recruit_slots,recruit_bank_cap,recruit_economy_q,recruit_place_mask;
 R92U recruit_army_off,recruit_army_count;
 R92U rest_place_mask,rest_hp,rest_country_slots,rest_city_slots,rest_army_off,rest_army_count;
 R92U capture_hp,capture_country_slots,capture_hold_turns,capture_recruit_slots,capture_battle_limit;
 R92U capture_army_off,capture_army_count;
 R92U trade_economy_q,trade_ports_min;
} FactionProfile2913;
_Static_assert(sizeof(FactionProfile2913)==26u*4u,"faction profile schema 1");
const FactionProfile2913 *faction_profile2913(R92U era,R92U country);
const FactionProfile2913 *faction_profile_id2913(R92U id);
const char *faction_profile_text2913(R92U offset);
int faction_profile_army2913(const FactionProfile2913 *profile,R92U block,R92U army_id);
R92U faction_profile_army_at2913(const FactionProfile2913 *profile,R92U block,R92U index);
#endif
