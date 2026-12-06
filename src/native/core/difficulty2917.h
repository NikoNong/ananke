#ifndef CROWNLESS_DIFFICULTY2917_H
#define CROWNLESS_DIFFICULTY2917_H
#include "receipts92.h"
#define DIFFICULTY2917_DOMAIN 92040u
/* Missing row means the unchanged normal game, including every older save.
 * Only the checked fresh-world initializer may stage the explicit hard mode.
 * The caller owns the transaction and commits it together with its grant. */
int difficulty_valid2917(const ReceiptBank92 *bank);
R92U difficulty_level2917(const ReceiptBank92 *bank);
int difficulty_stage2917(Receipts92 *store,R92U token,R92U level);
#endif
