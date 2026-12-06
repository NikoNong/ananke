#ifndef CROWNLESS_AI_TRADE2922_H
#define CROWNLESS_AI_TRADE2922_H
#include "receipts92.h"
#define AI_TRADE2922_DOMAIN 92050u
/* At most one decision at the opted-in conquest AI's normal owner begin.
 * Old/missing records never grant resources or invoke a trade on load. */
void ai_trade2922_country_begin(R92P country,R92P base);
int ai_trade2922_valid_bank(const ReceiptBank92 *bank);
#endif
