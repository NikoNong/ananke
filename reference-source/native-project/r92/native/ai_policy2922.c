/* Optional conquest policies. Decisions inspect the saved unit population
 * once per normal owner begin, plus six currently observed neighbouring
 * cells per unit. No UI calls, new income, map-wide per-frame scan or RNG. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "ai_policy2922.h"
#include "policy195.h"
#include "entities92.h"
#include "battle72.h"
#include "vision2918.h"
#include "realism2918.h"
#include "turns92.h"
#include "opponent2922.h"
typedef R92P P;typedef R92U U;
/* Only the newly added AI attempt field is constrained here. Existing
 * player policies and their old statistics keep their established codec. */
int ai_policy2922_valid_bank(const ReceiptBank92*bank){
 if(!bank||bank->count>R92_CAPACITY)return 0;
 U count=0;int opted=0;
 for(U i=0;i<bank->count;i++){
  const Receipt92*r=bank->rows+i;
  if(r->key.domain==OPPONENT2922_DOMAIN&&r->key.entity==2&&r->key.field==1&&r->lo==1&&r->hi==1)opted=1;
  if(r->key.domain!=P195_DOMAIN_ID||r->key.field!=5)continue;
  count++;
  if(!r->key.entity||r->key.entity>1048576u||r->key.subject||!r->lo||r->lo>R92_MAX||
     r->lo>turns_value92(bank,r->key.entity,181)||r->hi||receipts_lookup92(bank,r->key)!=r)return 0;
 }
 return !count||opted;
}
typedef struct {
 U total,land,navy,home,away,front,navalFront,homeFront,awayFront,low,homeLow,woundedHomeFront;
 P related[16];U hostile[16],relations;
} Forces2922;
static P clean(P p){return p&0x00fffffffffffffful;}
static int valid(P p){p=clean(p);return p>=65536ul&&!(p&7ul);}
static P raw(P p,U off){return valid(p)?*(P*)(clean(p)+off):0;}
static P ptr(P p,U off){return clean(raw(p,off));}
static U val(P p,U off){return valid(p)?*(U*)(clean(p)+off):0;}
static U min(U a,U b){return a<b?a:b;}
static int hostile(Forces2922*f,P c,P other,P b){
 other=clean(other);if(!valid(other)||other==c)return 0;
 for(U i=0;i<f->relations;i++)if(f->related[i]==other)return f->hostile[i];
 B72P args[2]={c,other};int ok=0;
 int yes=battle_readonly105("EW6_CrownlessRelation136",args,2,&ok,b)==2&&ok;
 if(f->relations<16){U i=f->relations++;f->related[i]=other;f->hostile[i]=(U)yes;}
 return yes;
}
static int front(Forces2922*f,P c,P area,int vision,P b){
 for(U i=0;i<6;i++){
  P next=ptr(area,0x20+i*8);if(!valid(next)||ptr(next,0x1d0)!=ptr(c,0x3e0))continue;
  P other=ptr(next,0x128),body=ptr(ptr(next,0xe8),0xd8);
  int army=valid(other)&&ptr(other,0xd0)==next&&val(other,0x44);
  int garrison=valid(body)&&val(body,0x44);
  /* Empty cells cannot be a front. Keep visibility before diplomacy so
   * hidden units never contribute to this decision or relation queries. */
  if(!army&&!garrison)continue;
  if(vision&&!vision2918_visible(c,next,b))continue;
  if(army&&hostile(f,c,ptr(other,0x28),b))return 1;
  if(garrison&&hostile(f,c,ptr(next,0x120),b))return 1;
 }
 return 0;
}
static Forces2922 forces(P c,P b){
 Forces2922 f={0};Receipts92*s=(void*)(b+JL_RECEIPTS92);
 if(s->live.count>R92_CAPACITY)return f;
 int vision=realism2918_enabled(b);
 const Receipt92 *unitRun=entities_unit_scan_run92(b);
 for(U i=0;i<s->live.count;i++){
  Receipt92 r=s->live.rows[i];
  if(r.key.domain!=E92_UNIT_DOMAIN||r.key.subject||r.key.field!=2||r.hi!=1)continue;
  P a=clean(entities_resolve_live_unit_row92(unitRun,s->live.rows+i,b));if(!valid(a)||ptr(a,0x28)!=c)continue;
  P cfg=ptr(a,8),area=ptr(a,0xd0);
  if(!valid(cfg)||!valid(area)||ptr(area,0x128)!=a||ptr(area,0x1d0)!=ptr(c,0x3e0))continue;
  U hp=val(a,0x44),cap=val(a,0x48);if(!hp||hp>cap||cap>65535)continue;
  U kind=((U(*)(P))(b+0x6f006a4))(raw(a,8));
  int land=(kind==1||kind==2||kind==3||kind==7)&&*(unsigned char*)(area+0x6c)!=1;
  if(!land&&kind!=4)continue;
  int atHome=ptr(area,0x120)==c,atFront=front(&f,c,area,vision,b);
  /* Read the already projected original morale tier. Selection never invokes
   * M.current, whose legacy migration can write temporary state. */
  int morale=(int)val(a,0x5c),low=morale>=-3&&morale<0;
  f.total++;
  if(kind==4){f.navy++;if(atFront)f.navalFront++;continue;}
  f.land++;if(low)f.low++;
  if(atHome){f.home++;if(low)f.homeLow++;}else f.away++;
  if(!atFront)continue;
  f.front++;
  if(atHome){f.homeFront++;if(hp*100u/cap<70)f.woundedHomeFront++;}else f.awayFront++;
 }
 return f;
}
static int utility(U p,const Forces2922*f,const U balance[3]){
 switch(p){
 case 1:return f->total&&balance[1]<60?80+(int)(60-balance[1]):0;
 case 2:return f->total&&balance[2]<30?75+(int)(30-balance[2]):0;
 case 3:return f->navy>=2&&f->navalFront?70+(int)min(f->navalFront,6)*8:0;
 case 4:return f->homeLow?100+(int)min(f->homeLow,4)*20:0;
 case 5:return f->front>=2?60+(int)min(f->front,6)*10+(int)min(f->low,4)*8:0;
 case 6:return f->awayFront>=2&&f->away*2>=f->land?90+(int)min(f->awayFront,6)*10:0;
 case 7:return f->homeFront>=2&&f->woundedHomeFront?95+(int)min(f->woundedHomeFront,6)*10:0;
 default:return 0;
 }
}
__attribute__((used)) void ai_policy2922_country_begin(P country,P b){
 P c=clean(country);if(!policy_ai_attempt195(c,b))return;
 U balance[3];for(U i=0;i<3;i++){balance[i]=val(c,0x70+i*4)^0x7ead3u;if(balance[i]>R92_MAX)return;}
 Forces2922 f=forces(c,b);if(!f.total)return;
 P k=((P(*)(void))(b+0x1dcb3c))();U weak=policy_weak_now195(k,c,b),chosen=0;int best=0;
 for(U p=1;p<=P195_POLICY_COUNT;p++){
  int score=utility(p,&f,balance);if(!score)continue;
  U cost[3],kind,amount;int gain;
  /* Budget conservatively at the undiscounted price. The actual payment
   * reuses the player's exact current deployed-General discount once. */
  policy_cost195(p,weak,0,cost);
  U reserve[3]={40,15,0};
  if(policy_tick195(p,weak,P195_DEBUFF,&kind,&amount,&gain)&&!gain&&kind<3)reserve[kind]+=amount*(weak?4u:3u);
  int affordable=1;
  for(U i=0;i<3;i++)if(balance[i]<cost[i]||balance[i]-cost[i]<reserve[i])affordable=0;
  if(!affordable)continue;
  if(score>best){best=score;chosen=p;}
 }
 if(chosen)policy_ai_enact195(c,chosen,b);
}
