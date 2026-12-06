#ifndef CROWNLESS_AI_TACTICS2922_H
#define CROWNLESS_AI_TACTICS2922_H
#include "receipts92.h"
#define AI_TACTICS2922_DOMAIN 92049u
/* Called once per original unit-planner decision, before its ordinary
 * eligibility checks. The original planner still runs after an action. */
int ai_tactics2922_try(R92P area,R92P base);
void ai_tactics2922_clear(R92P base);
int ai_tactics2922_valid_bank(const ReceiptBank92 *bank);
int ai_tactics2922_save_allowed(R92P base);
#endif
