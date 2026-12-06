/* Offline conquests use the original negotiation ledger in every era.
 * Legacy scheduled-entry buttons/events cannot buy or restore a countdown. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "native_layout72.h"
typedef unsigned long P;
typedef unsigned U;
extern int rep_muster_review124(P kernel,P target,P base);
static P clean(P p){return p&0x00fffffffffffffful;}
static int valid(P p){p=clean(p);return p>=65536ul&&!(p&7ul);}
static P ptr(P p,U o){return valid(p)?clean(*(P*)(clean(p)+o)):0;}
static U word(P p,U o){return valid(p)?*(U*)(clean(p)+o):0;}
static P conquest(P k,P b){
 if(!valid(k))return 0;
 P w=clean(((P(*)(P,const char*))(b+0x1dd674))(k,"Battle"));
 U era=word(w,0x1f8);
 return valid(w)&&ptr(w,8)==clean(k)&&word(w,0x1f4)==2&&era&&era<=31&&!*(unsigned char*)(w+0x254)?w:0;
}
P diplomacy_muster_auto2925(P manager,P b){
 P k=ptr(manager,8),world=conquest(k,b);
 return world&&ptr(world,0x290)==clean(manager)?0:((P(*)(P))(b+0x1b7a58))(manager);
}
int diplomacy_muster_manual2925(P k,P widget,P scene,P b){
 if(!conquest(k,b))return 0;
 if(valid(scene)&&ptr(scene,8)==clean(k))rep_muster_review124(k,ptr(widget,0x1a0),b);
 return 1;
}
int diplomacy_muster_stale2925(P k,P target,P b){
 if(!conquest(k,b))return 0;
 rep_muster_review124(k,clean(target),b);return 1;
}
