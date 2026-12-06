#ifndef CROWNLESS_AI_PLAYER2922_H
#define CROWNLESS_AI_PLAYER2922_H
#include "receipts92.h"
#define AI_PLAYER2922_DOMAIN 92047u
#define AI_PLAYER2922_SCHEMA 1u
#define AI_CARDS2922_DOMAIN 92048u
#define AI_PLAYER2922_FIRST_GENERAL 32800u
#define AI_PLAYER2922_GENERAL_COUNT 4u
static inline int ai_player2922_is_general(R92U id){return id>=AI_PLAYER2922_FIRST_GENERAL&&id-AI_PLAYER2922_FIRST_GENERAL<AI_PLAYER2922_GENERAL_COUNT;}
/* Only opponent2922_enabled conquest worlds can enter these operations. */
void ai_player2922_clear(R92P base);
void ai_player2922_country_begin(R92P country,R92P base);
int ai_player2922_valid_bank(const ReceiptBank92 *bank);
int ai_player2922_save_allowed(R92P base);
/* Decisions are read-only and bounded. Native legal candidate generation,
 * fixed orders and scripted/guard roles remain authoritative. */
int ai_player2922_plan_begin(R92P planner,R92P source,R92P base);
void ai_player2922_plan_end(R92P base);
int ai_player2922_retreat_score(R92P planner,R92P from,R92P destination,
                              int original,R92P base);
/* Original AI planner / card-dispatch / actual stock-consumption callsites. */
int ai_player_card_plan2922(R92P planner);
int ai_player_card_dispatch2922(R92P manager,unsigned id,int source,int target,int free_card,int instant);
void ai_player_card_consume2922(R92P country,unsigned id,int target,int free_card);
#endif
