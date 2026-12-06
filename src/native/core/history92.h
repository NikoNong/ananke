#ifndef CROWNLESS_HISTORY92_H
#define CROWNLESS_HISTORY92_H
#include "entities92.h"
#include "turns92.h"
#define H92_DOMAIN 92029u
#define H92_VERSION 9217u
int history_valid_bank92(const ReceiptBank92 *bank);
int history_ready92(R92P base);
void history_fault92(R92P base);
int history_save_allowed92(R92P base);
void history_clear92(R92P base);
void history_move92(R92P army,R92P nextArea,R92P base);
void history_attack92(R92P army,R92P base);
void history_owner92(R92P army,R92P nextCountry,R92P base);
void history_health92(R92P army,int nextHealth,R92P base);
int history_native92(R92P army,R92U op,R92U value,R92P base);
#endif
