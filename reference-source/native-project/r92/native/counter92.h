#ifndef CROWNLESS_COUNTER92_H
#define CROWNLESS_COUNTER92_H
#include "actions92.h"
#define CT92_DOMAIN 92030u
int counter_valid_bank92(const ReceiptBank92 *bank);
int counter_ready92(R92P army,R92P base);
int counter_arm92(R92P army,R92U token,R92U contract,R92P base);
R92U counter_prepare92(R92P army,R92P target,R92U serial,R92P base);
int counter_seal92(R92P army,R92U token,R92U damage,R92U result,R92U serial,R92P base);
int counter_commit92(R92P army,R92P target,R92U token,R92U serial,R92P base);
int counter_accept104(R92P army,R92P target,R92U serial,R92P base);
int counter_bound104(R92P army,R92P target,R92U serial,R92P base);
void counter_abort92(R92U token,R92P base);
#endif
