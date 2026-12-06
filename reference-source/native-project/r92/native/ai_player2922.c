/* Optional, finite conquest opponent. Persistent limits use the existing
 * world receipt bank. No HQ inventory, global General row or game RNG writes.
 * Anonymous officers are original battle-owned General objects; preparation
 * costs below are this opt-in rule, not an invented original engine fee. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "ai_player2922.h"
#include "ai_tactics2922.h"
#include "ai_trade2922.h"
#include "ai_policy2922.h"
#include "opponent2922.h"
#include "entities92.h"
#include "turns92.h"
#include "history92.h"
#include "battle72.h"
#include "realism2918.h"
#include "vision2918.h"
#include "undo178.h"
typedef R92P P;typedef R92U U;
#define MAGIC 0x41323922u
#define WORLD_SEATS 12u
#define COUNTRY_SEATS 3u
#define MEDICINE_STOCK 6u
#define RESERVE_ROWS 16384u
#define COUNTRY_KEY 1u
#define UNIT_KEY 2u
#define MEDICAL_KEY 3u
typedef struct {U magic,busy,fault;P planner,actor,anchor;U retreat,appointments,failures,medical;
 P cardCountry,cardManager,cardWorld;U cardId,cardTarget,cardStock,cardSeq,cardPeriod;
 P retreatFrom,retreatMap;int retreatDistance;
} Runtime;
typedef struct {P army,area,country,cfg,general;U uid,kind,hp,max;} Unit;
typedef struct {U count,rank,title,skill;} Peak;
typedef struct {P def,rank,title,skills[8];U gid,count,rankLv,titleLv,skillLv,cost[3];} Appointment;
_Static_assert(sizeof(Runtime)<=0x800,"opponent runtime precedes intrinsic AI state");
extern int can_upgrade29(void*);
extern void actions_notify_resource92(P,U,U,P);
extern void crownless_trace161(unsigned,unsigned,unsigned);
static P clean(P p){return p&0x00fffffffffffffful;}
static P raw(P p,U o){return p?*(P*)(clean(p)+o):0;}
static P ptr(P p,U o){return clean(raw(p,o));}
static U val(P p,U o){return p?*(U*)(clean(p)+o):0;}
static int valid(P p){p=clean(p);return p>=65536ul&&!(p&7ul);}
static U min(U a,U b){return a<b?a:b;}
static U max(U a,U b){return a>b?a:b;}
static Runtime*rt(P b){Runtime*r=(void*)(b+JL_AI_PLAYER2922);if(r->magic!=MAGIC)*r=(Runtime){.magic=MAGIC};return r;}
static Receipts92*store(P b){return(void*)(b+JL_RECEIPTS92);}
static const Receipt92*row(const ReceiptBank92*s,U entity,U kind,U f){return receipts_lookup92(s,(ReceiptKey92){AI_PLAYER2922_DOMAIN,entity,kind,f});}
static int put(Receipts92*s,U entity,U kind,U f,U lo,U hi){return receipts_command92(s,AI_PLAYER2922_DOMAIN,162,f)==1&&receipts_command92(s,entity,163,kind)==1&&receipts_command92(s,lo,166,hi)==1;}
static U start(Receipts92*s){return(U)receipts_command92(s,s->live.revision,161,0);}
static int finish(Receipts92*s,U token,int ok){if(ok&&receipts_command92(s,token,168,0)==1)return 1;receipts_command92(s,token,169,0);return 0;}
static U owner(P c){return valid(c)&&val(c,0)<1048576u?val(c,0)+1:0;}
static P game(P b){return((P(*)(void))(b+0x1dcb3c))();}
static P player(P b){P k=game(b),m=k?((P(*)(P,const char*))(b+0x1dd674))(k,"Country"):0;return m?((P(*)(P))(b+0x1b7578))(m):0;}
#include "ai_historical2925.inc"
static int current_relation2925(P a,P other,P b){
 if(!owner(a)||!owner(other)||clean(a)==clean(other))return -1;
 B72P args[2]={a,other};int ok=0;
 int relation=battle_readonly105("EW6_CrownlessRelation136",args,2,&ok,b);
 return ok&&relation>=0&&relation<=2?relation:-1;
}
static int hostile(P a,P other,P b){return current_relation2925(a,other,b)==2;}
/* A synchronous read-only decision sees unchanged relations. Cache only
 * successful queries in this stack frame; no turn/frame cache, no stale
 * treaty result and no extra RNG/state write. Overflow retains the original
 * query. This removes repeated Lua calls for the same six-neighbour foes. */
typedef struct {P actor,other[64];U hostile[64],count;} Relations2923;
static int hostile_cached2923(P a,P other,Relations2923*r,P b){
 P ca=clean(a),co=clean(other);
 if(!r)return hostile(a,other,b);
 if(!owner(a)||!owner(other)||ca==co)return 0;
 if(r->actor&&r->actor!=ca)return hostile(a,other,b);
 r->actor=ca;
 for(U i=0;i<r->count;i++)if(r->other[i]==co)return r->hostile[i];
 B72P args[2]={a,other};int ok=0;
 int relation=battle_readonly105("EW6_CrownlessRelation136",args,2,&ok,b);
 int yes=ok&&relation==2;
 if(ok&&r->count<64){U i=r->count++;r->other[i]=co;r->hostile[i]=(U)yes;}
 return yes;
}
static int unit(P a,P c,Unit*u,P b){
 a=clean(a);c=clean(c);if(!valid(a)||!owner(c)||ptr(a,0x28)!=c||entities_native92(a,214,0,b)!=1)return 0;
 P area=ptr(a,0xd0),cfg=ptr(a,8),map=ptr(c,0x3e0);
 if(!valid(area)||!valid(cfg)||!valid(map)||ptr(area,0x1d0)!=map||ptr(area,0x128)!=a)return 0;
 U hp=val(a,0x44),cap=val(a,0x48),kind=val(cfg,0x60);
 if(!hp||hp>cap||cap>65535u||(kind!=1&&kind!=2&&kind!=3&&kind!=4&&kind!=7))return 0;
 U uid=(U)entities_native92(a,210,0,b);if(!uid)return 0;
 *u=(Unit){raw(area,0x128),area,raw(a,0x28),raw(a,8),raw(a,0x30),uid,kind,hp,cap};return 1;
}
static int known_general(const Unit*u,Peak*p){
 P g=clean(u->general);if(!valid(g))return 0;
 P def=ptr(g,0x78),rank=ptr(g,0x80),title=ptr(g,0x88);
 if(ptr(g,0xd0)!=clean(u->army)||!valid(def)||!valid(rank)||!valid(title))return 0;
 U r=val(rank,0),t=val(title,0);if(!r||r>16||!t||t>40)return 0;
 if(p){p->count++;p->rank=max(p->rank,r);p->title=max(p->title,t);
  P first=ptr(g,0xb0),last=ptr(g,0xb8),cap=ptr(g,0xc0);
  if(first&&last>=first&&cap>=last&&!(first&7)&&!(last&7)&&last-first<=64){
   for(P at=first;at<last;at+=8){P sk=ptr(at,0);if(!valid(sk))continue;U lv=val(sk,0x28);if(lv>=1&&lv<=5)p->skill=max(p->skill,lv);}
  }
 }return 1;
}
static int medical_place(const Unit*u,P b){
 if(realism2918_enabled(b)&&realism2918_supply(u->army,b)<1)return 0;
 if(ptr(u->area,0x120)==clean(u->country))return 1;
 for(U i=0;i<7;i++){
  P area=i?ptr(u->area,0x20+(i-1)*8):u->area,building=ptr(area,0xe8),cfg=ptr(building,8),body=ptr(building,0xd8);
  if(!valid(cfg)||!valid(body)||!val(body,0x44))continue;
  U type=val(cfg,4);if(type!=3&&type!=9&&(type<6||type>8))continue;
  P depot=raw(area,0x120);if(clean(depot)==clean(u->country))return 1;
  if(owner(depot)){B72P args[2]={depot,u->country};int ok=0;
   if(battle_readonly105("EW6_CrownlessRelation136",args,2,&ok,b)==1&&ok)return 1;}
 }
 return 0;
}
/* Same exact registered-unit population as original growth. Never replace
 * it by Country+50: that is territory and omits expeditionary armies. */
static U cards_demand2922(const Unit*u,Relations2923*relations,P b);
static int scan(P c,P p,Peak*peak,U*core,Unit*chosen,Unit*patient,U*cardDemand,
                U era,U polity,int peaceful,U*gid,P b){
 HistoricalUsed2925 unavailable={0};
 Receipts92*s=store(b);Relations2923 relations={0};U count=s->live.count,best=0,medical_score=0,used=0,scores[4]={0};Unit candidates[4]={0};if(count>R92_CAPACITY)return 0;
 const Receipt92 *unitRun=entities_unit_scan_run92(b);
 for(U i=0;i<count;i++){
  Receipt92 r=s->live.rows[i];
  if(r.key.domain==AI_PLAYER2922_DOMAIN&&r.key.subject==UNIT_KEY&&r.key.field==1&&!ai_player2922_is_general(r.hi)){
   const Receipt92*commit=row(&s->live,r.key.entity,UNIT_KEY,2);
   if(commit&&commit->hi==1)historical_mark2925(&unavailable,r.hi);
  }
  if(r.key.domain!=E92_UNIT_DOMAIN||r.key.subject||r.key.field!=2||r.hi!=1)continue;
  P a=entities_resolve_live_unit_row92(unitRun,s->live.rows+i,b),own=ptr(a,0x28);Unit u;
  P general=ptr(a,0x30);
  if(valid(general)&&ptr(general,0xd0)==clean(a))
   historical_mark2925(&unavailable,val(ptr(general,0x78),0));
  if(own==clean(p)&&unit(a,p,&u,b)){known_general(&u,peak);continue;}
  if(own!=clean(c)||!unit(a,c,&u,b))continue;
  if(!peaceful)*cardDemand|=cards_demand2922(&u,&relations,b);
  const Receipt92*medical=row(&s->live,u.uid,MEDICAL_KEY,1);
  if(u.hp*100/u.max<=60&&(!medical||medical->lo<2)&&medical_place(&u,b)){
   U score=(100-u.hp*100/u.max)+(known_general(&u,0)?100u:0u);
   if(!patient->uid||score>medical_score||(score==medical_score&&u.uid<patient->uid)){*patient=u;medical_score=score;}
  }
  if(known_general(&u,0)){(*core)++;U gid=val(ptr(u.general,0x78),0);if(ai_player2922_is_general(gid))used|=1u<<(gid-AI_PLAYER2922_FIRST_GENERAL);continue;}
  if(u.general||row(&s->live,u.uid,UNIT_KEY,1)||u.hp*100/u.max<40||val(a,0xb4)||((int)val(a,0xc4))>=0)continue;
  U near=0;
  for(U d=0;d<6;d++){
   P area=ptr(u.area,0x20+d*8),other=ptr(area,0x128);
   if(other&&val(other,0x44)&&hostile_cached2923(c,raw(other,0x28),&relations,b)&&
      (!realism2918_enabled(b)||vision2918_visible(c,area,b)))near++;
  }
  /* At peace train a garrison only on its own intact city; a frontier
   * already at war with a third country remains eligible independently. */
  if(!near){
   if(!peaceful||ptr(u.area,0x120)!=clean(c))continue;
   P building=ptr(u.area,0xe8),def=ptr(building,8),body=ptr(building,0xd8);
   U type=val(def,4);
   if(!valid(body)||!val(body,0x44)||(type!=9&&(type<6||type>8)))continue;
  }
  U score=near*1000u+min(u.max,1000u)+u.hp*100/u.max;
  U role=(u.kind==7?3:u.kind)-1;
  if(!candidates[role].uid||score>scores[role]||(score==scores[role]&&u.uid<candidates[role].uid)){candidates[role]=u;scores[role]=score;}
 }
 int historical=0;
 for(U role=0;role<4;role++){
  if(!candidates[role].uid)continue;
  U local=historical_candidate2925(&unavailable,era,polity,role+1);
  if(!local&&(used&(1u<<role)))continue;
  if(historical&&!local)continue;
  if(!chosen->uid||(!historical&&local)||scores[role]>best||
     (scores[role]==best&&candidates[role].uid<chosen->uid)){
   *chosen=candidates[role];best=scores[role];*gid=local?local:AI_PLAYER2922_FIRST_GENERAL+role;
   historical=local!=0;
  }
 }
 return 1;
}
static U balance(P c,U index){return val(c,0x70+index*4)^0x7ead3u;}
static int prepare(const Unit*u,const Peak*p,U gid,Appointment*a,P b){
 U role=u->kind==7?3:u->kind;
 P k=game(b),db=raw(k,0x168);if(!valid(db)||role<1||role>4)return 0;
 P def=((P(*)(P,U))(b+0x19c590))(db,gid);if(!valid(def)||val(def,0)!=gid)return 0;
 U rank=min(p->rank,16),title=min(p->title,min(val(def,0x78),40)),skill=min(p->skill,5);
 if(!rank||!title)return 0;if(!skill)skill=1;
 P rr=((P(*)(P,U))(b+0x19c7e4))(db,rank),tt=((P(*)(P,U))(b+0x1a0d24))(db,title);
 if(!valid(rr)||!valid(tt)||val(rr,0)!=rank||val(tt,0)!=title)return 0;
 P first=ptr(def,0x88),last=ptr(def,0x90),cap=ptr(def,0x98);
 if(!valid(first)||last<=first||cap<last||(last-first)%8||last-first>64||
    (ai_player2922_is_general(gid)&&last-first!=24))return 0;
 *a=(Appointment){.def=def,.rank=rr,.title=tt,.gid=gid,.count=(U)((last-first)/8),.rankLv=rank,.titleLv=title,.skillLv=skill,
                  .cost={80+8*rank+2*title,15+2*rank,0}};
 for(U i=0;i<a->count;i++){
  P sk=raw(first,8*i);if(!valid(sk)||!val(sk,0)||!val(sk,0x28)||val(sk,0x28)>5)return 0;
  for(U guard=0;guard<8&&val(sk,0x28)<skill;guard++){
   if(!can_upgrade29((void*)sk))break;
   P next=raw(sk,0x68);if(!valid(next)||val(next,0x28)<=val(sk,0x28)||val(next,0x28)>skill)break;
   sk=next;
  }
  a->skills[i]=sk;
 }
 return 1;
}
static void debit(P c,const U costs[3],const U balances[3],P b){
 for(U i=0;i<3;i++)if(costs[i]){
  U encoded=(balances[i]-costs[i])^0x7ead3u;
  ((void(*)(P,U,U))(b+0x1f13088))(c,0x70+i*4,encoded);
  *(U*)(clean(c)+0x70+i*4)=encoded;
 }
 for(U i=0;i<3;i++)if(costs[i])actions_notify_resource92(c,i,balances[i]-costs[i],b);
}
static int appointment(const Unit*u,const Peak*p,U own,U seq,U era,U polity,U gid,P b){
 Receipts92*s=store(b);Runtime*r=rt(b);Appointment a;U balances[3];
 int historical=!ai_player2922_is_general(gid);
 if((historical&&!historical_valid2925(era,polity,gid))||!prepare(u,p,gid,&a,b))return 0;
 for(U i=0;i<3;i++){balances[i]=balance(u->country,i);if(balances[i]>R92_MAX||balances[i]<a.cost[i])return 0;}
 const Receipt92*global=row(&s->live,0,0,1),*country=row(&s->live,own,COUNTRY_KEY,1);
 const Receipt92*initial=row(&s->live,own,COUNTRY_KEY,2);
 if(!global||!country||!initial||global->hi>=min(WORLD_SEATS,global->lo*2)||country->hi+initial->lo>=min(COUNTRY_SEATS,global->lo))return 0;
 if(s->live.count>R92_CAPACITY-RESERVE_ROWS-5||row(&s->live,u->uid,UNIT_KEY,1))return 0;
 if(s->live.revision>R92_MAX-64||s->tokenSequence>R92_MAX-64)return 0;
 U peakCount=global->lo,worldUsed=global->hi,countryUsed=country->hi;
 U token=start(s);if(!token)return 0;
 int ok=put(s,u->uid,UNIT_KEY,1,own,a.gid)&&put(s,u->uid,UNIT_KEY,2,seq,0)&&
        put(s,u->uid,UNIT_KEY,3,a.rankLv,a.titleLv)&&put(s,u->uid,UNIT_KEY,4,a.skillLv,AI_PLAYER2922_SCHEMA)&&
        (!historical||put(s,u->uid,UNIT_KEY,5,era,polity));
 if(!finish(s,token,ok))return 0;
 /* A durable attempt never loops on this UID after reload or transfer.
  * Slots and currency are consumed only by a successful construction. */
 U movement=val(u->army,0x4c),hp=val(u->army,0x44),maximum=val(u->army,0x48);
 undo_irreversible178(b,32);
 ((void(*)(P,U,U,U))(b+0x1f61b4))(u->army,a.gid,a.rankLv,a.titleLv);
 P g=raw(u->army,0x30),vec=ptr(g,0xb0),end=ptr(g,0xb8),cap=ptr(g,0xc0);
 ok=valid(g)&&ptr(g,0xc8)==0&&ptr(g,0xd0)==clean(u->army)&&ptr(g,0x78)==clean(a.def)&&
    ptr(g,0x80)==clean(a.rank)&&ptr(g,0x88)==clean(a.title)&&valid(vec)&&end>=vec+a.count*8&&end-vec<=256&&(end-vec)%8==0&&cap>=end&&
    ptr(u->army,0x28)==clean(u->country)&&ptr(u->army,0xd0)==u->area&&ptr(u->area,0x128)==clean(u->army);
 for(U i=0;i<3&&ok;i++)if(balance(u->country,i)!=balances[i])ok=0;
 if(ok){
  const Receipt92*nowGlobal=row(&s->live,0,0,1),*nowCountry=row(&s->live,own,COUNTRY_KEY,1);
  ok=nowGlobal&&nowCountry&&nowGlobal->lo==peakCount&&nowGlobal->hi==worldUsed&&nowCountry->lo==seq&&nowCountry->hi==countryUsed;
  if(ok){token=start(s);ok=token&&finish(s,token,put(s,0,0,1,peakCount,worldUsed+1)&&put(s,own,COUNTRY_KEY,1,seq,countryUsed+1)&&put(s,u->uid,UNIT_KEY,2,seq,1));}
 }
 if(!ok){
  /* The precondition was an empty slot. Remove only this newly created
   * independent General through the original destructor/identity hooks. */
  if(g){
   if(!valid(g)||ptr(g,0xc8)||ptr(g,0xd0)!=clean(u->army)){r->fault=1;return 0;}
   ((void(*)(P,U,U,U))(b+0x1f61b4))(u->army,0,0,0);
  }
  if(raw(u->army,0x30)){r->fault=1;return 0;}
  *(U*)(clean(u->army)+0x4c)=movement;*(U*)(clean(u->army)+0x44)=hp;*(U*)(clean(u->army)+0x48)=maximum;
  r->failures++;crownless_trace161(23,2,u->uid);return 0;
 }
 for(U i=0;i<a.count;i++)*(P*)(vec+i*8)=a.skills[i];
 debit(u->country,a.cost,balances,b);
 ((void(*)(P))(b+0x1f4f04))(u->army);((void(*)(P))(b+0x1959ec))(u->army);
 r->appointments++;crownless_trace161(23,1,u->uid);return 1;
}
static int medical(const Unit*selected,U own,P b){
 Runtime*r=rt(b);Receipts92*s=store(b);Unit u;
 if(!unit(selected->army,selected->country,&u,b)||u.uid!=selected->uid||u.hp*100/u.max>60||!medical_place(&u,b))return 0;
 const Receipt92*c=row(&s->live,own,COUNTRY_KEY,2),*m=row(&s->live,u.uid,MEDICAL_KEY,1);
 if(!c||c->hi>=MEDICINE_STOCK||(m&&m->lo>=2)||s->live.count>R92_CAPACITY-RESERVE_ROWS-1)return 0;
 U costs[3]={30,5,0},balances[3];
 for(U i=0;i<3;i++){balances[i]=balance(u.country,i);if(balances[i]>R92_MAX||balances[i]<costs[i])return 0;}
 /* This original method traverses Army+18's already-owned strength display
  * thresholds after applying HP. Decline malformed objects before mutating. */
 P levels=ptr(u.army,0x18),first=ptr(levels,0),last=ptr(levels,8);
 if(!valid(levels)||last<first||(last-first)%16||last-first>4096||(!first&&last))return 0;
 /* The country sequence was already marked by country_begin: even a
  * failed attempt cannot loop this turn. Allocate an empty UID stock row
  * before calling out; zero means no package has actually been consumed. */
 if(s->live.revision>R92_MAX-64||s->tokenSequence>R92_MAX-64)return 0;
 U used=m?m->lo:0,consumed=c->hi,initial=c->lo;
 if(!m){U token=start(s);if(!token||!finish(s,token,put(s,u.uid,MEDICAL_KEY,1,0,AI_PLAYER2922_SCHEMA)))return 0;}
 undo_irreversible178(b,33);
 ((int(*)(P,int))(b+0x1f65a4))(u.army,20);
 U after=val(u.army,0x44);
 if(after<=u.hp){r->failures++;crownless_trace161(23,4,u.uid);return 0;}
 /* The original HP method has no resource writer or reentrant scheduler.
  * Verify that contract before publishing the independent preparation fee. */
 for(U i=0;i<3;i++)if(balance(u.country,i)!=balances[i]){r->fault=1;return 0;}
 /* Both rows now exist. This bounded update cannot fail for lack of row
  * capacity; unexpected callback/ledger corruption blocks saving instead
  * of persisting an uncharged recovery. No old archive is overwritten. */
 U token=start(s);
 if(!token||!finish(s,token,put(s,own,COUNTRY_KEY,2,initial,consumed+1)&&put(s,u.uid,MEDICAL_KEY,1,used+1,AI_PLAYER2922_SCHEMA))){r->fault=1;return 0;}
 debit(u.country,costs,balances,b);r->medical++;crownless_trace161(23,3,u.uid);return 1;
}
#include "ai_cards2922.inc"
void ai_player2922_clear(P b){*(Runtime*)(b+JL_AI_PLAYER2922)=(Runtime){.magic=MAGIC};ai_tactics2922_clear(b);}
int ai_player2922_save_allowed(P b){Runtime*r=rt(b);cards_cleanup2922(b);return !r->busy&&!r->fault&&ai_tactics2922_save_allowed(b)&&ai_player2922_valid_bank(&store(b)->live);}
void ai_player2922_country_begin(P c,P b){
 Runtime*r=rt(b);Receipts92*s=store(b);
 /* Keep the caller's raw Country for original card/army ABI calls. */
 if(r->busy||r->fault||!opponent2922_enabled(b)||!owner(c)||!*(unsigned char*)(clean(c)+0x138)||
    !turns_begin_settling92(c,b)||s->loading||s->activeToken||!history_ready92(b)||undo_in_progress178(b))return;
 P p=player(b);if(!owner(p)||clean(p)==clean(c)||!valid(ptr(c,0x3e0))||ptr(p,0x3e0)!=ptr(c,0x3e0))return;
 int relationship=current_relation2925(c,p,b);
 if(relationship<0)return;
 int peaceful=relationship!=2;
 U own=owner(c),seq=(U)turns_native92(c,181,0,b);if(!seq)return;
 if(peaceful&&(seq+own)%3u)return;
 U era=historical_era2925(c,b),polity=val(ptr(c,8),0),gid=0;
 const Receipt92*previous=row(&s->live,own,COUNTRY_KEY,1);if(previous&&previous->lo>=seq)return;
 Peak observed={0};U core=0,cardDemand=0;Unit chosen={0},patient={0};
 if(!scan(c,p,&observed,&core,&chosen,&patient,&cardDemand,era,polity,peaceful,&gid,b))return;
 const Receipt92*g1=row(&s->live,0,0,1),*g2=row(&s->live,0,0,2),*g3=row(&s->live,0,0,3);
 Peak peak={max(g1?g1->lo:0,min(observed.count,6)),max(g2?g2->lo:0,observed.rank),
            max(g2?g2->hi:0,observed.title),max(g3?g3->lo:0,observed.count?max(1,observed.skill):0)};
 const Receipt92*initial=row(&s->live,own,COUNTRY_KEY,2);
 if(s->live.count>R92_CAPACITY-RESERVE_ROWS-7)return;
 U token=start(s);if(!token)return;
 int ok=put(s,0,0,1,peak.count,g1?g1->hi:0)&&put(s,0,0,2,peak.rank,peak.title)&&put(s,0,0,3,peak.skill,AI_PLAYER2922_SCHEMA)&&
        put(s,own,COUNTRY_KEY,1,seq,previous?previous->hi:0)&&
        put(s,own,COUNTRY_KEY,2,initial?initial->lo:min(core,COUNTRY_SEATS),initial?initial->hi:0)&&
        put(s,own,COUNTRY_KEY,3,MEDICINE_STOCK,AI_PLAYER2922_SCHEMA);
 if(!finish(s,token,ok))return;
 r->busy=1;
 if(chosen.uid&&peak.count&&core<min(COUNTRY_SEATS,peak.count))appointment(&chosen,&peak,own,seq,era,polity,gid,b);
 if(patient.uid&&!r->fault)medical(&patient,own,b);
 if(cardDemand&&!r->fault)cards_develop2922(c,cardDemand,b);
 r->busy=0;
}
/* Foreign domains are preserved. Old/unmarked worlds have no rows here. */
int ai_player2922_valid_bank(const ReceiptBank92*s){
 HistoricalUsed2925 appointed={0};
 if(!s||s->count>R92_CAPACITY||!cards_valid2922(s)||!ai_tactics2922_valid_bank(s)||!ai_trade2922_valid_bank(s)||!ai_policy2922_valid_bank(s))return 0;U found=0,attempts=0,ownsum=0,medsum=0,medunits=0;int optin=0;
 const Receipt92*g1=row(s,0,0,1),*g2=row(s,0,0,2),*g3=row(s,0,0,3);
 for(U i=0;i<s->count;i++){
  const Receipt92*q=s->rows+i;
  if(q->key.domain==OPPONENT2922_DOMAIN&&q->lo==1&&q->hi==OPPONENT2922_SCHEMA&&q->key.entity==2)optin++;
  if(q->key.domain!=AI_PLAYER2922_DOMAIN)continue;found++;
  if(receipts_lookup92(s,q->key)!=q)return 0;
  U e=q->key.entity,k=q->key.subject,f=q->key.field;
  if(!e&&!k){
   if(f==1){if(q->lo>6||q->hi>min(WORLD_SEATS,q->lo*2))return 0;}
   else if(f==2){if(q->lo>16||q->hi>40||(!q->lo!=!q->hi))return 0;}
   else if(f==3){if(q->lo>5||q->hi!=AI_PLAYER2922_SCHEMA)return 0;}else return 0;
  }else if(e&&k==COUNTRY_KEY){
   const Receipt92*a=row(s,e,k,1),*v=row(s,e,k,2),*z=row(s,e,k,3);
   if(e>1048576u||!a||!v||!z||!a->lo||a->lo>turns_value92(s,e,181)||a->hi>COUNTRY_SEATS||v->lo>COUNTRY_SEATS||v->hi>MEDICINE_STOCK||z->lo!=MEDICINE_STOCK||z->hi!=AI_PLAYER2922_SCHEMA)return 0;
   if(f<1||f>3||a->hi+v->lo>COUNTRY_SEATS)return 0;if(f==1){ownsum+=a->hi;medsum+=v->hi;}
  }else if(e&&k==UNIT_KEY){
   const Receipt92*a=row(s,e,k,1),*v=row(s,e,k,2),*z=row(s,e,k,3),*sk=row(s,e,k,4);
   const Receipt92*id=receipts_lookup92(s,(ReceiptKey92){E92_UNIT_DOMAIN,e,0,2});
   const Receipt92*country=row(s,e,k,5);
   if(!a||!v||!z||!sk||!id||id->hi!=1||!a->lo||a->lo>1048576u||
      !v->lo||v->lo>turns_value92(s,a->lo,181)||v->hi>1||!z->lo||z->lo>16||!z->hi||z->hi>40||!sk->lo||sk->lo>5||sk->hi!=AI_PLAYER2922_SCHEMA)return 0;
   if(ai_player2922_is_general(a->hi)){if(country||f<1||f>4)return 0;}
   else if(!country||f<1||f>5||!historical_valid2925(country->lo,country->hi,a->hi))return 0;
   if(!row(s,a->lo,COUNTRY_KEY,1))return 0;
   if(f==1){
    attempts+=v->hi;
    if(country&&v->hi&&!historical_mark2925(&appointed,a->hi))return 0;
   }
  }else if(e&&k==MEDICAL_KEY){
   const Receipt92*id=receipts_lookup92(s,(ReceiptKey92){E92_UNIT_DOMAIN,e,0,2});
   if(f!=1||!id||id->hi!=1||q->lo>2||q->hi!=AI_PLAYER2922_SCHEMA)return 0;
   medunits+=q->lo;
  }else return 0;
 }
 return !found||(optin==1&&g1&&g2&&g3&&g1->hi==attempts&&ownsum==attempts&&medsum==medunits&&(!g1->lo||g2->lo)&&(!g1->lo||g3->lo));
}
int ai_player2922_plan_begin(P planner,P source,P b){
 Runtime*r=rt(b);r->planner=r->actor=r->anchor=0;r->retreat=0;r->retreatFrom=r->retreatMap=0;
 if(r->busy||r->fault||!opponent2922_enabled(b)||!valid(planner)||!valid(source))return 0;
 source=clean(source);
 P a=ptr(source,0x128),c=raw(a,0x28);Unit u;
 if(!valid(c)||!*(unsigned char*)(clean(c)+0x138)||!unit(a,c,&u,b)||val(a,0xb4)||((int)val(a,0xc4))>=0||!hostile(c,player(b),b))return 0;
 r->planner=planner;r->actor=clean(a);
 int supply=realism2918_supply(a,b);r->retreat=u.hp*100/u.max<=45||(realism2918_enabled(b)&&supply==0);
 if(!r->retreat)return 1;
 P nodes[127]={source},seen[256]={0};unsigned char depth[127]={0};U count=1;
 seen[((source>>4)^(source>>12))&255]=source;
 for(U i=0;i<count;i++){
  P area=nodes[i],building=ptr(area,0xe8),cfg=ptr(building,8),body=ptr(building,0xd8);
  U type=valid(cfg)?val(cfg,4):0;
  int depot=u.kind==4?type==3:(type==3||type==9||(type>=6&&type<=8));
  if(depot&&valid(body)&&val(body,0x44)&&ptr(area,0x120)==clean(c)&&
     (!realism2918_enabled(b)||vision2918_visible(c,area,b))){r->anchor=area;break;}
  if(depth[i]>=6)continue;
  for(U d=0;d<6;d++){
   P next=ptr(area,0x20+d*8);if(!valid(next)||ptr(next,0x1d0)!=ptr(source,0x1d0)||!*(unsigned char*)(next+0x14))continue;
   U slot=(U)((next>>4)^(next>>12))&255,n=0;
   while(seen[slot]&&seen[slot]!=next&&n++<256)slot=(slot+1)&255;
   if(n>=256)return 1;
   if(!seen[slot]){if(count>=127)return 1;seen[slot]=next;nodes[count]=next;depth[count]=(unsigned char)(depth[i]+1);count++;}
  }
 }
 return 1;
}
void ai_player2922_plan_end(P b){Runtime*r=rt(b);r->planner=r->actor=r->anchor=0;r->retreat=0;r->retreatFrom=r->retreatMap=0;}
int ai_player2922_retreat_score(P planner,P from,P to,int original,P b){
 Runtime*r=rt(b);if(r->planner!=planner||!r->retreat||!r->anchor||r->actor!=ptr(from,0x128)||original<=-1000||ptr(to,0x128))return original;
 P map=raw(planner,0x80);if(!map||ptr(to,0x1d0)!=clean(map))return original;
 /* The source-to-depot distance is invariant inside this read-only plan.
  * Retain neither it nor its pointers at either decision boundary. */
 if(r->retreatFrom!=clean(from)||r->retreatMap!=clean(map)){
  r->retreatDistance=((int(*)(P,int,int))(b+0x1bc1bc))(map,(int)val(from,8),(int)val(r->anchor,8));
  r->retreatFrom=clean(from);r->retreatMap=clean(map);
 }
 int before=r->retreatDistance;
 if(before<0)return original;
 int after=((int(*)(P,int,int))(b+0x1bc1bc))(map,(int)val(to,8),(int)val(r->anchor,8));
 if(before<0||after<0)return original;
 int change=(before-after)*8;if(change>32)change=32;if(change<-16)change=-16;
 long result=(long)original+change;return result>1000000000?1000000000:result<-1000000000?-1000000000:(int)result;
}
