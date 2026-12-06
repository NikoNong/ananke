/* Normal owner turns originate only at the world's original scheduler calls.
 * Unit begin/end callbacks, extra attacks, reloads and global-round reads
 * cannot allocate turns. All persistent values use the existing world bank. */
#include "turns92.h"
#ifndef CROWNLESS_TURNS_HOST92
#include "active92.h"
#include "harbor_events136.h"
#include "raven_orders138.h"
#include "raven_routes139.h"
#include "raven_extract140.h"
#include "raven_flow141.h"
#include "policy195.h"
#include "faction_ops291305.h"
#include "faction_runtime2913.h"
#include "realism2918.h"
#include "enemy_strength2918.h"
#include "ai_player2922.h"
#include "ai_technology2922.h"
#include "ai_policy2922.h"
#include "ai_trade2922.h"
#endif
static ReceiptKey92 key92(R92U country,R92U field){return (ReceiptKey92){T92_DOMAIN,country,0,field};}
static const Receipt92 *row92(const ReceiptBank92 *b,R92U country,R92U field){return receipts_lookup92(b,key92(country,field));}
static int put92(Receipts92 *s,R92U country,R92U field,R92U lo,R92U hi){
 return receipts_command92(s,T92_DOMAIN,162,field)==1&&receipts_command92(s,country,163,0)==1&&receipts_command92(s,lo,166,hi)==1;
}
R92U turns_value92(const ReceiptBank92 *b,R92U country,R92U field){
 if(!country||country>1048576u)return 0;
 const Receipt92 *r=row92(b,country,1),*active=row92(b,0,2);
 if(field==184)return country;
 if(!r)return 0;
 if(field==181)return r->lo;
 if(field==183)return r->hi;
 return field==182&&active&&active->lo==country?active->hi:0;
}
int turns_transition92(Receipts92 *s,R92U country,R92U phase){
 if(!s||!country||country>1048576u||phase>3||s->loading||s->activeToken)return 0;
 if(receipts_command92(s,R92_VERSION,160,0)!=R92_VERSION)return 0;
 const Receipt92 *a=row92(&s->live,0,2),*r=row92(&s->live,country,1);
 R92U owner=a?a->lo:0,oldPhase=a?a->hi:0,seq=r?r->lo:0,event=r?r->hi:0;
 if(phase==1){
  if(owner==country&&(oldPhase==1||oldPhase==2))return 2;
  if(owner||oldPhase||seq==R92_MAX)return 0;
 }else{
  if((phase==0||phase==3)&&!owner&&!oldPhase)return 2;
  if(owner!=country||!seq||!event)return 0;
  if(phase==oldPhase)return 2;
  if((phase==2&&oldPhase!=1)||(phase==3&&oldPhase!=2)||(phase==0&&oldPhase!=3))return 0;
 }
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 int ok=1;
 if(phase==1){
  event=receipts_command92(s,token,171,0);seq++;
  ok=event&&put92(s,country,1,seq,event)&&put92(s,0,3,seq,event);
 }
 if(phase==0)ok=ok&&put92(s,0,3,0,0);
 ok=ok&&put92(s,0,2,phase?country:0,phase);
 if(!ok){receipts_command92(s,token,169,0);return 0;}
 return receipts_command92(s,token,168,0)==1;
}
int turns_validate92(const ReceiptBank92 *b){
 if(!b||b->count>R92_CAPACITY)return 0;
 R92U count=0;
 for(R92U i=0;i<b->count;i++){
  const Receipt92 *r=b->rows+i;if(r->key.domain!=T92_DOMAIN)continue;count++;
  if(r->key.subject)return 0;
  if(r->key.entity){
   if(r->key.entity>1048576u||r->key.field!=1||!r->lo||!r->hi||r->lo>r->hi||r->hi>b->nextEvent)return 0;
  }else if(r->key.field!=2&&r->key.field!=3)return 0;
 }
 if(!count)return 1;
 const Receipt92 *a=row92(b,0,2),*v=row92(b,0,3);
 if(!a||!v||a->lo>1048576u)return 0;
 if(a->hi==0)return !a->lo&&!v->lo&&!v->hi;
 /* Begin/end callbacks are indivisible save boundaries, so only ACTIVE
  * can occur in an archive. Candidate validation precedes world loading. */
 if(a->hi!=2||!a->lo)return 0;
 const Receipt92 *r=row92(b,a->lo,1);
 return r&&r->lo==v->lo&&r->hi==v->hi;
}
#ifndef CROWNLESS_TURNS_HOST92
#include "world105.h"
#include "turn_timing_runtime2930.inc"
extern void kb2917_challenge_enter(R92P world,R92P b);
typedef struct {R92U depth,fault,enterOwner,enterPhase,fresh,settling;} TurnRuntime92;
static TurnRuntime92 *runtime92(R92P b){return (void *)(b+JL_TURNS92);}
static Receipts92 *receipts92(R92P b){return (void *)(b+JL_RECEIPTS92);}
static R92P pointer92(R92P a,R92P off){return *(R92P *)(a+off)&0x00fffffffffffffful;}
static R92U country_key92(R92P c){
 c&=0x00fffffffffffffful;if(!c)return 0;
 R92U id=*(R92U *)c;return id<1048576u?id+1:0;
}
static R92U scheduled92(R92P c,R92P world,R92P b){
 c&=0x00fffffffffffffful;world&=0x00fffffffffffffful;
 if(!c||!world)return 0;
 R92P m=pointer92(world,0x290);if(!m)return 0;
 if((((R92P (*)(R92P))(b+0x1b74dc))(m)&0x00fffffffffffffful)!=c)return 0;
 R92P first=pointer92(m,0x28),last=pointer92(m,0x30);
 if(!first||last<first||(last-first)%8||last-first>8192)return 0;
 R92U key=country_key92(c),found=0;if(!key)return 0;
 for(R92P p=first;p<last;p+=8){
  R92P other=pointer92(p,0);if(!other)continue;
  if(other==c)found++;
  else if(country_key92(other)==key)return 0;
 }
 return found==1?key:0;
}
__attribute__((used)) void turns_clear92(R92P b){turn_timing_reset2930(b);TurnRuntime92 *t=runtime92(b);*t=(TurnRuntime92){0};}
void turns_enter92(R92P c,R92P world,R92U phase,R92P b){
 /* Android's allocation tag is not part of our canonical pointer keys.
  * The assembly wrapper retains the original x0 for the stock callback;
  * only the added bookkeeping/territory comparisons use clean addresses. */
 c&=0x00fffffffffffffful;world&=0x00fffffffffffffful;
 turn_timing_owner2930(c,world,phase,b);
 TurnRuntime92 *t=runtime92(b);Receipts92 *s=receipts92(b);
 if(t->depth){t->depth++;t->fault=1;return;}
 t->depth=1;t->enterOwner=0;t->enterPhase=phase;t->fresh=0;
 /* Restoring the original world may invoke scheduler code. Candidate
  * receipts remain unpublished and cannot be advanced during that call. */
 if(s->loading)return;
 R92U key=scheduled92(c,world,b);
 if(key&&!t->fault&&phase==1){
  kb2917_challenge_enter(world,b);
  world_open105(world,b);
 }
 int result=key&&!t->fault?turns_transition92(s,key,phase):0;
 if(!result){t->fault=1;return;}
 t->enterOwner=key;t->fresh=result==1;
 if(phase==1&&t->fresh)harbor_normal_slot136(c,b);
 if(phase==1&&t->fresh)faction_ops_snapshot(c,b);
 if(phase==1&&t->fresh)enemy_strength2918_country(c,b);
 if(phase==1&&t->fresh)realism2918_before_begin(c,b);
 if(phase==3&&t->fresh)realism2918_before_end(c,b);
}
void turns_leave92(R92P c,R92U phase,R92P b){
 /* Canonical addresses identify receipts; stock methods must retain the
  * Android allocator tag used by their embedded intrusive-list sentinels. */
 R92P nativeCountry=c;
 /* active_begin92 walks clean linked-list pointers and compares them with
  * c+0x50. Passing a tagged sentinel made every normal slot permanently
  * fault, which disabled subsequent saves and own-turn policy queries. */
 c&=0x00fffffffffffffful;
 TurnRuntime92 *t=runtime92(b);Receipts92 *s=receipts92(b);
 if(!t->depth){t->fault=1;return;}
 if(t->depth>1){t->depth--;return;}
 if(!s->loading&&!t->fault){
  if(t->enterOwner!=country_key92(c)||phase!=(t->enterPhase==1?2u:0u))t->fault=1;
  /* Deferred effects settle only after the complete original country-end
   * routine, before closing phase 3. No Lua command can open this window. */
  if(!t->fault&&phase==0&&t->fresh){
   t->settling=1;
   if(!active_end92(c,b))t->fault=1;
   if(!t->fault)raven_routes_end139(c,b);
   if(!t->fault)raven_extract_end140(c,b);
   if(!t->fault)raven_flow_end141(c,b);
   if(!t->fault)faction_runtime_end2913(c,b);
   if(!t->fault)realism2918_end(c,b);
   t->settling=0;
  }
  if(!t->fault&&!turns_transition92(s,t->enterOwner,phase))t->fault=1;
  if(!t->fault&&phase==2&&t->fresh){
   t->settling=2;
   if(!active_next_begin92(c,b))t->fault=1;
   /* 需求H：国策的回合开始结算与原城中文案同一窗口；失败只跳过本回合，不置 fault。 */
   if(!t->fault)faction_ops_apply_produce(c,b);
   if(!t->fault)policy_begin195(c,b);
   if(!t->fault)faction_ops_periodic(c,b);
   if(!t->fault)faction_runtime_begin2913(c,b);
   if(!t->fault)realism2918_begin(c,b);
   if(!t->fault)ai_player2922_country_begin(nativeCountry,b);
   if(!t->fault)ai_trade2922_country_begin(nativeCountry,b);
   if(!t->fault)ai_technology2922_country_begin(nativeCountry,b);
   if(!t->fault)ai_policy2922_country_begin(nativeCountry,b);
   t->settling=0;
   if(!t->fault&&!active_begin92(c,b))t->fault=1;
   if(!t->fault)raven_orders_begin138(c,b);
   if(!t->fault)raven_routes_begin139(c,b);
   if(!t->fault)raven_extract_begin140(c,b);
  }
 }
 t->depth=t->enterOwner=t->enterPhase=t->fresh=0;
}
int turns_settling92(R92P c,R92P b){
 TurnRuntime92 *t=runtime92(b);
 return t->depth==1&&!t->fault&&t->enterPhase==3&&t->fresh&&t->settling&&
  t->enterOwner==country_key92(c)&&turns_native92(c,182,0,b)==3;
}
int turns_begin_settling92(R92P c,R92P b){
 TurnRuntime92 *t=runtime92(b);
 return t->depth==1&&!t->fault&&t->enterPhase==1&&t->fresh&&t->settling==2&&
  t->enterOwner==country_key92(c)&&turns_native92(c,182,0,b)==2;
}
__attribute__((used)) int turns_save_allowed92(R92P b){
 TurnRuntime92 *t=runtime92(b);return !t->depth&&!t->fault&&turns_validate92(&receipts92(b)->live)&&faction_runtime_save_allowed2913(b)&&realism2918_valid_bank(&receipts92(b)->live)&&enemy_strength2918_valid_bank(&receipts92(b)->live)&&ai_player2922_save_allowed(b);
}
__attribute__((used)) int turns_load_candidate92(R92P b){return turns_validate92(&receipts92(b)->pending)&&faction_runtime_valid2913(&receipts92(b)->pending)&&realism2918_valid_bank(&receipts92(b)->pending)&&enemy_strength2918_valid_bank(&receipts92(b)->pending)&&ai_player2922_valid_bank(&receipts92(b)->pending);}
int turns_native92(R92P c,R92U op,R92U value,R92P b){
 TurnRuntime92 *t=runtime92(b);Receipts92 *s=receipts92(b);
 if(value||s->loading||t->fault)return 0;
 if(op==185)return T92_VERSION;
 if(op<181||op>184)return 0;
 return (int)turns_value92(&s->live,country_key92(c),op);
}
#endif
