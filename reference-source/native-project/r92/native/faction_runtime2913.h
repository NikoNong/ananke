#ifndef CROWNLESS_FACTION_RUNTIME2913_H
#define CROWNLESS_FACTION_RUNTIME2913_H
#include "faction_profile2913.h"
#define F2913_STATE 291310u
#define F2913_STAY 291311u
#define F2913_PLACE_USE 291312u
#define F2913_UNIT_USE 291313u
#define F2913_CAPTURED 291314u
#define F2913_OWNED 291315u
#define F2913_LOG 291316u
/* Optional schema additions: old worlds have no priority/log and therefore
 * default to no priority and no reported event. Viewing never creates rows. */
typedef struct {
 R92U profile,era,country,seq,ready,quota,next_in,bound_tile;
 R92U priority,selected_uid,rest_ready,trade_q,capture_pending,capture_in;
 R92U event_seq[4],event_amount[4];
} FactionStatus2922;
int faction_status2922(R92P country,R92P selected_army,FactionStatus2922 *out,R92P base);
int faction_priority2922(R92P country,R92P army,R92P base);
R92P faction_action_area2922(R92P country,R92U kind,R92P base);
/* All persisted fields are exact world identities or monotonic owner epochs;
 * no process pointer, future effect or inflight purchase is serialised. */
int faction_runtime_valid2913(const ReceiptBank92 *bank);
void faction_runtime_clear2913(R92P base);
int faction_runtime_idle2913(R92P base);
int faction_runtime_save_allowed2913(R92P base);
void faction_runtime_begin2913(R92P country,R92P base);
void faction_runtime_end2913(R92P country,R92P base);
const FactionProfile2913 *faction_runtime_profile2913(R92P country,R92P base);
int faction_recruit_preview2913(R92P country,R92P area,R92U army_id,const int raw[3],int out[3],R92P base);
int faction_recruit_reserve2913(R92P country,R92P area,R92U army_id,const int raw[3],int out[3],R92P base);
int faction_recruit_locked2913(R92P country,R92P area,R92U army_id,int out[3],R92P base);
void faction_recruit_finish2913(int success,R92P base);
int faction_trade_q2913(R92P country,R92P base);
/* Exact natural hostile-entry callsite only. Prepare/finish span the original
 * owner setter without retaining a receipt token or publishing an effect. */
R92U faction_capture_prepare2913(R92P area,R92P army,R92P old_owner,R92P base);
void faction_capture_finish2913(R92U ticket,R92P base);
/* Narrow bridge to active92's existing continuously watched area epochs. */
int active_track_area2913(R92P area,R92P base);
R92U active_area_epoch2913(R92P area,R92P base);
#endif
