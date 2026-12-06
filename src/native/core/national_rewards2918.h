#ifndef CROWNLESS_NATIONAL_REWARDS2918_H
#define CROWNLESS_NATIONAL_REWARDS2918_H
#include "receipts92.h"
#define NR_FIRST2918 86101u
#define NR_LAST2918 86147u
#define NR_TYPE2918 41u
enum { NR_UNAVAILABLE2918=0,NR_READY2918=1,NR_CLAIMED2918=2,NR_PENDING2918=3,
 NR_NOT_WON2918=4,NR_BUSY2918=5,NR_INVALID2918=6,NR_SAVED2918=10,
 NR_SAVE_FAILED2918=11,NR_GRANT_FAILED2918=12 };
typedef struct { R92U id,profile,era,country,row,gold,item,count,state; } NationalRewardQuote2918;
/* Query is read-only. kind 0=current country's military profile, 1=AD1227.
 * Records are account-wide HQ achievements, shared by eras/countries/difficulties.
 * There is no auto-grant, no World receipt, and no sidecar reward ledger. */
int national_rewards_owns2918(R92U id);
int national_rewards_quote2918(R92P kernel,R92U era,R92U country,R92U kind,NationalRewardQuote2918 *out,R92P base);
int national_rewards_claim2918(R92P kernel,R92U era,R92U country,R92U kind,R92P base);
const char *national_rewards_title2918(R92U id);
const char *national_rewards_description2918(R92U id);
#endif
