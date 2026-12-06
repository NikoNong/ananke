#ifndef ARMY_IDENTITY2918_H
#define ARMY_IDENTITY2918_H
#include "receipts92.h"
typedef struct {
 R92P database,country,country_config,row;
 R92U ident,country_id,token;
} ArmyIdentityActive2918;
typedef struct {
 ArmyIdentityActive2918 previous;
 R92U token;
} ArmyIdentityScope2918;
void army_identity_enter2918(ArmyIdentityScope2918*,R92P country,R92U ident,R92P base);
void army_identity_leave2918(const ArmyIdentityScope2918*,R92P base);
R92P army_identity_lookup2918(R92P database,R92U ident,R92P base,R92P caller,R92P original_sp);
void army_identity_clear2918(R92P base);
int army_identity_idle2918(R92P base);
#endif
