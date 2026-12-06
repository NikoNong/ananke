#ifndef CROWNLESS_WORLD105_H
#define CROWNLESS_WORLD105_H
#include "receipts92.h"
void world_open105(R92P world,R92P base);
int world_enemies105(R92U firstOwner,R92U secondOwner,R92P base);
int world_city105(R92P area,R92P country,int requiresConquest,R92P base);
void world_owner105(R92P area,R92P oldOwner,R92P newOwner,R92P base);
void world_ruin105(R92P area,R92P base);
int world_valid105(const ReceiptBank92 *bank);
#endif
