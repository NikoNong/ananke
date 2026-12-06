#ifndef CROWNLESS_ACTIONS92_H
#define CROWNLESS_ACTIONS92_H
#include "entities92.h"
#include "turns92.h"
#define A92_VERSION 9210u
#define A92_DOMAIN 92025u
#define H113_CLOCK 113001u
#define H113_LOCK 113008u
int actions_native92(R92P army,R92U op,R92U value,R92P base);
int actions_morale92(R92U token,R92U amount,R92P base);
int actions_morale_target92(R92U token,R92P target,R92U amount,R92P base);
int actions_settlement_begin92(R92P army,R92P base);
int actions_next_turn_settlement92(R92P army,R92P base);
int actions_valid_bank92(const ReceiptBank92 *bank);
int actions_save_allowed92(R92P base);
int actions_idle92(R92P base);
void actions_clear92(R92P base);
int actions_enforce92(R92P army,R92P base);
int actions_normal_battle_allowed92(R92P fight,R92P base);
#endif
