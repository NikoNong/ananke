#ifndef CROWNLESS_RAVEN_FLOW141_H
#define CROWNLESS_RAVEN_FLOW141_H
#include "receipts92.h"
int raven_flow_birth141(R92P world,R92P base);
void raven_flow_owner141(R92P area,R92P next,R92P base);
void raven_flow_move141(R92P army,R92P next,R92P base);
void raven_flow_army_owner141(R92P army,R92P next,R92P base);
void raven_flow_health141(R92P army,int next,R92P base);
void raven_flow_end141(R92P country,R92P base);
void raven_flow_prepare141(R92P manager,R92P base);
int raven_flow_enabled141(R92P base);
int raven_flow_supply141(R92P base);
int raven_flow_dead141(int tag,R92P base);
const char *raven_flow_status141(R92P base);
#endif
