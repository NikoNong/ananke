#ifndef CROWNLESS_OPPONENT2922_H
#define CROWNLESS_OPPONENT2922_H
#include "receipts92.h"
#define OPPONENT2922_DOMAIN 92046u
#define OPPONENT2922_SCHEMA 1u
#define OPPONENT2922_MAGIC 0x50323922u
/* Optional conquest opponent rules. Preference only affects newly created
 * single-player conquests. Every older/unmarked battle remains disabled. */
R92U opponent2922_preference(R92P base);
int opponent2922_set_preference(R92P base,R92U enabled);
int opponent2922_stage(Receipts92 *store,R92U token,R92U mode,R92U ident,R92U enabled);
int opponent2922_valid_bank(const ReceiptBank92 *bank);
int opponent2922_enabled(R92P base);
int opponent2922_active(R92P base);
#endif
