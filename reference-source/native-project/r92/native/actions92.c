/* Bounded game-thread commit for receipts, movement/action flags and staged
 * resource changes. Target effects, UI selection and queue admission remain
 * separate adapters; this is not a general engine rollback. */
#include "actions92.h"
#include "raven_orders138.h"
#include "harbor_events136.h"
#include "battle72.h"
#include "active92.h"
#include "morale92.h"
#include "history92.h"
#include "counter92.h"
#define RESOURCE_MAX92 2147483647u
typedef struct {
 R92P army,general,country,area,info,generalConfig;
 R92U token,kind,committing,character,unit,owner,sequence,event,movement,acted,strength;
 R92U resourceFault,cost[3],balance[3],gain[3],resourceMask,settlement,morale;
 MoraleTarget92 moraleTarget;
} ActionRuntime92;
_Static_assert(sizeof(ActionRuntime92)<=0x1000,"action runtime segment");
static ActionRuntime92 *runtime92(R92P b){return (void *)(b+JL_ACTIONS92);}
static Receipts92 *store92(R92P b){return (void *)(b+JL_RECEIPTS92);}
static R92P clean92(R92P p){return p&0x00fffffffffffffful;}
static R92P pointer92(R92P p,R92U off){return clean92(*(R92P *)(p+off));}
static R92U balance92(R92P country,R92U index){return *(R92U *)(country+0x70+index*4)^0x7ead3u;}
void actions_notify_resource92(R92P country,R92U index,R92U value,R92P base);
static const Receipt92 *row92(const ReceiptBank92 *bank,R92U actor,R92U owner){
 return receipts_lookup92(bank,(ReceiptKey92){A92_DOMAIN,actor,owner,1});
}
static const Receipt92 *harbor_clock113(const ReceiptBank92 *bank,R92U owner){
 return receipts_lookup92(bank,(ReceiptKey92){H113_CLOCK,owner,0,1});
}
static int harbor_locked113(const ReceiptBank92 *bank,R92U actor){
 const Receipt92 *lock=receipts_lookup92(bank,(ReceiptKey92){H113_LOCK,actor,0,1});
 if(!lock)return 0;
 const Receipt92 *clock=harbor_clock113(bank,lock->lo);
 return !clock||clock->lo<lock->hi;
}
static int harbor_staged113(const Receipts92 *s,const ActionRuntime92 *a){
 const Receipt92 *clock=harbor_clock113(&s->live,a->owner);
 if(!clock||clock->hi||!clock->lo||clock->lo>=R92_MAX||
    a->cost[0]||a->cost[1]||a->cost[2]!=12||
    a->gain[0]!=8||a->gain[1]||a->gain[2])return 0;
 for(R92U i=0;i<s->stagedCount;i++){
  const Receipt92 *r=s->staged+i;
  if(r->key.domain==H113_LOCK&&r->key.entity==a->character&&!r->key.subject&&r->key.field==1)
   return r->lo==a->owner&&r->hi==clock->lo+1;
 }
 return 0;
}
int actions_valid_bank92(const ReceiptBank92 *bank){
 if(!bank||bank->count>R92_CAPACITY)return 0;
 if(!harbor_valid_bank136(bank))return 0;
 for(R92U i=0;i<bank->count;i++){
  const Receipt92 *r=bank->rows+i;
  if(r->key.domain==H113_CLOCK){
   if(!r->key.entity||r->key.entity>1048576||r->key.subject||r->key.field!=1||!r->lo||r->hi>1)return 0;
   continue;
  }
  if(r->key.domain==H113_LOCK){
   const Receipt92 *clock=harbor_clock113(bank,r->lo);
   if(!r->key.entity||r->key.subject||r->key.field!=1||!clock||r->hi<2||r->hi>clock->lo+1||
      !receipts_lookup92(bank,(ReceiptKey92){E92_DOMAIN,r->key.entity,0,2}))return 0;
   continue;
  }
  if(r->key.domain!=A92_DOMAIN)continue;
  if(!r->key.entity||r->key.entity>bank->nextEntity||r->key.field!=1||
    !r->key.subject||r->key.subject>1048576||!r->lo||r->hi<1||r->hi>3)return 0;
  if(r->lo>turns_value92(bank,r->key.subject,181)||
    !receipts_lookup92(bank,(ReceiptKey92){E92_DOMAIN,r->key.entity,0,2}))return 0;
 }
 return 1;
}
void actions_clear92(R92P b){ActionRuntime92 *r=runtime92(b);r->token=r->committing=r->morale=0;}
int actions_idle92(R92P b){ActionRuntime92 *r=runtime92(b);return !r->token&&!r->committing;}
int actions_save_allowed92(R92P b){return actions_idle92(b)&&actions_valid_bank92(&store92(b)->live)&&active_valid_bank92(&store92(b)->live)&&counter_valid_bank92(&store92(b)->live);}
static int eligible92(R92P a,R92U action){
 if(a<65536||(a&7)||!pointer92(a,8)||!pointer92(a,0x28)||!pointer92(a,0x30))return 0;
 R92P area=pointer92(a,0xd0),g=pointer92(a,0x30);
 return area&&pointer92(area,0x128)==a&&pointer92(g,0xd0)==a&&
  *(int *)(a+0x44)>0&&(!action||(*(R92U *)(a+0x4c)<=127&&*(unsigned char *)(a+0xa4)==0));
}
static int abort92(ActionRuntime92 *r,Receipts92 *s,R92P b){
 R92U token=r->token;
 if(r->morale)morale_call92(5,r->moraleTarget.army,0,token,b);
 r->token=r->committing=r->morale=0;
 if(token&&s->activeToken==token)receipts_command92(s,token,169,0);
 return 0;
}
static int unchanged92(ActionRuntime92 *r,R92P b){
 R92P a=r->army;
 if(r->resourceFault||!history_ready92(b))return 0;
 if(r->kind==4&&!harbor_queues136(b))return 0;
 if(r->morale&&!morale_same92(&r->moraleTarget,b))return 0;
 for(R92U i=0;i<3;i++)if((r->resourceMask&(1u<<i))&&balance92(r->country,i)!=r->balance[i])return 0;
 return eligible92(a,r->kind)&&pointer92(a,8)==r->info&&pointer92(a,0x30)==r->general&&
  pointer92(a,0x28)==r->country&&pointer92(a,0xd0)==r->area&&
  pointer92(r->general,0x78)==r->generalConfig&&*(R92U *)(a+0x44)==r->strength&&
  *(R92U *)(a+0x4c)==r->movement&&*(unsigned char *)(a+0xa4)==r->acted&&
  turns_native92(r->country,182,0,b)==(r->settlement==1?3:2)&&
  (!r->settlement||(r->settlement==1?turns_settling92(r->country,b):turns_begin_settling92(r->country,b)))&&turns_native92(r->country,181,0,b)==(int)r->sequence&&
  turns_native92(r->country,183,0,b)==(int)r->event&&
  entities_native92(a,186,0,b)==(int)r->character&&entities_native92(a,210,0,b)==(int)r->unit;
}
static int begin92(R92P a,R92U kind,R92U settlement,R92P b){
 ActionRuntime92 *r=runtime92(b);Receipts92 *s=store92(b);a=clean92(a);
 if(s->loading||r->committing||r->token||s->activeToken||!history_ready92(b)||!battle_idle72(b)||!raven_orders_idle138(b)||!eligible92(a,kind))return 0;
 if(kind==4&&(!(*(R92U *)(a+0x4c))||!harbor_queues136(b)))return 0;
 R92P country=pointer92(a,0x28);
 if(turns_native92(country,182,0,b)!=(settlement==1?3:2)||
    (settlement&&!(settlement==1?turns_settling92(country,b):turns_begin_settling92(country,b))))return 0;
 /* Settlement must resolve an existing saved actor; never allocate an
  * identity or enter HQ I/O while the original country end is unwinding. */
 R92U actor=entities_native92(a,186,!settlement,b),unit=entities_native92(a,210,!settlement,b);
 if(!actor||!unit)return 0;
 if(kind&&harbor_locked113(&s->live,actor))return 0;
 R92U owner=turns_native92(country,184,0,b),seq=turns_native92(country,181,0,b);
 R92U event=turns_native92(country,183,0,b);
 if(!owner||!seq||!event)return 0;
 const Receipt92 *old=row92(&s->live,actor,owner);
 /* Preserve the existing movement-only -> full-action escalation. Mode 3
  * is attack-only, so a movement-only cost cannot silently erase it. */
 if(kind&&old&&old->lo==seq){
  if(kind==4||old->hi==2||old->hi==kind)return 0;
  kind=2;
 }
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 *r=(ActionRuntime92){a,pointer92(a,0x30),country,pointer92(a,0xd0),pointer92(a,8),pointer92(pointer92(a,0x30),0x78),
     token,kind,0,actor,unit,owner,seq,event,*(R92U *)(a+0x4c),*(unsigned char *)(a+0xa4),*(R92U *)(a+0x44)};
 r->settlement=settlement;return token;
}
int actions_settlement_begin92(R92P army,R92P b){return begin92(army,0,1,b);}
int actions_next_turn_settlement92(R92P army,R92P b){return begin92(army,0,2,b);}
__attribute__((used)) int actions_morale_target92(R92U token,R92P target,R92U amount,R92P b){
 ActionRuntime92 *r=runtime92(b);Receipts92 *s=store92(b);
 if(!token||token!=r->token||s->activeToken!=token||r->committing||r->morale||!amount||amount>1000000)return 0;
 if(!morale_target92(target,r->country,&r->moraleTarget,b)){r->resourceFault=1;return 0;}
 r->morale=1;
 int result=morale_call92(2,r->moraleTarget.army,amount,token,b);
 if(result<=0)r->resourceFault=1;
 return result;
}
__attribute__((used)) int actions_morale92(R92U token,R92U amount,R92P b){
 return actions_morale_target92(token,runtime92(b)->army,amount,b);
}
int actions_native92(R92P a,R92U op,R92U value,R92P b){
 ActionRuntime92 *r=runtime92(b);Receipts92 *s=store92(b);
 if(op==230)return !a&&!value?A92_VERSION:0;
 if(op==241)return !a&&!value?9211:0;
 if(op==245)return !a&&!value?9212:0;
 if(op==246)return !a&&!value?9213:0;
 if(op==272)return !a&&!value?11301:0;
 /* A notification may run old reset effects after the commit. Queries and
  * enforcement stay available; starting/staging another action stays blocked. */
 if(s->loading||(r->committing&&op!=236&&op!=240))return 0;
 if(op==240)return !value?actions_enforce92(a,b):0;
 if(op==231||op==253){
  if(op==253?value!=0:(value<1||value>4))return 0;
  return begin92(a,op==253?0:value,0,b);
 }
 if(op==236){
  a=clean92(a);if(value||a<65536||(a&7))return 0;
  /* Generic Lua writes can address non-Army objects. Recognize a current
   * registered unit without dereferencing that address before reading any
   * Army field; an arbitrary object with offset 0x4c is not an Army. */
  Identity92 id;if(!identity_get92(a,&id,b))return 0;
  const Receipt92 *run=receipts_lookup92(&s->live,(ReceiptKey92){E92_DOMAIN,0,0,1});
  const Receipt92 *unit=receipts_lookup92(&s->live,(ReceiptKey92){E92_UNIT_DOMAIN,id.entity,0,2});
  if(!run||!unit||run->lo!=id.runLo||run->hi!=id.runHi||unit->lo!=id.origin||unit->hi!=id.flags)return 0;
  if(raven_orders_locked138(a,id.entity,b))return 2;
  R92U actor=entities_native92(a,186,0,b);if(!actor)return 0;
  if(harbor_locked113(&s->live,actor))return 2;
  R92P country=pointer92(a,0x28);if(!country)return 0;
  R92U owner=turns_native92(country,184,0,b),seq=turns_native92(country,181,0,b);
  if(!owner||!seq)return 0;
  const Receipt92 *old=row92(&s->live,actor,owner);
  return old&&old->lo==seq?(int)old->hi:0;
 }
 if(!r->token||a!=r->token)return 0;
 if(op>=242&&op<=244){
  R92U i=op-242;
  if(s->activeToken!=r->token||r->resourceFault)return 0;
  if(!value)return 1;
  R92U current=balance92(r->country,i);
  if(value>R92_MAX||current>RESOURCE_MAX92||((r->resourceMask&(1u<<i))&&current!=r->balance[i])||
     r->cost[i]>current||value>current-r->cost[i]){r->resourceFault=1;return 0;}
  r->balance[i]=current;r->resourceMask|=1u<<i;r->cost[i]+=value;return 1;
 }
 if(op>=247&&op<=252){
  R92U i=(op-247)%3;
  if(s->activeToken!=r->token||r->resourceFault)return 0;
  if(!value)return 1;
  R92U current=balance92(r->country,i);
  if(value>R92_MAX||current>RESOURCE_MAX92||((r->resourceMask&(1u<<i))&&current!=r->balance[i])||
     r->cost[i]>current){r->resourceFault=1;return 0;}
  R92U room=RESOURCE_MAX92-(current-r->cost[i]);
  if(r->gain[i]>room){r->resourceFault=1;return 0;}
  room-=r->gain[i];
  if(value>room&&op<250){r->resourceFault=1;return 0;}
  R92U accepted=value<room?value:room;
  r->balance[i]=current;r->resourceMask|=1u<<i;r->gain[i]+=accepted;
  /* 0 is failure; accepted+1 represents even a valid cap-truncated zero. */
  return (int)(accepted+1);
 }
 if(value)return 0;
 if(op==233){abort92(r,s,b);return 1;}
 if(op==234)return r->character;
 if(op==235)return r->unit;
 if(op==237)return r->owner;
 if(op==238)return r->sequence;
 if(op==239)return r->event;
 if(op!=232)return 0;
 if(s->activeToken!=r->token||!unchanged92(r,b))return abort92(r,s,b);
 int staged=r->kind==4?harbor_staged113(s,r):!r->kind||(receipts_command92(s,A92_DOMAIN,162,1)==1&&
  receipts_command92(s,r->character,163,r->owner)==1&&
  receipts_command92(s,r->sequence,166,r->kind)==1);
 if(!staged)return abort92(r,s,b);
 if(r->kind&&r->kind!=4&&!harbor_stage_source136(s,r->character))return abort92(r,s,b);
 r->committing=1;
 R92U morale=0,changed=0;
 if(r->morale){
  morale=morale_call92(3,r->moraleTarget.army,0,r->token,b);
  if((morale&15)<1||(morale&15)>5||(morale>>4)>64||!unchanged92(r,b)||!receipts_can_commit92(s,r->token))return abort92(r,s,b);
  changed=*(R92U *)(r->moraleTarget.army+0x64)!=(R92U)((int)(morale&15)-4);
  /* The protected publisher only replaces ten existing integer values and
   * returns a constant. It cannot call the engine, allocate or yield. The
   * receipt preflight stays valid until its bounded publication below. */
  if(morale_call92(4,r->moraleTarget.army,0,r->token,b)!=1)return abort92(r,s,b);
 }
 if(receipts_command92(s,r->token,168,0)!=1)return abort92(r,s,b);
 if(r->morale)morale_project92(r->moraleTarget.army,morale,b);
 /* Preserve the original debit AND positive-income observer, in that order.
  * For income, 0x1f13158 only performs the fixed short "Country" tree
  * lookup and current-country read, then 0x1f131e8 updates bounded counters.
  * These verified paths have no engine callback or allocation. All resource
  * writes and optional action flags finish before any original UI dispatch. */
 for(R92U i=0;i<3;i++)if(r->cost[i]){
  R92U encoded=(r->balance[i]-r->cost[i])^0x7ead3u;
  ((void (*)(R92P,R92U,R92U))(b+0x1f13088))(r->country,0x70+i*4,encoded);
  *(R92U *)(r->country+0x70+i*4)=encoded;
 }
 for(R92U i=0;i<3;i++)if(r->gain[i]){
  R92U encoded=(r->balance[i]-r->cost[i]+r->gain[i])^0x7ead3u;
  ((void (*)(R92P,R92U,R92U))(b+0x1f13088))(r->country,0x70+i*4,encoded);
  *(R92U *)(r->country+0x70+i*4)=encoded;
 }
 /* Identical fields to the original greenbox end-action false branch at
  * 0x110adc: movement=0, acted=1. These stores cannot call out or yield;
  * every archive entry is guarded until the entire commit has finished. */
 if(r->kind==1||r->kind==2||r->kind==4)*(R92U *)(r->army+0x4c)=0;
 if(r->kind==2||r->kind==3||r->kind==4)*(unsigned char *)(r->army+0xa4)=1;
 r->token=0;
 for(R92U i=0;i<3;i++)if(r->cost[i]||r->gain[i])
  actions_notify_resource92(r->country,i,r->balance[i]-r->cost[i]+r->gain[i],b);
 if(r->morale)morale_notify92(r->moraleTarget.army,changed,b);
 r->morale=r->committing=0;return 1;
}
/* Reapply only a saved, still-current lock. No identity is created, no RNG
 * is consumed and no receipt is changed. A normal scheduler begin already
 * advanced its owner sequence before the original unit reset gets here. */
int actions_enforce92(R92P a,R92P b){
 a=clean92(a);int lock=actions_native92(a,236,0,b);
 if(lock==1||lock==2){
  *(R92U *)(a+0x4c)=0;
 }
 if(lock==2||lock==3)*(unsigned char *)(a+0xa4)=1;
 return lock;
}
/* Both immediate and animated NORMAL independent attacks converge at
 * 0x24e974. Their callers ignore this void callee's result and finish their
 * own animation state. Direct counter-packets stay inside that invocation;
 * special/scripted fights (mode +0x130 != 0) keep the original route. */
int actions_normal_battle_allowed92(R92P fight,R92P b){
 fight=clean92(fight);if(!fight||*(R92U *)(fight+0x130))return 1;
 int from=*(int *)(fight+0x28),to=*(int *)(fight+0x2c);
 R92P map=pointer92(fight,0x150);
 if(!map||from<0||to<0||from==to)return 1;
 R92P area=((R92P (*)(R92P,int))(b+0x1b9948))(map,from);
 R92P a=area?pointer92(area,0x128):0;
 if(!a||pointer92(a,0xd0)!=area)return 1;
 int lock=actions_native92(a,236,0,b);return lock!=2&&lock!=3;
}
