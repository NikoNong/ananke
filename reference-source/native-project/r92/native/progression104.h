#ifndef CROWNLESS_PROGRESSION104_H
#define CROWNLESS_PROGRESSION104_H
#include "receipts92.h"
#define P104_SCHEMA 10440u
#define P104_FIELD 5350020u
#define P104_WORLD_DOMAIN 92037u
int progression_bank104(const ReceiptBank92 *bank);
int progression_snapshot104(R92P base);
int progression_schema104(R92P proto);
int progression_read104(R92P general,R92P proto,R92P base);
int progression_write104(R92P proto,int invalid,R92P base);
int progression_limit104(R92P config);
int progression_unit104(R92P army,R92U schema,R92P base);
#endif
