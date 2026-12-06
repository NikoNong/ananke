#ifndef CROWNLESS_AI_POLICY2922_H
#define CROWNLESS_AI_POLICY2922_H
#include "receipts92.h"
/* Call once after the existing policy/player/technology begin settlements,
 * while turns_begin_settling92 still identifies this country's normal begin. */
void ai_policy2922_country_begin(R92P country,R92P base);
int ai_policy2922_valid_bank(const ReceiptBank92 *bank);
#endif
