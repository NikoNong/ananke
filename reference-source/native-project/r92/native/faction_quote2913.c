/* Shared, finite recruitment support and per-scene port trade quotations.
 * Original author skills, availability checks, factories, +/- arithmetic and
 * resource writers remain in the call chain. No global price table is edited. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "faction_quote2913.h"
#include "faction_runtime2913.h"
#include "undo178.h"
#include "army_identity2918.h"
#include "ai_trade2922.h"
#include "opponent2922.h"
#include "actions92.h"
#include "history92.h"
#include "battle72.h"
#include "city_recruitment2930.inc"

#define FQ_STATE2913 (JL_FACTION_RUNTIME2913+0x5800ul)
#define FQ_MAX2913 2147483647u
#define FQ_MAGIC2913 0x46513239u
typedef struct {
 R92U magic,buy_busy,trade_busy,tracked,discount;
 R92P scene,country,country_cfg;
 R92U country_id;
 int level,boost[3],balance[3];
 R92P buy_country,buy_area;
 R92U buy_army;
} FactionQuoteState2913;
_Static_assert(sizeof(FactionQuoteState2913)<=0x800,"quote transient window");
_Static_assert(FQ_STATE2913+0x800ul==JL_UNDO178,"quote window ends before undo178");
_Static_assert(sizeof(FactionTradeQuote2922)==96,"trade quote has no padding or pointer table");

extern int faction_buy_original2913(R92P,R92U,R92U,R92U);
extern int faction_trade_commit_original2913(R92P);
extern void faction_trade_add_original2913(R92P,R92P,R92P);
extern void faction_trade_sub_original2913(R92P,R92P,R92P);

static R92P clean2913(R92P p){return p&0x00fffffffffffffful;}
static int valid2913(R92P p){p=clean2913(p);return p>=65536ul&&!(p&7ul);}
static R92P ptr2913(R92P p,R92U off){return valid2913(p)?clean2913(*(R92P*)(clean2913(p)+off)):0;}
static int word2913(R92P p,R92U off){return *(int*)(clean2913(p)+off);}
static void set2913(R92P p,R92U off,int v){*(int*)(clean2913(p)+off)=v;}
static FactionQuoteState2913 *state2913(R92P b){return (void*)(b+FQ_STATE2913);}
__attribute__((used)) void faction_quote_clear2913(R92P b){
 if(!b)return;
 FactionQuoteState2913 *s=state2913(b);
 unsigned char *p=(void*)s;
 for(R92U i=0;i<sizeof(*s);i++)p[i]=0;
 s->magic=FQ_MAGIC2913;
 army_identity_clear2918(b);
}
__attribute__((used)) int faction_quote_idle2913(R92P b){
 if(!b)return 0;
 const FactionQuoteState2913 *s=state2913(b);
 return s->magic!=FQ_MAGIC2913||(!s->buy_busy&&!s->trade_busy);
}
static FactionQuoteState2913 *ready2913(R92P b){
 FactionQuoteState2913 *s=state2913(b);
 if(s->magic!=FQ_MAGIC2913)faction_quote_clear2913(b);
 return s;
}
static FactionCost2913 original_quote2913(R92P building,R92U army,R92P b){
 return ((FactionCost2913(*)(R92P,R92U))(b+0x1c13300))(building,army);
}
static void unpack2913(FactionCost2913 p,int v[3]){v[0]=p.economy;v[1]=p.supplies;v[2]=p.culture;}
static FactionCost2913 pack2913(const int v[3]){return (FactionCost2913){v[0],v[1],v[2]};}
#include "ai_development2934.inc"
static R92P quote_area2913(R92P building,R92P *country){
 R92P a=ptr2913(building,0),c=ptr2913(a,0x120);
 if(!a||!c||ptr2913(a,0xe8)!=clean2913(building)||
    !ptr2913(c,0x3e0)||ptr2913(a,0x1d0)!=ptr2913(c,0x3e0))return 0;
 *country=c;return a;
}
FactionCost2913 faction_quote_cost2913(R92P building,R92U army,R92P b){
 R92P c=0,a=quote_area2913(building,&c);
 FactionQuoteState2913 *s=ready2913(b);
 ArmyIdentityScope2918 scope;
 army_identity_enter2918(&scope,s->buy_busy==2?0:c,army,b);
 FactionCost2913 raw=original_quote2913(building,army,b),result=raw;
 int price[3],out[3];
 if(s->buy_busy){
  /* Keep the previously reserved complete price during this exact factory. */
  if(s->buy_busy==1&&s->buy_area==ptr2913(building,0)&&s->buy_army==army&&
     faction_recruit_locked2913(s->buy_country,s->buy_area,army,out,b))result=pack2913(out);
 }else if(a){
  unpack2913(raw,price);
  if(faction_recruit_preview2913(c,a,army,price,out,b))result=pack2913(out);
 }
 army_identity_leave2918(&scope,b);
 return result;
}
int faction_quote_buy2913(R92P c,R92U army,R92U tile,R92U mode,R92P b){
 FactionQuoteState2913 *s=ready2913(b);
 if(s->buy_busy||s->trade_busy)return 0;
 s->buy_busy=mode?2u:1u;
 if(mode){
  int ok=faction_buy_original2913(c,army,tile,mode);
  s->buy_busy=0;return ok;
 }
 ArmyIdentityScope2918 scope;
 army_identity_enter2918(&scope,c,army,b);
 R92P kernel=((R92P(*)(void))(b+0x1dcb3c))();
 R92P database=ptr2913(kernel,0x168);
 /* The public factory rejects unknown ArmySettings before asking its quote.
  * Keep that order: the original quote assumes a successful settings lookup. */
 if(!database||!((R92P(*)(R92P,R92U))(b+0x19762c))(database,army)){
  army_identity_leave2918(&scope,b);s->buy_busy=0;return 0;
 }
 R92P map=ptr2913(c,0x3e0);
 R92P a=map?clean2913(((R92P(*)(R92P,R92U))(b+0x1b9948))(map,tile)):0;
 R92P building=ptr2913(a,0xe8);
 int price[3],out[3];
 /* Preserve the engine's parent-area/availability ownership rules for normal
  * purchases. Only runtime's perk eligibility requires directly owned places. */
 if(!building||ptr2913(building,0)!=a||ptr2913(a,0x1d0)!=map){
  army_identity_leave2918(&scope,b);s->buy_busy=0;return 0;
 }
 /* Check the actual spawn cell before reserving a recruitment credit. */
 if(city_recruit_live_occupied2930(a,b)){
  army_identity_leave2918(&scope,b);s->buy_busy=0;return 0;
 }
 s->buy_country=clean2913(c);s->buy_area=a;s->buy_army=army;
 unpack2913(original_quote2913(building,army,b),price);
 /* Recheck the current complete skill/faction-adjusted quotation before any
  * quota reservation or original debit. Preview is read-only. */
 if(valid2913(c)&&*(unsigned char*)(clean2913(c)+0x138)&&opponent2922_active(b)){
  int final_price[3]={price[0],price[1],price[2]};
  faction_recruit_preview2913(c,a,army,price,final_price,b);
  if(!ai_development_allowed2934(c,a,army,final_price,b)){
   army_identity_leave2918(&scope,b);s->buy_busy=0;return 0;
  }
 }
 /* reserve commits any quota debit and closes its receipt before returning.
  * All mode-0 purchases get an inflight lock; a failed reserve rejects buying. */
 if(!faction_recruit_reserve2913(c,a,army,price,out,b)){
  army_identity_leave2918(&scope,b);s->buy_busy=0;return 0;
 }
 int ok=faction_buy_original2913(c,army,tile,mode);
 faction_recruit_finish2913(ok==1,b);
 army_identity_leave2918(&scope,b);
 s->buy_busy=0;
 return ok;
}

/* Only the observed standard matrix is changed. Unknown rules are untouched.
 * M[source][target] is source units paid per target unit; route 0->1 is 5->4. */
static const int original_matrix2913[9]={1,5,10,5,1,8,4,2,1};
static int matrix2913(R92P scene,R92U discount){
 for(R92U i=0;i<9;i++)if(word2913(scene,0x27c+4*i)!=(i==1&&discount?4:original_matrix2913[i]))return 0;
 return 1;
}
static int boosts2913(R92P c,int level,int out[3]){
 for(R92U i=0;i<3;i++)out[i]=word2913(c,0x3cc+4*i);
 if(level<1||level>6)return 0;
 if(level!=6)return 1;
 /* Building level 6 keeps the original integer market roll and float32
  * rounding. These are the proven inclusive ranges, never a country trait. */
 return out[0]>=1&&out[0]<=10&&out[1]>=1&&out[1]<=8&&out[2]>=1&&out[2]<=8;
}
static int balances2913(R92P c,int out[3]){
 for(R92U i=0;i<3;i++){
  R92U v=(R92U)word2913(c,0x70+4*i)^0x7ead3u;
  if(v>FQ_MAX2913)return 0;
  out[i]=(int)v;
 }
 return 1;
}

__attribute__((used)) int faction_trade_lot2922(R92U balance,R92U rate,R92U level,R92U boost,R92U *paid,R92U *gained){
 if(!paid||!gained)return 0;
 *paid=*gained=0;
 if(!balance||balance>FQ_MAX2913||!rate||rate>10||level<1||level>6)return 0;
 R92U lots=balance/rate;if(!lots)return 0;
 R92U step=lots>4?lots/5:1;
 /* Preserve the original pair of integer divisions before multiplication. */
 R92U gain=(balance/lots)/rate*step;
 if(level==6){
  if(!boost||boost>10)return 0;
  /* Explicit float32 stages prevent fused multiply-add changing rounding. */
  volatile float roll=(float)boost/10.0f;
  volatile float factor=roll+1.0f;
  volatile float product=factor*(float)gain;
  volatile float rounded=product+0.5f;
  if(rounded<1.0f||rounded>=2147483648.0f)return 0;
  gain=(R92U)(int)rounded;
 }
 *paid=step*rate;*gained=gain;return gain&&*paid<=balance;
}

__attribute__((used)) R92U faction_trade_market2922(R92P country,R92P area,R92P b){
 R92P c=clean2913(country),a=clean2913(area),map=ptr2913(c,0x3e0);
 if(!valid2913(c)||!valid2913(a)||!valid2913(map)||ptr2913(a,0x1d0)!=map||ptr2913(a,0x120)!=c)return 0;
 R92U tile=(R92U)word2913(a,8);
 if(tile>=49152u||clean2913(((R92P(*)(R92P,R92U))(b+0x1b9948))(*(R92P*)(c+0x3e0),tile))!=a)return 0;
 R92P building=ptr2913(a,0xe8),cfg=ptr2913(building,8),body=ptr2913(building,0xd8);
 if(!valid2913(building)||!valid2913(cfg)||!valid2913(body)||ptr2913(building,0)!=a||
    word2913(cfg,4)!=9||!*(unsigned short*)(body+0x44))return 0;
 R92U level=((R92U(*)(R92P))(b+0x1f0990))(area);
 return level>=1&&level<=6?level:0;
}
__attribute__((used)) int faction_trade_quote2922(R92P country,R92P area,R92U source,R92U target,FactionTradeQuote2922*out,R92P b){
 if(!out)return 0;
 *out=(FactionTradeQuote2922){0};
 if(source>2||target>2||source==target)return 0;
 R92P c=clean2913(country),a=clean2913(area),cfg=ptr2913(c,8);
 R92U level=faction_trade_market2922(country,area,b);
 if(!level||!valid2913(cfg))return 0;
 R92P k=((R92P(*)(void))(b+0x1dcb3c))(),db=ptr2913(k,0x168);
 if(!valid2913(db))return 0;
 /* Same ConquerExchangeSettings API and three fields as scene Init.
  * Validate the vector before entering its original unchecked lookup. */
 R92P first=ptr2913(db,0x2838),last=ptr2913(db,0x2840),end=ptr2913(db,0x2848);
 if(!valid2913(first)||last<first||end<last||(last-first)%8||last-first>256)return 0;
 for(R92P p=first;p<last;p+=8)if(!valid2913(ptr2913(p,0)))return 0;
 for(R92U i=0;i<3;i++){
  R92P row=clean2913(((R92P(*)(R92P,R92U))(b+0x19f034))(*(R92P*)(clean2913(k)+0x168),i+1));
  if(!valid2913(row))return 0;
  for(R92U j=0;j<3;j++)if(word2913(row,4+j*4)!=original_matrix2913[i*3+j])return 0;
 }
 int boost[3],balance[3];
 if(!boosts2913(c,(int)level,boost)||!balances2913(c,balance))return 0;
 R92U rate=(R92U)original_matrix2913[source*3+target];
 if(source==0&&target==1&&faction_trade_q2913(c,b)==800)rate=4;
 FactionTradeQuote2922 q={.country=c,.area=a,.building=ptr2913(a,0xe8),.country_cfg=cfg,
  .building_cfg=ptr2913(ptr2913(a,0xe8),8),.country_id=(R92U)word2913(cfg,0),.tile=(R92U)word2913(a,8),
  .source=source,.target=target,.level=level,.rate=rate};
 if(!q.country_id||q.country_id>R92_MAX)return 0;
 for(R92U i=0;i<3;i++){q.boost[i]=(R92U)boost[i];q.balance[i]=(R92U)balance[i];}
 if(!faction_trade_lot2922(q.balance[source],rate,level,q.boost[source],&q.paid,&q.gained)||
    q.gained>FQ_MAX2913-q.balance[target])return 0;
 *out=q;return 1;
}
__attribute__((used)) int faction_trade_pay2922(const FactionTradeQuote2922*q,R92P b){
 if(!q||!valid2913(q->country))return 0;
 R92P c=q->country;Receipts92*rs=(void*)(b+JL_RECEIPTS92);
 /* Quote identity remains canonical. Only a current, validated ownership
  * edge may supply the original tagged Country to stock resource writers. */
 if(!valid2913(q->area))return 0;
 R92P nativeCountry=*(R92P*)(clean2913(q->area)+0x120);
 if(!valid2913(nativeCountry)||clean2913(nativeCountry)!=c)return 0;
 if(!*(unsigned char*)(c+0x138)||!opponent2922_enabled(b)||!turns_begin_settling92(c,b)||
    rs->loading||rs->activeToken||!history_ready92(b)||!actions_idle92(b)||!battle_idle72(b)||undo_in_progress178(b))return 0;
 R92U owner=turns_native92(c,184,0,b),seq=turns_native92(c,181,0,b);
 const Receipt92*attempt=receipts_lookup92(&rs->live,(ReceiptKey92){AI_TRADE2922_DOMAIN,owner,0,1});
 if(!owner||!seq||!attempt||attempt->lo!=seq||attempt->hi!=q->country_id)return 0;
 const Receipt92*paid=receipts_lookup92(&rs->live,(ReceiptKey92){AI_TRADE2922_DOMAIN,owner,0,2});
 if(paid&&paid->lo>=seq)return 0;
 FactionQuoteState2913*s=ready2913(b);if(s->buy_busy||s->trade_busy)return 0;
 s->trade_busy=1;
 FactionTradeQuote2922 current;
 int same=faction_trade_quote2922(c,q->area,q->source,q->target,&current,b);
 const unsigned char*x=(const void*)q,*y=(const void*)&current;
 for(R92U i=0;same&&i<sizeof(current);i++)if(x[i]!=y[i])same=0;
 if(same){
  R92U token=receipts_command92(rs,rs->live.revision,161,0);
  same=token&&receipts_command92(rs,AI_TRADE2922_DOMAIN,162,2)==1&&receipts_command92(rs,owner,163,0)==1&&
   receipts_command92(rs,seq,166,q->country_id)==1&&receipts_command92(rs,token,168,0)==1;
  if(!same&&token)receipts_command92(rs,token,169,0);
 }
 /* This path never invents a market scene or requires a deployed General.
  * Protect the same debit-then-credit sequence as original 0x28c748. */
 if(same){
  static const R92U writers[3]={0x1feef8u,0x1fef70u,0x200108u};
  undo_irreversible178(b,0xF52201u);
  ((void(*)(R92P,int))(b+writers[q->source]))(nativeCountry,-(int)q->paid);
  ((void(*)(R92P,int))(b+writers[q->target]))(nativeCountry,(int)q->gained);
 }
 s->trade_busy=0;return same;
}
static void clear_draft2913(R92P scene){for(R92U i=0;i<6;i++)set2913(scene,0x2ac+4*i,0);}
static void refresh2913(R92P scene,R92P b){
 ((void(*)(R92P))(b+0x28ba4c))(scene);
 ((void(*)(R92P))(b+0x28beb4))(scene);
}
static int capture_trade2913(FactionQuoteState2913 *s,R92P scene,R92P b){
 R92P c=ptr2913(scene,0x2d0);
 int boost[3],bal[3],level=word2913(scene,0x2d8);
 R92P cfg=ptr2913(c,8);
 if(!c||!valid2913(cfg)||!boosts2913(c,level,boost)||!balances2913(c,bal))return 0;
 s->scene=clean2913(scene);s->country=c;s->level=level;
 s->country_cfg=cfg;s->country_id=(R92U)word2913(cfg,0);
 s->discount=faction_trade_q2913(c,b)==800;
 for(R92U i=0;i<3;i++){
  s->boost[i]=boost[i];s->balance[i]=bal[i];
  set2913(scene,0x2a0+4*i,bal[i]);
 }
 set2913(scene,0x280,s->discount?4:5);
 s->tracked=1;return 1;
}
void faction_trade_init2913(R92P scene,R92P b){
 FactionQuoteState2913 *s=ready2913(b);
 if(s->buy_busy||s->trade_busy){
  ((void(*)(R92P))(b+0x28ba4c))(scene);return;
 }
 s->tracked=s->discount=0;s->scene=s->country=0;
 if(scene&&matrix2913(scene,0)){
  R92P c=ptr2913(scene,0x2d0);
  if(c)capture_trade2913(s,scene,b);
 }
 /* Exactly the displaced Init call; Init subsequently performs its own UI refresh. */
 ((void(*)(R92P))(b+0x28ba4c))(scene);
}
static int same_trade2913(FactionQuoteState2913 *s,R92P scene,R92P b){
 R92P c=ptr2913(scene,0x2d0);int bal[3],boost[3];
 int level=word2913(scene,0x2d8);
 if(c!=s->country||ptr2913(c,8)!=s->country_cfg||(R92U)word2913(s->country_cfg,0)!=s->country_id||
    level!=s->level||!matrix2913(scene,s->discount)||
    !c||!boosts2913(c,level,boost)||!balances2913(c,bal)||
    (faction_trade_q2913(c,b)==800)!=s->discount)return 0;
 for(R92U i=0;i<3;i++)if(bal[i]!=s->balance[i]||word2913(scene,0x2a0+4*i)!=bal[i]||
    (level==6&&boost[i]!=s->boost[i]))return 0;
 return 1;
}
static void changed_trade2913(FactionQuoteState2913 *s,R92P scene,R92P b){
 int known=matrix2913(scene,s->discount);
 clear_draft2913(scene);
 s->tracked=0;
 if(known){
  /* Reset only our known matrix. A new/unknown mod table is never overwritten. */
  set2913(scene,0x280,5);
  if(!capture_trade2913(s,scene,b))s->discount=0;
 }
 refresh2913(scene,b);
}
static int draft2913(FactionQuoteState2913 *s,R92P scene){
 int source=word2913(scene,0x270),source_ui=word2913(scene,0x26c);
 if(source<0||source>2||source_ui<0||source_ui>2)return 0;
 int a=word2913(scene,0x274),d=word2913(scene,0x278);
 if(a<0||a>2||d<0||d>2||a==d||a==source||d==source)return 0;
 R92P weighted=0,exactPaid=0;
 for(R92U i=0;i<3;i++){
  int gain=word2913(scene,0x2ac+4*i),spent=word2913(scene,0x2b8+4*i);
  if(gain<0||spent<0||spent>s->balance[i]||
     (R92P)(R92U)(s->balance[i]-spent)+(R92U)gain>FQ_MAX2913)return 0;
  if(i==(R92U)source){if(gain)return 0;}
  else{
   if(spent)return 0;
   weighted+=(R92P)(R92U)gain*(R92U)word2913(scene,0x27c+12*source+4*i);
   if(gain){
    R92U paid,one;
    if(!faction_trade_lot2922((R92U)s->balance[source],(R92U)word2913(scene,0x27c+12*source+4*i),
       (R92U)s->level,(R92U)s->boost[source],&paid,&one)||(R92U)gain%one)return 0;
    exactPaid+=(R92P)((R92U)gain/one)*paid;
   }
  }
 }
 /* Ordinary yield is exact. Level 6 has an ideal upper bound of twice the
  * lots; the actual float32 conversion can round a very large lot upward.
  * A 2^-20 relative margin bounds those two float32 roundings and the final
  * +0.5 at large values, while small integer lots still have a strict 2x bound.
  * This is a validation bound only: the original arithmetic supplies the
  * displayed and paid values. Every cycle's rate product remains far larger
  * than (2 + 2^-20)^legs; no new rounded quote or payout is introduced. */
 R92P paid=(R92U)word2913(scene,0x2b8+4*source);
 return exactPaid==paid&&weighted<=(s->level==6?paid*2u+(paid>>20):paid);
}
static void trade_step2913(R92P k,R92P e,R92P scene,R92P b,int subtract){
 FactionQuoteState2913 *s=ready2913(b);
 void(*stock)(R92P,R92P,R92P)=subtract?faction_trade_sub_original2913:faction_trade_add_original2913;
 if(s->buy_busy||s->trade_busy)return;
 if(!s->tracked||s->scene!=clean2913(scene)){stock(k,e,scene);return;}
 s->trade_busy=1;
 if(!same_trade2913(s,scene,b)||!draft2913(s,scene)){
  changed_trade2913(s,scene,b);s->trade_busy=0;return;
 }
 int before[6];for(R92U i=0;i<6;i++)before[i]=word2913(scene,0x2ac+4*i);
 stock(k,e,scene);
 if(!same_trade2913(s,scene,b))changed_trade2913(s,scene,b);
 else if(!draft2913(s,scene)){
  for(R92U i=0;i<6;i++)set2913(scene,0x2ac+4*i,before[i]);
  refresh2913(scene,b);
 }
 s->trade_busy=0;
}
void faction_trade_add2913(R92P k,R92P e,R92P s,R92P b){trade_step2913(k,e,s,b,0);}
void faction_trade_sub2913(R92P k,R92P e,R92P s,R92P b){trade_step2913(k,e,s,b,1);}
int faction_trade_commit2913(R92P scene,R92P b){
 FactionQuoteState2913 *s=ready2913(b);
 if(s->buy_busy||s->trade_busy)return 0;
 if(!s->tracked||s->scene!=clean2913(scene))return faction_trade_commit_original2913(scene);
 s->trade_busy=1;
 if(!same_trade2913(s,scene,b)||!draft2913(s,scene)){
  changed_trade2913(s,scene,b);s->trade_busy=0;return 0;
 }
 if(word2913(scene,0x2ac)||word2913(scene,0x2b0)||word2913(scene,0x2b4))undo_irreversible178(b,0xF51302u);
 int ok=faction_trade_commit_original2913(scene);
 if(ok==1){
  /* The original scene closes after success. Also make duplicate confirmation
   * harmless if an observer re-enters the same object before destruction. */
  clear_draft2913(scene);
  int bal[3];
  if(balances2913(s->country,bal))for(R92U i=0;i<3;i++){
   s->balance[i]=bal[i];set2913(scene,0x2a0+4*i,bal[i]);
  }
 }
 s->trade_busy=0;return ok;
}
