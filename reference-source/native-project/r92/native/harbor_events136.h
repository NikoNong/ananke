#ifndef CROWNLESS_HARBOR_EVENTS136_H
#define CROWNLESS_HARBOR_EVENTS136_H
#include "receipts92.h"
#define H136_SHIP 113002u
#define H136_PORT 113003u
#define H136_OBSERVATION 113009u
#define H136_ORIGIN 113010u
/* Observation is opted into by the harbor host. These observers do not
 * allocate identities, change base-game state, or enable the ability. */
int harbor_observing136(R92P base);
int harbor_gap136(R92U reason,R92P base);
int harbor_stage_source136(Receipts92 *s,R92U character);
void harbor_source136(R92P army,R92P base);
void harbor_move136(R92P army,R92P nextArea,R92P base);
void harbor_owner136(R92P army,R92P nextCountry,R92P base);
void harbor_port136(R92P area,R92P base);
int harbor_native136(R92P army,R92U op,R92U value,R92P base);
int harbor_valid_bank136(const ReceiptBank92 *bank);
int harbor_freeze_origin136(R92P army,R92P base);
R92U harbor_origin136(R92P army,R92P base);
int harbor_queues136(R92P base);
void harbor_diplomacy136(R92P state,R92P base);
int harbor_eligible136(R92P army,R92U port,R92P base);
void harbor_normal_slot136(R92P country,R92P base);
void harbor_health136(R92P army,R92U previous,R92U next,R92P base);
#endif
