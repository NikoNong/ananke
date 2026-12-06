#ifndef CROWNLESS_WARD_ACQUIRE2925_H
#define CROWNLESS_WARD_ACQUIRE2925_H
#include "ward_prices2925.h"
extern int ward_stock_grant2925(WU id,WardDriver *driver,A base);

__attribute__((used)) const WardPrice2925 *ward_price2925(WU id){
 if(id>=65009u&&id<=65025u)return gold_field2928(id,GS_PRICE2928,0);
 for(WU i=0;i<sizeof(ward_prices2925)/sizeof(*ward_prices2925);i++){
  if(ward_prices2925[i].id==id)return &ward_prices2925[i];
 }
 return 0;
}
__attribute__((used)) const char *ward_price_text2925(WU id,int en){
 const WardPrice2925 *p=ward_price2925(id);
 return p?(en?p->en:p->zh):0;
}

/* Reopen the original shop data even when the old shop screen is absent.
 * Compare every item in its loaded AND-price to the displayed confirmation. */
static int ward_live_offer2925(const WardPrice2925 *p,A b){
 if(!((int(*)(void))(b+0xda0068))())return 0;
 WU n=*(WU*)(b+0x16d200c);if(!n||n>128)return 0;
 for(WU j=0;j<n;j++){
  const WU *r=(const WU*)(b+0x16d2100+0x58u*j);
  if(r[1]!=p->id)continue;
  if(r[0]!=p->slot||r[2]!=p->gold||r[3]!=p->medals||r[4]!=p->count)return 0;
  for(WU i=0;i<p->count;i++)if(r[6+i]!=p->items[i][0]||r[14+i]!=p->items[i][1])return 0;
  return 1;
 }
 return 0;
}

typedef struct {WU id,cost;int before;} WardTender2925;
static int ward_balance2925(A inv,WU id,A b){
 return ((int(*)(A,WU))(b+0x22ba54))(inv,id);
}
/* The stock spend operation increments lifetime spending before setting the
 * balance. Stage the balance first and register the same stat after commit. */
static void ward_charge2925(A manager,A inv,const WardTender2925 *t,A b){
 if(t->id==101)((void(*)(A,WU))(b+0x2175ac))(manager,(WU)t->before-t->cost);
 else if(t->id==102)((void(*)(A,WU))(b+0x2176e4))(manager,(WU)t->before-t->cost);
 else ((int(*)(A,WU,WU))(b+0x22c068))(inv,t->id,t->cost);
}
static void ward_restore2925(A manager,A inv,const WardTender2925 *t,A b){
 int after=ward_balance2925(inv,t->id,b);if(after==t->before||after<0)return;
 if(t->id==101)((void(*)(A,WU))(b+0x2175ac))(manager,(WU)t->before);
 else if(t->id==102)((void(*)(A,WU))(b+0x2176e4))(manager,(WU)t->before);
 else if(after<t->before)((int(*)(A,WU,WU,WU))(b+0x22af24))(inv,t->id,(WU)(t->before-after),0);
 else ((int(*)(A,WU,WU))(b+0x22c068))(inv,t->id,(WU)(after-t->before));
}

/* The standard unlock writer stages the updated owned bit and all previously
 * owned choices. Commit only after the original inventory confirms each debit.
 * The same transaction guard also excludes a simultaneous equip or second buy. */
__attribute__((used)) int ward_buy2925(A k,WU id,A b){
 const WardPrice2925 *p=ward_price2925(id);
 if(!k||!p||!ward_live_offer2925(p,b))return 0;
 if(id>=65017u&&id<=65025u&&!gold_local_actor2928(k,gold_owner2928(id),b))return 0;
 WardRegistry r=ward_registry(b);int index=-1;
 for(WU i=0;i<r.n;i++)if(r.ids[i]==id){index=(int)i;break;}
 if(index<0)return 0;
 if(r.owned[index])return 2;
 A manager=((A(*)(A))(b+0x1e03c8))(k),inv=ward_ptr(manager,0x10);
 if(!manager||!inv)return -2;
 WardDriver d;d.tag=(A)wardrobe_stock_toggle2926;d.kernel=k;d.general=0;d.viewer=0;
 d.target[0]=0;d.temporary[0]=0;d.opened=0;
 A idle=0,*busy=(A*)(b+WARD_ACTIVE_DRIVER);
 if(!__atomic_compare_exchange_n(busy,&idle,(A)&d,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return -2;
 int result=-2,staged=0;unsigned count=0,charged=0;
 WardTender2925 wallet[10];
 if(r.owned[index]){result=2;goto finish;}
 if(p->gold)wallet[count++]=(WardTender2925){101,p->gold,0};
 if(p->medals)wallet[count++]=(WardTender2925){102,p->medals,0};
 for(WU i=0;i<p->count;i++)wallet[count++]=(WardTender2925){p->items[i][0],p->items[i][1],0};
 for(WU i=0;i<count;i++){
  int available=ward_balance2925(inv,wallet[i].id,b);wallet[i].before=available;
  if(available<0)goto finish;
  if((WU)available<wallet[i].cost){result=-1;goto finish;}
 }
 staged=1;
 if(ward_stock_grant2925(id,&d,b)!=1||!d.opened||!r.owned[index])goto rollback;
 /* Re-read the stage. On an open/short-write failure no currency was touched. */
 {
  A f=ward_open(b,d.temporary,"rb");if(!f)goto rollback;
  int valid=ward_matches(f,&r,b);int close=((int(*)(A))(b+0x163740))(f);
  if(!valid||close)goto rollback;
 }
 for(unsigned i=0;i<count;i++){
  WardTender2925 *t=&wallet[i];charged=i+1;
  ward_charge2925(manager,inv,t,b);
  if(ward_balance2925(inv,t->id,b)!=t->before-(int)t->cost)goto rollback;
 }
 if(!ward_commit(&d,&r,b))goto rollback;
 if(p->gold)((int(*)(A,WU))(b+0x209b30))(manager+0x150,p->gold);
 if(p->medals)((int(*)(A,WU))(b+0x209b30))(manager+0x168,p->medals);
 result=1;goto finish;
rollback:
 while(charged){charged--;ward_restore2925(manager,inv,&wallet[charged],b);}
 if(staged)r.owned[index]=0;
 if(d.temporary[0])((int(*)(const char*))(b+0x1587d0))(d.temporary);
finish:
 __atomic_store_n(busy,0,__ATOMIC_RELEASE);return result;
}
#endif
