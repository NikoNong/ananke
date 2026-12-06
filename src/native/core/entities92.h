#ifndef CROWNLESS_ENTITIES92_H
#define CROWNLESS_ENTITIES92_H
#include "identity92.h"
#define E92_DOMAIN 92021u
#define E92_UNIT_DOMAIN 92022u
#define E92_REFERENCE_DOMAIN 92023u
#define E92_REVERSE_DOMAIN 92024u
#define E92_VERSION 9206u
#define E92_ABI 9209u
int entities_valid_bank92(const ReceiptBank92 *bank);
int entities_native92(R92P army,R92U op,R92U value,R92P base);
R92P entities_resolve_unit92(R92U unit,R92P base);
/* Only for a synchronous read-only iteration of this World's live receipt
 * rows. Lookups by arbitrary unit IDs continue to use entities_resolve_unit92. */
const Receipt92 *entities_unit_scan_run92(R92P base);
R92P entities_resolve_live_unit_row92(const Receipt92 *run,const Receipt92 *unit,R92P base);
int entities_save_allowed92(R92P base);
int entities_begin_load92(R92P base);
int entities_load_ok92(R92P base);
int entities_recruit92(R92P army,R92P country,R92U mode,R92P base);
int entities_stage_birth138(R92P world,R92U mode,R92P base);
int entities_summon92(R92P army,R92P source,R92P country,R92P base);
void entities_clear92(R92P base);
#endif
