/* Realism supply is a property of the existing battle UID, not its country,
 * template, address or a global preference. Three compatible mutable receipts per UID;
 * no turn/ownership change allocates another key. Normal, legacy challenge,
 * nonlocal and unsupported worlds never enter this module. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "realism2918.h"
#include "difficulty2918.h"
#include "entities92.h"
#include "history92.h"
#include "turns92.h"
#include "undo178.h"
#include "battle72.h"
#include "vision2918.h"
typedef R92P P;typedef R92U U;
#define PERIODIC2918 65536u
#define STAGE2918 131072u
#define CARRY_VERSION2918 (REALISM2918_SCHEMA*4u)
#define DRY2918 16u
#define CAMP2922 32u
#define RESERVE2922 128u
#define SHIP_RESERVE2922 4u
static int carry_valid(U n){
 if(n>=4&&n<=6)return 1;
 return (n&12u)==8u&&(n&3u)<=2u&&(!(n&DRY2918)||!(n&3u))&&((n/32u)&3u)<=2u&&n/128u<=SHIP_RESERVE2922;
}
static U carry_value(U n){return n&3u;}
/* Leave 16,384 rows for stock identity/history/actions and other domains.
 * Existing supply rows update in place even after the admission threshold. */
#define RESERVE_ROWS2918 16384u
typedef struct {P army,area,country;U uid,kind,hp,max;} Unit2918;
typedef struct {U owner,event,seq;P map;} Turn2918;
static P clean(P p){return p&0x00fffffffffffffful;}
static P ptr(P p,U off){return p?clean(*(P*)(clean(p)+off)):0;}
static int aligned(P p){return p>=65536ul&&!(p&7ul);}
static Receipts92 *store(P b){return (void*)(b+JL_RECEIPTS92);}
static const Receipt92 *row(const ReceiptBank92 *s,U uid,U field){return receipts_lookup92(s,(ReceiptKey92){REALISM2918_DOMAIN,uid,0,field});}
static int put(Receipts92 *s,U uid,U field,U lo,U hi){return receipts_command92(s,REALISM2918_DOMAIN,162,field)==1&&receipts_command92(s,uid,163,0)==1&&receipts_command92(s,lo,166,hi)==1;}
static U start(Receipts92 *s){return (U)receipts_command92(s,s->live.revision,161,0);}
static int finish(Receipts92 *s,U token,int ok){if(ok&&receipts_command92(s,token,168,0)==1)return 1;receipts_command92(s,token,169,0);return 0;}
static U owner_key(P c){return aligned(c)&&*(U*)c<1048576u?*(U*)c+1:0;}
static P world(P b){P k=((P(*)(void))(b+0x1dcb3c))();return k?clean(((P(*)(P,const char*))(b+0x1dd674))(k,"Battle")):0;}
__attribute__((used)) int realism2918_enabled(P b){P w=world(b);return difficulty2918_ai_profile(b)==3&&aligned(w)&&*(U*)(w+0x1f4)==2&&!*(unsigned char*)(w+0x254);}
static int enabled(P b){return realism2918_enabled(b);}
static int ready(P c,U phase,Turn2918 *t,P b){
 Receipts92*s=store(b);if(!enabled(b)||s->loading||s->activeToken||!history_ready92(b)||undo_in_progress178(b))return 0;
 P w=world(b);if(!aligned(w)||*(unsigned char*)(w+0x254))return 0;
 if(*(U*)(w+0x1f4)!=2)return 0;
 t->owner=owner_key(c);t->event=(U)turns_native92(c,183,0,b);t->seq=(U)turns_native92(c,181,0,b);t->map=ptr(w,0x288);
 return t->owner&&t->event&&t->seq&&t->map&&ptr(c,0x3e0)==t->map&&turns_native92(c,182,0,b)==(int)phase;
}
static int valid_area(P area,P map,P b){
 if(!aligned(area)||ptr(area,0x1d0)!=map)return 0;
 U tile=*(U*)(area+8);return tile<R92_MAX&&clean(((P(*)(P,int))(b+0x1b9948))(*(P*)(area+0x1d0),(int)tile))==area;
}
static int unit(P a,P c,const Turn2918 *t,Unit2918 *u,P b){
 a=clean(a);if(!aligned(a)||!owner_key(c)||ptr(a,0x28)!=c||entities_native92(a,214,0,b)!=1)return 0;
 P area=ptr(a,0xd0),cfg=ptr(a,8);if(!aligned(cfg)||!valid_area(area,t->map,b)||ptr(area,0x128)!=a)return 0;
 U kind=((U(*)(P))(b+0x6f006a4))(*(P*)(a+8));
 if(kind!=1&&kind!=2&&kind!=3&&kind!=4&&kind!=7)return 0;
 U hp=*(U*)(a+0x44),max=*(U*)(a+0x48);if(!hp||!max||hp>max||max>65535u)return 0;
 *u=(Unit2918){.army=a,.area=area,.country=c,.uid=(U)entities_native92(a,210,0,b),.kind=kind,.hp=hp,.max=max};
 return u->uid!=0;
}
/* Original owner-end executes Army+0x90 and Area+0x100 periodic paths. A
 * positive path is conservatively reserved for stock damage, including when
 * immunity/healing obscures the net HP difference. No stock effect is removed. */
static U periodic(const Unit2918 *u){return *(int*)(u->army+0x90)>0||*(int*)(u->area+0x100)>0?PERIODIC2918:0;}
static int friendly(P owner,P c,P b){
 if(!owner_key(owner))return 0;if(owner==c)return 1;
 B72P args[2]={owner,c};int ok=0;
 /* Current diplomatic allies can differ from their original camps. Neutral,
  * transient/unreadable and hostile relations never authorize a depot. */
 return battle_readonly105("EW6_CrownlessRelation136",args,2,&ok,b)==1&&ok;
}
/* Building+0xd8 is the native city's defence Army. The original creates
 * it only for type 9. Harbours depend on their linked city; forts have a
 * named, stationary Army on the tile. A normal division cannot replace it. */
static int live_defence2928(P area,P body){
 return aligned(body)&&ptr(body,0xd0)==area&&*(int*)(body+0x44)>0;
}
static int live_city2928(P area){
 P building=ptr(area,0xe8),cfg=ptr(building,8);
 return aligned(building)&&ptr(building,0)==area&&aligned(cfg)&&*(U*)(cfg+4)==9&&
        live_defence2928(area,ptr(building,0xd8));
}
static int live_depot2928(P area,U kind,P map,P b){
 if(!*(unsigned char*)(area+0x14)||!owner_key(ptr(area,0x120)))return 0;
 P building=ptr(area,0xe8),cfg=ptr(building,8);
 if(!aligned(building)||ptr(building,0)!=area||!aligned(cfg)||*(U*)(cfg+4)!=kind)return 0;
 if(kind==9)return live_city2928(area);
 if(kind==3){
  P host=ptr(area,0x18);
  /* Stock recruitment reads the host's city and tests ownership. Its visual
   * BTL variant byte (Building+0x10) is also zero on operating stock docks. */
  return host!=area&&valid_area(host,map,b)&&*(unsigned char*)(host+0x14)&&
         ptr(host,0x120)==ptr(area,0x120)&&live_city2928(host);
 }
 if(kind<6||kind>8)return 0;
 P guard=ptr(area,0x128);
 if(!live_defence2928(area,guard)||ptr(guard,0x28)!=ptr(area,0x120))return 0;
 P army_cfg=ptr(guard,8);
 return aligned(army_cfg)&&*(U*)(cfg+0x24)&&*(U*)army_cfg==*(U*)(cfg+0x24);
}
static int anchor(P a,const Unit2918 *u,const Turn2918 *t,P b){
 if(!valid_area(a,t->map,b))return 0;
 P cfg=ptr(ptr(a,0xe8),8);
 if(!aligned(cfg))return 0;
 U kind=*(U*)(cfg+4);
 if(u->kind==4&&kind!=3)return 0;
 return live_depot2928(a,kind,t->map,b)&&friendly(ptr(a,0x120),u->country,b);
}
/* 1 home/own coast; 2 allied or own depot; 0 unsupported wilderness. */
static U supplied(const Unit2918 *u,const Turn2918 *t,P b){
 if(u->kind!=4&&ptr(u->area,0x120)==u->country)return 1;
 if(anchor(u->area,u,t,b))return 2;
 for(U i=0;i<6;i++){
  P next=ptr(u->area,0x20+i*8);
  if(u->kind==4&&valid_area(next,t->map,b)&&*(unsigned char*)(next+0x6c)!=1&&ptr(next,0x120)==u->country)return 1;
  if(anchor(next,u,t,b))return 2;
 }
 return 0;
}
/* Initial port availability is a world rule, never recomputed after a load
 * or by dismantling ports. No-port worlds are rescanned once per global
 * round until a live port first appears; that transition is permanent. */
static void port_rule(P c,const Turn2918*t,P b){
 Receipts92*s=store(b);const Receipt92*r=row(&s->live,0,1),*last=row(&s->live,0,2);
 if(r&&(!(r->hi&256u)||(last&&last->hi)))return;
 P k=((P(*)(void))(b+0x1dcb3c))();U round=k?((U(*)(P,const char*))(b+0x1ddc9c))(k,"GameRound"):0;
 if(!round||round>R92_MAX||(last&&last->lo==round))return;
 U count=*(U*)(t->map+0x150);if(!count||count>49152u)return;
 U ports=0;P mapraw=*(P*)(c+0x3e0);
 for(U i=0;i<count;i++){
  P a=clean(((P(*)(P,int))(b+0x1b9948))(mapraw,(int)i));if(!a)continue;
  if(!valid_area(a,t->map,b))return;
  if(live_depot2928(a,3,t->map,b)){ports=1;break;}
 }
 U token=start(s);if(!token)return;
 finish(s,token,(r||put(s,0,1,count,2u|(ports?0:256u)))&&put(s,0,2,round,ports));
}
static int reserve_available(P b){const Receipt92*r=row(&store(b)->live,0,1),*last=row(&store(b)->live,0,2);return r&&(r->hi&256u)&&last&&!last->hi;}
static int complete(const ReceiptBank92*s,U uid){for(U f=1;f<=3;f++)if(!row(s,uid,f))return 0;return 1;}
/* History already records real move/attack/owner/death events before the
 * original operation. It also records a move-and-return and an owner-return.
 * Undo rolls that journal back only when the entire move is reversible. */
static U actions(const ReceiptBank92*s,U uid,const Turn2918*t){
 const Receipt92*r=receipts_lookup92(s,(ReceiptKey92){H92_DOMAIN,uid,t->owner,2});
 return r&&r->lo==t->seq?r->hi:0;
}
static int initialize(Receipts92*s,const Unit2918*u,const Turn2918*t,U stage){
 if(row(&s->live,u->uid,1))return complete(&s->live,u->uid);
 for(U f=2;f<=3;f++)if(row(&s->live,u->uid,f))return 0;
 if(s->live.count>R92_CAPACITY-RESERVE_ROWS2918-3u)return 0;
 U token=start(s);if(!token)return 0;
 return finish(s,token,put(s,u->uid,1,0,CARRY_VERSION2918|REALISM2918_SUPPLY_TURNS)&&
  put(s,u->uid,2,t->owner,0)&&put(s,u->uid,3,t->event,u->hp|periodic(u)|(stage*STAGE2918)));
}
static int before_begin_unit(const Unit2918*u,const Turn2918*t,P b){
 Receipts92*s=store(b);if(!initialize(s,u,t,0))return 0;
 const Receipt92*last=row(&s->live,u->uid,1),*pre=row(&s->live,u->uid,3);
 if(last->lo>=t->event||pre->lo==t->event)return 1;
 U token=start(s);if(!token)return 0;
 return finish(s,token,put(s,u->uid,2,t->owner,0)&&put(s,u->uid,3,t->event,u->hp|periodic(u)));
}
static int begin_unit(const Unit2918*u,const Turn2918*t,P b){
 Receipts92*s=store(b);if(!complete(&s->live,u->uid))return 1;
 const Receipt92*last=row(&s->live,u->uid,1),*pre=row(&s->live,u->uid,3),*birth=row(&s->live,u->uid,2);
 if(last->lo>=t->event||pre->lo!=t->event||pre->hi/STAGE2918!=0||birth->lo!=t->owner)return 1;
 U damage=(pre->hi&PERIODIC2918)|periodic(u);if(u->hp<(pre->hi&65535u))damage=PERIODIC2918;
 /* A conversion/revival inside stock begin is a partial turn for that UID. */
 U full=actions(&s->live,u->uid,t)&12u?0:t->event;
 U token=start(s);if(!token)return 0;
 return finish(s,token,put(s,u->uid,2,t->owner,full)&&put(s,u->uid,3,t->event,damage|STAGE2918));
}
static int before_end_unit(const Unit2918*u,const Turn2918*t,P b){
 Receipts92*s=store(b);if(!initialize(s,u,t,2))return 0;
 const Receipt92*last=row(&s->live,u->uid,1),*pre=row(&s->live,u->uid,3),*birth=row(&s->live,u->uid,2);
 if(last->lo>=t->event||(pre->lo==t->event&&pre->hi/STAGE2918>=2))return 1;
 U damage=periodic(u)|(pre->lo==t->event?(pre->hi&PERIODIC2918):0);
 int partial=birth->lo!=t->owner||birth->hi!=t->event;
 U token=start(s);if(!token)return 0;
 return finish(s,token,(!partial||put(s,u->uid,2,t->owner,0))&&put(s,u->uid,3,t->event,u->hp|damage|(2u*STAGE2918)));
}
static int end_unit(const Unit2918*u,const Turn2918*t,P b){
 Receipts92*s=store(b);if(!complete(&s->live,u->uid))return 1;
 const Receipt92*last=row(&s->live,u->uid,1),*pre=row(&s->live,u->uid,3),*birth=row(&s->live,u->uid,2);
 if(last->lo>=t->event||pre->lo!=t->event||pre->hi/STAGE2918!=2||birth->lo!=t->owner||!carry_valid(last->hi))return 1;
 U mask=actions(&s->live,u->uid,t);int full=birth->hi==t->event&&!(mask&12u);
 U carry=carry_value(last->hi),dry=last->hi&DRY2918,camp=(last->hi/32u)&3u,spent=last->hi/128u,loss=0;
 int morale=0;int rest=full&&!(mask&3u);U source=supplied(u,t,b);
 if(!full){camp=0;}
 else if(source){if(carry<REALISM2918_SUPPLY_TURNS)carry++;dry=0;camp=0;if(rest)morale=-5;}
 else if(rest){
  if(u->kind!=4){if(camp<2)camp++;if(camp==2){if(carry<REALISM2918_SUPPLY_TURNS)carry++;dry=0;morale=-5;}}
  else {camp=0;if(carry<REALISM2918_SUPPLY_TURNS&&spent<SHIP_RESERVE2922&&reserve_available(b)){carry++;spent++;dry=0;morale=-5;}}
  /* Stopping conserves rations. The first empty camp turn costs morale but
   * never HP; land foraging becomes productive only on the second turn. */
  if(!carry){B72P probe[2]={u->army,0};int ok=0;if(battle_lua92("EW6_RealismSupplyMorale2922",probe,2,&ok,b)==2922&&ok){morale=REALISM2918_MORALE_LOSS;dry=DRY2918;}}
 }
 else {
  camp=0;
  if(carry){carry--;dry=0;}
  else {
   B72P probe[2]={u->army,0};int ok=0;
   if(battle_lua92("EW6_RealismSupplyMorale2922",probe,2,&ok,b)==2922&&ok){
    morale=REALISM2918_MORALE_LOSS;
    if(dry&&!(pre->hi&PERIODIC2918)&&u->hp>=(pre->hi&65535u)){
     U floor=(u->max*REALISM2918_MIN_STRENGTH_PERCENT+99u)/100u;
     U amount=(u->max*REALISM2918_ATTRITION_PERCENT+99u)/100u;
     if(u->hp>floor)loss=amount<u->hp-floor?amount:u->hp-floor;
    }
    dry=DRY2918;
   }
  }
 }
 U token=start(s);if(!token)return 0;
 if(!finish(s,token,put(s,u->uid,1,t->event,CARRY_VERSION2918|carry|dry|(camp*32u)|(spent*128u))&&
    put(s,u->uid,3,t->event,(pre->hi&PERIODIC2918)|(3u*STAGE2918))))return 0;
 /* Scheduler depth prevents a save between the receipt and this stock setter.
  * It retains original HP observers, undo invalidation and display refresh. */
 if(morale){B72P args[2]={u->army,(B72P)(long)morale};int ok=0;undo_irreversible178(b,32);battle_lua92("EW6_RealismSupplyMorale2922",args,2,&ok,b);}
 if(loss)((void(*)(P,int))(b+0x1f63c4))(*(P*)(u->area+0x128),(int)loss);
 return 1;
}
/* Before/after stock turn pairs share an exact UID list. A stock-created
 * army has no complete-turn proof; it joins at the next before boundary.
 * Overflow falls back to the old complete scan, never drops existing units. */
#define REALISM_CACHE_CAP2922 1664u
typedef struct {P country,map;U event,step,count,overflow,scanned,cached;U ids[REALISM_CACHE_CAP2922];} SupplyCache2922;
_Static_assert(sizeof(SupplyCache2922)<=VISION2922_CACHE_OFFSET-0x1000,"supply cache/vision boundary");
static SupplyCache2922*scache(P b){return(void*)(b+JL_FACTION_RUNTIME2913+0x1000);}
__attribute__((used)) void realism2922_counters(P b,U*out){if(out){out[0]=scache(b)->scanned;out[1]=scache(b)->cached;}}
static void apply_unit(const Unit2918*u,const Turn2918*t,int step,P b){
 int ok=step==0?before_begin_unit(u,t,b):step==1?begin_unit(u,t,b):step==2?before_end_unit(u,t,b):end_unit(u,t,b);
 (void)ok;
}
static void scan(P c,U phase,int step,P b){
 c=clean(c);Turn2918 t;if(!ready(c,phase,&t,b))return;
 if(step==1&&!turns_begin_settling92(c,b))return;
 if(step==3&&!turns_settling92(c,b))return;
 if(step==0)port_rule(c,&t,b);
 SupplyCache2922*cache=scache(b);
 if((step==1||step==3)&&cache->country==c&&cache->map==t.map&&cache->event==t.event&&cache->step+1==(U)step&&!cache->overflow&&cache->count<=REALISM_CACHE_CAP2922){
  for(U i=0;i<cache->count;i++){Unit2918 u;cache->cached++;if(unit(entities_resolve_unit92(cache->ids[i],b),c,&t,&u,b)&&u.uid==cache->ids[i])apply_unit(&u,&t,step,b);}
  cache->step=(U)step;return;
 }
 cache->country=c;cache->map=t.map;cache->event=t.event;cache->step=(U)step;cache->count=cache->overflow=0;
 Receipts92*s=store(b);U count=s->live.count;if(count>R92_CAPACITY)return;
 for(U i=0;i<count;i++){
  cache->scanned++;Receipt92 r=s->live.rows[i];if(r.key.domain!=E92_UNIT_DOMAIN||r.key.subject||r.key.field!=2||r.hi!=1)continue;
  Unit2918 u;if(!unit(entities_resolve_unit92(r.key.entity,b),c,&t,&u,b)||u.uid!=r.key.entity)continue;
  if(cache->count<REALISM_CACHE_CAP2922)cache->ids[cache->count++]=u.uid;else cache->overflow=1;
  apply_unit(&u,&t,step,b);
 }
}
void realism2918_before_begin(P c,P b){scan(c,1,0,b);}
void realism2918_begin(P c,P b){scan(c,2,1,b);if(enabled(b)&&turns_begin_settling92(c,b))vision2918_observe_country(c,b);}
void realism2918_before_end(P c,P b){scan(c,3,2,b);}
void realism2918_end(P c,P b){scan(c,3,3,b);}
__attribute__((used)) int realism2918_supply(P a,P b){
 if(!enabled(b))return REALISM2918_SUPPLY_NOT_APPLICABLE;
 a=clean(a);Turn2918 t={0};t.map=ptr(world(b),0x288);Unit2918 u;
 if(!unit(a,ptr(a,0x28),&t,&u,b))return REALISM2918_SUPPLY_NOT_APPLICABLE;
 const Receipt92*r=row(&store(b)->live,u.uid,1);
 if(r)return carry_valid(r->hi)?(int)carry_value(r->hi):REALISM2918_SUPPLY_NOT_APPLICABLE;
 return store(b)->live.count>R92_CAPACITY-RESERVE_ROWS2918-3u?REALISM2918_SUPPLY_CAPACITY:REALISM2918_SUPPLY_NOT_APPLICABLE;
}
/* 1 home/coast,2 depot,3 land camp,4 finite ship reserve,5 ocean,6 wild. */
__attribute__((used)) int realism2918_status(P a,RealismSupply2922*out,P b){
 if(!out)return 0;*out=(RealismSupply2922){0};if(!enabled(b))return 0;
 a=clean(a);Turn2918 t={0};t.map=ptr(world(b),0x288);Unit2918 u;
 if(!unit(a,ptr(a,0x28),&t,&u,b))return 0;const Receipt92*r=row(&store(b)->live,u.uid,1);if(!r||!carry_valid(r->hi))return 0;
 t.owner=owner_key(u.country);t.seq=turns_native92(u.country,181,0,b);
 out->carry=carry_value(r->hi);out->camp=(r->hi/32u)&3u;out->dry=!!(r->hi&DRY2918);out->acted=!!(actions(&store(b)->live,u.uid,&t)&15u);
 out->source=supplied(&u,&t,b);
 if(!out->source){
  if(u.kind==4){out->reserve=reserve_available(b)&&r->hi/128u<SHIP_RESERVE2922?SHIP_RESERVE2922-r->hi/128u:0;out->source=out->reserve?4:5;}
  else out->source=out->camp?3:6;
 }
 return 1;
}
static const Receipt92 *turn(const ReceiptBank92*s,U owner){return owner&&owner<=1048576u?receipts_lookup92(s,(ReceiptKey92){T92_DOMAIN,owner,0,1}):0;}
int realism2918_valid_bank(const ReceiptBank92*s){
 if(!s||s->count>R92_CAPACITY||!vision2918_valid_bank(s))return 0;U mode=0;
 for(U i=0;i<s->count;i++)if(s->rows[i].key.domain==DIFFICULTY2918_DOMAIN&&s->rows[i].lo==3&&s->rows[i].hi==DIFFICULTY2918_SCHEMA)mode++;
 for(U i=0;i<s->count;i++){
  const Receipt92*r=s->rows+i;if(r->key.domain!=REALISM2918_DOMAIN)continue;U uid=r->key.entity;
  if(!uid){
   const Receipt92*rule=row(s,0,1),*scan=row(s,0,2);
   if(mode!=1||r->key.subject||(r->key.field!=1&&r->key.field!=2)||!rule||!scan||!rule->lo||rule->lo>49152u||(rule->hi!=2u&&rule->hi!=258u)||!scan->lo||scan->lo>R92_MAX||scan->hi>1u||(!(rule->hi&256u)&&!scan->hi))return 0;
   continue;
  }
  if(mode!=1||r->key.subject||r->key.field<1||r->key.field>3||receipts_lookup92(s,r->key)!=r||!complete(s,uid))return 0;
  const Receipt92*id=receipts_lookup92(s,(ReceiptKey92){E92_UNIT_DOMAIN,uid,0,2});
  const Receipt92*last=row(s,uid,1),*birth=row(s,uid,2),*pre=row(s,uid,3),*bt=turn(s,birth->lo);
  U stage=pre->hi/STAGE2918;
  if(last->hi/128u&&(!row(s,0,1)||!(row(s,0,1)->hi&256u)))return 0;
  if(!id||id->hi!=1||!bt||!carry_valid(last->hi)||
     !pre->lo||pre->lo>s->nextEvent||pre->lo>bt->hi||birth->hi>pre->lo||last->lo>pre->lo||
     (stage!=1&&stage!=3)||(pre->hi&65535u)||
     (stage==3?last->lo!=pre->lo:last->lo>=pre->lo))return 0;
 }
 return 1;
}
