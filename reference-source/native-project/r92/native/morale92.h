#ifndef CROWNLESS_MORALE92_H
#define CROWNLESS_MORALE92_H
#include "receipts92.h"
typedef struct {
 R92P army,area,info,country,general,config,map;
 R92U unit,strength,terrain,tile;
} MoraleTarget92;
int morale_target92(R92P army,R92P country,MoraleTarget92 *out,R92P base);
int morale_same92(const MoraleTarget92 *saved,R92P base);
int morale_call92(R92U op,R92P army,R92U value,R92U token,R92P base);
void morale_project92(R92P army,R92U packed,R92P base);
void morale_notify92(R92P army,R92U changed,R92P base);
#endif
