/* Unified conquest diplomacy. One current-state policy owns quotes,
 * negotiations, voluntary AI decisions and human correspondence. The original
 * engine supplies saved table/receipt transport and ordinary world metrics. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "opponent2922.h"
typedef R92P P;
typedef R92U U;
static P clean(P p){return p&0x00fffffffffffffful;}
static int valid(P p){p=clean(p);return p>=65536ul&&!(p&7ul);}
static P raw(P p,U o){return valid(p)?*(P*)(clean(p)+o):0;}
static P ptr(P p,U o){return clean(raw(p,o));}
static U value(P p,U o){p=clean(p);return p>=65536ul&&!(p&3ul)?*(U*)(p+o):0;}

static P bilateral(P state,U p,U q,P b){
 P r=((P(*)(P,U,U))(b+0x2030a5c))(state,p,q);
 return value(r,28)==1?r:0;
}
static void drift(P row,int target,int step){
 int *opinion=(int*)row;
 if(*opinion < -200 || *opinion > 200)return;
 if(step>0&&*opinion<target)*opinion=*opinion+step>target?target:*opinion+step;
 if(step<0&&*opinion>target)*opinion=*opinion+step<target?target:*opinion+step;
}


static int independent(P state,U slot){
 U *r=(U*)(state+0x24+28*slot);
 return r[0]==r[1]&&r[5]==1&&!r[6];
}

static U mix(U value){
 value^=value>>16;value*=0x7feb352dU;
 value^=value>>15;value*=0x846ca68bU;
 return value^(value>>16);
}

static U era_fee(P state,U action,P b){
 P cfg=((P(*)(U))(b+0x2031e84))(value(state,12));
 if(!cfg)return 0;
 if(value(cfg,0x114)){
  U tier=value(cfg,0x14c+4*action);
  return tier>=1&&tier<=3?value(cfg,0x134+4*tier):0;
 }
 return value(cfg,0x28+4*action);
}

int rep_pair_adjustment(P,U,U,P);
int rep_ai_contract(P,U,U,U,P);
int rep_can_offer(P,U,U,U,P);
void rep_round_world(P,U,U,P);
#include "ai_treaty_letter2925.inc"

/* Follow the area's real list; only bordering powers on the same map qualify.
 * Reject broken lists before taking any diplomatic action. */
static int frontier(P army,P map,U count,const U *slots,unsigned char *border){
 army=clean(army);map=clean(map);
 P sentinel=army+0x50,previous=sentinel,node=ptr(army,0x58);
 for(U i=0;i<count;i++){
  if(!valid(node)||node==sentinel||ptr(node,0)!=previous)return 0;
  P a=ptr(node,0x10);
  if(!valid(a)||ptr(a,0x1d0)!=map||ptr(a,0x120)!=army)return 0;
  for(U d=0;d<6;d++){
   P neighbour=ptr(a,0x20+8*d);
   if(!valid(neighbour)||ptr(neighbour,0x1d0)!=map)continue;
   P owner=ptr(neighbour,0x120);U id=value(ptr(owner,8),0);
   if(owner!=army&&id&&id<1024&&slots[id])border[slots[id]-1]=1;
  }
  previous=node;node=ptr(node,8);
 }
 return node==sentinel&&ptr(army,0x50)==previous;
}

void rep_dynamic_turn2934(P state,U round,U previous,P b);
void ai_coalition_turn2925(P state,U round,U previous,P b){
 if(b)rep_round_world(state,round,previous,b);
 rep_dynamic_turn2934(state,round,previous,b);
}

#pragma clang section text=".textpresentation2928" rodata=".ropresentation2928"
#include "rep_runtime.inc"
#include "rep_world_routes.inc"
#include "rep_contracts.inc"
#include "rep_journal.inc"
#include "diplomacy_unified2934.inc"
#include "rep_ui.inc"
