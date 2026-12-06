#ifndef CROWNLESS_TURNS92_H
#define CROWNLESS_TURNS92_H
#include "receipts92.h"
#define T92_DOMAIN 92020u
#define T92_VERSION 9203u
/* Runtime country ID + 1, NOT CountrySettings ID, team or global game round.
 * One mutable receipt per country; no new key is allocated each turn. */
int turns_transition92(Receipts92 *s,R92U country,R92U phase);
int turns_validate92(const ReceiptBank92 *bank);
R92U turns_value92(const ReceiptBank92 *bank,R92U country,R92U field);
#ifndef CROWNLESS_TURNS_HOST92
void turns_enter92(R92P country,R92P world,R92U phase,R92P base);
void turns_leave92(R92P country,R92U phase,R92P base);
void turns_clear92(R92P base);
int turns_save_allowed92(R92P base);
int turns_load_candidate92(R92P base);
int turns_native92(R92P country,R92U op,R92U value,R92P base);
int turns_settling92(R92P country,R92P base);
int turns_begin_settling92(R92P country,R92P base);
#endif
#endif
