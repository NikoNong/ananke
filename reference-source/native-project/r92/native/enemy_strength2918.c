/* First published legal enemy-formation rules. Targets are captured once per
 * battle Unit UID, not multiplied per turn/load or indexed by global general.
 * Runtime values always point to original configuration rows used by the UI
 * and combat consumers. No damage multiplier, free resources or HQ mutation. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "enemy_strength2918.h"
#include "difficulty2918.h"
#include "entities92.h"
#include "battle72.h"
#include "ai_player2922.h"
typedef R92P P;typedef R92U U;
extern int can_upgrade29(void*);
#define ROWS 7u
#define RESERVE 16384u
typedef struct {U general,rank,title,army,level,skills[8];} Target;
typedef struct {P a,g,c,area,cfg,game,db,rank,title,level,vec;U uid,count;P skills[8];} Live;
static P clean(P p){return p&0x00fffffffffffffful;}
/* Canonical addresses are only for our validation and identity comparisons.
 * The engine's intrusive-list sentinels compare full pointers: passing a
 * stripped Android heap pointer as `this` makes an empty list look nonempty.
 * Keep the engine's original tag on calls and on pointers written back. */
static P raw(P p,U o){return p?*(P*)(clean(p)+o):0;}
static P ptr(P p,U o){return clean(raw(p,o));}
static int valid(P p){p=clean(p);return p>=65536ul&&!(p&7ul);}
static U val(P p,U o){return *(U*)(clean(p)+o);}
static Receipts92* store(P b){return (void*)(b+JL_RECEIPTS92);}
static const Receipt92* row(const ReceiptBank92*s,U uid,U f){return receipts_lookup92(s,(ReceiptKey92){ENEMY_STRENGTH2918_DOMAIN,uid,0,f});}
static int complete(const ReceiptBank92*s,U uid){for(U f=1;f<=ROWS;f++)if(!row(s,uid,f))return 0;return 1;}
static int put(Receipts92*s,U uid,U f,U lo,U hi){return receipts_command92(s,ENEMY_STRENGTH2918_DOMAIN,162,f)==1&&receipts_command92(s,uid,163,0)==1&&receipts_command92(s,lo,166,hi)==1;}
static U halfway(U v,U cap,U profile){return v>=cap?v:profile==2?cap:v+(cap-v+1)/2;}
static int read_target(const ReceiptBank92*s,U uid,Target*t){
 if(!complete(s,uid))return 0;
 const Receipt92*r=row(s,uid,1);if(r->hi!=ENEMY_STRENGTH2918_SCHEMA)return 0;t->general=r->lo;
 r=row(s,uid,2);t->rank=r->lo;t->title=r->hi;r=row(s,uid,3);t->army=r->lo;t->level=r->hi;
 for(U i=0;i<4;i++){r=row(s,uid,4+i);t->skills[2*i]=r->lo;t->skills[2*i+1]=r->hi;}return 1;
}
static int live(P a,Live*l,P b){
 a=clean(a);Receipts92*s=store(b);
 if(!valid(a)||s->loading||s->activeToken||!difficulty2918_strength_ruleset(b)||entities_native92(a,214,0,b)!=1)return 0;
 P game=((P(*)(void))(b+0x1dcb3c))();
 P world=game?((P(*)(P,const char*))(b+0x1dd674))(game,"Battle"):0;
 P map=ptr(world,0x288),c=raw(a,0x28),area=raw(a,0xd0),cfg=raw(a,8),db=raw(game,0x168);
 if(!valid(map)||!valid(c)||!valid(area)||!valid(cfg)||!valid(db)||ptr(c,0x3e0)!=map||ptr(area,0x1d0)!=map||ptr(area,0x128)!=a)return 0;
 if(!val(a,0x44)||val(a,0x44)>val(a,0x48)||val(a,0x48)>65535u)return 0;
 U type=val(cfg,0x60);if(type!=1&&type!=2&&type!=3&&type!=4&&type!=7)return 0;
 P level=raw(a,0x10);if(!valid(level)||val(level,8)<1||val(level,8)>6)return 0;
 /* The UID registry deliberately stores canonical addresses. Recover the
  * exact engine Army pointer from its already-validated owning Area edge. */
 *l=(Live){.a=raw(area,0x128),.c=c,.area=area,.cfg=cfg,.game=game,.db=db,.level=level,.uid=(U)entities_native92(a,210,0,b)};
 if(!l->uid)return 0;l->g=raw(a,0x30);if(!l->g)return 1;
 if(!valid(l->g)||ptr(l->g,0xc8)||ptr(l->g,0xd0)!=a||!valid(ptr(l->g,0x78)))return 0;
 l->rank=raw(l->g,0x80);l->title=raw(l->g,0x88);l->vec=raw(l->g,0xb0);P vec=clean(l->vec),end=ptr(l->g,0xb8),cap=ptr(l->g,0xc0);
 if(!valid(l->rank)||!valid(l->title)||end<vec||cap<end||(end-vec)%8||end-vec>64||(cap-vec)%8||(!vec&&(end||cap)))return 0;
 l->count=(U)((end-vec)/8);if(val(l->rank,0)<1||val(l->rank,0)>16||val(l->title,0)<1||val(l->title,0)>40)return 0;
 for(U i=0;i<l->count;i++){l->skills[i]=raw(l->vec,i*8);if(!valid(l->skills[i])||!val(l->skills[i],0))return 0;}return 1;
}
static int hostile(const Live*l,P b){
 P mgr=((P(*)(P,const char*))(b+0x1dd674))(l->game,"Country");
 P player=mgr?((P(*)(P))(b+0x1b7578))(mgr):0;
 if(!valid(player)||clean(player)==clean(l->c)||ptr(player,0x3e0)!=ptr(l->c,0x3e0)||!*(unsigned char*)(clean(l->c)+0x138))return 0;
 B72P args[2]={clean(l->c),clean(player)};int ok=0;
 return battle_readonly105("EW6_CrownlessRelation136",args,2,&ok,b)==2&&ok;
}
/* Every followed edge is the same validated paid-upgrade edge used by the
 * purchase UI. Fixed signatures and equipment-only levels are not granted. */
static P skill_target(P from,U profile){
 P chain[128];U n=0;chain[n++]=from;
 while(n<128&&can_upgrade29((void*)chain[n-1])){P next=raw(chain[n-1],0x68);if(!valid(next))return 0;chain[n++]=next;}
 if(n==128&&can_upgrade29((void*)chain[n-1]))return 0;
 return chain[profile==2?n-1:n/2];
}
static int make_target(const Live*l,U profile,Target*t,P b){
 *t=(Target){.army=val(l->cfg,0),.level=val(l->level,8)};
 /* Original country/settlement permission gives the level currently legal
  * for this Army ID. A stronger authored unit is retained, never downgraded. */
 int cap=((int(*)(P,U,int))(b+0x203594))(l->c,t->army,(int)val(l->area,8));
 if(cap>=1&&cap<=6){
  U next=t->level+(profile==2?2u:1u);if(next>(U)cap)next=(U)cap;
  for(U n=t->level+1;n<=next;n++){
   P candidate=((P(*)(P,U,U))(b+0x19d8b4))(l->db,val(l->cfg,0x60),n);
   if(!valid(candidate)||val(candidate,8)!=n)break;
   t->level=n;
  }
 }
 if(!l->g||ai_player2922_is_general(val(ptr(l->g,0x78),0)))return 1;
 P def=ptr(l->g,0x78);U titlecap=val(def,0x78);if(titlecap<1||titlecap>40)return 0;
 t->general=val(def,0);t->rank=halfway(val(l->rank,0),16,profile);t->title=halfway(val(l->title,0),titlecap,profile);
 for(U i=0;i<l->count;i++){P sk=skill_target(l->skills[i],profile);if(!sk)return 0;t->skills[i]=val(sk,0);}return 1;
}
static P reachable(P from,U id){
 P seen[128];U n=0;
 for(P at=from;at&&n<128;at=raw(at,0x68)){
  if(val(at,0)==id)return at;
  for(U i=0;i<n;i++)if(seen[i]==clean(at))return 0;seen[n++]=clean(at);
  if(!can_upgrade29((void*)at))return 0;
 }return 0;
}
static int prepare(const Live*l,const Target*t,P*rank,P*title,P*level,P skills[8],P b){
 if(t->army!=val(l->cfg,0)||t->level<1||t->level>6)return 0;
 *level=l->level;*rank=l->rank;*title=l->title;
 if(t->level>val(l->level,8)){
  *level=((P(*)(P,U,U))(b+0x19d8b4))(l->db,val(l->cfg,0x60),t->level);
  if(!valid(*level)||val(*level,8)!=t->level)return 0;
 }
 for(U i=0;i<8;i++)skills[i]=i<l->count?l->skills[i]:0;
 /* A later replacement general never inherits another identity's target.
  * The already-earned unit tier still restores after capture/reassignment. */
 if(!l->g||t->general!=val(ptr(l->g,0x78),0))return 1;
 if(t->rank>val(l->rank,0)){*rank=((P(*)(P,U))(b+0x19c7e4))(l->db,t->rank);if(!valid(*rank)||val(*rank,0)!=t->rank)return 0;}
 if(t->title>val(l->title,0)){*title=((P(*)(P,U,P))(b+0x1c6380))(l->db,t->title,l->g);if(!valid(*title)||val(*title,0)!=t->title)return 0;}
 for(U i=0;i<8;i++){
  skills[i]=i<l->count?l->skills[i]:0;
  if(!t->skills[i])continue;
  if(i>=l->count)return 0;
  P next=reachable(l->skills[i],t->skills[i]);
  if(next)skills[i]=next;
  else {
   /* A later legitimate paid upgrade is retained. An unrelated scripted
    * replacement is also retained rather than overwritten by an old target. */
   P saved=((P(*)(P,U))(b+0x19bea4))(l->db,t->skills[i]);
   if(!valid(saved))return 0;
  }
 }return 1;
}
static int capture(Receipts92*s,U uid,const Target*t,int appointment){
 if(appointment){
  Target old;if(!read_target(&s->live,uid,&old)||old.general||!t->general||old.army!=t->army||old.level!=t->level)return 0;
 }else{
  if(s->live.count>R92_CAPACITY-RESERVE-ROWS)return 0;
  for(U f=1;f<=ROWS;f++)if(row(&s->live,uid,f))return 0;
 }
 U token=(U)receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 int ok=put(s,uid,1,t->general,ENEMY_STRENGTH2918_SCHEMA)&&put(s,uid,2,t->rank,t->title)&&put(s,uid,3,t->army,t->level);
 for(U i=0;i<4&&ok;i++)ok=put(s,uid,4+i,t->skills[2*i],t->skills[2*i+1]);
 if(ok&&receipts_command92(s,token,168,0)==1)return 1;
 receipts_command92(s,token,169,0);return 0;
}
int enemy_strength2918_unit(P a,int allow_new,P b){
 Live l;if(!live(a,&l,b))return 0;Receipts92*s=store(b);Target t;
 int known=row(&s->live,l.uid,1)!=0,appointment=0;
 if(known){if(!read_target(&s->live,l.uid,&t))return -1;
  if(!t.general&&l.g&&!ai_player2922_is_general(val(ptr(l.g,0x78),0))&&allow_new&&hostile(&l,b)){
   Target next;if(!make_target(&l,difficulty2918_ai_profile(b),&next,b))return -1;
   next.army=t.army;next.level=t.level;t=next;appointment=1;
  }
 }
 else {if(!allow_new||!hostile(&l,b))return 0;if(s->live.count>R92_CAPACITY-RESERVE-ROWS)return -1;
  if(!make_target(&l,difficulty2918_ai_profile(b),&t,b))return -1;}
 P rank,title,level,skills[8]={0};if(!prepare(&l,&t,&rank,&title,&level,skills,b))return -1;
 if((!known||appointment)&&!capture(s,l.uid,&t,appointment))return -1;
 int changed=clean(level)!=clean(l.level);*(P*)(clean(l.a)+0x10)=level;
 if(l.g){changed|=clean(rank)!=clean(l.rank)||clean(title)!=clean(l.title);*(P*)(clean(l.g)+0x80)=rank;*(P*)(clean(l.g)+0x88)=title;
  for(U i=0;i<l.count;i++)if(clean(skills[i])!=clean(l.skills[i])){*(P*)(clean(l.vec)+i*8)=skills[i];changed=1;}}
 if(changed){
  /* These are Army methods, not generic object invalidators. The original
   * rank-up flow (208314..208320) notifies General::army at +d0, never the
   * General itself. Passing General here makes the VM interpret +8 as an
   * Army config and crash during HP refresh. Match original reassignment:
   * rebuild the Army first, preserving its HP ratio, then notify that Army. */
  ((void(*)(P))(b+0x1f4f04))(l.a);
  ((void(*)(P))(b+0x1959ec))(l.a);
 }return 1;
}
static void scan(P country,int allow_new,P b){
 Receipts92*s=store(b);if(s->loading||s->activeToken||!difficulty2918_strength_ruleset(b))return;
 U count=s->live.count;if(count>R92_CAPACITY)return;
 for(U i=0;i<count;i++){Receipt92 r=s->live.rows[i];
  if(r.key.domain!=E92_UNIT_DOMAIN||r.key.subject||r.key.field!=2||r.hi!=1)continue;
  P a=entities_resolve_unit92(r.key.entity,b);if(a&&(!country||ptr(a,0x28)==clean(country)))enemy_strength2918_unit(a,allow_new,b);
 }
}
void enemy_strength2918_world(P world,int allow_new,P b){
 P k=((P(*)(void))(b+0x1dcb3c))();P current=k?((P(*)(P,const char*))(b+0x1dd674))(k,"Battle"):0;
 if(current&&clean(current)==clean(world))scan(0,allow_new,b);
}
void enemy_strength2918_country(P c,P b){if(c)scan(c,1,b);}
int enemy_strength2918_capacity(P b){return difficulty2918_strength_ruleset(b)&&store(b)->live.count>R92_CAPACITY-RESERVE-ROWS;}
int enemy_strength2918_valid_bank(const ReceiptBank92*s){
 if(!s||s->count>R92_CAPACITY)return 0;U marked=0;
 for(U i=0;i<s->count;i++){const Receipt92*r=s->rows+i;if(r->key.domain==DIFFICULTY2918_STRENGTH_DOMAIN&&r->lo==1&&r->hi==1)marked++;}
 for(U i=0;i<s->count;i++){
  const Receipt92*r=s->rows+i;if(r->key.domain!=ENEMY_STRENGTH2918_DOMAIN)continue;U uid=r->key.entity;
  if(marked!=1||!uid||r->key.subject||r->key.field<1||r->key.field>ROWS||receipts_lookup92(s,r->key)!=r||!complete(s,uid))return 0;
  const Receipt92*id=receipts_lookup92(s,(ReceiptKey92){E92_UNIT_DOMAIN,uid,0,2});Target t;
  if(!id||id->hi!=1||!read_target(s,uid,&t)||!t.army||t.army>R92_MAX||t.level<1||t.level>6||t.general>R92_MAX)return 0;
  if(t.general){if(t.rank<1||t.rank>16||t.title<1||t.title>40)return 0;}
  else if(t.rank||t.title)return 0;
  int empty=0;for(U j=0;j<8;j++){if(t.skills[j]>R92_MAX||(!t.general&&t.skills[j])||(empty&&t.skills[j]))return 0;if(!t.skills[j])empty=1;}
 }return 1;
}
