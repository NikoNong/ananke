/* The original manager grants again if its claim API is called twice, even
 * when the row already has status -1. Guard only the new Raven reward IDs;
 * continue through the complete upstream grant/unlock implementation. */
#include "receipts92.h"
#include "national_rewards2918.h"
extern void raven_stars_sync148(R92P,R92P);
int achievement_stock_claim2936(R92P,int,R92P);
static R92P pointer142(R92P p,int off){return p?(*(R92P *)(p+off)&0x00fffffffffffffful):0;}
static int value142(R92P p,int off){return *(int *)(p+off);}
static R92P reward142(R92P manager,int id){
 R92P node=pointer142(manager,0x40),end=manager+0x40;
 for(int i=0;node&&node!=end&&i<4096;i++){
  int key=value142(node,0x20);if(key==id)return pointer142(node,0x28);
  node=pointer142(node,id<key?0:8);
 }return 0;
}
int raven_reward_claim142(R92P manager,int id,R92P b){
 /* National rewards require their exact country context and durable HQ transaction. */
 if(national_rewards_owns2918((unsigned)id))return 0;
 int own=(id>=86000&&id<=86009)||(id>=86021&&id<=86028);
 if(!own)return achievement_stock_claim2936(manager,id,b);
 if(id>=86025&&id<=86028)raven_stars_sync148(pointer142(manager,0x10),b);
 unsigned *busy=(void *)(b+JL_REWARDS142);if(*busy||!manager)return 0;
 R92P row=reward142(manager,id),cfg=pointer142(row,0);
 if(!row||!cfg||value142(row,8)!=id||value142(cfg,0)!=id||
    value142(row,0xc)!=1||!*(unsigned char *)(row+0x1c))return 0;
 int type=value142(cfg,0xc),expected=id<=86003?32:id<=86006?33:id<=86009?34:40;
 if(type!=expected||value142(cfg,0x14)!=expected)return 0;
 *busy=1;
 int result=((int (*)(R92P,int))(b+0x16e9884))(manager,id);
 *busy=0;return result;
}

/* Shared upstream Achievement/Stage successor: heap tags are not node identity.
 * Preserve the caller's exact sentinel representation so untouched native
 * loops terminate for tagged managers as well as canonicalized managers.
 * No tree links, reward counters, grant calls or claim receipts are modified. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "stage_tree165.h"
__attribute__((used,noinline)) R92P achievement_next2936(R92P node,R92P end){
 R92P next=stage_next165(node,end);
 return next==stage_address165(end)?end:next;
}

/* These two stock leaf queries have inline copies of the same iterator.
 * Keep their row-selection predicates and return values; only compare
 * canonical addresses when walking the manager's tree. */
static R92P achievement_find2936(R92P manager,int type,int ready){
 manager=stage_address165(manager);if(!manager)return 0;
 R92P end=manager+0x40,node=stage_link165(manager,0x38);
 for(unsigned n=0;node&&node!=end&&n<4096;n++){
  R92P raw=*(R92P *)(node+0x28),row=stage_address165(raw),cfg=stage_link165(row,0);
  if(row&&cfg&&value142(cfg,0xc)==type&&
     (ready?value142(row,0xc)==1:*(unsigned char *)(row+0x1c)))return raw;
  node=stage_next165(node,end);
 }
 return 0;
}
__attribute__((used,noinline)) R92P achievement_visible2936(R92P manager,int type){
 return achievement_find2936(manager,type,0);
}
__attribute__((used,noinline)) R92P achievement_ready2936(R92P manager,int type){
 return achievement_find2936(manager,type,1);
}

/* Exact ordinary-conquest IDs from the current effective reward tables.
 * Repeated UI events must not replay an already-claimed stock grant. */
static const unsigned conquest_claim_ids2936[] = {
2701,2702,2703,2704,20101,20102,20103,20104,20201,20202,20203,20204,20301,20302,20303,20304,20305,20306,20307,20308,20401,20402,20403,20404,20501,20502,20503,20504,20601,20602,20603,20604,20701,20702,20703,20704,20801,20802,20803,20804,23305,23306,23307,23308,60301,60302,60303,60304,60501,60502,60503,60504,60505,60506,60507,60508,60509,60510,60511,60512,60589,60590,60591,60592,61101,61102,61103,61104,61201,61202,61203,61204,61301,61302,61303,61304,61401,61402,61403,61404,61405,61406,61407,61408,61509,61510,61511,61512,66589,66590,66591,66592,71313,71314,71315,71316,81301,81302,81303,81304,81305,81306,81307,81308,81309,81310,81311,81312,81313,81314,81315,81316,81317,81318,81319,81320
};
__attribute__((noinline)) int achievement_stock_claim2936(R92P manager,int id,R92P b){
 unsigned lo=0,hi=sizeof(conquest_claim_ids2936)/sizeof(*conquest_claim_ids2936);
 while(lo<hi){unsigned mid=(lo+hi)/2;if(conquest_claim_ids2936[mid]<(unsigned)id)lo=mid+1;else hi=mid;}
 if(lo==sizeof(conquest_claim_ids2936)/sizeof(*conquest_claim_ids2936)||conquest_claim_ids2936[lo]!=(unsigned)id)
  return ((int (*)(R92P,int))(b+0x16e9884))(manager,id);
 R92P row=reward142(stage_address165(manager),id),cfg=pointer142(row,0);
 unsigned *busy=(void *)(b+JL_REWARDS142);
 if(*busy||!row||!cfg||value142(row,8)!=id||value142(cfg,0)!=id||value142(row,0xc)!=1)return 0;
 *busy=1;
 int result=((int (*)(R92P,int))(b+0x16e9884))(manager,id);
 *busy=0;
 return result;
}
