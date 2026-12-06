/* Stock conquest victory is owned by two existing game branches. Add a
 * winning reason, then let their original end-screen, Stage and HQ journaling
 * code consume it. World saves already contain ownership, cities and crops. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "country_compat2937.h"
#include "victories2928.h"
#include "east95_route_tiles.h"
#include "raven_asset108.h"
#include "native_layout72.h"
#include "receipts92.h"
#include "victory_strategy2936.h"
#include "map_victory_bindings2937.h"
#include "map_victory_runtime2937.inc"
extern VPtr2928 ui_base50(void);
typedef VPtr2928 P;
typedef unsigned U;
typedef unsigned short H;
typedef struct { U magic,revision,rows,anchors,textBytes,cities,actors,opponents,claims,cores; } TableHeader;
typedef struct {
 H era,actor,country,owned;U start;H count,need;U zh,en;H minTurn,reserved;
 H stageOwned,stageNeed,initialOwned,gainNeed,opponentsNeed,holdNeed;
 U openingStart,actorStart,opponentStart,claimStart,polity;
 H openingCount,actorCount,opponentCount,claimCount;
 U requiredMask,stageMask,strategicMask;
} Route;
typedef struct {U tile,zh,en;} Anchor;
typedef struct {U tile,polity;H actor,reserved;} OpeningCity;
typedef struct {U polity;H actor,reserved;} OpeningActor;
typedef struct {U capital,polity;} Opponent;
typedef struct {H target,tier,cities,captures,opponents,coreCount;U coreStart,zh,en;} Claim;
typedef struct {const TableHeader *table;const Route *rows;const Anchor *anchors,*cores;
 const OpeningCity *cities;const OpeningActor *actors;const Opponent *opponents;const Claim *claims;
 const char *text;U busy;P observed,at,nonce,pendingNonce,pendingWorld,pendingKernel,retryAt;int claimed;U writing,ack;char name[28];} Catalog;
#define VICTORY_CATALOG (JL_MUSIC_SHUFFLE2922+0x400ul)
_Static_assert(VICTORY_CATALOG+sizeof(Catalog)<JL_MUSIC_SHUFFLE2922+0x1800ul,"wardrobe overlap");
_Static_assert(sizeof(TableHeader)==40 && sizeof(Route)==80 && sizeof(Anchor)==12 && sizeof(Claim)==24,"route data layout");
_Static_assert(sizeof(OpeningCity)==12 && sizeof(OpeningActor)==8 && sizeof(Opponent)==8,"opening data layout");
#define ROUTE_DOMAIN 2936001u
#define CHOICE_SCHEMA 3u
static U held_rounds2936(P w,P p,P b,U field,U round);
static P clean(P p){return p&0x00ffffffffffffffUL;}
static P field(P p,U off){return p?clean(*(const P*)(p+off)):0;}
static U number(P p,U off){return *(const U*)(p+off);}
static unsigned char flag(P p,U off){return *(const unsigned char*)(p+off);}
static int object(P p){return p>65535UL && !(p&7);}
static int text_ok(const char *text,U size,U off){
 if(off>=size||!text[off]||(off&&text[off-1]))return 0;
 for(U i=off;i<size&&i-off<=320;i++)if(!text[i])return 1;
 return 0;
}
static int accept(Catalog *loaded,const TableHeader *t,P bytes){
 if(!t||bytes<sizeof(*t)||t->magic!=0x38545256||t->revision!=3||!t->rows||t->rows>8192||t->anchors>131072||!t->textBytes||
    t->cities>65536||t->actors>8192||t->opponents>131072||t->claims>8192||t->cores>65536)return 0;
 P size=sizeof(*t)+(P)t->rows*sizeof(Route)+(P)t->anchors*sizeof(Anchor)+(P)t->cities*sizeof(OpeningCity)+
  (P)t->actors*sizeof(OpeningActor)+(P)t->opponents*sizeof(Opponent)+(P)t->claims*sizeof(Claim)+(P)t->cores*sizeof(Anchor)+t->textBytes;
 if(size!=bytes)return 0;
 const Route *rows=(const Route*)(t+1);
 const Anchor *anchors=(const Anchor*)(rows+t->rows);
 const OpeningCity *cities=(const OpeningCity*)(anchors+t->anchors);
 const OpeningActor *actors=(const OpeningActor*)(cities+t->cities);
 const Opponent *opponents=(const Opponent*)(actors+t->actors);
 const Claim *claims=(const Claim*)(opponents+t->opponents);
 const Anchor *cores=(const Anchor*)(claims+t->claims);
 const char *text=(const char*)(cores+t->cores);
 if(text[t->textBytes-1])return 0;
 U last=0;
 for(U i=0;i<t->rows;i++){
  const Route *r=rows+i;U key=(r->era<<16)|r->actor;
  if(!r->era||!r->country||r->actor>=255||key<=last||r->count>VICTORY_ANCHORS2928||r->need>r->count||
     !r->owned||!r->need||r->minTurn<24||r->holdNeed<6||!r->gainNeed||!r->opponentsNeed||!r->polity||r->reserved||
     r->start>t->anchors||r->count>t->anchors-r->start||r->openingStart>t->cities||r->openingCount>t->cities-r->openingStart||
     r->actorStart>t->actors||r->actorCount>t->actors-r->actorStart||!r->actorCount||r->actorCount>255||
     r->opponentStart>t->opponents||r->opponentCount>t->opponents-r->opponentStart||r->opponentCount>16||r->opponentsNeed>r->opponentCount||
     r->claimStart>t->claims||r->claimCount>t->claims-r->claimStart||r->claimCount>VICTORY_CLAIMS2936||
     ((r->stageMask|r->strategicMask|r->requiredMask)>>r->count)||
     !text_ok(text,t->textBytes,r->zh)||!text_ok(text,t->textBytes,r->en))return 0;
  for(U k=0;k<r->count;k++){const Anchor *a=anchors+r->start+k;
   if(a->tile>=49152||!text_ok(text,t->textBytes,a->zh)||!text_ok(text,t->textBytes,a->en))return 0;
   for(U j=0;j<k;j++)if(anchors[r->start+j].tile==a->tile)return 0;
  }
  for(U k=0;k<r->openingCount;k++){const OpeningCity*a=cities+r->openingStart+k;
   if(a->tile>=17100||a->actor>=r->actorCount||!a->polity||a->reserved||(k&&a[-1].tile>=a->tile))return 0;
  }
  for(U k=0;k<r->actorCount;k++){const OpeningActor*a=actors+r->actorStart+k;if(a->actor!=k||!a->polity||a->reserved)return 0;}
  for(U k=0;k<r->opponentCount;k++){const Opponent*a=opponents+r->opponentStart+k;if(a->capital>=17100||!a->polity||a->polity==r->polity)return 0;}
  for(U k=0;k<r->claimCount;k++){const Claim*q=claims+r->claimStart+k;
   if(!q->target||q->target==r->country||!q->cities||!q->captures||!q->opponents||q->opponents>r->opponentCount||
      !q->coreCount||q->coreCount>VICTORY_CORES2936||q->coreStart>t->cores||q->coreCount>t->cores-q->coreStart||
      !text_ok(text,t->textBytes,q->zh)||!text_ok(text,t->textBytes,q->en))return 0;
   for(U j=0;j<q->coreCount;j++){const Anchor*a=cores+q->coreStart+j;if(a->tile>=17100||!text_ok(text,t->textBytes,a->zh)||!text_ok(text,t->textBytes,a->en))return 0;}
  }
  last=key;
 }
 loaded->rows=rows;loaded->anchors=anchors;loaded->cities=cities;loaded->actors=actors;loaded->opponents=opponents;
 loaded->claims=claims;loaded->cores=cores;loaded->text=text;loaded->table=t;return 1;
}
static Catalog *catalog(P b){
 Catalog *s=(Catalog*)(b+VICTORY_CATALOG);
 if(s->table)return s;
 if(s->busy)return 0;
 s->busy=1;
 size_t bytes=0;
 TableHeader *t=(TableHeader*)raven_asset108(b,"crownless/victories2928/routes.bin",4u*1024u*1024u,&bytes);
 int ok=accept(s,t,bytes);
 if(t&&!ok)((void(*)(void*))(b+0x1580f0))(t);
 s->busy=0;return ok?s:0;
}
static const Route *lookup(Catalog *c,U era,int actor,U country){
 if(!c||!era||era>65535||actor>=255||actor< -1)return 0;
 U lo=0,hi=c->table->rows;
 U key=(era<<16)|(actor<0?0:(U)actor);
 while(lo<hi){U m=lo+(hi-lo)/2;const Route *r=c->rows+m;U k=(r->era<<16)|r->actor;if(k<key)lo=m+1;else hi=m;}
 if(actor>=0){
  if(lo==c->table->rows)return 0;
  const Route *r=c->rows+lo;
  return r->era==era&&r->actor==(U)actor&&(!country||country_same2937(era,country,r->country))?r:0;
 }
 if(!country)return 0;
 const Route *match=0;
 for(;lo<c->table->rows&&c->rows[lo].era==era;lo++)if(country_same2937(era,c->rows[lo].country,country)){
  if(match)return 0;match=c->rows+lo;
 }
 return match;
}
static void describe(const Catalog *c,const Route *r,VictoryProgress2928 *v){
 *v=(VictoryProgress2928){.era=r->era,.actorIndex=r->actor,.countryId=country_canonical2937(r->era,r->country),.routeIndex=(U)(r-c->rows),
  .anchorCount=r->count,.needCities=r->need,.minCities=r->owned,.minTurn=r->minTurn,.availableMask=(1u<<r->count)-1u,
  .title={c->text+r->zh,c->text+r->en},.stageMask=r->stageMask,.strategicMask=r->strategicMask,.requiredMask=r->requiredMask,
  .stageCities=r->stageOwned,.stageAnchors=r->stageNeed,.initialCities=r->initialOwned,.minCaptures=r->gainNeed,
  .needOpponents=r->opponentsNeed,.totalOpponents=r->opponentCount,.needHold=r->holdNeed,.claimCount=r->claimCount};
 for(U j=0;j<r->count;j++){
  const Anchor *a=c->anchors+r->start+j;v->tiles[j]=a->tile;v->cities[j][0]=c->text+a->zh;v->cities[j][1]=c->text+a->en;
 }
 for(U j=0;j<r->claimCount;j++){
  const Claim*q=c->claims+r->claimStart+j;VictoryClaim2936*vq=v->claims+j;
  *vq=(VictoryClaim2936){.target=q->target,.tier=q->tier,.minCities=q->cities,.minCaptures=q->captures,.needOpponents=q->opponents,
   .coreCount=q->coreCount,.title={c->text+q->zh,c->text+q->en}};
  for(U k=0;k<q->coreCount;k++){const Anchor*a=c->cores+q->coreStart+k;vq->tiles[k]=a->tile;vq->cities[k][0]=c->text+a->zh;vq->cities[k][1]=c->text+a->en;}
 }
}
int victory_lookup2928(U era,int actor,U country,VictoryProgress2928 *out){
 if(!out)return 0;
 Catalog *c=catalog(ui_base50());const Route *r=lookup(c,era,actor,country);
 if(!r)return 0;describe(c,r,out);return 1;
}
static int city(P a,P map){
 if(!object(a)||field(a,0x1d0)!=map||!flag(a,0x14))return 0;
 P building=field(a,0xe8),cfg=field(building,8);
 /* Wall HP and the unit standing in a city can change independently of
  * control. Stock diplomacy classifies an urban building by config type 9. */
 return cfg&&number(cfg,4)==9;
}
static P local_player(P w,P b){
 if(!object(w)||!object(field(w,8))||number(w,0x1f4)!=2||flag(w,0x254)||flag(w,0x255))return 0;
 P m=field(w,0x290);if(!object(m))return 0;
 P countries=field(m,0x28),end=field(m,0x30);
 if(!object(countries)||end<=countries||end-countries>255*sizeof(P)||(end&7))return 0;
 /* The patched public player getter also republishes all HUD balances and
  * clears Country::pendingOrder. Read the original unique human identity
  * without those writes on progress/preview and preserve cooperative rules. */
 if(((int(*)(P))(b+0x184b340))(field(w,8)))return 0;
 P p=0;
 for(P it=countries;it<end;it+=sizeof(P)){
  P candidate=field(it,0);if(!candidate)continue;
  if(!object(candidate))return 0;
  if(!field(candidate,8)||flag(candidate,0x138))continue;
  if(p)return 0;p=candidate;
 }
 if(!p)return 0;
 U corp=number(p,0);if(!corp||corp>(end-countries)/sizeof(P)||clean(((P*)countries)[corp-1])!=p)return 0;
 return p;
}
static const OpeningCity *opening_city2936(const Catalog*c,const Route*r,U tile){
 U lo=0,hi=r->openingCount;
 while(lo<hi){U mid=lo+(hi-lo)/2;const OpeningCity*q=c->cities+r->openingStart+mid;if(q->tile<tile)lo=mid+1;else hi=mid;}
 const OpeningCity*q=c->cities+r->openingStart+lo;return lo<r->openingCount&&q->tile==tile?q:0;
}
static U stable_tile2936(U map,U index){
 if(map==5)return index<15900?index:~0u;
 if(map!=95||index>=17100)return ~0u;
 U x=index%171,y=index/171;return x<159?y*159+x:15900+(x-159)*100+y;
}
/* Names are persisted independently of control and surviving buildings. */
typedef struct {P map,base;} MapNameContext2937;
static U persisted_city_name2937(void *context,U stable){
 MapNameContext2937 *c=(MapNameContext2937*)context;
 U index=east95_area_index(number(c->map,0x16c),stable),size=number(c->map,0x150);
 P a=index<size?clean(((P(*)(P,U))(c->base+0x1b9948))(c->map,index)):0;
 return object(a)&&number(a,8)==index&&field(a,0x1d0)==c->map?number(a,0x198):0;
}
static int held_city2936(P map,P player,P b,U tile){
 U index=east95_area_index(number(map,0x16c),tile),size=number(map,0x150);
 P area=index<size?clean(((P(*)(P,U))(b+0x1b9948))(map,index)):0;
 return object(area)&&number(area,8)==index&&city(area,map)&&field(area,0x120)==player;
}
static int opponent_defeated2936(const Catalog*c,const Route*r,const Opponent*o,P world,P player,P map,P b){
 MapNameContext2937 context={map,b};U capital;
 if(!map_goal_tile2937(r->era,o->capital,persisted_city_name2937,&context,&capital)||
    !held_city2936(map,player,b,capital))return 0;
 P manager=field(world,0x290),first=field(manager,0x28),last=field(manager,0x30);
 if(!object(first)||last<first||last-first!=(P)r->actorCount*sizeof(P))return 0;
 U members=0;
 for(U i=0;i<r->actorCount;i++){
  const OpeningActor*a=c->actors+r->actorStart+i;if(a->polity!=o->polity)continue;
  P country=field(first,i*sizeof(P));
  /* Every corps of the starting political country must really be defeated.
   * A third party's elimination without our control of its centre does not
   * qualify; a single defeated corps cannot stand in for an entire nation. */
  if(!object(country)||number(country,0)!=i+1||!flag(country,0x2c))return 0;
  members++;
 }
 return members!=0;
}
static MilitaryRule2936 military_rule2936(const VictoryProgress2928*v){
 return (MilitaryRule2936){v->minCities,v->minCaptures,v->needCities,v->needOpponents,v->needHold,v->minTurn};
}
static MilitaryFacts2936 military_facts2936(const VictoryProgress2928*v){
 return (MilitaryFacts2936){v->ownedCities,v->capturedForeign,v->heldAnchors,v->defeatedOpponents,v->hold,v->currentTurn};
}
static int from_world(P w,P p,P b,VictoryProgress2928 *out){
 P map=field(w,0x288);
 if(!object(map)||!object(field(map,0x1e0))||field(p,0x3e0)!=map)return 0;
 /* Route records keep published city keys. The map API takes its live row-major index. */
 U size=number(map,0x150),map_id=number(map,0x16c),width=number(map,0x178);
 if(map_id==95u){if(width!=171u||number(map,0x17c)!=100u||size!=17100u)return 0;}
 else if(map_id!=5u||width!=159u||!size||size>49152u)return 0;
 Catalog *c=catalog(b);const Route *r=lookup(c,number(w,0x1f8),(int)number(p,0)-1,0);
 if(!r)return 0;
 P roster=field(w,0x290),first=field(roster,0x28),last=field(roster,0x30);
 /* Retain ordinary compatibility for pre-expansion saves whose roster has
  * no matching authenticated opening. Do not borrow another era's actors. */
 if(!object(first)||last<first||last-first!=(P)r->actorCount*sizeof(P))return 0;
 describe(c,r,out);
 U currentCountry=number(field(p,8),0);int identity=country_same2937(r->era,currentCountry,r->country);
 for(U j=0;j<out->claimCount;j++)if(out->claims[j].target==currentCountry)identity=1;
 /* Keep the world recognised, so an unrelated/unsupported changed identity
  * cannot fall back to the removed short-victory branch. Legitimate saved
  * declarations remain bound to their original era and roster actor. */
 out->unsupportedIdentity=!identity;
 MapNameContext2937 mapNames={map,b};
 U available=0;
 for(U j=0;j<r->count;j++){
  U resolved;
  if(!map_goal_tile2937(r->era,out->tiles[j],persisted_city_name2937,&mapNames,&resolved)){
   out->availableMask&=~(1u<<j);continue;
  }
  out->tiles[j]=resolved;
  U tile=east95_area_index(map_id,resolved);P area=tile<size?clean(((P(*)(P,U))(b+0x1b9948))(map,tile)):0;
  if(!area||number(area,8)!=tile||!city(area,map)){out->availableMask&=~(1u<<j);continue;}
  if(r->strategicMask&(1u<<j))available++;
  if(field(area,0x120)==p){
   if(r->strategicMask&(1u<<j))out->heldAnchors++;
   if(r->stageMask&(1u<<j))out->stageHeld++;
   out->heldMask|=1u<<j;
  }
 }
 /* A missing/destroyed mandatory city never silently substitutes an easier
  * victory. Unmatched pre-expansion rosters were handled before this point. */
 out->oldMap=available<out->needCities||((out->availableMask&r->requiredMask)!=r->requiredMask);
 int round=((int(*)(P,const char*))(b+0x1ddc9c))(field(w,8),"GameRound");
 out->currentTurn=round>0?(U)round:0;
 P head=p+0x50,node=field(head,8),prev=head;
 P count=*(const P*)(p+0x60);
 if(count>size)return 0;
 for(P i=0;i<count;i++){
  if(!object(node)||node==head||field(node,0)!=prev)return 0;
  P a=field(node,16);
  if(!object(a)||field(a,0x120)!=p||field(a,0x1d0)!=map)return 0;
  if(city(a,map)){
   out->ownedCities++;
   U live=stable_tile2936(map_id,number(a,8)),published,actorIndex;
   const OpeningCity*q=map_opening_tile2937(r->era,live,persisted_city_name2937,&mapNames,&published)?
    opening_city2936(c,r,published):0;
   if(q){if(q->polity!=r->polity)out->capturedForeign++;}
   else if(map_added_opening_actor2937(r->era,live,persisted_city_name2937,&mapNames,&actorIndex)&&actorIndex<r->actorCount){
    const OpeningActor*opening=c->actors+r->actorStart+actorIndex;
    if(opening->actor==actorIndex&&opening->polity!=r->polity)out->capturedForeign++;
   }
  }
  prev=node;node=field(node,8);
 }
 if(node!=head||field(head,0)!=prev)return 0;
 out->stageComplete=(out->stageAnchors||out->stageCities)&&out->stageHeld>=out->stageAnchors&&out->ownedCities>=out->stageCities;
 for(U j=0;j<r->opponentCount;j++)if(opponent_defeated2936(c,r,c->opponents+r->opponentStart+j,w,p,map,b))out->defeatedOpponents++;
 out->hold=held_rounds2936(w,p,b,2,out->currentTurn);
 MilitaryRule2936 rule=military_rule2936(out);MilitaryFacts2936 facts=military_facts2936(out);
 out->militaryReady=identity&&!out->oldMap&&((out->heldMask&r->requiredMask)==r->requiredMask)&&strategy_military_ready2936(&rule,&facts);
 out->progressScore=strategy_progress2936(&rule,&facts);
 out->complete=out->militaryReady&&strategy_complete2936(&rule,&facts);
 U allCentres=0;for(U mask=r->strategicMask;mask;mask>>=1)allCentres+=mask&1u;
 out->strategicScore=strategy_score2936(&rule,&facts,allCentres,r->opponentCount);
 if(out->complete)out->qualifiedKind=1;
 for(U j=0;j<out->claimCount;j++){
  VictoryClaim2936*q=out->claims+j;q->completedClaim=currentCountry==q->target&&!country_same2937(r->era,currentCountry,r->country);
  for(U k=0;k<q->coreCount;k++){
   U resolved;if(!map_goal_tile2937(r->era,q->tiles[k],persisted_city_name2937,&mapNames,&resolved))continue;
   q->tiles[k]=resolved;
   if(held_city2936(map,p,b,resolved)){q->heldCores++;q->heldMask|=1u<<k;}
  }
  q->hold=held_rounds2936(w,p,b,100+q->target,out->currentTurn);
  MilitaryRule2936 qr={q->minCities,q->minCaptures,q->coreCount,q->needOpponents,out->needHold,out->minTurn};
  MilitaryFacts2936 qf={out->ownedCities,out->capturedForeign,q->heldCores,out->defeatedOpponents,q->hold,out->currentTurn};
  q->ready=q->completedClaim&&strategy_military_ready2936(&qr,&qf);
  q->complete=q->ready&&strategy_complete2936(&qr,&qf);
  q->score=strategy_score2936(&qr,&qf,q->coreCount,r->opponentCount);
  if(q->complete&&(!out->complete||q->score>out->strategicScore)){out->complete=1;out->qualifiedKind=j+2;out->strategicScore=q->score;}
 }
 return 1;
}
int victory_progress2928(P world,P b,VictoryProgress2928 *out){
 P w=clean(world);if(!out)return 0;P p=local_player(w,b);
 return p&&from_world(w,p,b,out);
}
/* The author saves a per-run nonce even in manual slots. The stock HQ
 * country-clear record and this nonce serve different purposes. A new game
 * with the same country must still be able to complete its own route. */
#pragma clang section text=".text" rodata=".rodata"
enum { FIRST=1,DEFERRED,CONFIRMED,FINISHED };
extern int victory_profile_receipt2928(P b,P nonce,U ident,int write);
extern int frontier_player_loaded_finished2928(P world,P base);
extern int equipment_checkpoint107(P k,P b);
static Catalog *choice_cache(P b){return (void*)(b+VICTORY_CATALOG);}
static Receipts92 *bank(P b){return (void*)(b+JL_RECEIPTS92);}
static ReceiptKey92 choice_key(P w,P player){return (ReceiptKey92){ROUTE_DOMAIN,number(w,0x1f8),number(player,0),1};}
static int remember_pair2936(Receipts92*s,ReceiptKey92 k,U lo,U hi){
 if(s->activeToken||s->loading)return 0;
 U token=(U)receipts_command92(s,s->live.revision,161,0);
 if(!token)return 0;
 if(receipts_command92(s,k.domain,162,k.field)&&receipts_command92(s,k.entity,163,k.subject)&&
    receipts_command92(s,lo,166,hi)&&receipts_command92(s,token,168,0))return 1;
 receipts_command92(s,token,169,0);return 0;
}
static int remember(Receipts92*s,ReceiptKey92 k,U value){return remember_pair2936(s,k,value,CHOICE_SCHEMA);}
static U held_rounds2936(P w,P p,P b,U field,U round){
 ReceiptKey92 k=choice_key(w,p);k.field=field;
 const Receipt92*r=receipts_lookup92(&bank(b)->live,k);
 return r&&r->hi<=round&&round-r->hi<=1&&r->lo<=65535?r->lo:0;
}
static int hold_observation2936(P w,P p,P b,U field,U round,int ready){
 ReceiptKey92 k=choice_key(w,p);k.field=field;Receipts92*s=bank(b);
 const Receipt92*r=receipts_lookup92(&s->live,k);
 U next=strategy_next_hold2936(r?r->hi:0,r?r->lo:0,round,ready,r&&r->lo<=65535);
 if(r&&r->lo==next&&r->hi==round)return 0;
 /* Unknown/incomplete worlds require no row until their first qualifying
  * observation; a lost qualifying streak does get reset in the saved bank. */
 if(!r&&!ready)return 0;
 return remember_pair2936(s,k,next,round);
}
static int observe_progress2936(P w,P p,P b,VictoryProgress2928*v){
 int changed=hold_observation2936(w,p,b,2,v->currentTurn,v->militaryReady);
 for(U i=0;i<v->claimCount;i++)changed|=hold_observation2936(w,p,b,100+v->claims[i].target,v->currentTurn,v->claims[i].ready);
 if(changed)return from_world(w,p,b,v);
 return 1;
}
static int profile(P b,ReceiptKey92 k,int record){
 Catalog*s=choice_cache(b);P nonce=((P(*)(void))(b+0x1770000))();
 if(!nonce)return -1;
 if(!record&&s->nonce==nonce&&s->claimed>=0)return s->claimed;
 int status=victory_profile_receipt2928(b,nonce,(k.entity<<8)|k.subject,record==1);
 s->nonce=nonce;s->claimed=status;return status;
}
static P active(P w,P b){
 P p=local_player(w,b);if(!p||clean(((P(*)(P))(b+0x1b74dc))(field(w,0x290)))!=p)return 0;
 return p;
}
static P milliseconds(P b){
 long t[2]={0,0};
 return ((int(*)(int,long*))(b+0x159520))(1,t)?0:(P)t[0]*1000+(P)t[1]/1000000;
}
static void finished(P w,P p,P b);
static int choice(P w,P p,P b,int force){
 Catalog*c=choice_cache(b);Receipts92*s=bank(b);
 if(!p||s->activeToken||s->loading||s->version!=R92_VERSION||c->writing)return 0;
 if(c->pendingNonce&&c->pendingWorld==w&&c->pendingKernel==field(w,8)&&
    c->pendingNonce==((P(*)(void))(b+0x1770000))()){
  P t=milliseconds(b);
  if(!t||t>=c->retryAt){c->retryAt=t+2000;finished(w,p,b);}
  return FINISHED;
 }
 if(flag(w,0x219)||frontier_player_loaded_finished2928(w,b))return FINISHED;
 if(flag(p,0x2c))return 0;
 ReceiptKey92 k=choice_key(w,p);
 const Receipt92*r=receipts_lookup92(&s->live,k);
 if(r){
  if(r->hi!=CHOICE_SCHEMA||r->lo<FIRST||r->lo>FINISHED)return 0;
  if(r->lo==FINISHED)return FINISHED;
 }else{
  if(!force){
   P now=milliseconds(b);
   if(now){
    if(c->observed==w&&now>=c->at&&now-c->at<450)return 0;
    c->observed=w;c->at=now;
   }
  }
 }
 /* A banked offer is not an irrevocable military victory. Re-check actual
  * control, eliminated opponents and the legally completed declaration at
  * the instant the player asks to settle. Old domain 2928001 choices cannot
  * silently become victories under this revision. */
 VictoryProgress2928 v;if(!from_world(w,p,b,&v)||!observe_progress2936(w,p,b,&v)||!v.complete)return 0;
 r=receipts_lookup92(&s->live,k);
 if(((int(*)(P))(b+0x1fe440))(p))return 0;
 int already=profile(b,k,0);
 if(already==1)return FINISHED;
 if(r)return (int)r->lo;
 return remember(s,k,FIRST)?FIRST:0;
}
int victory_choice_state2928(P world,P b){
 P w=clean(world);return choice(w,active(w,b),b,0);
}
VICTORY_ENTRY2928 U victory_score2936(P country){
 P b=ui_base50(),k=clean(((P(*)(void))(b+0x1dcb3c))());
 P w=object(k)?clean(((P(*)(P,const char*))(b+0x1dd674))(k,"Battle")):0;
 P p=object(w)&&field(w,8)==k?local_player(w,b):0;
 if(p&&p==clean(country)){
  const Receipt92*r=receipts_lookup92(&bank(b)->live,choice_key(w,p));VictoryProgress2928 v;
  if(r&&r->hi==CHOICE_SCHEMA&&r->lo==CONFIRMED&&from_world(w,p,b,&v)&&v.complete)
   return v.strategicScore;
 }
 return ((U(*)(P))(b+0x1fe8e0))(country);
}
VICTORY_ENTRY2928 void victory_settlement2936(P stage,U era,U country,U score,P result){
 P b=ui_base50(),k=field(clean(stage),0x10);
 P w=object(k)?clean(((P(*)(P,const char*))(b+0x1dd674))(k,"Battle")):0;
 P p=object(w)&&field(w,8)==k?local_player(w,b):0;
 if(p&&number(w,0x1f8)==era){
  const Receipt92*r=receipts_lookup92(&bank(b)->live,choice_key(w,p));VictoryProgress2928 v;
  if(r&&r->hi==CHOICE_SCHEMA&&r->lo==CONFIRMED&&from_world(w,p,b,&v)&&v.complete){
   /* A declaration changes CountrySettings, but its first conquest victory
    * belongs to the original selected country/era row, not the new flag. */
   country=v.countryId;
  }
 }
 ((void(*)(P,U,U,U,P))(b+0x237174))(stage,era,country,score,result);
}
/* Called by the existing atomic World writer. A short write, sync error,
 * failed rename or a save to a different filename cannot acknowledge us. */
VICTORY_ENTRY2928 int victory_checkpoint_file2928(const char *path,P b,U committed){
 Catalog*c=choice_cache(b);if(!c->writing||!path)return 0;
 const char*leaf=path;for(const char*p=path;*p;p++)if(*p=='/')leaf=p+1;
 U i=0;while(c->name[i]&&c->name[i]==leaf[i])i++;
 if(c->name[i]||leaf[i])return 0;
 if(committed)c->ack=1;return 1;
}
static int persist(P w,P b,ReceiptKey92 k,U old,U next){
 Catalog*c=choice_cache(b);Receipts92*s=bank(b);
 int len=((int(*)(char*,P,const char*,...))(b+0x158f10))(c->name,sizeof(c->name),"conquest%u.sav",k.entity);
 if(len<1||(U)len>=sizeof(c->name)||!remember(s,k,next))return 0;
 c->ack=0;c->writing=1;
 ((void(*)(P,const char*))(b+0x1b0920))(w,c->name);
 c->writing=0;
 if(c->ack)return 1;
 /* During this synchronous call no map command can run. Restore only our
  * row, even if the receipt counter has reached the revision ceiling. */
 Receipt92*r=(Receipt92*)receipts_lookup92(&s->live,k);
 if(r&&r->lo==next&&r->hi==CHOICE_SCHEMA)r->lo=old;
 return 0;
}
static int ready_for_player(P w,P p,P b){
 if(!p||flag(w,0x219)||clean(((P(*)(P))(b+0x1b74dc))(field(w,0x290)))!=p)return 0;
 return choice(w,p,b,1)==CONFIRMED&&profile(b,choice_key(w,p),0)==0;
}
static void finished(P w,P p,P b){
 Catalog*c=choice_cache(b);ReceiptKey92 k=choice_key(w,p);
 c->pendingNonce=((P(*)(void))(b+0x1770000))();c->pendingWorld=w;c->pendingKernel=field(w,8);
 if(equipment_checkpoint107(c->pendingKernel,b)&&profile(b,k,1)==1){
  remember(bank(b),k,FINISHED);c->pendingNonce=0;
 }
}
/* The diplomatic dispatcher can reuse a cached result without re-running
 * its goal callback. Authorise BEFORE invoking either scoring function,
 * since those original functions also issue rewards and save HQ state. */
static int score_authority2936(P w,P p,P b){
 VictoryProgress2928 v;if(!p||flag(p,0x2c)||!from_world(w,p,b,&v))return -1;
 ReceiptKey92 k=choice_key(w,p);const Receipt92*r=receipts_lookup92(&bank(b)->live,k);
 if((r&&r->hi==CHOICE_SCHEMA&&r->lo==FINISHED)||profile(b,k,0)==1||frontier_player_loaded_finished2928(w,b))return 2;
 return r&&r->hi==CHOICE_SCHEMA&&r->lo==CONFIRMED&&v.complete?1:0;
}
static void suppress_cached_diplomatic_result2936(P w,P b){
 if(flag(w,0x219)||clean(((P(*)(void))(b+0x203d658))())!=w)return;
 /* The dispatcher ignores the score return value. Its bit3 is the existing
  * 'do not open results this tick' gate; a fresh legal win clears that bit
  * at 20438a0. Preserve bit1 (already-issued rewards), invalidate only the
  * unconfirmed win/classification caches, and request fresh classification.
  * Widths match the original STRB / STR instructions, not adjacent globals. */
 U flags=*(U*)(b+0x39ffa6c);*(U*)(b+0x39ffa6c)=(flags&~5u)|8u;
 *(unsigned char*)(b+0x3f7a950)=0;
 *(U*)(b+0x3f7a954)=0;
 *(unsigned char*)(b+0x3f7a958)=0;
 *(unsigned char*)(b+0x3f7a928)=1;
}
/* Public result screen's normal World::CalculateScore entry. Inactive games
 * pass straight through. The original Stage first-clear set remains the
 * authority for ordinary conquest funding and is serialized in the same HQ
 * as the wallet; the repeat path can only update best grade/unique prizes. */
VICTORY_ENTRY2928 int victory_stock_result2928(P world){
 P b=ui_base50(),w=clean(world),p=local_player(w,b);
 int authority=score_authority2936(w,p,b);
 if(authority==0)return 0;
 if(authority==2)return 3;
 int grade=((int(*)(P))(b+0x1b5160))(world);
 if(authority==1&&grade>0)finished(w,p,b);
 return grade;
}
/* Diplomacy can finish on a later engine tick, including after process
 * death between a durable player choice and the next calculation. Observe
 * its verified profile/journal success at that tick too. */
VICTORY_ENTRY2928 int victory_diplomatic_score2928(P world){
 P b=ui_base50(),w=clean(world);
 P p=local_player(w,b);int authority=score_authority2936(w,p,b);
 if(authority==0){suppress_cached_diplomatic_result2936(w,b);return 0;}
 if(authority==2)return 3;
 int grade=((int(*)(P))(b+0x2043128))(world);
 if((*(const U*)(b+0x39ffa6c)&3u)!=3u||!object(w)||
    clean(((P(*)(void))(b+0x203d658))())!=w)return grade;
 if(!p||authority!=1)return grade;
 ReceiptKey92 k=choice_key(w,p);const Receipt92*r=receipts_lookup92(&bank(b)->live,k);
 if(r&&r->hi==CHOICE_SCHEMA&&r->lo>=FIRST&&r->lo<FINISHED)finished(w,p,b);
 return grade;
}
int victory_choice_action2928(P s,P b,U action){
 P scene=clean(s);if(!object(scene)||(action!=1&&action!=2))return 0;
 P w=field(scene,0x2d0),k=field(scene,8);
 if(!object(w)||!object(k)||field(w,8)!=k||clean(((P(*)(P,const char*))(b+0x1dd674))(k,"Battle"))!=w)return 0;
 P p=active(w,b);int state=choice(w,p,b,1);
 if(state<FIRST||state>=FINISHED)return 0;
 ReceiptKey92 key=choice_key(w,p);
 if(action==1)return state==DEFERRED||(state==FIRST&&persist(w,b,key,FIRST,DEFERRED));
 if(profile(b,key,2)!=0||!equipment_checkpoint107(k,b))return 0;
 if(state!=CONFIRMED&&!persist(w,b,key,(U)state,CONFIRMED))return 0;
 /* Go through World::CheckGameOver and SceneBattle's own result dispatcher.
  * Ordinary and diplomatic modes use different original dispatchers. */
 if(((int(*)(P))(b+0x1b3efc))(w)){
  if(flag(w,0x219))((void(*)(P))(b+0x1ea8c8))(scene);
 }else{
  ((void(*)(P,P))(b+0x20433c4))(scene,k);
 }
 return 1;
}
#pragma clang section text=".text147" rodata=".rodata147"
int victory_ordinary2928(P world,U condition,unsigned char *result,P b){
 int original=((int(*)(P,U,unsigned char*))(b+0x1c6200))(world,condition,result);
 if(!result)return original;
 P w=clean(world),p=local_player(w,b);
 VictoryProgress2928 v;
 if(!p||!from_world(w,p,b,&v))return original;
 /* Losing remains an engine decision. Old short conquest/side goals can
  * no longer settle a world governed by the military strategy catalogue. */
 if(original&&!*result)return original;
 if(!ready_for_player(w,p,b)){*result=0;return 0;}
 *result=1;return 1;
}
static int duplicate_template(P mgr){
 P first=field(mgr,0x28),last=field(mgr,0x30);
 if(!first||last<first||last-first>255*sizeof(P))return 0;
 H ids[255];U n=0;
 for(P it=first;it<last;it+=sizeof(P)){
  P p=field(it,0),cfg=field(p,8);if(!cfg)return 0;U id=number(cfg,0);
  if(!id||id>65535)return 0;
  for(U i=0;i<n;i++)if(ids[i]==id)return 1;
  ids[n++]=(H)id;
 }
 return 0;
}
int victory_diplomacy2928(P kernel,U *summary,int *classic,int *alive,P world,P b){
 int original=((int(*)(P,U*,int*,int*))(b+0x207407c))(kernel,summary,classic,alive);
 if(!classic||!alive||!summary)return original;
 P w=clean(world);
 if(!object(w)||field(w,8)!=clean(kernel)||clean(((P(*)(void))(b+0x203d658))())!=w)return original;
 P p=local_player(w,b);VictoryProgress2928 v;
 if(!p||!from_world(w,p,b,&v))return original;
 if(flag(p,0x2c))return original;
 if(!ready_for_player(w,p,b)){
  /* A mutable peace/alliance is not the military victory checkbox which
   * the removed fixed-camp system used to feed this dispatcher. */
  if(original==1||*classic){*classic=0;return 0;}
  return original;
 }
 if(original==1)return original;
 if(original==0 && *alive==1)return 1;
 /* Stock rejects duplicate national templates before testing the player's
  * survival. Only handle that known roster on eras without authored
  * diplomatic objectives, after the same original survival classifier. */
 if(original<0 && !*alive && duplicate_template(field(w,0x290))){
  P meta=clean(((P(*)(U))(b+0x2031e84))(number(w,0x1f8)));
  if(meta&&number(meta,4)==1&&number(meta,0x18)==1&&!number(meta,0x44)&&
     ((int(*)(P,U,P,P))(b+0x2042ae0))(p,0,0,0)==1){*alive=1;return 1;}
 }
 return original;
}
