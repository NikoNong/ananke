#pragma clang section text=".text2913" rodata=".rodata2913"
#include "starter2922.h"
typedef unsigned long P;
static P clean(P p){return p&0x00fffffffffffffful;}
static P raw(P p,unsigned off){return p?*(P*)(clean(p)+off):0;}
/* Only ItemBag::Init's final AddItem(401,10,true) tail is redirected here.
 * Keep the original grant/result and call the original checked inventory API.
 * CCorps::Init has already written its HQ flag (+8) before constructing this
 * bag; battle corps have flag 0. No reward/claim bit is added to save files:
 * the initial tickets are ordinary items saved with the rest of this HQ.
 * ItemBag::Read (22b4ac) first calls the complete reset (22ac64), which removes
 * the seed even when an older save contains no 3104 entry at all. */
int starter_items2922(P bag,unsigned id,int count,int notify,P base){
 int (*add)(P,unsigned,int,int)=(void*)(base+0x22af24);
 int result=add(bag,id,count,notify);
 P owner=raw(bag,8),kernel=raw(bag,0);
 if(id==401u&&count==10&&notify==1&&owner&&kernel&&
    clean(raw(owner,0))==clean(kernel)&&
    *(unsigned char*)(clean(owner)+8)==1)
  add(bag,3104u,60,1);
 return result;
}
