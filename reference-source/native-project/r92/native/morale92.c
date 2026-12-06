/* Original unit-state morale points are prepared in Lua, then published to
 * existing keys without setters. Native projection mirrors the proven three
 * stores and defers the original redraw until the whole action is visible. */
#include "morale92.h"
#include "battle72.h"
#include "entities92.h"
static R92P ptr92(R92P p,R92U o){return *(R92P *)(p+o)&0x00fffffffffffffful;}
int morale_target92(R92P a,R92P country,MoraleTarget92 *out,R92P b){
 a&=0x00fffffffffffffful;
 if(a<65536||(a&7)||!country||entities_native92(a,214,0,b)!=1)return 0;
 R92P area=ptr92(a,0xd0),info=ptr92(a,8),general=ptr92(a,0x30);
 R92U unit=entities_native92(a,210,0,b);
 if(!unit||!area||!info||ptr92(a,0x28)!=country||ptr92(area,0x128)!=a||*(int *)(a+0x44)<=0||
    (general&&ptr92(general,0xd0)!=a))return 0;
 *out=(MoraleTarget92){a,area,info,country,general,general?ptr92(general,0x78):0,ptr92(area,0x1d0),
  unit,*(R92U *)(a+0x44),*(unsigned char *)(area+0x6c),*(R92U *)(area+8)};
 return out->map!=0;
}
int morale_same92(const MoraleTarget92 *old,R92P b){
 MoraleTarget92 now;
 if(!morale_target92(old->army,old->country,&now,b))return 0;
 return now.army==old->army&&now.area==old->area&&now.info==old->info&&now.country==old->country&&
  now.general==old->general&&now.config==old->config&&now.map==old->map&&now.unit==old->unit&&
  now.strength==old->strength&&now.terrain==old->terrain&&now.tile==old->tile;
}
int morale_call92(R92U op,R92P army,R92U value,R92U token,R92P b){
 R92U *busy=(void *)(b+JL_ACTIVE92+0x800);
 if(*busy)return 0;
 B72P args[4]={op,army,value,token};int ok;
 *busy=1;long result=battle_lua92("EW6_JLMorale92",args,4,&ok,b);*busy=0;
 return ok&&result>=0&&result<=2147483647?(int)result:0;
}
void morale_project92(R92P army,R92U packed,R92P b){
 R92U stage=(R92U)((int)(packed&15)-4);
 *(R92U *)(army+0x5c)=stage;*(R92U *)(army+0x60)=0;*(R92U *)(army+0x64)=stage;
 /* The old TempVar invalidator (op 5) increments this UI epoch.
  * Original op 3 branches directly to 0x1e9225c and skips that increment.
  * Replay exactly the number of suppressed original invalidations. */
 *(R92U *)(b+0x1ea0000)+=packed>>4;
}
void morale_notify92(R92P army,R92U changed,R92P b){
 if(changed&&(*(R92P *)(army+0xd0)&0x00fffffffffffffful)&&(*(R92P *)(army+0xd8)&0x00fffffffffffffful))
  ((void (*)(R92P))(b+0x1f6950))(army);
}
