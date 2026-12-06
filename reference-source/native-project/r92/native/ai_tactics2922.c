/* Optional conquest intrinsic tactics. This is not the card planner.
 * Native status/commit owns every price, prerequisite, action flag and use.
 * No full-map scan: inspect the original planner's actor and its six edges.
 * At most 24 intrinsic candidates and one success per country's own turn. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "ai_tactics2922.h"
#include "active92.h"
#include "opponent2922.h"
#include "entities92.h"
#include "turns92.h"
#include "battle72.h"
#include "history92.h"
#include "morale92.h"
#include "realism2918.h"
#include "vision2918.h"
#include "undo178.h"
typedef R92P P;typedef R92U U;
typedef struct {U busy,fault;} Runtime;
static Runtime*rt(P b){return(void*)(b+JL_AI_PLAYER2922+0x800);}
static P clean(P p){return p&0x00fffffffffffffful;}
static int valid(P p){p=clean(p);return p>=65536ul&&!(p&7);}
static P ptr(P p,U o){return valid(p)?clean(*(P*)(clean(p)+o)):0;}
static U val(P p,U o){return valid(p)?*(U*)(clean(p)+o):0;}
static Receipts92*store(P b){return(void*)(b+JL_RECEIPTS92);}
static const Receipt92*row(const ReceiptBank92*s,U own,U f){return receipts_lookup92(s,(ReceiptKey92){AI_TACTICS2922_DOMAIN,own,0,f});}
static int put(Receipts92*s,U own,U f,U lo,U hi){return receipts_command92(s,AI_TACTICS2922_DOMAIN,162,f)==1&&receipts_command92(s,own,163,0)==1&&receipts_command92(s,lo,166,hi)==1;}
static int commit(Receipts92*s,U t,int ok){if(ok&&receipts_command92(s,t,168,0)==1)return 1;receipts_command92(s,t,169,0);return 0;}
static U balance(P c,U kind){return kind<3?val(c,0x70+kind*4)^0x7ead3u:0;}
static int hostile(P c,P target,P b){
 if(!valid(c)||!valid(target)||c==target)return 0;
 B72P args[2]={c,target};int ok=0;return battle_readonly105("EW6_CrownlessRelation136",args,2,&ok,b)==2&&ok;
}
static int alive(P a){return valid(a)&&val(a,0x44)&&val(a,0x48)&&val(a,0x44)<=val(a,0x48)&&val(a,0x48)<=65535;}
static int visible(P c,P area,P b){return !realism2918_enabled(b)||vision2918_visible(c,area,b);}
/* Economic actions consume this actor's turn. Only arrange resources in a
 * quiet rear position and when the actual gain is presently scarce. */
static int economic(const ActiveAiView2922*v,P c,int front){
 const U low[3]={120,90,60};if(front||v->gainKind>=3||!v->gain)return 0;
 if(balance(c,v->gainKind)>=low[v->gainKind])return 0;
 if(v->cost&&(v->costKind>=3||balance(c,v->costKind)<2*v->cost))return 0;
 if(v->secondaryCost&&(v->secondaryKind>=3||balance(c,v->secondaryKind)<2*v->secondaryCost))return 0;
 return 1;
}
void ai_tactics2922_clear(P b){*rt(b)=(Runtime){0};}
int ai_tactics2922_save_allowed(P b){return !rt(b)->busy&&!rt(b)->fault;}
__attribute__((used)) int ai_tactics2922_try(P area,P b){
 Runtime*r=rt(b);Receipts92*s=store(b);area=clean(area);
 if(r->busy||r->fault||!opponent2922_enabled(b)||s->loading||s->activeToken||!history_ready92(b)||undo_in_progress178(b)||!actions_idle92(b)||!battle_idle72(b))return 0;
 P a=ptr(area,0x128),c=ptr(a,0x28),g=ptr(a,0x30),map=ptr(area,0x1d0);
 if(!alive(a)||!valid(c)||!*(unsigned char*)(c+0x138)||!g||ptr(g,0xd0)!=a||ptr(a,0xd0)!=area||!map||ptr(c,0x3e0)!=map||val(a,0xb4)||(int)val(a,0xc4)>=0)return 0;
 U own=val(c,0)+1,seq=(U)turns_native92(c,181,0,b);
 if(!own||own>1048576||!seq||turns_native92(c,182,0,b)!=2||turns_begin_settling92(c,b)||turns_settling92(c,b))return 0;
 const Receipt92*attempt=row(&s->live,own,1),*done=row(&s->live,own,2),*last=row(&s->live,own,3);
 /* Saved limits apply before any per-actor identity or Lua diplomacy work.
  * Exhaustion still means the same one success / 24 candidates; no eligible
  * intrinsic is dropped and the live relation is checked before admission. */
 if((done&&done->lo>=seq)||(attempt&&(attempt->lo>seq||(attempt->lo==seq&&attempt->hi>=24))))return 0;
 U uid=(U)entities_native92(a,210,0,b);
 if(!uid||(attempt&&attempt->lo==seq&&last&&last->lo==uid))return 0;
 P k=((P(*)(void))(b+0x1dcb3c))(),m=k?((P(*)(P,const char*))(b+0x1dd674))(k,"Country"):0;
 if(!m||clean(((P(*)(P))(b+0x1b74dc))(m))!=c||!hostile(c,clean(((P(*)(P))(b+0x1b7578))(m)),b))return 0;
 ActiveAiView2922 v;if(!active_ai_view2922(a,&v,b))return 0;
 /* Persist the bounded attempt before checking/committing the action, so a
  * save/reload cannot reopen a failed candidate or the same-turn allowance. */
 if(s->live.count>R92_CAPACITY-16384-3||s->live.revision>R92_MAX-128||s->tokenSequence>R92_MAX-128||(done&&done->hi>=R92_MAX))return 0;
 U tried=attempt&&attempt->lo==seq?attempt->hi:0,successSeq=done?done->lo:0,total=done?done->hi:0;
 U token=(U)receipts_command92(s,s->live.revision,161,0);
 if(!token||!commit(s,token,put(s,own,1,seq,tried+1)&&put(s,own,2,successSeq,total)&&put(s,own,3,uid,1)))return 0;
 if(active_status92(a,b)!=1)return 0;
 if(realism2918_enabled(b)){vision2918_invalidate_observer(c,b);if(!vision2918_visible(c,area,b)||realism2918_supply(a,b)==0)return 0;}
 int front=0,counter=0;P choices[6]={0};U choiceCount=0;
 for(U i=0;i<6;i++){
  P near=ptr(area,0x20+i*8);if(!near||ptr(near,0x1d0)!=map||!visible(c,near,b))continue;
  P enemy=ptr(near,0x128);
  if(alive(enemy)&&hostile(c,ptr(enemy,0x28),b)){
   front=1;P info=ptr(enemy,8);int kind=info?((int(*)(P))(b+0x6f006a4))(*(P*)(clean(enemy)+8)):0;
   if(kind>0&&kind<8&&kind!=4&&(!v.targetMask||(v.targetMask&(1u<<kind))))counter=1;
  }
  if(v.family==10){if(ptr(near,0x120)==c&&val(near,8)<R92_MAX)choices[choiceCount++]=(P)val(near,8)+1;}
  else if((v.family==5||v.family==6||v.family==9)&&alive(enemy)&&ptr(enemy,0x28)==c&&morale_call92(1,enemy,0,0,b)>1)choices[choiceCount++]=enemy;
 }
 int useful=0;
 if(v.family==1||v.family==2||(v.family==8&&v.gainKind<3))useful=economic(&v,c,front);
 else if(v.family==3||v.family==4||v.family==8)useful=morale_call92(1,a,0,0,b)>1;
 else if(v.family==5||v.family==6||v.family==9)useful=choiceCount>0;
 else if(v.family==7)useful=counter&&(ptr(area,0xe8)||val(a,0x44)*100/val(a,0x48)<65);
 else if(v.family==10)useful=!front&&balance(c,0)<120&&balance(c,2)>=24&&choiceCount>0;
 if(!useful)return 0;
 r->busy=1;int result=0;
 if(active_freeze_origin92(a,b)&&active_status92(a,b)==1){
  if(v.family==5||v.family==6||v.family==9||v.family==10){
   for(U i=0;i<choiceCount&&!result;i++)result=active_commit_target92(a,choices[i],b);
  }else result=active_commit92(a,b);
 }
 if(result){
  token=(U)receipts_command92(s,s->live.revision,161,0);
  if(!token||!commit(s,token,put(s,own,2,seq,total+1)))r->fault=1;
 }
 r->busy=0;return result;
}
int ai_tactics2922_valid_bank(const ReceiptBank92*s){
 if(!s||s->count>R92_CAPACITY)return 0;U found=0,optin=0;
 for(U i=0;i<s->count;i++){
  const Receipt92*q=s->rows+i;
  if(q->key.domain==OPPONENT2922_DOMAIN&&q->key.entity==2&&q->lo==1&&q->hi==OPPONENT2922_SCHEMA)optin++;
  if(q->key.domain!=AI_TACTICS2922_DOMAIN)continue;found++;
  U own=q->key.entity,f=q->key.field;
  const Receipt92*a=row(s,own,1),*d=row(s,own,2),*l=row(s,own,3);
  if(!own||own>1048576||q->key.subject||f<1||f>3||!a||!d||!l||receipts_lookup92(s,q->key)!=q||!a->lo||a->lo>turns_value92(s,own,181)||!a->hi||a->hi>24||d->lo>a->lo||d->hi>d->lo||(!d->lo!=!d->hi)||!l->lo||l->hi!=1||!receipts_lookup92(s,(ReceiptKey92){E92_UNIT_DOMAIN,l->lo,0,2}))return 0;
 }
 return !found||optin==1;
}
