#include "native_layout72.h"
#ifndef JUNLUE_CAMPAIGN63_H
#define JUNLUE_CAMPAIGN63_H
typedef unsigned int C63U;
typedef unsigned long C63P;
#define C63_OFFSET JL_CAMPAIGN72
#define C63_MAGIC 0x33434c4au
#define C63_VERSION 630u
#define C63_WORDS 40u
#define C63_SENTINEL 0x800069a0u
enum {C_SCENARIO,C_COUNTRY,C_ROUND,C_START,C_ROUTE,C_CHOSEN,C_DOCTRINE,C_LEGACY,C_MERIT,C_CLAIMED,C_KILLS,C_MIXED,C_GUARD_DAYS,C_GENERAL_MASK,C_STRIKES,C_RANGED_KILLS,C_LASTGUARD,C_MIX_MASK,C_MIX_STAMP,C_RESERVED19,C_EVENT0,C_EVENT1,C_EVENT2,C_ACTIVE_EVENT,C_EVENT_UNTIL,C_NOTICES,C_TOTAL_MERIT};
typedef struct {
 C63U magic,version,lock,epoch;
 C63U v[C63_WORDS];
 C63U killRound,killCount;
 C63P killed[1024];
} Campaign63;
_Static_assert(sizeof(Campaign63)<=0x3000,"campaign overlaps battle callback frame");
Campaign63 *campaign_state63(C63P base);
void campaign_clear63(C63P base);
int campaign_sync63(Campaign63 *s,C63U scenario,C63U country,C63U round,int enabled);
int campaign_action63(Campaign63 *s,C63U epoch,C63U action,C63U choice);
int campaign_snapshot63(Campaign63 *s,C63U *out);
int campaign_event63(Campaign63 *s,C63U kind,C63P unit,C63U bits);
int campaign_valid63(const C63U *v);
int campaign_native63(C63P argument,C63U operation,C63U value,C63P base);
int campaign_open63(void *kernel,C63P base);
C63P campaign_save63(C63P world,C63U *size,C63U mode,C63P base);
int campaign_load63(C63P world,const unsigned char *raw,C63U size,C63U mode,C63U flags,C63P base);
#endif
