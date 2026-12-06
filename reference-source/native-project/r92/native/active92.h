#ifndef CROWNLESS_ACTIVE92_H
#define CROWNLESS_ACTIVE92_H
#include "actions92.h"
#define AC92_SNAPSHOT 92026u
#define AC92_USAGE 92027u
#define AC92_DEFERRED 92028u
#define AC92_SCOPE 92031u /* 92029=H92 history, 92030=CT92 counter */
#define AC92_ORIGIN 92032u
#define AC92_SHARED 92033u
#define AC92_TARGET 92034u
#define AC92_AREA 92035u
#define AC92_OWNED 92036u
int active_freeze_origin92(R92P army,R92P base);
void active_building_death105(R92P body,R92P base);
void active_area_owner92(R92P area,R92P nextCountry,R92P base);
int active_area_native92(R92P area,R92U op,R92U value,R92P base);
int active_end92(R92P country,R92P base);
int active_next_begin92(R92P country,R92P base);
int active_begin92(R92P country,R92P base);
int active_valid_bank92(const ReceiptBank92 *bank);
int active_status92(R92P army,R92P base);
int active_family92(R92P army,R92P base);
/* Read-only AI projection of the exact intrinsic definition used by the
 * player commit. No copied design table or invented resource conversion. */
typedef struct {
 R92U id,family,costKind,cost,gainKind,gain,secondaryKind,secondaryCost,targetMask;
} ActiveAiView2922;
int active_ai_view2922(R92P army,ActiveAiView2922 *out,R92P base);
int active_contract_family92(R92U contract);
int active_counter_rule104(R92P army,R92U field,R92P base);
int active_counter_anchors105(R92P army,R92U actor,int saving,R92P base);
int active_counter_place104(R92P army,R92P base);
int active_commit92(R92P army,R92P base);
int active_commit_target92(R92P army,R92P target,R92P base);
void active_clear92(R92P base);
void active_bind92(R92P scene,R92P base);
#endif
