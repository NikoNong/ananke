#ifndef CROWNLESS_REALISM2918_H
#define CROWNLESS_REALISM2918_H
#include "receipts92.h"
/* Player-visible rules shared with difficulty settings copy. */
#define REALISM2918_SUPPLY_TURNS 2u
#define REALISM2918_ATTRITION_PERCENT 5u
#define REALISM2918_MIN_STRENGTH_PERCENT 25u
#define REALISM2918_DOMAIN 92042u
#define REALISM2918_SCHEMA 2u
#define REALISM2918_MORALE_LOSS 10u
#define REALISM2918_SUPPLY_NOT_APPLICABLE (-1)
#define REALISM2918_SUPPLY_CAPACITY (-2)
/* All four hooks run only in a fresh normal-owner turn, on the game thread.
 * Before begin: after fresh phase1 admission, before original begin.
 * Begin: after original begin, within turns_begin_settling92.
 * Before end: after fresh phase3 admission, immediately before original end.
 * End: after original and prior deferred end effects, within turns_settling92. */
int realism2918_enabled(R92P base);
void realism2918_before_begin(R92P country,R92P base);
void realism2918_begin(R92P country,R92P base);
void realism2918_before_end(R92P country,R92P base);
void realism2918_end(R92P country,R92P base);
int realism2918_valid_bank(const ReceiptBank92 *bank);
/* Read-only, never assigns a UID or writes a receipt: 0..2 known carry,
 * -2 eligible UID cannot be admitted at the bank limit, -1 not applicable
 * or no start/end snapshot yet. */
int realism2918_supply(R92P army,R92P base);
typedef struct {R92U carry,source,camp,reserve,dry,acted;} RealismSupply2922;
int realism2918_status(R92P army,RealismSupply2922 *out,R92P base);
void realism2922_counters(R92P base,R92U *twoCounters);
#endif
