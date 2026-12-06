/* One paid market exchange when the optional conquest opponent has a real
 * military-material or currently legal research shortfall. No scene, random
 * draw, free resource, ration refill, turn loop or General requirement. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "ai_trade2922.h"
#include "faction_quote2913.h"
#include "opponent2922.h"
#include "entities92.h"
#include "actions92.h"
#include "history92.h"
#include "battle72.h"
#include "undo178.h"
typedef R92P P;typedef R92U U;
extern int tech_can_J(P,int);
static P clean(P p){return p&0x00fffffffffffffful;}
static int valid(P p){p=clean(p);return p>=65536ul&&!(p&7ul);}
static P raw(P p,U off){return valid(p)?*(P*)(clean(p)+off):0;}
static P ptr(P p,U off){return clean(raw(p,off));}
static U val(P p,U off){return valid(p)?*(U*)(clean(p)+off):0;}
static U min(U a,U b){return a<b?a:b;}
int ai_trade2922_valid_bank(const ReceiptBank92*bank){
 if(!bank||bank->count>R92_CAPACITY)return 0;
 U count=0;int opted=0;
 for(U i=0;i<bank->count;i++){
  const Receipt92*r=bank->rows+i;
  if(r->key.domain==OPPONENT2922_DOMAIN&&r->key.entity==2&&r->key.field==1&&r->lo==1&&r->hi==1)opted=1;
  if(r->key.domain!=AI_TRADE2922_DOMAIN)continue;
  count++;
  if(!r->key.entity||r->key.entity>1048576u||r->key.subject||(r->key.field!=1&&r->key.field!=2)||
     !r->lo||r->lo>R92_MAX||r->lo>turns_value92(bank,r->key.entity,181)||
     !r->hi||r->hi>R92_MAX||receipts_lookup92(bank,r->key)!=r)return 0;
  if(r->key.field==2){
   const Receipt92*a=receipts_lookup92(bank,(ReceiptKey92){AI_TRADE2922_DOMAIN,r->key.entity,0,1});
   if(!a||r->lo>a->lo||(r->lo==a->lo&&r->hi!=a->hi))return 0;
  }
 }
 return !count||opted;
}
static int attempt(P c,P b){
 Receipts92*s=(void*)(b+JL_RECEIPTS92);
 if(!valid(c)||!valid(ptr(c,8))||!valid(ptr(c,0x3e0))||!*(unsigned char*)(c+0x138)||
    !opponent2922_enabled(b)||!turns_begin_settling92(c,b)||s->loading||s->activeToken||
    !history_ready92(b)||!actions_idle92(b)||!battle_idle72(b)||!faction_quote_idle2913(b)||undo_in_progress178(b))return 0;
 U owner=turns_native92(c,184,0,b),seq=turns_native92(c,181,0,b),cid=val(ptr(c,8),0);
 if(!owner||!seq||!cid||cid>R92_MAX)return 0;
 ReceiptKey92 key={AI_TRADE2922_DOMAIN,owner,0,1};
 const Receipt92*r=receipts_lookup92(&s->live,key);
 /* A same-owner country claim cannot create a second action this turn. */
 if(r&&r->lo>=seq)return 0;
 U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 int ok=receipts_command92(s,key.domain,162,key.field)==1&&receipts_command92(s,key.entity,163,0)==1&&
  receipts_command92(s,seq,166,cid)==1&&receipts_command92(s,token,168,0)==1;
 if(!ok)receipts_command92(s,token,169,0);
 return ok;
}
static P market(P c,P b){
 P end=c+0x50,n=ptr(c,0x58),prev=end;P count=0,expected=raw(c,0x60);
 if(expected>32768)return 0;
 P best=0;U bestLevel=0;
 while(n!=end){
  if(!valid(n)||++count>expected||ptr(n,0)!=prev)return 0;
  P a=raw(n,0x10);if(!valid(a))return 0;
  U level=faction_trade_market2922(c,a,b);
  if(level&&(!best||level>bestLevel||(level==bestLevel&&val(a,8)<val(best,8)))){best=a;bestLevel=level;}
  prev=n;n=ptr(n,8);
 }
 return count==expected&&ptr(c,0x50)==prev?best:0;
}
static int troops(P c,P b){
 Receipts92*s=(void*)(b+JL_RECEIPTS92);if(s->live.count>R92_CAPACITY)return 0;
 const Receipt92 *unitRun=entities_unit_scan_run92(b);
 for(U i=0;i<s->live.count;i++){
  const Receipt92*r=s->live.rows+i;
  if(r->key.domain!=E92_UNIT_DOMAIN||r->key.subject||r->key.field!=2||r->hi!=1)continue;
  P a=clean(entities_resolve_live_unit_row92(unitRun,r,b));
  if(!valid(a)||ptr(a,0x28)!=c||!valid(ptr(a,8)))continue;
  P area=ptr(a,0xd0);U hp=val(a,0x44),cap=val(a,0x48);
  if(valid(area)&&ptr(area,0x128)==a&&ptr(area,0x1d0)==ptr(c,0x3e0)&&hp&&hp<=cap&&cap<=65535)return 1;
 }
 return 0;
}
typedef struct {FactionTradeQuote2922 quote;unsigned long score;int found;} Choice;
static void consider(P c,P area,const U balance[3],const U goal[3],U target,U priority,Choice*best,P b){
 if(target>2||balance[target]>=goal[target])return;
 U need=goal[target]-balance[target];static const U weight[3]={1,5,10};
 for(U source=0;source<3;source++){
  if(source==target||balance[source]<=goal[source])continue;
  FactionTradeQuote2922 q;
  if(!faction_trade_quote2922(c,area,source,target,&q,b)||q.paid>balance[source]/5||
     q.paid>balance[source]-goal[source])continue;
  /* Same complete original click as the player, never a cheaper fractional
   * lot. A fixed 20% source ceiling and reserve prevent draining the army. */
  unsigned long score=(unsigned long)priority*100000u+
   (unsigned long)min(q.gained,need)*10000u/((unsigned long)q.paid*weight[source]);
  if(!best->found||score>best->score){best->quote=q;best->score=score;best->found=1;}
 }
}
static P tech_cell(P tree,U col,U level){
 P first=ptr(tree,col*24),last=ptr(tree,col*24+8),end=ptr(tree,col*24+16);
 if(!valid(first)||last<first||end<last||(last-first)%8||last-first>0x8000||level>=(last-first)/8)return 0;
 return ptr(first,level*8);
}
__attribute__((used)) void ai_trade2922_country_begin(P country,P b){
 P c=clean(country);if(!attempt(c,b))return;
 U balance[3];for(U i=0;i<3;i++){balance[i]=val(c,0x70+i*4)^0x7ead3u;if(balance[i]>R92_MAX)return;}
 P area=market(c,b);if(!area)return;
 int army=troops(c,b);U reserve[3]={40,army?30u:15u,20};Choice best={0};
 if(army&&balance[1]<30)consider(c,area,balance,reserve,1,3,&best,b);
 P technology=raw(c,0x18),tree=ptr(technology,8);U level=val(technology,0x4c);
 if(valid(technology)&&valid(tree)&&ptr(technology,0)==c&&level<5&&!val(technology,0x54)){
  for(U col=0;col<2;col++){
   P row=tech_cell(tree,col,level);if(!valid(row))continue;
   U id=val(row,0),duration=val(row,0x60),goal[3],target=3,missing=0;int legal=1;
   if(!id||id>R92_MAX||!duration||duration>1000)continue;
   for(U i=0;i<3;i++){
    U fee=val(row,0x6c+i*4);if(fee>R92_MAX-reserve[i]){legal=0;break;}
    goal[i]=fee+reserve[i];
    if(fee&&balance[i]<goal[i]){target=i;missing++;}
   }
   if(!legal||missing!=1||!tech_can_J(technology,(int)id))continue;
   consider(c,area,balance,goal,target,2,&best,b);
  }
 }
 if(best.found)faction_trade_pay2922(&best.quote,b);
}
