#ifndef CROWNLESS_RAVEN_ORDERS138_H
#define CROWNLESS_RAVEN_ORDERS138_H
#include "receipts92.h"
int raven_orders_status138(R92P army,int kind,R92P base);
int raven_orders_accept138(R92P army,int kind,R92P base);
int raven_orders_cancel138(R92P base);
int raven_orders_locked138(R92P army,R92U uid,R92P base);
void raven_orders_begin138(R92P country,R92P base);
void raven_orders_prepare138(R92P manager,R92P base);
void raven_orders_terminal138(R92P base);
int raven_orders_idle138(R92P base);
int raven_orders_open138(R92P scene,R92P kernel,R92P base);
void raven_orders_bind138(R92P scene,R92P base);
int raven_orders_back138(R92P scene,R92P kernel,R92P base);
int raven_orders_local138(R92P army,int tag,R92P base);
#endif
