/* Shared era/country faction mechanisms. Effects have a committed world
 * receipt before they touch the original engine. A missing proof or full
 * ledger skips the perk, never faults the original country scheduler. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "faction_runtime2913.h"
#include "faction_data2913.h"
#include "turns92.h"
#include "history92.h"
#include "actions92.h"
#include "active92.h"
#include "battle72.h"
#include "undo178.h"
#include "faction_quote2913.h"
#include "vision2918.h"
#define F2913_MAGIC 0x46323913u
#define F2913_MAX_UNITS 2u
#define F2913_MAX_SCAN 32768u

typedef struct {
 R92P country,area;
 R92U active,discount,army,owner,seq,profile,bank_before,uses_before,tile,epoch;
 int price[3];
} Recruit2913;
typedef struct {
 R92P area,army,old_owner,country;
 R92U active,ticket,owner,seq,unit,profile,tile,owners,deaths,army_id;
} Capture2913;
typedef struct {
 R92U magic,busy,ticket;
 Recruit2913 recruit;
 Capture2913 capture;
} Runtime2913;
_Static_assert(sizeof(Runtime2913)<=0x400ul,"faction runtime intrudes into quote scratch");
_Static_assert(JL_FACTION_OPS+0x2000ul<=JL_FACTION_RUNTIME2913,"faction parser overlap");
_Static_assert(JL_FACTION_RUNTIME2913+0x6000ul==JL_UNDO178,"faction/undo boundary");
_Static_assert(JL_UNDO178+0x8000ul<=JL_END72,"faction runtime exceeds mapped RW end");

static R92P clean(R92P p){return p&0x00fffffffffffffful;}
static R92P ptr(R92P p,R92U off){return p?clean(*(R92P *)(clean(p)+off)):0;}
static int aligned(R92P p){return p>=65536ul&&!(p&7ul);}
static Receipts92 *store(R92P b){return (void *)(b+JL_RECEIPTS92);}
static Runtime2913 *run(R92P b){return (void *)(b+JL_FACTION_RUNTIME2913);}
static const Receipt92 *row(const ReceiptBank92 *s,R92U d,R92U e,R92U o,R92U f){return receipts_lookup92(s,(ReceiptKey92){d,e,o,f});}
static int put(Receipts92 *s,R92U d,R92U e,R92U o,R92U f,R92U lo,R92U hi){
 return receipts_command92(s,d,162,f)==1&&receipts_command92(s,e,163,o)==1&&receipts_command92(s,lo,166,hi)==1;
}
static R92U start(Receipts92 *s){return receipts_command92(s,s->live.revision,161,0);}
static int close_tx(Receipts92 *s,R92U t,int ok){
 if(ok&&receipts_command92(s,t,168,0)==1)return 1;
 receipts_command92(s,t,169,0);return 0;
}
static R92U owner_key(R92P c);
static R92P game(R92P b);
/* Feedback is observed after actual effect; losing a log never reissues it. */
static void record_event(R92P c,R92U seq,R92U kind,R92U amount,R92P b){
 if(!amount||kind<1||kind>4||store(b)->activeToken||store(b)->loading)return;
 R92U owner=owner_key(c);R92P cfg=ptr(c,8),k=game(b);
 if(!owner||!cfg||!k)return;
 R92U era=((R92U(*)(R92P,const char*))(b+0x1ddc9c))(k,"BattleIdent"),cid=*(R92U*)cfg;
 const Receipt92*identity=row(&store(b)->live,F2913_STATE,owner,0,5);
 if(!identity||identity->lo!=cid||identity->hi!=era)return;
 Receipts92*s=store(b);const Receipt92*r=row(&s->live,F2913_LOG,owner,kind,1),*id=row(&s->live,F2913_LOG,owner,kind,2);
 if(r&&id&&r->lo==seq&&id->lo==cid&&id->hi==era){if(amount>R92_MAX-r->hi)return;amount+=r->hi;}
 R92U t=start(s);if(t)close_tx(s,t,put(s,F2913_LOG,owner,kind,1,seq,amount)&&put(s,F2913_LOG,owner,kind,2,cid,era));
}
static int idle(R92P b){
 Runtime2913 *r=run(b);Receipts92 *s=store(b);
 return !s->loading&&!s->activeToken&&!r->busy&&!r->recruit.active&&!r->capture.active&&
  history_ready92(b)&&actions_idle92(b)&&battle_idle72(b)&&!undo_in_progress178(b);
}
static R92U owner_key(R92P c){return aligned(c)&&*(R92U *)c<1048576u?*(R92U *)c+1u:0;}
static R92P game(R92P b){return ((R92P(*)(void))(b+0x1dcb3c))();}
const FactionProfile2913 *faction_runtime_profile2913(R92P c,R92P b){
 c=clean(c);if(!owner_key(c)||store(b)->loading)return 0;
 R92P cfg=ptr(c,8),k=game(b);if(!aligned(cfg)||!k)return 0;
 R92U (*prop)(R92P,const char *)=(void *)(b+0x1ddc9c);
 if(prop(k,"BattleMode")!=2)return 0;
 R92U era=prop(k,"BattleIdent"),cid=*(R92U *)cfg;
 return era&&cid?faction_profile2913(era,cid):0;
}
static int country_army(R92P c,R92U block,R92U army,R92P b){
 R92P cfg=ptr(c,8),k=game(b);if(!cfg||!k)return 0;
 R92U era=((R92U(*)(R92P,const char *))(b+0x1ddc9c))(k,"BattleIdent");
 return faction_profile_country_army2913(era,*(R92U *)cfg,block,army);
}
static int place_type(R92P area){
 R92P building=ptr(area,0xe8),cfg=ptr(building,8),body=ptr(building,0xd8);
 if(!building||!cfg||!body||*(unsigned short *)(body+0x44)==0)return 0;
 return (int)*(R92U *)(cfg+4);
}
static R92U place_mask(R92P area){
 int type=place_type(area);return type==9?F2913_CITY:type==3?F2913_PORT:type>=6&&type<=8?F2913_FORT:0;
}
static int area_valid(R92P a,R92P c,R92P b){
 if(!aligned(a)||!owner_key(c))return 0;
 R92P map=ptr(a,0x1d0);R92U tile=*(R92U *)(a+8);
 /* CEntityCountry.map and Map::GetArea are both checked, so a stale world's
  * tile with the same integer cannot claim a current-world entitlement. */
 return map&&ptr(c,0x3e0)==map&&tile<R92_MAX&&
  clean(((R92P(*)(R92P,int))(b+0x1b9948))(*(R92P*)(a+0x1d0),(int)tile))==a;
}
static int owned_area(R92P a,R92P c,R92P b){return area_valid(a,c,b)&&ptr(a,0x120)==c&&place_mask(a);}
static int owner_ready(R92P c,R92U *owner,R92U *seq,R92P b){
 *owner=owner_key(c);*seq=(R92U)turns_native92(c,181,0,b);
 return *owner&&*seq&&turns_native92(c,182,0,b)==2;
}
static int state_ready(const ReceiptBank92 *s,R92U o,R92U seq,const FactionProfile2913 *p){
 const Receipt92 *r=row(s,F2913_STATE,o,0,1),*done=row(s,F2913_STATE,o,0,2);
 return r&&done&&r->hi==p->id&&r->lo<=seq&&done->lo==seq;
}
static int country_state_ready(R92P c,R92U owner,R92U seq,const FactionProfile2913 *p,R92P b){
 const Receipt92 *key=row(&store(b)->live,F2913_STATE,owner,0,5);
 R92P cfg=ptr(c,8),k=game(b);
 return cfg&&k&&key&&state_ready(&store(b)->live,owner,seq,p)&&key->lo==*(R92U *)cfg&&
  key->hi==((R92U(*)(R92P,const char *))(b+0x1ddc9c))(k,"BattleIdent");
}
static int stable_place(R92P a,R92U owner,R92U seq,R92P b){
 const Receipt92 *r=row(&store(b)->live,F2913_OWNED,*(R92U *)(a+8)+1,owner,1);
 const Receipt92 *last=row(&store(b)->live,F2913_OWNED,*(R92U *)(a+8)+1,owner,2);
 return r&&last&&last->lo==seq&&r->lo<seq&&r->hi==active_area_epoch2913(a,b);
}
static int quota_place(R92P c,R92P a,R92U o,R92U seq,const FactionProfile2913 *p,R92P b){
 if(!owned_area(a,c,b)||!(place_mask(a)&p->recruit_place_mask))return 0;
 const Receipt92 *binding=row(&store(b)->live,F2913_STATE,o,0,4);
 if(!binding)return 0;
 if(binding->lo)return binding->lo==*(R92U *)(a+8)+1&&binding->hi==active_area_epoch2913(a,b);
 return stable_place(a,o,seq,b);
}
static int raw_price(const int raw[3],int out[3]){
 if(!raw||!out)return 0;
 for(R92U i=0;i<3;i++){out[i]=raw[i];if(raw[i]<0)return 0;}return 1;
}
static int quote_discount(R92P c,R92P a,R92U army,const int raw[3],int out[3],R92P b){
 if(!raw_price(raw,out)||!raw[0])return 0;
 const FactionProfile2913 *p=faction_runtime_profile2913(c,b);R92U o,seq;
 if(!p||!owner_ready(c,&o,&seq,b)||!country_state_ready(c,o,seq,p,b)||
    !p->recruit_army_count||!country_army(c,F2913_RECRUIT,army,b)||
    p->recruit_economy_q<1||p->recruit_economy_q>=1000||!quota_place(c,a,o,seq,p,b))return 0;
 const Receipt92 *q=row(&store(b)->live,F2913_STATE,o,0,3),*bind=row(&store(b)->live,F2913_STATE,o,0,4);
 if(!q||!q->lo||q->lo>p->recruit_bank_cap||(bind&&bind->lo&&p->capture_battle_limit&&q->hi>=p->capture_battle_limit))return 0;
 long price=(long)raw[0]*p->recruit_economy_q/1000;if(price<1)price=1;
 if(price>=raw[0])return 0;out[0]=(int)price;return 1;
}
__attribute__((used)) int faction_recruit_locked2913(R92P c,R92P a,R92U army,int out[3],R92P b){
 const Recruit2913 *r=&run(b)->recruit;
 if(!out||!r->active||r->country!=clean(c)||r->area!=clean(a)||r->army!=army)return 0;
 for(R92U i=0;i<3;i++)out[i]=r->price[i];return 1;
}
int faction_recruit_preview2913(R92P c,R92P a,R92U army,const int raw[3],int out[3],R92P b){
 if(!raw_price(raw,out))return 0;
 if(faction_recruit_locked2913(c,a,army,out,b))return run(b)->recruit.discount?2:1;
 if(!idle(b))return 1;
 return quote_discount(clean(c),clean(a),army,raw,out,b)?2:1;
}
int faction_recruit_reserve2913(R92P c,R92P a,R92U army,const int raw[3],int out[3],R92P b){
 Runtime2913 *r=run(b);c=clean(c);a=clean(a);
 if(r->busy||r->recruit.active||r->capture.active||store(b)->activeToken||!raw||!out||!owner_key(c)||!aligned(a)||!army)return 0;
 for(R92U i=0;i<3;i++){out[i]=raw[i];if(raw[i]<0)return 0;}
 int discount=idle(b)&&quote_discount(c,a,army,raw,out,b);Recruit2913 next={0};
 next.active=1;next.country=c;next.area=a;next.army=army;
 for(R92U i=0;i<3;i++)next.price[i]=out[i];
 if(discount){
  const FactionProfile2913 *p=faction_runtime_profile2913(c,b);R92U owner,seq;
  if(!p||!owner_ready(c,&owner,&seq,b))return 0;
  Receipts92 *s=store(b);const Receipt92 *q=row(&s->live,F2913_STATE,owner,0,3),*binding=row(&s->live,F2913_STATE,owner,0,4);
  if(!q||!binding||!q->lo)return 0;
  next.discount=1;next.owner=owner;next.seq=seq;next.profile=p->id;
  next.bank_before=q->lo;next.uses_before=q->hi;next.tile=binding->lo;next.epoch=binding->hi;
  R92U used=q->hi+(binding->lo?1u:0u);if(used>R92_MAX)return 0;
  R92U token=start(s);if(!token)return 0;
  if(!close_tx(s,token,put(s,F2913_STATE,owner,0,3,q->lo-1,used)))return 0;
 }
 r->recruit=next;return discount?2:1;
}
void faction_recruit_finish2913(int success,R92P b){
 Runtime2913 *rt=run(b);Recruit2913 saved=rt->recruit;
 if(!saved.active)return;
 /* The quota is already spent. A failed original purchase may restore only
  * the exact unchanged reservation in the very same normal owner turn. */
 if(!success&&saved.discount&&!store(b)->loading&&!store(b)->activeToken&&
    turns_native92(saved.country,181,0,b)==(int)saved.seq&&turns_native92(saved.country,182,0,b)==2){
  Receipts92 *s=store(b);const Receipt92 *q=row(&s->live,F2913_STATE,saved.owner,0,3),*binding=row(&s->live,F2913_STATE,saved.owner,0,4);
  const FactionProfile2913 *p=faction_runtime_profile2913(saved.country,b);
  if(p&&p->id==saved.profile&&country_state_ready(saved.country,saved.owner,saved.seq,p,b)&&q&&binding&&
     q->lo+1==saved.bank_before&&q->hi==saved.uses_before+(saved.tile?1u:0u)&&
     binding->lo==saved.tile&&binding->hi==saved.epoch){
   R92U token=start(s);if(token)close_tx(s,token,put(s,F2913_STATE,saved.owner,0,3,saved.bank_before,saved.uses_before));
  }
 }
 rt->recruit=(Recruit2913){0};
 if(success&&saved.discount)record_event(saved.country,saved.seq,2,1,b);
}

/* Validate a complete country list before walking or establishing any proof. */
static int country_list(R92P c){
 R92P end=c+0x50,node=ptr(c,0x58),prior=end,expected=*(R92P *)(c+0x60);R92U count=0;
 if(expected>F2913_MAX_SCAN)return 0;
 while(node!=end){if(!aligned(node)||++count>expected||ptr(node,0)!=prior||!aligned(ptr(node,0x10)))return 0;prior=node;node=ptr(node,8);}
 return ptr(c,0x50)==prior&&count==expected;
}
static void observe_places(R92P c,R92U owner,R92U seq,R92P b){
 Receipts92 *s=store(b);R92P end=c+0x50;
 for(R92P node=ptr(c,0x58);node!=end;node=ptr(node,8)){
  R92P a=ptr(node,0x10);if(!owned_area(a,c,b)||!active_track_area2913(a,b))continue;
  R92U tile=*(R92U *)(a+8)+1,epoch=active_area_epoch2913(a,b);
  const Receipt92 *r=row(&s->live,F2913_OWNED,tile,owner,1),*last=row(&s->live,F2913_OWNED,tile,owner,2);
  if(r&&last&&last->lo==seq&&r->hi==epoch)continue;
  R92U first=r&&last&&last->lo+1==seq&&r->hi==epoch?r->lo:seq;
  R92U token=start(s);if(!token)return;
  if(!close_tx(s,token,put(s,F2913_OWNED,tile,owner,1,first,epoch)&&put(s,F2913_OWNED,tile,owner,2,seq,0)))return;
 }
}
int faction_trade_q2913(R92P c,R92P b){
 c=clean(c);if(!idle(b))return 1000;
 const FactionProfile2913 *p=faction_runtime_profile2913(c,b);R92U owner,seq;
 if(!p||p->trade_economy_q>=1000||p->trade_economy_q<1||!p->trade_ports_min||
    !owner_ready(c,&owner,&seq,b)||!country_state_ready(c,owner,seq,p,b)||!country_list(c))return 1000;
 R92U ports=0;R92P end=c+0x50;
 for(R92P node=ptr(c,0x58);node!=end;node=ptr(node,8)){
  R92P a=ptr(node,0x10);if(owned_area(a,c,b)&&place_type(a)==3&&stable_place(a,owner,seq,b)&&++ports>=p->trade_ports_min)return p->trade_economy_q;
 }
 return 1000;
}

typedef struct {R92P army,area,anchor;R92U uid,tile,anchor_tile,move,attack,owners,deaths,epoch,tile_epoch,army_id,place;} Unit2913;
static int regular(R92P a,R92P c,Unit2913 *u,R92P b){
 a=clean(a);if(!aligned(a)||entities_native92(a,214,0,b)!=1)return 0;
 R92P area=ptr(a,0xd0),info=ptr(a,8),general=ptr(a,0x30);
 R92U uid=entities_native92(a,210,0,b);
 if(!uid||!area||!info||ptr(a,0x28)!=c||ptr(area,0x128)!=a||
    !area_valid(area,c,b)||!*(unsigned short *)(a+0x44)||(general&&ptr(general,0xd0)!=a))return 0;
 *u=(Unit2913){0};u->army=a;u->area=area;u->uid=uid;u->tile=*(R92U *)(area+8)+1;u->army_id=*(R92U *)info;
 u->move=history_native92(a,255,0,b);u->attack=history_native92(a,256,0,b);
 u->owners=history_native92(a,259,0,b);u->deaths=history_native92(a,260,0,b);
 return u->army_id&&u->move&&u->attack&&u->owners&&u->deaths;
}
static int rest_unit(R92P a,R92P c,const FactionProfile2913 *p,Unit2913 *u,int watching,R92P b){
 if(!regular(a,c,u,b)||!country_army(c,F2913_REST,u->army_id,b))return 0;
 R92U mask=place_mask(u->area);
 if(ptr(u->area,0x120)==c&&(mask&(F2913_CITY|F2913_FORT))&&(mask&p->rest_place_mask))u->anchor=u->area;
 else if((p->rest_place_mask&F2913_PORT)&&*(unsigned char *)(u->area+0x6c)==1&&
    ((int(*)(R92P))(b+0x6f006a4))(*(R92P*)(clean(a)+8))==4){
  /* Stable tie-break when several ports touch one sea tile. Whitelist and
   * regular-unit provenance also exclude transports and map objects. */
  for(R92U i=0;i<6;i++){
   R92P n=ptr(u->area,0x20+i*8);
   if(n&&owned_area(n,c,b)&&place_type(n)==3&&ptr(n,0x1d0)==ptr(u->area,0x1d0)&&
      (!u->anchor||*(R92U *)(n+8)<*(R92U *)(u->anchor+8)))u->anchor=n;
  }
 }
 if(!u->anchor)return 0;
 if(watching&&(!active_track_area2913(u->area,b)||!active_track_area2913(u->anchor,b)))return 0;
 u->anchor_tile=*(R92U *)(u->anchor+8)+1;u->epoch=active_area_epoch2913(u->anchor,b);
 u->tile_epoch=active_area_epoch2913(u->area,b);u->place=place_mask(u->anchor);
 return u->epoch&&u->tile_epoch&&u->place;
}
static int stay_same(const ReceiptBank92 *s,const Unit2913 *u,R92U owner,R92U seq,int require_end){
 const Receipt92 *time=row(s,F2913_STAY,u->uid,owner,1),*place=row(s,F2913_STAY,u->uid,owner,2),
  *move=row(s,F2913_STAY,u->uid,owner,3),*life=row(s,F2913_STAY,u->uid,owner,4),
  *kind=row(s,F2913_STAY,u->uid,owner,5),*tile=row(s,F2913_STAY,u->uid,owner,6);
 return time&&place&&move&&life&&kind&&tile&&time->lo==seq&&(!require_end||time->hi==seq)&&
  place->lo==u->tile&&place->hi==u->anchor_tile&&move->lo==u->move&&move->hi==u->attack&&
  life->lo==u->owners&&life->hi==u->deaths&&kind->lo==u->epoch&&kind->hi==u->army_id&&
  tile->lo==u->tile_epoch&&tile->hi==u->place;
}
static int snapshot(R92P a,R92P c,R92U owner,R92U seq,const FactionProfile2913 *p,R92P b){
 Unit2913 u;if(!rest_unit(a,c,p,&u,1,b))return 1;
 Receipts92 *s=store(b);const Receipt92 *old=row(&s->live,F2913_STAY,u.uid,owner,1);
 if(old&&old->lo==seq)return 1;
 R92U t=start(s);if(!t)return 0;
 int ok=put(s,F2913_STAY,u.uid,owner,1,seq,0)&&put(s,F2913_STAY,u.uid,owner,2,u.tile,u.anchor_tile)&&
  put(s,F2913_STAY,u.uid,owner,3,u.move,u.attack)&&put(s,F2913_STAY,u.uid,owner,4,u.owners,u.deaths)&&
  put(s,F2913_STAY,u.uid,owner,5,u.epoch,u.army_id)&&put(s,F2913_STAY,u.uid,owner,6,u.tile_epoch,u.place);
 return close_tx(s,t,ok);
}
static int health(R92P army,R92U *hp,R92U *missing,R92P b){
 B72P args[1]={army};int ok=0;
 long h=battle_lua92("Lua_CUnitArmyGetStrength",args,1,&ok,b);if(!ok||h<=0||h>65535)return 0;
 long m=battle_lua92("Lua_CurrentLossStrength",args,1,&ok,b);if(!ok||m<0||m>65535||h+m>65535)return 0;
 *hp=(R92U)h;*missing=(R92U)m;return 1;
}
static int was_recovered(const ReceiptBank92 *s,R92U uid,R92U owner,R92U seq){
 const Receipt92 *r=row(s,F2913_UNIT_USE,uid,owner,1);return r&&r->lo==seq;
}
static int recover(const Unit2913 *u,R92U amount,R92P b){
 R92U before,missing;if(!health(u->army,&before,&missing,b)||!missing)return 0;
 if(amount>missing)amount=missing;if(!amount)return 0;
 undo_irreversible178(b,31);
 B72P args[2]={u->army,amount};int ok=0;
 /* RecStrengthNum may return no Lua value; only actual strength difference
  * is observed. The preceding durable receipt is kept on partial failure. */
 battle_lua92("Lua_CUnitArmyRecStrengthNum",args,2,&ok,b);
 R92U after,loss;return health(u->army,&after,&loss,b)&&after>before?(int)(after-before):0;
}
static void rest_settle(R92P c,R92U owner,R92U seq,const FactionProfile2913 *p,R92P b){
 const Receipt92 *origin=row(&store(b)->live,F2913_STATE,owner,0,1);
 if(!origin||origin->lo>=seq||!p->rest_hp||!p->rest_army_count||!p->rest_country_slots||p->rest_country_slots>F2913_MAX_UNITS)return;
 Receipts92 *s=store(b);R92U selected=0;
 const Receipt92 *priority=row(&s->live,F2913_STATE,owner,0,6);
 R92U prefer=priority&&priority->hi+1==seq?priority->lo:0;
 for(R92U slot=0;slot<p->rest_country_slots;slot++){
  Unit2913 best={0};R92U best_hp=0,best_loss=0;R92U limit=s->live.count;
  for(R92U i=0;i<limit;i++){
   Receipt92 r=s->live.rows[i];if(r.key.domain!=F2913_STAY||r.key.subject!=owner||r.key.field!=1||r.lo+1!=seq||r.hi!=r.lo)continue;
   Unit2913 u;R92P a=entities_resolve_unit92(r.key.entity,b);
   if(!rest_unit(a,c,p,&u,0,b)||!stay_same(&s->live,&u,owner,seq-1,1)||was_recovered(&s->live,u.uid,owner,seq))continue;
   const Receipt92 *used=row(&s->live,F2913_PLACE_USE,u.anchor_tile,owner,1);
   if(used&&used->lo==seq&&used->hi>=p->rest_city_slots)continue;
   R92U hp,loss;if(!health(a,&hp,&loss,b)||!loss)continue;
   if(!best.uid||(u.uid==prefer&&best.uid!=prefer)||(best.uid!=prefer&&
      ((R92P)loss*(best_hp+best_loss)>(R92P)best_loss*(hp+loss)||
       ((R92P)loss*(best_hp+best_loss)==(R92P)best_loss*(hp+loss)&&u.uid<best.uid)))){
    best=u;best_hp=hp;best_loss=loss;
   }
  }
  if(!best.uid)break;
  const Receipt92 *used=row(&s->live,F2913_PLACE_USE,best.anchor_tile,owner,1);
  R92U count=used&&used->lo==seq?used->hi:0;R92U t=start(s);if(!t)break;
  int ok=put(s,F2913_UNIT_USE,best.uid,owner,1,seq,1)&&put(s,F2913_PLACE_USE,best.anchor_tile,owner,1,seq,count+1);
  if(!close_tx(s,t,ok))break;
  int healed=recover(&best,p->rest_hp,b);if(healed>0)record_event(c,seq,3,(R92U)healed,b);selected++;
 }
 (void)selected;
}
static void snapshot_all(R92P c,R92U owner,R92U seq,const FactionProfile2913 *p,R92P b){
 if(!p->rest_hp||!p->rest_army_count)return;
 Receipts92 *s=store(b);R92P end=c+0x50;
 for(R92P node=ptr(c,0x58);node!=end;node=ptr(node,8)){
  R92P area=ptr(node,0x10);if(!snapshot(ptr(area,0x128),c,owner,seq,p,b))return;
 }
 R92U limit=s->live.count;
 for(R92U i=0;i<limit;i++){
  Receipt92 r=s->live.rows[i];if(r.key.domain!=E92_UNIT_DOMAIN||r.key.field!=2||r.hi!=1)continue;
  R92P a=entities_resolve_unit92(r.key.entity,b),area=ptr(a,0xd0);
  if(a&&area&&ptr(a,0x28)==c&&ptr(area,0x120)!=c&&!snapshot(a,c,owner,seq,p,b))return;
 }
}
void faction_runtime_end2913(R92P c,R92P b){
 c=clean(c);if(!idle(b)||!turns_settling92(c,b))return;
 const FactionProfile2913 *p=faction_runtime_profile2913(c,b);if(!p||!p->rest_army_count)return;
 R92U owner=owner_key(c),seq=turns_native92(c,181,0,b);Receipts92 *s=store(b);
 if(!owner||!seq||!country_state_ready(c,owner,seq,p,b))return;
 run(b)->busy=1;R92U limit=s->live.count;
 for(R92U i=0;i<limit;i++){
  Receipt92 r=s->live.rows[i];if(r.key.domain!=F2913_STAY||r.key.subject!=owner||r.key.field!=1||r.lo!=seq||r.hi==seq)continue;
  Unit2913 u;R92P a=entities_resolve_unit92(r.key.entity,b);
  if(!rest_unit(a,c,p,&u,0,b)||!stay_same(&s->live,&u,owner,seq,0)||
     *(unsigned char *)(a+0xa4)||actions_native92(a,236,0,b))continue;
  R92U token=start(s);if(!token)break;
  if(!close_tx(s,token,put(s,F2913_STAY,u.uid,owner,1,seq,seq)))break;
 }
 run(b)->busy=0;
}
R92U faction_capture_prepare2913(R92P area,R92P army,R92P old,R92P b){
 area=clean(area);army=clean(army);old=clean(old);
 if(!idle(b)||!owner_key(old)||!aligned(area)||ptr(area,0x120)!=old||place_type(area)!=9)return 0;
 R92P c=ptr(army,0x28);R92U owner,seq;Unit2913 u;
 const FactionProfile2913 *p=faction_runtime_profile2913(c,b);
 if(!p||c==old||!owner_ready(c,&owner,&seq,b)||!country_state_ready(c,owner,seq,p,b)||
    !p->capture_army_count||(!p->capture_hp&&!p->capture_recruit_slots)||
    !regular(army,c,&u,b)||u.area!=area||!country_army(c,F2913_CAPTURE,u.army_id,b)||
    row(&store(b)->live,F2913_CAPTURED,u.tile,0,1))return 0;
 B72P args[2]={old,c};int ok=0;
 if(battle_readonly105("EW6_CrownlessRelation136",args,2,&ok,b)!=2||!ok||!active_track_area2913(area,b))return 0;
 Runtime2913 *r=run(b);r->ticket=r->ticket>=R92_MAX?1:r->ticket+1;
 r->capture=(Capture2913){area,army,old,c,1,r->ticket,owner,seq,u.uid,p->id,u.tile,u.owners,u.deaths,u.army_id};
 return r->ticket;
}
void faction_capture_finish2913(R92U ticket,R92P b){
 Runtime2913 *rt=run(b);Capture2913 saved=rt->capture;
 if(!ticket||!saved.active||saved.ticket!=ticket)return;
 rt->capture=(Capture2913){0};
 if(store(b)->loading||store(b)->activeToken||undo_in_progress178(b)||!history_ready92(b))return;
 R92U owner,seq;Unit2913 u;const FactionProfile2913 *p=faction_runtime_profile2913(saved.country,b);
 if(!p||p->id!=saved.profile||!owner_ready(saved.country,&owner,&seq,b)||owner!=saved.owner||seq!=saved.seq||
    !regular(saved.army,saved.country,&u,b)||u.uid!=saved.unit||u.tile!=saved.tile||u.area!=saved.area||
    u.owners!=saved.owners||u.deaths!=saved.deaths||u.army_id!=saved.army_id||
    ptr(saved.area,0x120)!=saved.country||place_type(saved.area)!=9||
    !p->capture_hold_turns||p->capture_hold_turns>2||seq>R92_MAX-p->capture_hold_turns)return;
 Receipts92 *s=store(b);if(row(&s->live,F2913_CAPTURED,u.tile,0,1))return;
 R92U epoch=active_area_epoch2913(saved.area,b);if(!epoch)return;
 R92U token=start(s);if(!token)return;
 int ok=put(s,F2913_CAPTURED,u.tile,0,1,owner,seq)&&put(s,F2913_CAPTURED,u.tile,0,2,u.uid,p->id)&&
  put(s,F2913_CAPTURED,u.tile,0,3,epoch,seq+p->capture_hold_turns)&&put(s,F2913_CAPTURED,u.tile,0,4,1,0)&&
  put(s,F2913_CAPTURED,u.tile,0,5,u.owners,u.deaths)&&put(s,F2913_CAPTURED,u.tile,0,6,u.army_id,0);
 close_tx(s,token,ok);
}
static void capture_settle(R92P c,R92U owner,R92U seq,const FactionProfile2913 *p,R92P b){
 Receipts92 *s=store(b);R92U limit=s->live.count,events=0;
 for(R92U i=0;i<limit;i++){
  Receipt92 entry=s->live.rows[i];if(entry.key.domain!=F2913_CAPTURED||entry.key.field!=1||entry.lo!=owner)continue;
  R92U tile=entry.key.entity;
  const Receipt92 *target=row(&s->live,F2913_CAPTURED,tile,0,2),*place=row(&s->live,F2913_CAPTURED,tile,0,3),
   *status=row(&s->live,F2913_CAPTURED,tile,0,4),*life=row(&s->live,F2913_CAPTURED,tile,0,5),*kind=row(&s->live,F2913_CAPTURED,tile,0,6);
  if(!target||!place||!status||!life||!kind||status->lo!=1||place->hi>seq)continue;
  R92P area=clean(((R92P(*)(R92P,int))(b+0x1b9948))(*(R92P*)(c+0x3e0),(int)tile-1));
  Unit2913 u;R92P army=entities_resolve_unit92(target->lo,b);
  const Receipt92 *origin=row(&s->live,F2913_STATE,owner,0,1);
  int eligible=origin&&entry.hi>=origin->lo&&target->hi==p->id&&owned_area(area,c,b)&&place_type(area)==9&&place->lo==active_area_epoch2913(area,b)&&
   regular(army,c,&u,b)&&u.owners==life->lo&&u.deaths==life->hi&&u.army_id==kind->lo&&
   country_army(c,F2913_CAPTURE,u.army_id,b);
  R92U hp=0,loss=0;int healing=eligible&&p->capture_hp&&u.area==area&&!was_recovered(&s->live,u.uid,owner,seq)&&health(army,&hp,&loss,b)&&loss;
  const Receipt92 *quota=row(&s->live,F2913_STATE,owner,0,3);
  int recruit=eligible&&p->capture_recruit_slots&&p->recruit_army_count&&quota&&quota->lo==0&&
   (!p->capture_battle_limit||quota->hi<p->capture_battle_limit);
  /* Unusable captures are consumed without effects. A valid queued city may
   * wait for the next country slot, but never bypass a lost ownership epoch. */
  if((healing||recruit)&&events>=p->capture_country_slots)continue;
  R92U token=start(s);if(!token)return;
  int ok=put(s,F2913_CAPTURED,tile,0,4,2,seq);
  if(healing)ok=ok&&put(s,F2913_UNIT_USE,u.uid,owner,1,seq,1);
  if(recruit){
   R92U amount=p->capture_recruit_slots;if(amount>p->recruit_bank_cap)amount=p->recruit_bank_cap;
   ok=ok&&amount&&put(s,F2913_STATE,owner,0,3,amount,quota->hi)&&put(s,F2913_STATE,owner,0,4,tile,place->lo);
  }
  if(!close_tx(s,token,ok))return;
  if(healing){int healed=recover(&u,p->capture_hp,b);if(healed>0)record_event(c,seq,4,(R92U)healed,b);}
  if(healing||recruit)events++;
 }
}
static int begin_state(R92P c,R92U owner,R92U seq,const FactionProfile2913 *p,R92P b){
 Receipts92 *s=store(b);const Receipt92 *origin=row(&s->live,F2913_STATE,owner,0,1),*done=row(&s->live,F2913_STATE,owner,0,2),
  *quota=row(&s->live,F2913_STATE,owner,0,3),*binding=row(&s->live,F2913_STATE,owner,0,4),*identity=row(&s->live,F2913_STATE,owner,0,5);
 if(origin&&done&&done->lo==seq)return 0;
 if(origin&&(!done||!quota||!binding||!identity))return 0;
 R92P cfg=ptr(c,8),k=game(b);if(!cfg||!k)return 0;
 R92U cid=*(R92U *)cfg,era=((R92U(*)(R92P,const char *))(b+0x1ddc9c))(k,"BattleIdent");
 if(!cid||!era)return 0;
 int changed=!origin||origin->hi!=p->id||identity->lo!=cid||identity->hi!=era;
 R92U baseline=changed?seq:origin->lo,next=changed?0:done->hi;
 R92U bank=changed?0:quota->lo,used=quota?quota->hi:0;
 R92U tile=changed?0:binding->lo,epoch=changed?0:binding->hi;
 /* A claim changes CountrySettings on the same runtime country. Expire its
  * prior allowance, restart the delay, retain battle spending and global
  * captured-city records. Switching back cannot mint another battle budget. */
 if(changed&&p->recruit_every){
  if(seq>R92_MAX-p->recruit_initial_delay)return 0;
  next=seq+p->recruit_initial_delay;
 }
 if(tile){
  R92P area=clean(((R92P(*)(R92P,int))(b+0x1b9948))(*(R92P*)(c+0x3e0),(int)tile-1));
  if(!owned_area(area,c,b)||place_type(area)!=9||active_area_epoch2913(area,b)!=epoch)bank=tile=epoch=0;
 }
 if(!bank)tile=epoch=0;
 if(p->recruit_every&&next&&seq>=next){
  if(!tile){R92U room=p->recruit_bank_cap>bank?p->recruit_bank_cap-bank:0;bank+=p->recruit_slots<room?p->recruit_slots:room;}
  next=seq<=R92_MAX-p->recruit_every?seq+p->recruit_every:0;
 }
 R92U token=start(s);if(!token)return 0;
 R92U granted=!changed&&!tile&&quota&&bank>quota->lo?bank-quota->lo:0;
 int committed=close_tx(s,token,put(s,F2913_STATE,owner,0,1,baseline,p->id)&&put(s,F2913_STATE,owner,0,2,seq,next)&&
  put(s,F2913_STATE,owner,0,3,bank,used)&&put(s,F2913_STATE,owner,0,4,tile,epoch)&&put(s,F2913_STATE,owner,0,5,cid,era)&&
  (!changed||put(s,F2913_STATE,owner,0,6,0,0)));
 if(committed&&granted)record_event(c,seq,1,granted,b);return committed;
}
static void begin_unsupported(R92P c,R92U owner,R92U seq,R92P b){
 Receipts92 *s=store(b);const Receipt92 *origin=row(&s->live,F2913_STATE,owner,0,1),*q=row(&s->live,F2913_STATE,owner,0,3);
 R92P cfg=ptr(c,8),k=game(b);if(!origin||!q||!cfg||!k)return;
 R92U cid=*(R92U *)cfg,era=((R92U(*)(R92P,const char *))(b+0x1ddc9c))(k,"BattleIdent");
 if(!cid||!era)return;
 R92U token=start(s);if(!token)return;
 close_tx(s,token,put(s,F2913_STATE,owner,0,1,seq,origin->hi)&&put(s,F2913_STATE,owner,0,2,seq,0)&&
  put(s,F2913_STATE,owner,0,3,0,q->hi)&&put(s,F2913_STATE,owner,0,4,0,0)&&put(s,F2913_STATE,owner,0,5,cid,era)&&put(s,F2913_STATE,owner,0,6,0,0));
}

void faction_runtime_begin2913(R92P c,R92P b){
 c=clean(c);if(!idle(b)||!turns_begin_settling92(c,b))return;
 const FactionProfile2913 *p=faction_runtime_profile2913(c,b);R92U owner,seq;
 if(!owner_ready(c,&owner,&seq,b)||!country_list(c))return;
 if(!p){begin_unsupported(c,owner,seq,b);return;}
 if(!begin_state(c,owner,seq,p,b))return;
 Runtime2913 *r=run(b);r->busy=1;
 observe_places(c,owner,seq,b);
 capture_settle(c,owner,seq,p,b);
 rest_settle(c,owner,seq,p,b);
 {const Receipt92 *pr=row(&store(b)->live,F2913_STATE,owner,0,6);if(pr&&pr->lo){R92U t=start(store(b));if(t)close_tx(store(b),t,put(store(b),F2913_STATE,owner,0,6,0,0));}}
 snapshot_all(c,owner,seq,p,b);
 r->busy=0;
}
__attribute__((used)) void faction_runtime_clear2913(R92P b){for(R92U i=0;i<VISION2922_CACHE_OFFSET/sizeof(R92P);i++)((R92P*)run(b))[i]=0;run(b)->magic=F2913_MAGIC;faction_quote_clear2913(b);vision2918_invalidate(b);}
__attribute__((used)) int faction_runtime_idle2913(R92P b){
 Runtime2913 *r=run(b);return !r->busy&&!r->recruit.active&&!r->capture.active&&faction_quote_idle2913(b);
}
int faction_runtime_save_allowed2913(R92P b){return faction_runtime_idle2913(b)&&faction_runtime_valid2913(&store(b)->live);}

static int unit_row(const ReceiptBank92 *b,R92U uid){
 const Receipt92 *r=row(b,E92_UNIT_DOMAIN,uid,0,2);return uid&&r&&r->hi==1;
}
static int watched(const ReceiptBank92 *b,R92U tile,R92U epoch){
 const Receipt92 *r=row(b,AC92_AREA,tile,0,1);return tile&&r&&epoch&&epoch<=r->lo+1;
}
static int epoch_valid(const ReceiptBank92 *b,R92U uid,R92U field,R92U lo,R92U hi){
 const Receipt92 *r=row(b,H92_DOMAIN,uid,0,field);
 return lo&&hi&&lo<=(r?r->lo:0)+1&&hi<=(r?r->hi:0)+1;
}
static const Receipt92 *owner_turn(const ReceiptBank92 *b,R92U owner){
 return owner&&owner<=1048576u?row(b,T92_DOMAIN,owner,0,1):0;
}
int faction_runtime_valid2913(const ReceiptBank92 *b){
 if(!b||b->count>R92_CAPACITY)return 0;
 for(R92U i=0;i<b->count;i++){
  const Receipt92 *r=b->rows+i;R92U d=r->key.domain,e=r->key.entity,o=r->key.subject,f=r->key.field;
  if(d<F2913_STATE||d>F2913_LOG)continue;
  if(d==F2913_STATE){
   const Receipt92 *turn=owner_turn(b,e),*origin=row(b,d,e,0,1),*done=row(b,d,e,0,2),*quota=row(b,d,e,0,3),*bind=row(b,d,e,0,4),*identity=row(b,d,e,0,5);
   const FactionProfile2913 *p=origin?faction_profile_id2913(origin->hi):0;
   if(o||f<1||f>6||!turn||!p||!done||!quota||!bind||!identity||!identity->lo||!identity->hi||!origin->lo||origin->lo>done->lo||done->lo>turn->lo||
      (done->hi&&done->hi<=done->lo)||quota->lo>p->recruit_bank_cap||
      quota->hi>2||(!bind->lo&&bind->hi)||
      (bind->lo&&!watched(b,bind->lo,bind->hi)))return 0;
   const Receipt92 *priority=row(b,d,e,0,6);
   if(priority&&((!priority->lo&&priority->hi)||(priority->lo&&(!unit_row(b,priority->lo)||!priority->hi||priority->hi>done->lo))))return 0;
   const FactionProfile2913 *current=faction_profile2913(identity->hi,identity->lo);
   if(current?current->id!=p->id:(quota->lo||bind->lo||done->hi))return 0;
   if(current){
    if(!p->recruit_every){if(done->hi)return 0;}
    else if(origin->lo>R92_MAX-p->recruit_initial_delay)return 0;
    else if(done->lo<origin->lo+p->recruit_initial_delay){
     if(done->hi!=origin->lo+p->recruit_initial_delay||(!bind->lo&&quota->lo))return 0;
    }else if(done->lo<=R92_MAX-p->recruit_every){
     if(done->hi<=done->lo||done->hi>done->lo+p->recruit_every)return 0;
    }else if(done->hi&&done->hi<=done->lo)return 0;
    if(!bind->lo&&quota->lo&&!p->recruit_every)return 0;
   }
   if(bind->lo){
    const Receipt92 *capture=row(b,F2913_CAPTURED,bind->lo,0,1),*status=row(b,F2913_CAPTURED,bind->lo,0,4),
     *target=row(b,F2913_CAPTURED,bind->lo,0,2),*place=row(b,F2913_CAPTURED,bind->lo,0,3);
    if(!capture||capture->lo!=e||capture->hi<origin->lo||!status||status->lo!=2||!p->capture_recruit_slots||
       !target||target->hi!=p->id||!place||place->lo!=bind->hi)return 0;
   }
  }else if(d==F2913_LOG){
   const Receipt92 *turn=owner_turn(b,e),*v=row(b,d,e,o,1),*id=row(b,d,e,o,2);
   if(o<1||o>4||(f!=1&&f!=2)||!turn||!v||!id||!v->lo||v->lo>turn->lo||!v->hi||v->hi>R92_MAX||!id->lo||!id->hi||!faction_profile2913(id->hi,id->lo))return 0;
  }else if(d==F2913_STAY){
   const Receipt92 *turn=owner_turn(b,o),*time=row(b,d,e,o,1),*place=row(b,d,e,o,2),*action=row(b,d,e,o,3),
    *life=row(b,d,e,o,4),*kind=row(b,d,e,o,5),*tile=row(b,d,e,o,6);
   if(f<1||f>6||!unit_row(b,e)||!turn||!time||!place||!action||!life||!kind||!tile||
      !time->lo||time->lo>turn->lo||(time->hi&&time->hi!=time->lo)||!action->lo||!action->hi||!life->lo||!life->hi||
      !epoch_valid(b,e,1,action->lo,action->hi)||!epoch_valid(b,e,3,life->lo,life->hi)||
      !kind->hi||!watched(b,place->hi,kind->lo)||!watched(b,place->lo,tile->lo)||
      (tile->hi!=F2913_CITY&&tile->hi!=F2913_FORT&&tile->hi!=F2913_PORT))return 0;
   if(time->lo==turn->lo&&time->hi==time->lo&&turns_value92(b,o,182)==2)return 0;
  }else if(d==F2913_PLACE_USE||d==F2913_UNIT_USE){
   const Receipt92 *turn=owner_turn(b,o);
   if(f!=1||!turn||!r->lo||r->lo>turn->lo||r->hi!=1||
      (d==F2913_UNIT_USE?!unit_row(b,e):!row(b,AC92_AREA,e,0,1)))return 0;
  }else if(d==F2913_CAPTURED){
   const Receipt92 *origin=row(b,d,e,0,1),*target=row(b,d,e,0,2),*place=row(b,d,e,0,3),
    *status=row(b,d,e,0,4),*life=row(b,d,e,0,5),*kind=row(b,d,e,0,6);
   const Receipt92 *turn=origin?owner_turn(b,origin->lo):0;
   const FactionProfile2913 *p=target?faction_profile_id2913(target->hi):0;
   if(o||f<1||f>6||!origin||!target||!place||!status||!life||!kind||!turn||!p||!p->capture_hold_turns||
      !origin->hi||origin->hi>turn->lo||origin->hi>R92_MAX-p->capture_hold_turns||place->hi!=origin->hi+p->capture_hold_turns||
      !unit_row(b,target->lo)||!watched(b,e,place->lo)||!epoch_valid(b,target->lo,3,life->lo,life->hi)||kind->hi||
      !faction_profile_army2913(p,F2913_CAPTURE,kind->lo)||status->lo<1||status->lo>2||
      (status->lo==1?status->hi!=0:status->hi<place->hi||status->hi>turn->lo))return 0;
  }else{
   const Receipt92 *turn=owner_turn(b,o),*last=row(b,F2913_OWNED,e,o,2);
   if((f!=1&&f!=2)||!turn||!last)return 0;
   const Receipt92 *first=row(b,F2913_OWNED,e,o,1);
   if(!first||!first->lo||first->lo>last->lo||last->lo>turn->lo||last->hi||!watched(b,e,first->hi))return 0;
  }
 }
 return 1;
}

/* Battle status and command share the executor's actual proof functions. */
__attribute__((used)) int faction_status2922(R92P c,R92P army,FactionStatus2922 *out,R92P b){
 if(!out)return 0;*out=(FactionStatus2922){0};c=clean(c);army=clean(army);
 const FactionProfile2913 *p=faction_runtime_profile2913(c,b);if(!p)return 0;
 R92P cfg=ptr(c,8),k=game(b);if(!cfg||!k)return 0;
 out->profile=p->id;out->country=*(R92U*)cfg;
 out->era=((R92U(*)(R92P,const char*))(b+0x1ddc9c))(k,"BattleIdent");
 R92U owner=owner_key(c),seq=turns_native92(c,181,0,b);out->seq=seq;
 const ReceiptBank92*s=&store(b)->live;
 for(R92U i=0;i<4;i++){
  const Receipt92*r=row(s,F2913_LOG,owner,i+1,1),*id=row(s,F2913_LOG,owner,i+1,2);
  if(r&&id&&id->lo==out->country&&id->hi==out->era){out->event_seq[i]=r->lo;out->event_amount[i]=r->hi;}
 }
 out->trade_q=1000;
 const Receipt92*identity=row(s,F2913_STATE,owner,0,5);
 if(!identity||identity->lo!=out->country||identity->hi!=out->era)return 1;
 out->ready=idle(b)&&owner_ready(c,&owner,&seq,b)&&country_state_ready(c,owner,seq,p,b);
 const Receipt92*q=row(s,F2913_STATE,owner,0,3),*due=row(s,F2913_STATE,owner,0,2),*bind=row(s,F2913_STATE,owner,0,4),*priority=row(s,F2913_STATE,owner,0,6);
 out->quota=q?q->lo:0;out->next_in=due&&due->hi>seq?due->hi-seq:0;out->bound_tile=bind?bind->lo:0;
 out->priority=priority&&priority->hi==seq?priority->lo:0;
 out->trade_q=faction_trade_q2913(c,b);
 Unit2913 u;
 if(p->rest_hp&&rest_unit(army,c,p,&u,0,b)){
  out->selected_uid=u.uid;out->rest_ready=1;
  if(out->ready&&stay_same(s,&u,owner,seq,0)&&!*(unsigned char*)(army+0xa4)&&!actions_native92(army,236,0,b)&&
    *(R92U*)(army+0x44)<*(R92U*)(army+0x48))out->rest_ready=2;
 }
 for(R92U i=0;i<s->count;i++){
  const Receipt92*r=s->rows+i;if(r->key.domain!=F2913_CAPTURED||r->key.field!=1||r->lo!=owner)continue;
  R92U tile=r->key.entity;const Receipt92*target=row(s,F2913_CAPTURED,tile,0,2),*place=row(s,F2913_CAPTURED,tile,0,3),*status=row(s,F2913_CAPTURED,tile,0,4);
  if(!target||!place||!status||status->lo!=1||target->hi!=p->id)continue;
  R92P a=((R92P(*)(R92P,int))(b+0x1b9948))(*(R92P*)(c+0x3e0),(int)tile-1);
  const Receipt92*life=row(s,F2913_CAPTURED,tile,0,5),*kind=row(s,F2913_CAPTURED,tile,0,6),*origin=row(s,F2913_STATE,owner,0,1);Unit2913 entrant;
  if(!origin||r->hi<origin->lo||!life||!kind||!regular(entities_resolve_unit92(target->lo,b),c,&entrant,b)||entrant.owners!=life->lo||entrant.deaths!=life->hi||entrant.army_id!=kind->lo||!country_army(c,F2913_CAPTURE,entrant.army_id,b)||!owned_area(clean(a),c,b)||active_area_epoch2913(a,b)!=place->lo)continue;
  out->capture_pending++;R92U wait=place->hi>seq?place->hi-seq:0;
  if(out->capture_pending==1||wait<out->capture_in)out->capture_in=wait;
 }
 return 1;
}
__attribute__((used)) int faction_priority2922(R92P c,R92P army,R92P b){
 FactionStatus2922 st;if(!faction_status2922(c,army,&st,b)||!st.ready||!st.selected_uid)return 0;
 int cancel=st.priority==st.selected_uid;if(!cancel&&st.rest_ready!=2)return 0;
 R92U owner=owner_key(clean(c)),token=start(store(b));if(!token)return 0;
 if(!close_tx(store(b),token,put(store(b),F2913_STATE,owner,0,6,cancel?0:st.selected_uid,cancel?0:st.seq)))return 0;
 undo_irreversible178(b,33);return cancel?2:1;
}
__attribute__((used)) R92P faction_action_area2922(R92P c,R92U kind,R92P b){
 c=clean(c);R92U owner,seq;const FactionProfile2913*p=faction_runtime_profile2913(c,b);
 if(!p||!idle(b)||!owner_ready(c,&owner,&seq,b)||!country_state_ready(c,owner,seq,p,b)||!country_list(c))return 0;
 const Receipt92*q=row(&store(b)->live,F2913_STATE,owner,0,3);
 if(kind==1&&(!q||!q->lo||!p->recruit_army_count))return 0;
 if(kind==2&&faction_trade_q2913(c,b)==1000)return 0;
 R92P chosen=0,end=c+0x50;
 for(R92P n=ptr(c,0x58);n!=end;n=ptr(n,8)){
  R92P raw=*(R92P*)(n+0x10),a=clean(raw);
  int yes=kind==1?quota_place(c,a,owner,seq,p,b):kind==2&&owned_area(a,c,b)&&place_type(a)==3&&stable_place(a,owner,seq,b);
  if(yes&&(!chosen||*(R92U*)(a+8)<*(R92U*)(clean(chosen)+8)))chosen=raw;
 }
 return chosen;
}
