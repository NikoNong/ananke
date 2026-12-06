/* City exchange: frozen normal-turn eligibility and one shared battle usage
 * per actual character. No skill-vector edits, cooldown resets or template IDs
 * as instance keys. Original resources and action fields commit together. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "undo178.h"
#include "active92.h"
#include "goldskin2928.h"
#include "raven_story137.h"
#include "raven_routes139.h"
#include "raven_extract140.h"
#include "raven_flow141.h"
#include "battle72.h"
#include "active_data92.h"
#include "morale92.h"
#include "history92.h"
#include "counter92.h"
#include "world105.h"
#include "harbor_events136.h"
#include "policy195.h"
extern unsigned crownless_mechanic92(unsigned long,unsigned long);
static R92P clean92(R92P p){return p&0x00fffffffffffffful;}
static R92P ptr92(R92P p,R92U off){return clean92(*(R92P *)(p+off));}
static Receipts92 *store92(R92P b){return (void *)(b+JL_RECEIPTS92);}
static const Receipt92 *row92(const ReceiptBank92 *s,R92U d,R92U e,R92U o,R92U f){
 return receipts_lookup92(s,(ReceiptKey92){d,e,o,f});
}
static int put92(Receipts92 *s,R92U d,R92U e,R92U o,R92U f,R92U lo,R92U hi){
 return receipts_command92(s,d,162,f)==1&&receipts_command92(s,e,163,o)==1&&receipts_command92(s,lo,166,hi)==1;
}
static int canonical92(const ActiveDefinition92 *d){
 if(!d)return 0;
 if(d->kindMask)return 0;
 if(d->family==1)return d->costKind==0&&d->cost==12&&d->gainKind==1&&d->gain==6&&d->battleUses==1&&!d->flags;
 if(d->family==2)return d->costKind==0&&d->cost==6&&d->gainKind==2&&d->gain==4&&d->battleUses==1&&d->flags==AC92_F_DEFERRED;
 if(d->family==5)return d->costKind==0&&d->cost==6&&d->gainKind==3&&d->gain==6&&d->battleUses==1&&!d->flags;
 return 1;
}
static R92U usage_count92(const Receipts92 *s,R92U character,R92U family){
 const Receipt92 *r=character?row92(&s->live,AC92_USAGE,character,family,1):0;
 return r?r->lo:0;
}
static int resource_ready92(const ActiveDefinition92 *d,R92P c,int *status){
 R92U bal[3]={*(R92U *)(c+0x70)^0x7ead3u,*(R92U *)(c+0x74)^0x7ead3u,*(R92U *)(c+0x78)^0x7ead3u};
 if(d->cost){
  if(d->costKind>2||bal[d->costKind]<d->cost||bal[d->costKind]>2147483647u){
   *status=d->costKind==1?14:d->costKind==2?22:(d->family==1?7:11);
   return 0;
  }
 }
 if(d->secondaryCost){
  if(d->secondaryKind>2||bal[d->secondaryKind]<d->secondaryCost||bal[d->secondaryKind]>2147483647u){
   *status=d->secondaryKind==1?14:d->secondaryKind==2?22:11;return 0;
  }
 }
 if(!(d->flags&AC92_F_DEFERRED)&&d->gain&&d->gainKind<3){
  R92U have=bal[d->gainKind];
  if(d->cost&&d->costKind==d->gainKind){
   if(have<d->cost){*status=d->gainKind==1?14:d->gainKind==2?22:7;return 0;}
   have-=d->cost;
  }
  if(have>2147483647u||2147483647u-have<d->gain){
   *status=d->gainKind==0?23:d->gainKind==2?24:8;
   return 0;
  }
 }
 return 1;
}
static const ActiveDefinition92 *definition_id92(R92U);
extern unsigned crownless_tactic_alias2927(R92P,R92P);
extern unsigned crownless_cloned_tactic2927(R92P,R92P);
unsigned active_source2927(R92P cfg,R92P base){
 R92U inherent=crownless_mechanic92(cfg,base);
 if(inherent&&definition_id92(inherent))return inherent;
 R92U direct=crownless_tactic_alias2927(cfg,base);return direct?direct:crownless_cloned_tactic2927(cfg,base);
}
static const ActiveDefinition92 *definition92(R92P a,R92P b){
 if(a<65536||(a&7))return 0;
 R92P g=ptr92(a,0x30);if(!g||ptr92(g,0xd0)!=a)return 0;
 R92U id=active_source2927(ptr92(g,0x78),b);
 for(R92U i=0;i<ACTIVE_DEFINITIONS92;i++)if(active_definitions92[i].id==id)return active_definitions92+i;
 return 0;
}
static const ActiveDefinition92 *definition_id92(R92U id){
 for(R92U i=0;i<ACTIVE_DEFINITIONS92;i++)if(active_definitions92[i].id==id)return active_definitions92+i;
 return 0;
}
/* The new parameterized contracts share budgets by historical definition
 * and frozen first owner. An ownership change never substitutes the payer
 * for that frozen budget key. Existing seven-family receipts stay readable. */
int active_freeze_origin92(R92P a,R92P b){
 const ActiveDefinition92 *d=definition92(a,b);if(!d||!d->sharedBudget)return 1;
 Receipts92 *s=store92(b);if(s->loading||s->activeToken||entities_native92(a,214,0,b)!=1)return 0;
 R92U actor=entities_native92(a,186,0,b);
 if(actor&&row92(&s->live,AC92_ORIGIN,actor,0,1))return 1;
 if(history_native92(a,259,0,b)!=1)return 0;
 R92P c=ptr92(a,0x28);if(!c||*(R92U *)c>=1048576)return 0;
 if(!actor)actor=entities_native92(a,186,1,b);if(!actor)return 0;
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 int ok=put92(s,AC92_ORIGIN,actor,0,1,*(R92U *)c+1,d->id);
 if(ok&&receipts_command92(s,token,168,0)==1)return 1;
 receipts_command92(s,token,169,0);return 0;
}
static R92U budget_owner92(const Receipts92 *s,R92U actor,const ActiveDefinition92 *d){
 const Receipt92 *r=row92(&s->live,AC92_ORIGIN,actor,0,1);
 return r&&r->hi==d->id?r->lo:0;
}
static R92U shared_count92(const Receipts92 *s,R92U actor,const ActiveDefinition92 *d){
 if(!d->sharedBudget)return usage_count92(s,actor,d->family);
 R92U owner=budget_owner92(s,actor,d);if(!owner)return R92_MAX;
 const Receipt92 *r=row92(&s->live,AC92_SHARED,d->id,d->sharedBudget==2?0:owner,1);
 return r?r->lo:0;
}
static int pending_definition92(const ReceiptBank92 *bank,R92U definition){
 for(R92U i=0;i<bank->count;i++){
  const Receipt92 *r=bank->rows+i;
  if(r->key.domain!=AC92_DEFERRED||r->key.field!=4||r->lo!=definition)continue;
  const Receipt92 *state=row92(bank,AC92_DEFERRED,r->key.entity,2,3);
  if(state&&state->hi==1)return 1;
 }
 return 0;
}
static int scoped92(const Receipts92 *s,R92U actor,const ActiveDefinition92 *d,R92U subject,R92U field){
 R92U owner=d->id==10116?budget_owner92(s,actor,d):0;
 return row92(&s->live,subject==2?AC92_SCOPE:AC92_TARGET,d->id,owner,field)!=0;
}
static R92U area_epoch92(R92P area,R92P b){
 const Receipt92 *r=row92(&store92(b)->live,AC92_AREA,*(R92U *)(area+8)+1,0,1);
 return r?r->lo+1:0;
}
static int track_area92(R92P area,R92P b){
 Receipts92 *s=store92(b);R92U tile=*(R92U *)(area+8)+1;
 if(!tile||tile>R92_MAX)return 0;
 if(row92(&s->live,AC92_AREA,tile,0,1))return 1;
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 if(put92(s,AC92_AREA,tile,0,1,0,0)&&receipts_command92(s,token,168,0)==1)return 1;
 receipts_command92(s,token,169,0);return 0;
}
/* Faction proofs reuse these existing ownership/death observers. Neither
 * wrapper changes the active-skill snapshot schema or publishes an effect. */
int active_track_area2913(R92P area,R92P b){
 area=clean92(area);if(area<65536||(area&7)||store92(b)->loading||store92(b)->activeToken||!history_ready92(b))return 0;
 R92P map=ptr92(area,0x1d0);R92U tile=*(R92U *)(area+8);
 return map&&tile<R92_MAX&&clean92(((R92P(*)(R92P,int))(b+0x1b9948))(map,(int)tile))==area&&track_area92(area,b);
}
R92U active_area_epoch2913(R92P area,R92P b){
 area=clean92(area);return area>=65536&&!(area&7)&&history_ready92(b)?area_epoch92(area,b):0;
}
static void area_change92(R92U tile,R92P b){
 Receipts92 *s=store92(b);if(s->loading)return;
 const Receipt92 *r=row92(&s->live,AC92_AREA,tile,0,1);if(!r)return;
 if(s->activeToken||r->lo>=R92_MAX-1){history_fault92(b);return;}
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token){history_fault92(b);return;}
 if(put92(s,AC92_AREA,tile,0,1,r->lo+1,0)&&receipts_command92(s,token,168,0)==1)return;
 receipts_command92(s,token,169,0);history_fault92(b);
}
void active_area_owner92(R92P area,R92P next,R92P b){
 if(store92(b)->loading)return;
 area=clean92(area);next=clean92(next);
 if(area<65536||(area&7)||ptr92(area,0x120)==next)return;
 harbor_port136(area,b);
 undo_owner178(area,b);
 if(!undo_in_progress178(b))raven_story_owner137(area,next,b);
 raven_routes_owner139(area,next,b);
 raven_extract_owner140(area,next,b);
 raven_flow_owner141(area,next,b);
 R92U tile=*(R92U *)(area+8);R92P map=ptr92(area,0x1d0);
 if(tile>=R92_MAX||!map||!row92(&store92(b)->live,AC92_AREA,tile+1,0,1))return;
 if(((R92P (*)(R92P,int))(b+0x1b9948))(map,(int)tile)!=area)return;
 world_owner105(area,ptr92(area,0x120),next,b);
 area_change92(tile+1,b);
}
void active_building_death105(R92P body,R92P base){
 if(!body||store92(base)->loading)return;
 R92P area=ptr92(body,0xd0);if(!area)return;
 R92P building=ptr92(area,0xe8);
 if(!building||ptr92(building,0xd8)!=body)return;
 harbor_port136(area,base);
 R92U tile=*(R92U *)(area+8)+1;
 if(!row92(&store92(base)->live,AC92_AREA,tile,0,1))return;
 world_ruin105(area,base);area_change92(tile,base);
}
int active_area_native92(R92P area,R92U op,R92U value,R92P b){
 if(value||(op!=264&&op!=265)||!history_ready92(b))return 0;
 /* Generic Lua writes are not typed. Recognize a tracked live Map area
  * before following any supplied object's fields. */
 R92P kernel=ptr92(b,0x94edc0);if(!kernel)return 0;
 R92P map=((R92P (*)(R92P,const char *))(b+0x1dd674))(kernel,"Map");if(!map)return 0;
 const ReceiptBank92 *bank=&store92(b)->live;
 for(R92U i=0;i<bank->count;i++){
  const Receipt92 *r=bank->rows+i;if(r->key.domain!=AC92_AREA)continue;
  if(((R92P (*)(R92P,int))(b+0x1b9948))(map,(int)r->key.entity-1)!=clean92(area))continue;
  if(op==264)return r->lo+1;
  area_change92(r->key.entity,b);return history_ready92(b);
 }
 return 0;
}
static int city92(R92P a,R92P c,R92U *tile){
 R92P area=ptr92(a,0xd0);if(!area||ptr92(a,0x28)!=c||ptr92(area,0x128)!=a||
    ptr92(area,0x120)!=c||*(int *)(a+0x44)<=0)return 0;
 R92P building=ptr92(area,0xe8),cfg=building?ptr92(building,8):0;
 if(!cfg||*(R92U *)(cfg+4)!=9)return 0;
 R92U index=*(R92U *)(area+8);if(index>=R92_MAX)return 0;
 *tile=index+1;return 1;
}
int active_family92(R92P a,R92P b){const ActiveDefinition92 *d=definition92(a,b);return d?(int)d->family:0;}
int active_ai_view2922(R92P a,ActiveAiView2922*out,R92P b){
 if(!out)return 0;*out=(ActiveAiView2922){0};
 const ActiveDefinition92*d=definition92(clean92(a),b);if(!d)return 0;
 *out=(ActiveAiView2922){d->id,d->family,d->costKind,d->cost,d->gainKind,d->gain,
                       d->secondaryKind,d->secondaryCost,d->targetMask};return 1;
}
int active_contract_family92(R92U contract){
 for(R92U i=0;i<ACTIVE_DEFINITIONS92;i++)if(active_definitions92[i].id==contract)return active_definitions92[i].family;
 return 0;
}
static int regular92(R92P a,R92P b){return entities_native92(a,214,0,b)==1;}
static int port92(R92P a,R92P c,R92P b){
 R92P area=ptr92(a,0xd0),info=ptr92(a,8);
 if(!area||!info||ptr92(a,0x28)!=c||ptr92(area,0x128)!=a||*(int *)(a+0x44)<=0||
    *(unsigned char *)(area+0x6c)!=1)return 0;
 R92P map=ptr92(area,0x1d0);if(!map||((int (*)(R92P))(b+0x6f006a4))(info)!=4)return 0;
 for(R92U i=0;i<6;i++){
  R92P next=ptr92(area,0x20+8*i);if(!next||next==area||ptr92(next,0x1d0)!=map||ptr92(next,0x120)!=c)continue;
  R92P building=ptr92(next,0xe8),cfg=building?ptr92(building,8):0;
  if(cfg&&*(R92U *)(cfg+4)==3)return 1;
 }
 return 0;
}
static int target_family92(R92U family){return family==5||family==6||family==9||family==10;}
static int harbor_can_trade92(R92P a,R92U port,R92P b){
 B72P args[2]={a,port};int ok=0;
 return battle_readonly105("EW6_CrownlessCanTrade136",args,2,&ok,b)==1&&ok;
}
static int harbor_target92(R92P a,const MoraleTarget92 *port,R92P b){
 R92P area=ptr92(a,0xd0),map=area?ptr92(area,0x1d0):0;
 return map&&map==port->map&&port->tile<R92_MAX&&
  ((R92P (*)(R92P,int))(b+0x1b9948))(map,(int)port->tile)==port->area&&
  harbor_can_trade92(a,port->tile+1,b);
}
static int building_type104(R92P area){
 R92P building=ptr92(area,0xe8),cfg=building?ptr92(building,8):0;
 return cfg?(int)*(R92U *)(cfg+4):0;
}
static int owned_building104(R92P area,R92P country,R92P base);
static R92P counter_anchor105(R92P army,R92U direction,R92P base){
 R92P area=ptr92(army,0xd0),country=ptr92(army,0x28);
 if(!area||direction>=6)return 0;
 R92P next=ptr92(area,0x20+8*direction);
 if(!next||next==area||ptr92(next,0x1d0)!=ptr92(area,0x1d0)||!owned_building104(next,country,base))return 0;
 R92P body=ptr92(ptr92(next,0xe8),0xd8);
 return body&&*(unsigned short *)(body+0x44)?next:0;
}
int active_counter_anchors105(R92P army,R92U actor,int saving,R92P base){
 Receipts92 *s=store92(base);int found=0;
 for(R92U i=0;i<6;i++){
  R92P area=counter_anchor105(army,i,base);
  R92U tile=area?*(R92U *)(area+8)+1:0,epoch=area?area_epoch92(area,base):0;
  if(saving){
   if(!put92(s,CT92_DOMAIN,actor,7,11+i,tile,epoch))return 0;
   if(tile&&epoch)found=1;
  }else{
   const Receipt92 *r=row92(&s->live,CT92_DOMAIN,actor,7,11+i);
   if(tile&&r&&r->lo==tile&&r->hi==epoch)found=1;
  }
 }
 return found;
}
static int specialized_place104(R92P a,R92P c,const ActiveDefinition92 *d,R92P b){
 R92P area=ptr92(a,0xd0),info=ptr92(a,8);
 if(!area||!info||ptr92(area,0x128)!=a||ptr92(a,0x28)!=c||*(int *)(a+0x44)<=0||!ptr92(area,0x1d0))return 0;
 int kind=((int (*)(R92P))(b+0x6f006a4))(info);
 if(kind<1||kind>7||!(d->kindMask&(1u<<kind))||((*(unsigned char *)(area+0x6c)==1)!=(kind==4)))return 0;
 if(!d->place)return 1;
 if(d->place==5)return !ptr92(area,0xe8);
 if(d->place==7){
  for(R92U i=0;i<6;i++)if(counter_anchor105(a,i,b))return 1;
  return 0;
 }
 if(ptr92(area,0x120)!=c)return 0;
 if(d->place==4)return building_type104(area)==3;
 if(d->place==6){
  if(building_type104(area)!=9)return 0;
  R92P map=ptr92(area,0x1d0);
  for(R92U i=0;i<6;i++){
   R92P next=ptr92(area,0x20+8*i);
   if(!next||next==area||ptr92(next,0x1d0)!=map)continue;
   int terrain=morale_call92(9,next,0,0,b)-1;
   if(terrain>=3&&terrain<=5)return 1;
  }
  return 0;
 }
 int type=building_type104(area);
 return d->place==1?type==9:d->place==2?(type>=6&&type<=8):d->place==3&&(type==9||(type>=6&&type<=8));
}
/* The original greenbox strength getters load unsigned halfwords at 0x44
 * and 0x48. City durability belongs to its building Army, independently
 * of the garrison standing on the same tile. */
static int strict_half105(R92P body){
 if(!body)return 0;
 R92U current=*(unsigned short *)(body+0x44),maximum=*(unsigned short *)(body+0x48);
 return current&&maximum&&2u*current<maximum;
}
static int terrain_class105(R92P army,R92P base){
 R92P area=ptr92(army,0xd0);
 if(!area||ptr92(area,0xe8))return 0;
 int type=morale_call92(8,army,0,0,base)-1; /* original lower terrain */
 if(type==0&&*(unsigned char *)(area+0x6c)==0)return 1;
 if(type==7)return 2; /* woods */
 if(type==3)return 3; /* low hills, e.g. source terrain 17 */
 return 0;
}
/* The equipped original skill vector is also the one used by the original
 * general to enumerate its passive skills. An unlearned HQ template entry
 * does not confer mounted infantry eligibility. */
static int dismounted_infantry105(R92P army,R92P base){
 R92P info=ptr92(army,8);
 int kind=info?((int (*)(R92P))(base+0x6f006a4))(info):0;
 if(kind==1)return 1;
 R92P general=ptr92(army,0x30);
 if(kind!=2||!general||ptr92(general,0xd0)!=army)return 0;
 R92P first=ptr92(general,0xb0),last=ptr92(general,0xb8),cap=ptr92(general,0xc0);
 if(!first||last<first||cap<last||(last-first)%8||last-first>64)return 0;
 for(R92P slot=first;slot<last;slot+=8){
  R92P skill=ptr92(slot,0);if(!skill)continue;
  R92U id=*(R92U *)skill;
  if(id>=2892&&id<=2897)return 1;
 }
 return 0;
}
static int source_condition105(const ActiveDefinition92 *definition,R92P army,R92P base){
 if(definition->predicate==1)return strict_half105(army);
 if(definition->predicate==2){
  R92P building=ptr92(ptr92(army,0xd0),0xe8);
  return building&&strict_half105(ptr92(building,0xd8));
 }
 if(definition->predicate==3)return terrain_class105(army,base);
 if(definition->predicate==4){
  R92P city=ptr92(ptr92(army,0xd0),0xe8),body=city?ptr92(city,0xd8):0;
  return body&&*(unsigned short *)(body+0x44)>0;
 }
 if(definition->predicate==5)return dismounted_infantry105(army,base);
 if(definition->predicate==8){
  R92P area=ptr92(army,0xd0),own=ptr92(army,0x28),map=ptr92(area,0x1d0);
  for(R92U i=0;i<6;i++){
   R92P shore=ptr92(area,0x20+8*i);if(!shore||shore==area||ptr92(shore,0x1d0)!=map||*(unsigned char*)(shore+0x6c)==1)continue;
   R92P other=ptr92(shore,0x120);if(!other||other==own)continue;
   B72P pair[2]={own,other};int ok=0;
   if(battle_readonly105("EW6_CrownlessRelation136",pair,2,&ok,base)==2&&ok)return 1;
  }
  return 0;
 }
 if(definition->predicate==6||definition->predicate==7)return world_city105(ptr92(army,0xd0),ptr92(army,0x28),definition->predicate==7,base);
 return 1;
}
static int owned_building104(R92P area,R92P c,R92P b){
 int type=building_type104(area);
 if(!c||ptr92(area,0x120)!=c||(type!=9&&(type<6||type>8)))return 0;
 R92U owner=turns_native92(c,184,0,b),seq=turns_native92(c,181,0,b),tile=*(R92U *)(area+8)+1;
 const Receipt92 *r=row92(&store92(b)->live,AC92_OWNED,tile,owner,1);
 return r&&r->lo==seq&&r->hi==area_epoch92(area,b);
}
static int track_owned104(R92P c,R92U owner,R92U seq,R92P b){
 R92P end=c+0x50,node=ptr92(c,0x58);int needed=0;
 for(;node!=end;node=ptr92(node,8)){
  R92P area=ptr92(node,0x10),a=ptr92(area,0x128);const ActiveDefinition92 *d=a?definition92(a,b):0;
  if(d&&(d->targetPlace==3||d->place==7))needed=1;
 }
 Receipts92 *s=store92(b);
 if(!needed)for(R92U i=0;i<s->live.count;i++){
  const Receipt92 *r=s->live.rows+i;
  if(r->key.domain!=E92_UNIT_DOMAIN||r->key.field!=2||r->hi!=1)continue;
  R92P a=entities_resolve_unit92(r->key.entity,b);
  if(!a||ptr92(a,0x28)!=c)continue;
  const ActiveDefinition92 *d=definition92(a,b);
  if(d&&(d->targetPlace==3||d->place==7)){needed=1;break;}
 }
 if(!needed)return 1;
 R92U token=0;
 /* A large conquest country can own more buildings than one transaction
  * can stage. Existing markers make a partially completed pass retryable. */
 for(node=ptr92(c,0x58);node!=end;node=ptr92(node,8)){
  R92P area=ptr92(node,0x10);int type=building_type104(area);
  if(ptr92(area,0x120)!=c||(type!=9&&(type<6||type>8)))continue;
  R92U tile=*(R92U *)(area+8)+1;if(!tile||tile>R92_MAX)goto failed;
  const Receipt92 *r=row92(&s->live,AC92_AREA,tile,0,1);
  const Receipt92 *prior=row92(&s->live,AC92_OWNED,tile,owner,1);
  if(prior&&prior->lo==seq)continue;
  if(!token){token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;}
  if((!r&&!put92(s,AC92_AREA,tile,0,1,0,0))||!put92(s,AC92_OWNED,tile,owner,1,seq,r?r->lo+1:1))goto failed;
  if(s->stagedCount+2>R92_STAGED){
   if(receipts_command92(s,token,168,0)!=1)goto failed;
   token=0;
  }
 }
 if(!token||receipts_command92(s,token,168,0)==1)return 1;
failed:
 if(token)receipts_command92(s,token,169,0);
 return 0;
}
static int self_place92(R92P a,R92P c,R92U family,R92P b){
 const ActiveDefinition92 *d=definition92(a,b);
 if(d&&d->kindMask)return specialized_place104(a,c,d,b);
 R92U tile;
 if(family==1||family==2||family==5)return city92(a,c,&tile);
 if(family==3)return port92(a,c,b);
 R92P area=ptr92(a,0xd0);
 if(family==7){
  R92P info=ptr92(a,8);
  return area&&info&&ptr92(area,0x128)==a&&ptr92(a,0x28)==c&&*(int *)(a+0x44)>0&&
   *(unsigned char *)(area+0x6c)!=1&&ptr92(area,0x1d0)&&((int (*)(R92P))(b+0x6f006a4))(info)==2;
 }
 if(!area||ptr92(area,0x128)!=a||ptr92(a,0x28)!=c||*(int *)(a+0x44)<=0||ptr92(area,0x120)!=c)return 0;
 if(family==4)return *(unsigned char *)(area+0x6c)!=1&&morale_call92(8,a,0,0,b)==3;
 if(family!=6)return 0;
 R92P map=ptr92(area,0x1d0);if(!map)return 0;
 for(R92U i=0;i<6;i++){
  R92P next=ptr92(area,0x20+8*i);
  if(!next||next==area||ptr92(next,0x1d0)!=map||ptr92(next,0x120)!=c)continue;
  R92P building=ptr92(next,0xe8),cfg=building?ptr92(building,8):0;
  if(cfg&&*(R92U *)(cfg+4)==9)return 1;
 }
 return 0;
}
int active_counter_rule104(R92P a,R92U field,R92P b){
 const ActiveDefinition92 *d=definition92(a,b);if(!d||d->family!=7)return 0;
 if(!field)return d->kindMask!=0;
 if(field==1)return d->kindMask?d->kindMask:4;
 if(field==2)return d->targetMask?d->targetMask:142;
 if(field==3)return d->kindMask?d->counterPercent:8;
 if(field==4)return d->counterFlat;
 if(field==5)return d->id==10091||d->id==10226; /* paid on the first accepted attack */
 if(field==7)return d->place==1||d->place==2||d->place==3;
 if(field==8)return d->id==10226;
 if(field==6)return d->id==10091; /* any original direct attacker */
 return 0;
}
int active_counter_place104(R92P a,R92P b){
 const ActiveDefinition92 *d=definition92(a,b);
 return d&&self_place92(a,ptr92(a,0x28),7,b)&&source_condition105(d,a,b);
}
static int target_place92(R92P a,R92P target,R92P b){
 if(!target||a==target)return 0;
 MoraleTarget92 t;if(!morale_target92(target,ptr92(a,0x28),&t,b))return 0;
 R92P area=ptr92(a,0xd0);if(!area||ptr92(area,0x1d0)!=t.map)return 0;
 int kind=((int (*)(R92P))(b+0x6f006a4))(t.info);
 const ActiveDefinition92 *d=definition92(a,b);
 if((t.terrain==1)!=(d&&d->targetPlace==4))return 0;
 if(d&&d->kindMask){
  if(kind<1||kind>7||!(d->targetMask&(1u<<kind)))return 0;
  if((d->targetPlace==1||d->targetPlace==2)&&ptr92(t.area,0xe8))return 0;
  if(d->targetPlace==3&&!owned_building104(t.area,ptr92(a,0x28),b))return 0;
  if(d->targetPlace==2){
   int coastal=0;for(R92U i=0;i<6;i++){R92P n=ptr92(t.area,0x20+8*i);if(n&&ptr92(n,0x1d0)==t.map&&*(unsigned char *)(n+0x6c)==1)coastal=1;}
   if(!coastal)return 0;
  }
 }else if(kind!=1&&kind!=2&&kind!=3&&kind!=7)return 0;
 for(R92U i=0;i<6;i++)if(ptr92(area,0x20+8*i)==t.area)return 1;
 return 0;
}
static int target_ready92(R92P a,R92P target,R92P b){
 return target_place92(a,target,b)&&morale_call92(1,target,0,0,b)>1;
}
static int target_free92(R92P a,R92P target,const ActiveDefinition92 *d,R92U character,const Receipts92 *s,R92P b){
 if(!target_ready92(a,target,b))return 0;
 if(!(d->flags&AC92_F_PER_TARGET))return 1;
 R92U unit=entities_native92(target,210,0,b);
 return unit&&!scoped92(s,character,d,3,unit);
}
/* One genuine, uninterrupted normal owner turn. Fields 5--7 record only
 * monotonic game/ownership history, never process pointers. Field 8 holds
 * the last proven end and the one following turn allowed to redeem it. */
static int stay_matches105(R92P army,R92U actor,R92U owner,const ActiveDefinition92 *d,R92P b){
 if(!army||!d||!(d->requirements&32)||definition92(army,b)!=d||!regular92(army,b))return 0;
 R92P country=ptr92(army,0x28),area=ptr92(army,0xd0);
 if(!country||!area||turns_native92(country,184,0,b)!=(int)owner||
    !self_place92(army,country,d->family,b))return 0;
 const ReceiptBank92 *bank=&store92(b)->live;
 const Receipt92 *unit=row92(bank,AC92_SNAPSHOT,actor,owner,2),*epoch=row92(bank,AC92_SNAPSHOT,actor,owner,4),
  *action=row92(bank,AC92_SNAPSHOT,actor,owner,5),*life=row92(bank,AC92_SNAPSHOT,actor,owner,6),
  *kind=row92(bank,AC92_SNAPSHOT,actor,owner,7);
 R92P info=ptr92(army,8);
 return unit&&epoch&&action&&life&&kind&&info&&unit->lo==(R92U)entities_native92(army,210,0,b)&&
  unit->hi==*(R92U *)(area+8)+1&&epoch->lo==area_epoch92(area,b)&&
  kind->hi==d->id&&kind->lo==(R92U)((int (*)(R92P))(b+0x6f006a4))(info)&&
  action->lo==(R92U)history_native92(army,255,0,b)&&
  (d->id==10064||action->hi==(R92U)history_native92(army,256,0,b))&&
  life->lo==(R92U)history_native92(army,259,0,b)&&life->hi==(R92U)history_native92(army,260,0,b);
}
static int stay_begin105(R92P army,R92U actor,R92U owner,R92U seq,const ActiveDefinition92 *d,R92P b){
 Receipts92 *s=store92(b);const Receipt92 *previous=row92(&s->live,AC92_SNAPSHOT,actor,owner,8);
 int eligible=previous&&previous->lo&&previous->lo+1==seq&&stay_matches105(army,actor,owner,d,b);
 R92U move=history_native92(army,255,0,b),attack=history_native92(army,256,0,b),
      owners=history_native92(army,259,0,b),deaths=history_native92(army,260,0,b);
 int kind=((int (*)(R92P))(b+0x6f006a4))(ptr92(army,8));
 return move&&attack&&owners&&deaths&&kind>0&&
  put92(s,AC92_SNAPSHOT,actor,owner,5,move,attack)&&put92(s,AC92_SNAPSHOT,actor,owner,6,owners,deaths)&&
  put92(s,AC92_SNAPSHOT,actor,owner,7,(R92U)kind,d->id)&&put92(s,AC92_SNAPSHOT,actor,owner,8,0,eligible?seq:0);
}
static int finish_stays105(R92P country,R92P b){
 Receipts92 *s=store92(b);R92U owner=turns_native92(country,184,0,b),seq=turns_native92(country,181,0,b);
 for(R92U i=0;i<s->live.count;i++){
  Receipt92 r=s->live.rows[i];
  if(r.key.domain!=AC92_SNAPSHOT||r.key.subject!=owner||r.key.field!=7)continue;
  R92U actor=r.key.entity;const Receipt92 *time=row92(&s->live,AC92_SNAPSHOT,actor,owner,1),
    *unit=row92(&s->live,AC92_SNAPSHOT,actor,owner,2),*end=row92(&s->live,AC92_SNAPSHOT,actor,owner,8);
  if(!time||time->lo!=seq||!unit||!end||end->lo==seq)continue;
  R92P army=entities_resolve_unit92(unit->lo,b);const ActiveDefinition92 *d=definition_id92(r.hi);
  if(!stay_matches105(army,actor,owner,d,b)||
     (d->id!=10064&&(actions_native92(army,236,0,b)||*(unsigned char *)(army+0xa4))))continue;
  R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
  if(put92(s,AC92_SNAPSHOT,actor,owner,8,seq,end->hi)&&receipts_command92(s,token,168,0)==1)continue;
  receipts_command92(s,token,169,0);return 0;
 }
 return 1;
}
/* An actor can spend the family allowance and the budget of their one
 * frozen shared contract. Several actors may draw on that same budget. */
static int valid_usage92(const ReceiptBank92 *bank,const Receipt92 *usage,R92U ordinaryLimit){
 if(usage->lo<=ordinaryLimit)return 1;
 const Receipt92 *origin=row92(bank,AC92_ORIGIN,usage->key.entity,0,1);
 const ActiveDefinition92 *d=origin?definition_id92(origin->hi):0;
 if(!d||!d->sharedBudget||d->family!=usage->key.subject)return 0;
 const Receipt92 *shared=row92(bank,AC92_SHARED,d->id,d->sharedBudget==2?0:origin->lo,1);
 return shared&&usage->lo-ordinaryLimit<=shared->lo;
}
int active_valid_bank92(const ReceiptBank92 *bank){
 R92U ordinaryLimits[10]={0};
 for(R92U i=0;i<ACTIVE_DEFINITIONS92;i++){
  const ActiveDefinition92 *d=active_definitions92+i;
  if(d->sharedBudget||d->family>=10)continue;
  R92U limit=d->battleUses?d->battleUses:R92_MAX;
  if(limit>ordinaryLimits[d->family])ordinaryLimits[d->family]=limit;
 }
 for(R92U i=0;i<bank->count;i++){
  const Receipt92 *r=bank->rows+i;
  if(r->key.domain==AC92_USAGE){
   if(!r->key.entity||r->key.subject<1||r->key.subject>9||r->key.field!=1||!r->lo||r->lo>r->hi||r->hi>bank->nextEvent||
      !row92(bank,E92_DOMAIN,r->key.entity,0,2)||!valid_usage92(bank,r,ordinaryLimits[r->key.subject]))return 0;
   if(r->key.subject==2&&!row92(bank,AC92_DEFERRED,r->key.entity,2,1))return 0;
   if(r->key.subject==7&&!row92(bank,CT92_DOMAIN,r->key.entity,7,1))return 0;
  }else if(r->key.domain==AC92_DEFERRED){
   if(!r->key.entity||r->key.subject!=2||r->key.field<1||r->key.field>8)return 0;
   const Receipt92 *owner=row92(bank,AC92_DEFERRED,r->key.entity,2,1);
   const Receipt92 *place=row92(bank,AC92_DEFERRED,r->key.entity,2,2);
   const Receipt92 *state=row92(bank,AC92_DEFERRED,r->key.entity,2,3);
   const Receipt92 *usage=row92(bank,AC92_USAGE,r->key.entity,2,1);
   const Receipt92 *pay=row92(bank,AC92_DEFERRED,r->key.entity,2,4);
   const Receipt92 *amount=row92(bank,AC92_DEFERRED,r->key.entity,2,5);
   const Receipt92 *epochs=row92(bank,AC92_DEFERRED,r->key.entity,2,6);
   const Receipt92 *life=row92(bank,AC92_DEFERRED,r->key.entity,2,7);
   const Receipt92 *city=row92(bank,AC92_DEFERRED,r->key.entity,2,8);
   if(pay||amount||epochs||life||city){
    const ActiveDefinition92 *d=pay?definition_id92(pay->lo):0;
    if(!d||!(d->flags&AC92_F_NEXT_BEGIN)||!amount||!epochs||!life||pay->hi!=d->gainKind+1||
       amount->lo!=d->gain||amount->hi!=2||!epochs->lo||!epochs->hi||!life->lo||life->hi||!city||!city->lo||city->hi)return 0;
   }
   if(!owner||!place||!state||!usage||usage->hi!=state->lo||!owner->lo||owner->lo>1048576||
      !owner->hi||!place->hi||state->hi<1||state->hi>3||!state->lo)return 0;
   const Receipt92 *turn=row92(bank,T92_DOMAIN,owner->lo,0,1);
   const Receipt92 *unit=row92(bank,E92_UNIT_DOMAIN,place->lo,0,2);
   if(!turn||!unit||unit->hi!=1||owner->hi>turn->lo||state->lo<owner->hi||state->lo>turn->hi||
      (owner->hi==turn->lo&&state->lo!=turn->hi))return 0;
   if(state->hi==1){
    R92U phase=turns_value92(bank,owner->lo,182);
    if(owner->hi!=turn->lo||(!pay&&(phase!=2&&phase!=3)))return 0;
   }
  }else if(r->key.domain==AC92_OWNED){
   const Receipt92 *area=row92(bank,AC92_AREA,r->key.entity,0,1);
   if(!r->key.entity||!r->key.subject||r->key.subject>1048576||r->key.field!=1||!r->lo||!r->hi||
      r->lo>(R92U)turns_value92(bank,r->key.subject,181)||!area||r->hi>area->lo+1)return 0;
  }else if(r->key.domain==AC92_AREA){
   if(!r->key.entity||r->key.subject||r->key.field!=1||r->lo>=R92_MAX||r->hi)return 0;
  }else if(r->key.domain==AC92_ORIGIN){
   const ActiveDefinition92 *d=definition_id92(r->hi);
   if(!r->key.entity||r->key.subject||r->key.field!=1||!r->lo||r->lo>1048576||!d||!d->sharedBudget||
      !row92(bank,E92_DOMAIN,r->key.entity,0,2))return 0;
  }else if(r->key.domain==AC92_SHARED){
   const ActiveDefinition92 *d=definition_id92(r->key.entity);
   if(!d||!d->sharedBudget||r->key.subject>1048576||((d->sharedBudget==2)!=(r->key.subject==0)))return 0;
   if(r->key.field==1){if(!r->lo||(d->battleUses&&r->lo>d->battleUses)||r->lo>r->hi||r->hi>bank->nextEvent)return 0;}
   else if(r->key.field==3){if(r->hi||r->lo>d->gain*d->battleUses||!row92(bank,AC92_SHARED,d->id,r->key.subject,1))return 0;}
   else return 0;
  }else if(r->key.domain==AC92_SCOPE||r->key.domain==AC92_TARGET){
   const ActiveDefinition92 *d=definition_id92(r->key.entity);
   if(!d||!r->key.field||r->key.subject>1048576||r->lo!=1||!r->hi||r->hi>bank->nextEvent)return 0;
   if(r->key.domain==AC92_TARGET&&!row92(bank,E92_UNIT_DOMAIN,r->key.field,0,2))return 0;
  }else if(r->key.domain==AC92_SNAPSHOT){
   if(!r->key.subject||r->key.subject>1048576)return 0;
   const Receipt92 *turn=row92(bank,T92_DOMAIN,r->key.subject,0,1);
   if(!turn)return 0;
   if(!r->key.entity){
    if(r->key.field!=3||!r->lo||r->lo>turn->lo||r->hi<r->lo||r->hi>turn->hi||
       (r->lo==turn->lo&&r->hi!=turn->hi))return 0;
   }else{
    if(!row92(bank,E92_DOMAIN,r->key.entity,0,2)||(r->key.field<1||r->key.field>8))return 0;
    const Receipt92 *time=row92(bank,AC92_SNAPSHOT,r->key.entity,r->key.subject,1);
    const Receipt92 *unit=row92(bank,AC92_SNAPSHOT,r->key.entity,r->key.subject,2);
    if(!time||!unit||!time->lo||time->lo>turn->lo||time->hi<time->lo||time->hi>turn->hi||(time->lo==turn->lo&&time->hi!=turn->hi)||!unit->hi)return 0;
    const Receipt92 *origin=row92(bank,E92_UNIT_DOMAIN,unit->lo,0,2);
    if(!origin||origin->hi!=1)return 0;
    if(r->key.field>=5){
     const Receipt92 *kind=row92(bank,AC92_SNAPSHOT,r->key.entity,r->key.subject,7),
       *end=row92(bank,AC92_SNAPSHOT,r->key.entity,r->key.subject,8);
     const ActiveDefinition92 *d=kind?definition_id92(kind->hi):0;
     if(!d||!(d->requirements&32)||!kind->lo||kind->lo>7||!end||
        (end->hi&&end->hi!=time->lo)||(end->lo&&end->lo!=time->lo))return 0;
     for(R92U field=5;field<7;field++){
      const Receipt92 *stamp=row92(bank,AC92_SNAPSHOT,r->key.entity,r->key.subject,field);
      if(!stamp||!stamp->lo||!stamp->hi)return 0;
     }
    }
    if(r->key.field==4&&(!r->lo||r->hi||!row92(bank,AC92_AREA,unit->hi,0,1)))return 0;
   }
  }
 }
 return 1;
}
static int begin_unit105(R92P a,R92P area,R92P c,R92U owner,R92U seq,R92U event,R92P b,int *matched){
 if(!a||!area||ptr92(a,0x28)!=c||ptr92(a,0xd0)!=area||ptr92(area,0x128)!=a)return 1;
 Receipts92 *s=store92(b);R92U tile;
  const ActiveDefinition92 *def=a?definition92(a,b):0;
  if(def&&def->family==10)return 1; /* Dedicated harbor normal-slot ledger. */
  if(def&&def->sharedBudget&&regular92(a,b))active_freeze_origin92(a,b);
  int place=def&&((def->requirements&AC92_R_START_CITY)&&city92(a,c,&tile));
  if(def&&(def->requirements&16)&&specialized_place104(a,c,def,b)&&(def->predicate<4||source_condition105(def,a,b))){tile=*(R92U *)(area+8)+1;place=1;}
  if(def&&place&&regular92(a,b)){
   *matched=1;
   R92U character=entities_native92(a,186,1,b),unit=entities_native92(a,210,0,b);
   if(!character||!unit)return 0;
   const Receipt92 *old=row92(&s->live,AC92_SNAPSHOT,character,owner,1);
   if(!old||old->lo!=seq||old->hi!=event){
    if(def->sharedBudget&&!track_area92(area,b))return 0;
    R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
    int ok=put92(s,AC92_SNAPSHOT,character,owner,1,seq,event)&&put92(s,AC92_SNAPSHOT,character,owner,2,unit,tile);
    if(def->sharedBudget)ok=ok&&put92(s,AC92_SNAPSHOT,character,owner,4,area_epoch92(area,b),0);
    if(def->requirements&32)ok=ok&&stay_begin105(a,character,owner,seq,def,b);
    if(!ok||receipts_command92(s,token,168,0)!=1){receipts_command92(s,token,169,0);return 0;}
   }
  }
 return 1;
}
int active_begin92(R92P c,R92P b){
 Receipts92 *s=store92(b);
 R92U owner=turns_native92(c,184,0,b),seq=turns_native92(c,181,0,b),event=turns_native92(c,183,0,b);
 if(s->loading||!owner||!seq||!event||turns_native92(c,182,0,b)!=2)return 0;
 const Receipt92 *done=row92(&s->live,AC92_SNAPSHOT,0,owner,3);
 if(done&&done->lo==seq&&done->hi==event)return 1;
 /* CEntityCountry's original doubly linked owned-area list. Validate the
  * complete traversal first; no late-discovered broken list can earn a slot. */
 R92P end=c+0x50,node=ptr92(c,0x58),prior=end,expected=*(R92P *)(c+0x60);R92U count=0;
 if(expected>1048576)return 0;
 while(node!=end){
  if(node<65536||(node&7)||++count>expected||ptr92(node,0)!=prior||!ptr92(node,0x10))return 0;
  prior=node;node=ptr92(node,8);
 }
 if(ptr92(c,0x50)!=prior||count!=expected)return 0;
 if(!track_owned104(c,owner,seq,b))return 0;
 int matched=0;
 for(node=ptr92(c,0x58);node!=end;node=ptr92(node,8)){
  R92P area=ptr92(node,0x10);
  if(!begin_unit105(ptr92(area,0x128),area,c,owner,seq,event,b,&matched))return 0;
 }
 /* The country's territory list does not include its regular army standing
  * on an allied road, a neutral sea tile or hostile ground. The world
  * identity index also survives archive relocation. */
 R92U limit=s->live.count;
 for(R92U i=0;i<limit;i++){
  const Receipt92 *r=s->live.rows+i;
  if(r->key.domain!=E92_UNIT_DOMAIN||r->key.field!=2||r->hi!=1)continue;
  R92P a=entities_resolve_unit92(r->key.entity,b);
  if(!a||ptr92(a,0x28)!=c)continue;
  R92P area=ptr92(a,0xd0);
  if(area&&ptr92(area,0x120)!=c&&!begin_unit105(a,area,c,owner,seq,event,b,&matched))return 0;
 }
 if(!matched)return 1;
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 if(!put92(s,AC92_SNAPSHOT,0,owner,3,seq,event)||receipts_command92(s,token,168,0)!=1){
  receipts_command92(s,token,169,0);return 0;
 }
 return 1;
}
/* Player-facing statuses: 1 ready; 2 no supported intrinsic; 3 not normal own
 * turn; 4 missing frozen city/regular source; 5 already acted; 6 battle usage;
 * 7 economy; 8 storage; 9 engine busy. This query never allocates identities. */
int active_status92(R92P a,R92P b){
 a=clean92(a);Receipts92 *s=store92(b);
 const ActiveDefinition92 *def=definition92(a,b);if(!def)return 2;
 R92P c=ptr92(a,0x28);if(!c||turns_native92(c,182,0,b)!=2)return 3;
 if(s->loading||s->activeToken||!history_ready92(b)||!actions_idle92(b)||!battle_idle72(b)||!raven_extract_idle140(b))return 9;
 if(def->family==10){
  R92U actor=entities_native92(a,186,0,b),origin=harbor_origin136(a,b);
  if(!actor||!origin)return 26;
  if(!harbor_observing136(b))return 30;
  if(*(unsigned char *)(a+0xa4)||!*(R92U *)(a+0x4c)||actions_native92(a,236,0,b)==2)return 5;
  if(!harbor_queues136(b))return 9;
  R92U culture=*(R92U *)(c+0x78)^0x7ead3,economy=*(R92U *)(c+0x70)^0x7ead3;
  if(culture<12)return 22;if(economy>2147483639u)return 23;
  const Receipt92 *uses=row92(&s->live,113007,10137,origin,1);
  if(uses&&uses->lo>=2)return 6;
  R92P area=ptr92(a,0xd0);int eligible=0,unused=0;
  if(!area)return 13;
  for(R92U i=0;i<6;i++){
   R92P port=ptr92(area,0x20+i*8);if(!port)continue;
   R92U tile=*(R92U *)(port+8)+1;
   if(!harbor_eligible136(a,tile,b))continue;
   eligible=1;if(row92(&s->live,113006,tile,0,1))continue;
   unused=1;if(harbor_can_trade92(a,tile,b))return 1;
  }
  return !eligible?32:!unused?31:29;
 }
 R92U owner=turns_native92(c,184,0,b),seq=turns_native92(c,181,0,b),event=turns_native92(c,183,0,b),tile;
 R92U character=entities_native92(a,186,0,b),unit=entities_native92(a,210,0,b);
 if(!unit||!regular92(a,b)||!self_place92(a,c,def->family,b)){
  if(def->family==1)return 4;
  if(def->family==3)return 13;
  if(def->family==4)return 17;
  if(def->family==6)return 19;
  if(def->family==7)return 20;
  return 10;
 }
 if(def->requirements&(AC92_R_START_CITY|16)){
  if(def->requirements&16)tile=*(R92U *)(ptr92(a,0xd0)+8)+1;
  else if(!city92(a,c,&tile))return 4;
  const Receipt92 *done=row92(&s->live,AC92_SNAPSHOT,0,owner,3);
  const Receipt92 *time=row92(&s->live,AC92_SNAPSHOT,character,owner,1);
  const Receipt92 *place=row92(&s->live,AC92_SNAPSHOT,character,owner,2);
  if(!character||!done||done->lo!=seq||done->hi!=event||!time||time->lo!=seq||time->hi!=event||
     !place||place->lo!=unit||place->hi!=tile)return 4;
  if(def->requirements&AC92_R_CONTINUOUS){
   const Receipt92 *epoch=row92(&s->live,AC92_SNAPSHOT,character,owner,4);
   if(!epoch||epoch->lo!=area_epoch92(ptr92(a,0xd0),b))return 4;
  }
 }
 if(def->requirements&32){
  const Receipt92 *r=row92(&s->live,AC92_SNAPSHOT,character,owner,8);
  if(!r||r->hi!=seq||!stay_matches105(a,character,owner,def,b))return 29;
 }
 if(*(unsigned char *)(a+0xa4)||*(R92U *)(a+0x4c)>127||actions_native92(a,236,0,b))return 5;
 if((def->requirements&AC92_R_UNMOVED)&&history_native92(a,257,0,b)!=1)return 21;
 if((def->requirements&AC92_R_POSITIVE_MOVE)&&!*(R92U *)(a+0x4c))return 5;
 if(def->sharedBudget&&budget_owner92(s,character,def)!=owner)return 26;
 if(character&&def->battleUses&&shared_count92(s,character,def)>=def->battleUses)return 6;
 if(def->id==12367&&pending_definition92(&s->live,def->id))return 27;
 if((def->family==1||def->family==2||def->family==5)&&(def->flags&AC92_F_PER_CITY)){
  if(city92(a,c,&tile)&&scoped92(s,character,def,2,tile))return 25;
 }
 if(def->kindMask){
  int condition=source_condition105(def,a,b);
  if(!condition)return 28;
  if((def->flags&AC92_F_PER_TERRAIN)&&scoped92(s,character,def,2,(R92U)condition))return 25;
  int st=0;if(!resource_ready92(def,c,&st))return st;
  if(def->flags&AC92_F_PER_CITY){
   R92U here=*(R92U *)(ptr92(a,0xd0)+8)+1;if(scoped92(s,character,def,2,here))return 25;
  }
  if(def->family==7)return history_native92(a,257,0,b)==1?1:21;
  if(def->family==8&&def->gainKind<3)return 1;
  if(morale_call92(0,a,0,0,b)!=9216)return 16;
  if(def->family==8){int room=morale_call92(1,a,0,0,b);return room>1?1:room==1?15:16;}
  if(def->family==9){
   R92P area=ptr92(a,0xd0);
   for(R92U i=0;i<6;i++){R92P next=ptr92(area,0x20+8*i),t=next?ptr92(next,0x128):0;
    if(target_free92(a,t,def,character,s,b))return 1;
   }return 18;
  }
 }
 if(def->family==7)return history_native92(a,257,0,b)==1?1:21;
 R92U economy=*(R92U *)(c+0x70)^0x7ead3u,supplies=*(R92U *)(c+0x74)^0x7ead3u;
 if(def->family==3||def->family==4){
  if(supplies<6||supplies>2147483647u)return 14;
  if(morale_call92(0,a,0,0,b)!=9216)return 16;
  int room=morale_call92(1,a,0,0,b);return room>1?1:room==1?15:16;
 }
 if(def->family==1||def->family==2||def->family==5){
  int st=0;if(!resource_ready92(def,c,&st))return st;
  if(target_family92(def->family)){
   if(morale_call92(0,a,0,0,b)!=9216)return 16;
   R92P area=ptr92(a,0xd0);
   for(R92U i=0;i<6;i++){
    R92P neighbor=ptr92(area,0x20+8*i),target=neighbor?ptr92(neighbor,0x128):0;
    if(target_free92(a,target,def,character,s,b))return 1;
   }
   return 18;
  }
  return 1;
 }
 if(target_family92(def->family)){
  if(economy<6||economy>2147483647u)return 11;
  if(morale_call92(0,a,0,0,b)!=9216)return 16;
  R92P area=ptr92(a,0xd0);
  for(R92U i=0;i<6;i++){
   R92P neighbor=ptr92(area,0x20+8*i),target=neighbor?ptr92(neighbor,0x128):0;
   if(target_ready92(a,target,b))return 1;
  }
  return 18;
 }
 if(economy<12||economy>2147483647u)return 7;
 if(supplies>2147483641u)return 8;
 return 1;
}
int active_commit_target92(R92P a,R92P target,R92P b){
 a=clean92(a);target=clean92(target);if(active_status92(a,b)!=1)return 0;
 const ActiveDefinition92 *harbor=definition92(a,b);
 if(harbor&&harbor->family==10){
  if(!target||target>R92_MAX)return 0;
  B72P args[2]={a,target};int ok=0;
  return battle_lua92("EW6_CrownlessAdmit136",args,2,&ok,b)==1&&ok;
 }
 const ActiveDefinition92 *def=definition92(a,b);
 Receipts92 *s=store92(b);
 R92U character0=entities_native92(a,186,0,b);
 if(def->family==5||def->family==9){if(!target_free92(a,target,def,character0,s,b))return 0;}
 else if(target_family92(def->family)){if(!target_ready92(a,target,b))return 0;}
 else if(target)return 0;
 R92U token=actions_native92(a,231,def->actionMode,b);if(!token)return 0;
 R92U character=actions_native92(token,234,0,b),event=actions_native92(token,239,0,b);
 R92U used=usage_count92(s,character,def->family);
 int ok=definition92(a,b)==def&&(!def->battleUses||shared_count92(s,character,def)<def->battleUses)&&
  put92(s,AC92_USAGE,character,def->family,1,used+1,event);
 if(def->sharedBudget){
  R92U origin=budget_owner92(s,character,def),count=shared_count92(s,character,def);
  ok=ok&&origin&&(!def->battleUses||count<def->battleUses)&&put92(s,AC92_SHARED,def->id,def->sharedBudget==2?0:origin,1,count+1,event);
 }
 if(def->kindMask){
  if(def->cost)ok=ok&&actions_native92(token,242+def->costKind,def->cost,b)==1;
  if(def->secondaryCost)ok=ok&&actions_native92(token,242+def->secondaryKind,def->secondaryCost,b)==1;
  if(def->requirements&32){
   R92U owner=actions_native92(token,237,0,b),seq=actions_native92(token,238,0,b);
   const Receipt92 *end=row92(&s->live,AC92_SNAPSHOT,character,owner,8);
   ok=ok&&end&&end->hi==seq&&stay_matches105(a,character,owner,def,b)&&
      put92(s,AC92_SNAPSHOT,character,owner,8,0,0);
  }
  if(def->family==7)ok=ok&&counter_arm92(a,token,def->id,b);
  else if(def->family==8)ok=ok&&(def->gainKind==3?actions_morale92(token,def->gain,b)>0:
      actions_native92(token,247+def->gainKind,def->gain,b)==(int)(def->gain+1));
  else if(def->family==9)ok=ok&&actions_morale_target92(token,target,def->gain,b)>0&&target_place92(a,target,b);
  if(def->flags&AC92_F_PER_TARGET){
   R92U tunit=entities_native92(target,210,0,b);
   ok=ok&&tunit&&!scoped92(s,character,def,3,tunit)&&put92(s,AC92_TARGET,def->id,0,tunit,1,event);
  }
  if(def->flags&AC92_F_PER_CITY){
   R92U tile=*(R92U *)(ptr92(a,0xd0)+8)+1;
   ok=ok&&!scoped92(s,character,def,2,tile)&&put92(s,AC92_SCOPE,def->id,0,tile,1,event);
  }
  int condition=source_condition105(def,a,b);
  ok=ok&&condition&&self_place92(a,ptr92(a,0x28),def->family,b);
  if(def->flags&AC92_F_PER_TERRAIN)
   ok=ok&&!scoped92(s,character,def,2,(R92U)condition)&&put92(s,AC92_SCOPE,def->id,0,(R92U)condition,1,event);
 }else if(def->family==1||def->family==2||def->family==5){
  if(def->cost)ok=ok&&actions_native92(token,242+def->costKind,def->cost,b)==1;
  if(def->family==5)
   ok=ok&&actions_morale_target92(token,target,def->gain,b)>0&&
    self_place92(a,ptr92(a,0x28),def->family,b)&&target_place92(a,target,b);
  else if(def->family==2){
   R92U tile,owner=actions_native92(token,237,0,b),seq=actions_native92(token,238,0,b),unit=actions_native92(token,235,0,b);
   ok=ok&&city92(a,ptr92(a,0x28),&tile)&&
    put92(s,AC92_DEFERRED,character,2,1,owner,seq)&&put92(s,AC92_DEFERRED,character,2,2,unit,tile)&&
    put92(s,AC92_DEFERRED,character,2,3,event,1);
   if(def->flags&AC92_F_NEXT_BEGIN){
    R92U moves=history_native92(a,255,0,b),owners=history_native92(a,259,0,b),deaths=history_native92(a,260,0,b);
    ok=ok&&moves&&owners&&deaths&&put92(s,AC92_DEFERRED,character,2,4,def->id,def->gainKind+1)&&
     put92(s,AC92_DEFERRED,character,2,5,def->gain,2)&&put92(s,AC92_DEFERRED,character,2,6,moves,owners)&&
     put92(s,AC92_DEFERRED,character,2,7,deaths,0)&&
     put92(s,AC92_DEFERRED,character,2,8,area_epoch92(ptr92(a,0xd0),b),0);
   }
  }else if(def->gain&&def->gainKind<3)
   ok=ok&&actions_native92(token,247+def->gainKind,def->gain,b)==(int)(def->gain+1);
  if(def->flags&AC92_F_PER_CITY){
   R92U tile=0,origin=def->id==10116?budget_owner92(s,character,def):0;
   ok=ok&&city92(a,ptr92(a,0x28),&tile)&&!scoped92(s,character,def,2,tile)&&
    put92(s,AC92_SCOPE,def->id,origin,tile,1,event);
  }
  if(def->flags&AC92_F_PER_TARGET){
   R92U tunit=entities_native92(target,210,0,b);
   ok=ok&&tunit&&!scoped92(s,character,def,3,tunit)&&put92(s,AC92_TARGET,def->id,0,tunit,1,event);
  }
 }
 else if(def->family==7)ok=ok&&counter_arm92(a,token,def->id,b)&&self_place92(a,ptr92(a,0x28),7,b);
 else if(def->family==3||def->family==4)
  ok=ok&&actions_native92(token,243,6,b)==1&&actions_morale92(token,8,b)>0&&self_place92(a,ptr92(a,0x28),def->family,b);
 else if(target_family92(def->family))
  ok=ok&&actions_native92(token,242,6,b)==1&&actions_morale_target92(token,target,def->family==5?6:8,b)>0&&
   self_place92(a,ptr92(a,0x28),def->family,b)&&target_place92(a,target,b);
 else{
  R92U tile,owner=actions_native92(token,237,0,b),seq=actions_native92(token,238,0,b),unit=actions_native92(token,235,0,b);
  ok=ok&&city92(a,ptr92(a,0x28),&tile)&&actions_native92(token,242,6,b)==1&&
   put92(s,AC92_DEFERRED,character,2,1,owner,seq)&&put92(s,AC92_DEFERRED,character,2,2,unit,tile)&&
   put92(s,AC92_DEFERRED,character,2,3,event,1);
 }
 if(!ok){actions_native92(token,233,0,b);return 0;}
 int committed=actions_native92(token,232,0,b)==1;
 if(committed&&def->id==10887u)gold_intrinsic_cast2928(a,def->family,b);
 return committed;
}
int active_commit92(R92P a,R92P b){return active_commit_target92(a,0,b);}
/* Receipts pin the original country, character, unit and city. A captured,
 * replaced or departed army forfeits this already-paid opportunity. The
 * reverse registry resolves only this world's exact unit identity. */
static int settle92(R92P c,int nextBegin,R92P b){
 if(!(nextBegin?turns_begin_settling92(c,b):turns_settling92(c,b))||!actions_idle92(b)||!battle_idle72(b))return 0;
 Receipts92 *s=store92(b);if(s->loading||s->activeToken)return 0;
 R92U owner=turns_native92(c,184,0,b),seq=turns_native92(c,181,0,b);
 for(R92U i=0;i<s->live.count;i++){
  Receipt92 r=s->live.rows[i];
  if(r.key.domain!=AC92_DEFERRED||r.key.field!=1||r.key.subject!=2||r.lo!=owner)continue;
  const Receipt92 *place=row92(&s->live,AC92_DEFERRED,r.key.entity,2,2);
  const Receipt92 *state=row92(&s->live,AC92_DEFERRED,r.key.entity,2,3);
  const Receipt92 *pay=row92(&s->live,AC92_DEFERRED,r.key.entity,2,4);
  if(nextBegin!=(pay!=0))continue;
  if(nextBegin?r.hi>=seq:r.hi!=seq)continue;
  if(!place||!state)return 0;
  if(state->hi!=1)continue;
  R92P a=entities_resolve_unit92(place->lo,b);R92U tile=0;
  int qualifies=a&&regular92(a,b)&&city92(a,c,&tile)&&tile==place->hi&&entities_native92(a,186,0,b)==(int)r.key.entity;
  const ActiveDefinition92 *d=pay?definition_id92(pay->lo):0;
  if(pay){
   const Receipt92 *epochs=row92(&s->live,AC92_DEFERRED,r.key.entity,2,6),*life=row92(&s->live,AC92_DEFERRED,r.key.entity,2,7),*city=row92(&s->live,AC92_DEFERRED,r.key.entity,2,8);
   qualifies=qualifies&&r.hi+1==seq&&d&&definition92(a,b)==d&&epochs&&life&&
    history_native92(a,255,0,b)==(int)epochs->lo&&history_native92(a,259,0,b)==(int)epochs->hi&&history_native92(a,260,0,b)==(int)life->lo&&
    city&&city->lo==area_epoch92(ptr92(a,0xd0),b);
  }
  R92U token=qualifies?(nextBegin?actions_next_turn_settlement92(a,b):actions_settlement_begin92(a,b)):receipts_command92(s,s->live.revision,161,0);
  if(!token)return 0;
  int ok=put92(s,AC92_DEFERRED,r.key.entity,2,3,state->lo,qualifies?2:3);
  if(qualifies){
   R92U amount=d?d->gain:4,kind=d?d->gainKind:2,credited=0;
   if(d&&d->sharedBudget==2){
    const Receipt92 *total=row92(&s->live,AC92_SHARED,d->id,0,3);credited=total?total->lo:0;
    if(credited>d->gain*d->battleUses){actions_native92(token,233,0,b);return 0;}
    R92U room=d->gain*d->battleUses-credited;if(amount>room)amount=room;
   }
   int accepted=ok?actions_native92(token,250+kind,amount,b):0;ok=ok&&accepted>0;
   if(d&&d->sharedBudget==2)ok=ok&&put92(s,AC92_SHARED,d->id,0,3,credited+(accepted>0?(R92U)accepted-1:0),0);
   if(!ok||actions_native92(token,232,0,b)!=1){actions_native92(token,233,0,b);return 0;}
  }else if(!ok||receipts_command92(s,token,168,0)!=1){receipts_command92(s,token,169,0);return 0;}
 }
 return 1;
}
int active_end92(R92P c,R92P b){return finish_stays105(c,b)&&settle92(c,0,b);}
int active_next_begin92(R92P c,R92P b){return settle92(c,1,b);}

typedef struct {
 R92P scene,kernel,form,army,general,area,map,config;
 R92U character,unit,lo,hi,owner,sequence,event,contract,opened,terrainClass;
} ActivePin92;
typedef struct {
 ActivePin92 pin;
 MoraleTarget92 targets[6];
 R92U count,chosen,rosterPage149,rosterMode149,rosterTotal149;
 R92U policyMode195,policyPage195,policyChosen195,rulesOpen195;
 char targetText[6][160],selectionText[224];
} ActiveUi92;
_Static_assert(sizeof(ActiveUi92)<=0x800,"active UI state segment");
static ActiveUi92 *ui92(R92P b){return (void *)(b+JL_ACTIVE92);}
extern R92P ui_base50(void);
void active_clear92(R92P b){ActiveUi92 *u=ui92(b);u->pin=(ActivePin92){0};u->count=u->chosen=u->rosterMode149=u->rosterPage149=u->rosterTotal149=0;u->policyMode195=u->policyPage195=u->policyChosen195=u->rulesOpen195=0;}
static R92P child92(R92P form,const char *name,R92P b){
 return form?((R92P (*)(R92P,const char *))(b+0x2e51c4))(form,name):0;
}
static void show92(R92P form,const char *name,int visible,R92P b){
 R92P control=child92(form,name,b);if(control)((void (*)(R92P,int))(b+0x2e5740))(control,visible);
}
static void text92(R92P form,const char *name,const char *value,R92P b){
 R92P control=child92(form,name,b);if(control)((void (*)(R92P,const char *))(b+0x2eb5b4))(control,value);
}
/* Reading a selected army is independent of whether it may act. A missing
 * general or a passive-only character must never be reported as enemy turn. */
static R92P viewed148(R92P kernel,R92P scene,R92P b){
 if(!scene)return 0;
 /* The live battle scene owns the selection. An event sender or a registry
  * alias must not replace it. Use the same getters as stock army actions. */
 R92P owner=ptr92(scene,8);if(!owner)return 0;(void)kernel;
 R92P map=ptr92(scene,0x2b8);
 if(!map)map=((R92P (*)(R92P,const char *))(b+0x1dd674))(owner,"Map");
 R92P area=map?((R92P(*)(R92P))(b+0x1ba518))(map):0;
 return area?clean92(((R92P(*)(R92P))(b+0x1f0774))(area)):0;
}
static int permission148(R92P a,R92P scene,R92P b){
 if(!a)return 33;
 R92P area=ptr92(a,0xd0),map=ptr92(scene,0x2b8);
 if(!area||ptr92(area,0x128)!=a||(map&&ptr92(map,0x60)!=area))return 9;
 R92P country=ptr92(a,0x28);
 if(!country||*(unsigned char *)(country+0x138))return 35;
 if(!((int (*)(R92P))(b+0x1e8ae4))(scene))return 9;
 if(turns_native92(country,182,0,b)!=2)return 3;
 return 1;
}
static R92P selected92(R92P kernel,R92P scene,R92P b){
 R92P a=viewed148(kernel,scene,b);
 return permission148(a,scene,b)==1?a:0;
}
static ActivePin92 snapshot92(R92P kernel,R92P scene,R92P a,R92P b){
 R92P c=ptr92(a,0x28),g=ptr92(a,0x30),area=ptr92(a,0xd0);
 return (ActivePin92){scene,kernel,ptr92(scene,0x60),a,g,area,ptr92(area,0x1d0),ptr92(g,0x78),
  entities_native92(a,186,0,b),entities_native92(a,210,0,b),entities_native92(a,187,0,b),entities_native92(a,188,0,b),
  turns_native92(c,184,0,b),turns_native92(c,181,0,b),turns_native92(c,183,0,b),active_source2927(ptr92(g,0x78),b),1,
  active_source2927(ptr92(g,0x78),b)==10497?(R92U)terrain_class105(a,b):0};
}
static int same92(const ActivePin92 *a,const ActivePin92 *b){
 return a->opened&&a->scene==b->scene&&a->kernel==b->kernel&&a->form==b->form&&a->army==b->army&&
  a->general==b->general&&a->area==b->area&&a->map==b->map&&a->config==b->config&&
  a->character==b->character&&a->unit==b->unit&&a->lo==b->lo&&a->hi==b->hi&&
  a->owner==b->owner&&a->sequence==b->sequence&&a->event==b->event&&a->contract==b->contract&&a->terrainClass==b->terrainClass;
}
/* Fixed-width inline text prevents compiler pointer-table absolute addresses
 * in the appended, independently relocated ELF segment. */
static const char status_texts92[][240]={
 "当前正在结算，请稍后再试。",
 "可发动：支付12经济，获得6物资，结束本回合行动。",
 "这位将领没有需要手动发动的战法。被动技能会在满足条件时自动生效。",
 "现在还不能指挥这支部队。请在它所属国家的回合发动战法。",
 "需要在本回合开始时驻守己方城市，并仍驻守该城。",
 "本回合已行动，不能发动。",
 "本场次数已用尽。",
 "经济不足，不能发动。",
 "物资容量不足，不能发动。",
 "当前正在结算，请稍后再试。",
 "需要驻守己方城市，并使用正规部队。",
 "经济不足，不能发动。",
 "当前正在结算，请稍后再试。",
 "需要非运输舰位于海格，并邻接己方港口。",
 "物资不足，不能发动。",
 "士气已满，不能发动。",
 "暂时无法读取士气，请重新选择部队。",
 "需要位于己方控制的沙漠陆格。",
 "没有可支援的相邻友军：需要士气未满的己方正规陆军。",
 "需要位于己方领土，并邻接己方城市。",
 "需要使用未处于运输状态的正规骑兵。",
 "本回合已移动或发动攻击，不能发动。",
 "文化不足，不能发动。",
 "经济容量不足，不能发动。",
 "文化容量不足，不能发动。",
 "本城本场已使用，不能再发动。",
 "这支部队暂不满足出战条件，不能发动这项战法。",
 "尚有未结算的宫廷筹备。",
 "当前兵力、城防或地形未满足这项战法的条件。",
 "须在上一个己方回合完整驻守，并留在原地。",
 "本战局未能连续确认驻守条件，暂不能通商。",
 "相邻港口本场已通商，不能再次使用。",
 "需要正规舰船邻接己方完好港口，且港口周围一格内无敌军。",
 "先在地图上点选一支部队，再打开战法面板。",
 "这支部队尚未任命将领。任命拥有主动战法的将领后，即可在这里查看。",
 "无法替敌军或其他国家的部队发动战法。请选择你当前指挥的部队。"
};
static const char *status_text92(int status){
 return status_texts92[status>=1&&status<=35?status:0];
}
static const char *resource_name92(R92U kind){
 static const char names92[][8]={"经济","物资","文化"};
 return kind<3?names92[kind]:"资源";
}
static const char ready_texts92[][240]={
 "", "可发动：支付12经济，获得6物资，结束本回合行动。",
 "可发动：支付6经济并结束行动；回合末仍驻原城时获得4文化。",
 "可发动：支付6物资，恢复8士气至原上限，结束本回合行动。",
 "可发动：支付6物资，恢复至多8士气，结束本回合行动。",
 "请选择一支相邻己方正规陆军。确认后支付6经济，结束该部队行动。",
 "请选择一支相邻己方正规陆军。确认后支付6经济，结束该部队行动。",
 "可准备候击：原地结束行动，至下个己方回合开始，首次反击相邻敌方陆军时，伤害+8%。"
};
static const char success_texts92[][240]={
 "", "已兑换：经济−12，物资+6。本回合行动结束。",
 "已安排编纂：经济−6。本回合行动结束，回合末核对驻城后结算文化。",
 "已整备：物资−6，士气已恢复。本回合行动结束。",
 "已整队：物资−6，士气已恢复。本回合行动结束。",
 "已支援：经济−6，所选友军士气已恢复。本回合行动结束。",
 "已支援：经济−6，所选友军士气已恢复。本回合行动结束。",
 "已准备候击，本回合行动结束。至下个己方回合开始，首次反击相邻敌方陆军时，伤害+8%。"
};
static const char target_buttons92[][32]={"btn_intrinsic_target0_92","btn_intrinsic_target1_92","btn_intrinsic_target2_92",
 "btn_intrinsic_target3_92","btn_intrinsic_target4_92","btn_intrinsic_target5_92"};
static const char target_labels92[][32]={"lbl_intrinsic_target0_92","lbl_intrinsic_target1_92","lbl_intrinsic_target2_92",
 "lbl_intrinsic_target3_92","lbl_intrinsic_target4_92","lbl_intrinsic_target5_92"};
static const char troop_names92[][16]={"部队","步兵","骑兵","远程陆军","舰船","建筑","城市","攻城部队","工程部队"};
extern const char *crownless_text92(const char *,R92P);
static const char *string92(R92P p){return *(unsigned char *)p&1?(const char *)ptr92(p,16):(const char *)(p+1);}
static const char *target_name92(const MoraleTarget92 *t,R92P b){
 const char *s=string92((t->config?t->config:t->info)+8);
 if(!s||!s[0])return "友军";
 return t->config?crownless_text92(s,b):s;
}
/* Bounded UTF-8 copying keeps names intact and never allocates in a callback. */
static R92U append92(char *dst,R92U at,R92U size,const char *src,int line){
 if(!src)return at;
 while(*src&&(!line||*src!='\n')){
  unsigned char c=(unsigned char)*src;R92U n=c<128?1:(c&0xe0)==0xc0?2:(c&0xf0)==0xe0?3:(c&0xf8)==0xf0?4:1;
  if(at+n>=size)break;
  for(R92U i=0;i<n;i++){if(!src[i]){dst[at]=0;return at;}dst[at++]=src[i];}src+=n;
 }
 dst[at]=0;return at;
}
static R92U number92(char *dst,R92U at,R92U size,R92U value){
 char digits[11];R92U used=0;do{digits[used++]=(char)('0'+value%10);value/=10;}while(value&&used<10);
 while(used&&at+1<size)dst[at++]=digits[--used];dst[at]=0;return at;
}
static R92U phrase_pay92(char *dst,R92U at,R92U size,const ActiveDefinition92 *d){
 if(!d->cost)return at;
 at=append92(dst,at,size,"支付",0);at=number92(dst,at,size,d->cost);
 return append92(dst,at,size,resource_name92(d->costKind),0);
}
static void ready_text92(char *dst,R92U size,const ActiveDefinition92 *d){
 if(d->family==10){append92(dst,0,size,"请选择要通商的己方港口。确认后支付12文化，获得8经济，结束本回合行动。",0);return;}
 if(d->kindMask){append92(dst,0,size,d->family==9?"选择目标后确认发动。":"确认后发动。",0);return;}
 if(canonical92(d)){append92(dst,0,size,ready_texts92[d->family],0);return;}
 R92U at=0;
 if(d->family==5){
  at=append92(dst,at,size,"请选择一支相邻己方正规陆军。确认后",0);
  at=phrase_pay92(dst,at,size,d);append92(dst,at,size,"，结束该部队行动。",0);return;
 }
 at=append92(dst,at,size,"可发动：",0);at=phrase_pay92(dst,at,size,d);
 if(d->flags&AC92_F_DEFERRED){
  at=append92(dst,at,size,d->flags&AC92_F_NEXT_BEGIN?"并留守；下回合开始仍连续驻守原城时获得":"并结束行动；回合末仍驻原城时获得",0);
  at=number92(dst,at,size,d->gain);at=append92(dst,at,size,resource_name92(d->gainKind),0);
  append92(dst,at,size,"。",0);return;
 }
 if(d->gain&&d->gainKind<3){
  if(d->cost)at=append92(dst,at,size,"，获得",0);
  else at=append92(dst,at,size,"获得",0);
  at=number92(dst,at,size,d->gain);at=append92(dst,at,size,resource_name92(d->gainKind),0);
 }
 append92(dst,at,size,d->actionMode==3?"，本回合不能主动攻击，保留移动。":"，结束本回合行动。",0);
}
static void success_text92(char *dst,R92U size,const ActiveDefinition92 *d){
 if(d->family==10){append92(dst,0,size,"通商完成：文化−12，经济+8。本回合行动结束。",0);return;}
 if(d->kindMask){append92(dst,0,size,d->family==7?"列阵完成。":"已发动。",0);return;}
 if(canonical92(d)){append92(dst,0,size,success_texts92[d->family],0);return;}
 R92U at=0;
 if(d->family==5){
  at=append92(dst,at,size,"已支援：",0);
  if(d->cost){at=append92(dst,at,size,resource_name92(d->costKind),0);at=append92(dst,at,size,"−",0);at=number92(dst,at,size,d->cost);at=append92(dst,at,size,"，",0);}
  append92(dst,at,size,"所选友军士气已恢复。本回合行动结束。",0);return;
 }
 if(d->flags&AC92_F_DEFERRED){
  at=append92(dst,at,size,"已安排：",0);
  if(d->cost){at=append92(dst,at,size,resource_name92(d->costKind),0);at=append92(dst,at,size,"−",0);at=number92(dst,at,size,d->cost);}
  append92(dst,at,size,d->flags&AC92_F_NEXT_BEGIN?"。本回合行动结束，下回合开始核对连续驻城后结算。":"。本回合行动结束，回合末核对驻城后结算。",0);return;
 }
 at=append92(dst,at,size,"已兑换：",0);
 if(d->cost){at=append92(dst,at,size,resource_name92(d->costKind),0);at=append92(dst,at,size,"−",0);at=number92(dst,at,size,d->cost);}
 if(d->gain&&d->gainKind<3){
  if(d->cost)at=append92(dst,at,size,"，",0);
  at=append92(dst,at,size,resource_name92(d->gainKind),0);at=append92(dst,at,size,"+",0);at=number92(dst,at,size,d->gain);
 }
 append92(dst,at,size,d->actionMode==3?"。本回合不能主动攻击，保留移动。":"。本回合行动结束。",0);
}
static void target_text92(ActiveUi92 *u,R92U index,R92P b){
 MoraleTarget92 *t=u->targets+index;char *dst=u->targetText[index];R92U at=0,size=sizeof(u->targetText[0]);
 const ActiveDefinition92 *def=definition92(u->pin.army,b);
 if(def&&def->family==10){
  at=append92(dst,at,size,"己方港口",0);
  R92U width=*(R92U *)(t->map+0x178),height=*(R92U *)(t->map+0x17c);
  if(width&&height&&(R92P)t->tile<(R92P)width*height){
   int x=0,y=0;((void (*)(R92P,int,int *,int *))(b+0x1b99cc))(t->map,t->tile,&x,&y);
   at=append92(dst,at,size," (",0);at=number92(dst,at,size,(R92U)x);at=append92(dst,at,size,", ",0);
   at=number92(dst,at,size,(R92U)y);at=append92(dst,at,size,")",0);
  }
  append92(dst,at,size,"\n文化−12 · 经济+8",0);return;
 }
 at=append92(dst,at,size,target_name92(t,b),0);at=append92(dst,at,size,"\n",0);
 int kind=((int (*)(R92P))(b+0x6f006a4))(t->info);
 at=append92(dst,at,size,troop_names92[kind>=1&&kind<=8?kind:0],0);at=append92(dst,at,size," · 士气 ",0);
 at=number92(dst,at,size,morale_call92(6,t->army,0,0,b));at=append92(dst,at,size,"/",0);
 at=number92(dst,at,size,morale_call92(7,t->army,0,0,b));
 R92U width=*(R92U *)(t->map+0x178),height=*(R92U *)(t->map+0x17c);
 if(width&&width<=1048576&&height&&height<=1048576&&(R92P)t->tile<(R92P)width*height){
  int x=0,y=0;((void (*)(R92P,int,int *,int *))(b+0x1b99cc))(t->map,t->tile,&x,&y);
  at=append92(dst,at,size,"\n位置 (",0);at=number92(dst,at,size,(R92U)x);at=append92(dst,at,size,", ",0);
  at=number92(dst,at,size,(R92U)y);append92(dst,at,size,")",0);
 }
}
/* All pages share one modal mask. Only one paper body is visible at a time. */
static void page173(R92P form,int page,R92P b){
 show92(form,"intrinsic173_detail",page==1,b);
 show92(form,"gbox_intrinsic_targets92",page==2,b);
 show92(form,"intrinsic173_notice",page==3,b);
}
static void notice173(R92P form,const char*title,const char*text,R92P b){
 page173(form,3,b);
 text92(form,"intrinsic173_notice_title",title,b);
 text92(form,"intrinsic173_notice_text",text,b);
 show92(form,"btn_intrinsic_commit92",0,b);
 show92(form,"btn_intrinsic_retarget92",0,b);
 show92(form,"gbox_intrinsic92",1,b);
}
static void policy_chrome195(R92P form,R92P kernel,int policy,R92P b);
static void targets_open92(ActiveUi92 *u,R92P b){
 u->rosterMode149=0;
 policy_chrome195(u->pin.form,0,0,b);
 show92(u->pin.form,"btn_intrinsic_prev149",0,b);show92(u->pin.form,"btn_intrinsic_next149",0,b);
 text92(u->pin.form,"lbl_intrinsic_target_title149","选择战法目标",b);
 text92(u->pin.form,"lbl_intrinsic_target_hint149","选择目标后，可查看消耗并确认发动。",b);
 u->count=u->chosen=0;
 const ActiveDefinition92 *pick=definition92(u->pin.army,b);
 for(R92U i=0;i<6;i++){
  R92P neighbor=ptr92(u->pin.area,0x20+8*i),target=neighbor?ptr92(neighbor,0x128):0;
  if(pick&&pick->family==10){
   if(!neighbor)continue;
   R92U tile=*(R92U *)(neighbor+8);int duplicate=0;
   for(R92U j=0;j<u->count;j++)if(u->targets[j].area==neighbor)duplicate=1;
   if(duplicate||tile>=R92_MAX||!harbor_can_trade92(u->pin.army,tile+1,b))continue;
   u->targets[u->count]=(MoraleTarget92){.area=neighbor,.map=u->pin.map,.tile=tile};
   target_text92(u,u->count,b);u->count++;continue;
  }
  int duplicate=0;for(R92U j=0;j<u->count;j++)if(u->targets[j].army==target)duplicate=1;
  if(duplicate||!pick||!target_free92(u->pin.army,target,pick,u->pin.character,store92(b),b))continue;
  if(morale_target92(target,ptr92(u->pin.army,0x28),u->targets+u->count,b)){
   target_text92(u,u->count,b);u->count++;
  }
 }
 for(R92U i=0;i<6;i++){
  show92(u->pin.form,target_buttons92[i],i<u->count,b);
  if(i<u->count)text92(u->pin.form,target_labels92[i],u->targetText[i],b);
 }
 page173(u->pin.form,u->count?2:1,b);
 show92(u->pin.form,"btn_intrinsic_commit92",0,b);
 if(!u->count){u->pin.opened=0;text92(u->pin.form,"lbl_intrinsic_status92",status_text92(pick&&pick->family==10?32:18),b);}
}
static void open92(R92P kernel,R92P element,R92P scene);
#pragma clang section text=".text147" rodata=".rodata147"
static R92P roster_ptr149(R92P p,R92U off){return p?ptr92(p,off):0;}
static R92P roster_country149(R92P kernel,R92P b){
 R92P manager=((R92P(*)(R92P,const char*))(b+0x1dd674))(kernel,"Country");if(!manager)return 0;
 /* Match ptr92-normalized links before comparing Country/list sentinels. */
 R92P c=clean92(((R92P(*)(R92P))(b+0x1b74dc))(manager));
 if(c&&!*(unsigned char*)(c+0x138))return c;
 return clean92(((R92P(*)(R92P))(b+0x1b7510))(manager));
}
static void roster_open149(R92P kernel,R92P element,R92P scene){
 (void)element;R92P b=ui_base50();ActiveUi92*u=ui92(b);if(!scene)return;
 kernel=roster_ptr149(scene,8);R92P f=roster_ptr149(scene,0x60);if(!kernel||!f)return;
 if(!scene||!u->rosterMode149||u->pin.scene!=scene||u->pin.form!=f)u->rosterPage149=0;
 R92P map=roster_ptr149(scene,0x2b8);if(!map)map=((R92P(*)(R92P,const char*))(b+0x1dd674))(kernel,"Map");
 R92P c=roster_country149(kernel,b);
 u->pin=(ActivePin92){.scene=scene,.kernel=kernel,.form=f,.map=map};u->rosterMode149=1;u->count=u->chosen=0;
 policy_chrome195(f,0,0,b);u->policyMode195=0;
 R92U seen=0,guard=0;R92P end=c?c+0x50:0,node=roster_ptr149(end,8);
 for(;node&&node!=end&&guard++<32768;node=roster_ptr149(node,8)){
  R92P area=roster_ptr149(node,16),a=roster_ptr149(area,0x128),g=roster_ptr149(a,0x30),cfg=roster_ptr149(g,0x78);
  if(!a||!g||!cfg||roster_ptr149(a,0x28)!=c||roster_ptr149(a,0xd0)!=area)continue;
  const ActiveDefinition92*d=definition92(a,b);if(!d)continue;
  R92U index=seen++;if(index<u->rosterPage149*6||u->count>=6)continue;
  R92U n=u->count++;u->targets[n]=(MoraleTarget92){.army=a,.area=area,.country=c,.general=g,.config=cfg,.map=map,.tile=*(R92U*)(area+8)};
  char *dst=u->targetText[n];const char*name=crownless_text92(string92(cfg+8),b);
  R92U at=append92(dst,0,sizeof(u->targetText[n]),name&&name[0]?name:"将领",1);
  at=append92(dst,at,sizeof(u->targetText[n]),"\n",0);
  append92(dst,at,sizeof(u->targetText[n]),d->name,1);
 }
 u->rosterTotal149=seen;
 if(!u->count&&u->rosterPage149){u->rosterPage149=0;roster_open149(kernel,0,scene);return;}
 if(!seen){u->rosterMode149=0;notice173(f,"没有主动战法","当前没有拥有主动战法的己方将领。被动技能会在满足条件时自动生效。",b);return;}
 show92(f,"gbox_intrinsic92",1,b);show92(f,"btn_intrinsic_commit92",0,b);show92(f,"btn_intrinsic_retarget92",0,b);
 page173(f,2,b);
 text92(f,"lbl_intrinsic_target_title149","选择战法将领",b);
 text92(f,"lbl_intrinsic_target_hint149","仅列出拥有主动战法的己方将领，点击查看效果和使用条件。",b);
 for(R92U i=0;i<6;i++){show92(f,target_buttons92[i],i<u->count,b);if(i<u->count)text92(f,target_labels92[i],u->targetText[i],b);}
 show92(f,"btn_intrinsic_prev149",u->rosterPage149>0,b);show92(f,"btn_intrinsic_next149",seen>(u->rosterPage149+1)*6,b);
}
static void policy_page195(R92P scene,int delta,R92P b);
static void roster_prev149(R92P k,R92P e,R92P s){ActiveUi92*u=ui92(ui_base50());if(u->policyMode195){policy_page195(s,-1,ui_base50());return;}if(u->rosterMode149&&u->pin.scene==s&&u->rosterPage149){u->rosterPage149--;roster_open149(k,e,s);}}
static void roster_next149(R92P k,R92P e,R92P s){ActiveUi92*u=ui92(ui_base50());if(u->policyMode195){policy_page195(s,1,ui_base50());return;}if(u->rosterMode149&&u->pin.scene==s&&(u->rosterPage149+1)*6<u->rosterTotal149){u->rosterPage149++;roster_open149(k,e,s);}}
static void roster_choose149(R92P kernel,R92P scene,R92U index,R92P b){
 ActiveUi92*u=ui92(b);if(!scene||!u->rosterMode149||u->pin.scene!=scene||u->pin.kernel!=roster_ptr149(scene,8)||u->pin.form!=roster_ptr149(scene,0x60)||index>=u->count)return;
 kernel=roster_ptr149(scene,8);R92P c=roster_country149(kernel,b);MoraleTarget92 saved=u->targets[index];
 /* Locate in the current live country list before dereferencing any cached
  * unit pointer. A new world, dead unit or reassigned general cannot act. */
 R92P end=c?c+0x50:0,node=roster_ptr149(end,8),area=0;R92U guard=0;
 for(;node&&node!=end&&guard++<32768;node=roster_ptr149(node,8)){
  R92P p=roster_ptr149(node,16);if(p&&*(R92U*)(p+8)==saved.tile){area=p;break;}}
 R92P a=roster_ptr149(area,0x128),g=roster_ptr149(a,0x30),map=roster_ptr149(scene,0x2b8);
 if(!map)map=((R92P(*)(R92P,const char*))(b+0x1dd674))(kernel,"Map");
 if(!map||map!=saved.map||a!=saved.army||g!=saved.general||roster_ptr149(g,0x78)!=saved.config||roster_ptr149(a,0x28)!=c||roster_ptr149(a,0xd0)!=area){roster_open149(kernel,0,scene);return;}
 ((void(*)(R92P,int))(b+0x1ba458))(map,(int)saved.tile);
 u->rosterMode149=0;open92(kernel,0,scene);
}
/* ---- 国策有独立入口；战法始终只显示将领战法。
 * 复用现有 6 行 gbox_intrinsic_targets92 和 R149 的上一页/下一页按钮，7 条分 6+1 两页，
 * 不改 layout。文字全部按键从 stringtable 读（guoce_*），读不到时退回内置中文。 ---- */
static const char *lang195(R92P kernel,const char *key,const char *fallback,R92P b){
 const char *t=kernel?((const char *(*)(R92P,const char *))(b+0x1de71c))(kernel,key):0;
 if(t&&*t){R92U i=0;while(key[i]&&key[i]==t[i])i++;if(key[i]!=t[i])return t;}
 return fallback;
}
static const char *lang_n195(R92P kernel,const char *prefix,R92U n,const char *suffix,const char *fallback,R92P b){
 char key[48];R92U at=append92(key,0,sizeof(key),prefix,0);at=number92(key,at,sizeof(key),n);append92(key,at,sizeof(key),suffix,0);
 return lang195(kernel,key,fallback,b);
}
/* 只替换 {0} {1}，其余原样（含 [#FFFF09#…] 颜色码）。 */
static R92U fmt195(char *dst,R92U at,R92U size,const char *tpl,R92U a0,R92U a1){
 if(!tpl)return at;
 while(*tpl&&at+1<size){
  if(tpl[0]=='{'&&(tpl[1]=='0'||tpl[1]=='1')&&tpl[2]=='}'){at=number92(dst,at,size,tpl[1]=='0'?a0:a1);tpl+=3;continue;}
  unsigned char c=(unsigned char)*tpl;R92U n=c<128?1:(c&0xe0)==0xc0?2:(c&0xf0)==0xe0?3:(c&0xf8)==0xf0?4:1;
  if(at+n>=size)break;
  for(R92U i=0;i<n&&*tpl;i++)dst[at++]=*tpl++;
 }
 dst[at]=0;return at;
}
static R92U prop195(R92P kernel,const char *name,R92P b){
 return kernel?((R92U (*)(R92P,const char *))(b+0x1ddc9c))(kernel,name):0;
}
/* 反馈2917：国策仅用于征服/王国会战；剧情战役、竞技场和联机不得使用。 */
static int policy_mode195(R92P kernel,R92P b){return prop195(kernel,"BattleMode",b)==2;}
/* 弱国：只在征服模式，(BattleIdent=ConquestId, CountrySettings Id) 命中 265 条生成名单。
 * 引擎自己的 ConquerCountrySettings 查找（claims176 同一入口）若返回行，行 Id 必须一致。 */
R92U policy_weak_now195(R92P kernel,R92P c,R92P b){
 if(prop195(kernel,"BattleMode",b)!=2)return 0;
 R92P cfg=ptr92(c,8);if(!cfg)return 0;
 R92U conquest=prop195(kernel,"BattleIdent",b),country=*(R92U *)cfg,row=0;
 if(!policy_weak_pair195(conquest,country,&row))return 0;
 R92P db=ptr92(kernel,0x168);
 R92P r=db?clean92(((R92P (*)(R92P,R92U,R92U))(b+0x19eb5c))(db,conquest,country)):0;
 if(r&&*(R92U *)r!=row)return 0;
 return 1;
}
/* −25%：本国有将领的主动战法按 §3.2 归入这条国策（领土上的部队 + 领土外的正规部队）。 */
int policy_discount195(R92P c,R92U policy,R92P b){
 R92P end=c+0x50,node=ptr92(c,0x58);R92U guard=0;
 for(;node&&node!=end&&guard++<32768;node=ptr92(node,8)){
  R92P area=ptr92(node,0x10),a=area?ptr92(area,0x128):0;
  if(!a||ptr92(a,0x28)!=c||!ptr92(a,0x30))continue;
  const ActiveDefinition92 *d=definition92(a,b);
  if(d&&policy_for_skill195(d->id)==policy)return 1;
 }
 Receipts92 *s=store92(b);R92U limit=s->live.count;
 for(R92U i=0;i<limit;i++){
  const Receipt92 *r=s->live.rows+i;
  if(r->key.domain!=E92_UNIT_DOMAIN||r->key.field!=2||r->hi!=1)continue;
  R92P a=entities_resolve_unit92(r->key.entity,b);
  if(!a||ptr92(a,0x28)!=c||!ptr92(a,0x30))continue;
  const ActiveDefinition92 *d=definition92(a,b);
  if(d&&policy_for_skill195(d->id)==policy)return 1;
 }
 return 0;
}
static R92U cost_line195(char *dst,R92U at,R92U size,R92P kernel,R92U policy,const R92U cost[3],R92P b){
 if(cost[0]&&cost[1]){
  /* 词序跟方案表：征船令「物资+经济」，因粮于敌「经济+物资」。 */
  if(policy==3)return fmt195(dst,at,size,lang195(kernel,"guoce_cost_supplies_gold","花费[#FFFF09#{0}]物资和[#FFFF09#{1}]经济",b),cost[1],cost[0]);
  return fmt195(dst,at,size,lang195(kernel,"guoce_cost_gold_supplies","花费[#FFFF09#{0}]经济和[#FFFF09#{1}]物资",b),cost[0],cost[1]);
 }
 if(cost[1])return fmt195(dst,at,size,lang195(kernel,"guoce_cost_supplies","花费[#FFFF09#{0}]物资",b),cost[1],0);
 return fmt195(dst,at,size,lang195(kernel,"guoce_cost_gold","花费[#FFFF09#{0}]经济",b),cost[0],0);
}
static R92U left_line195(char *dst,R92U at,R92U size,R92P kernel,R92U phase,R92U left,R92P b){
 if(phase==P195_BONUS)return fmt195(dst,at,size,lang195(kernel,"guoce_buff_left","加成剩余[#FFFF09#{0}]回合",b),left,0);
 if(phase==P195_DEBUFF)return fmt195(dst,at,size,lang195(kernel,"guoce_negative_left","负面状态剩余[#FFFF09#{0}]回合",b),left,0);
 return at;
}
static const char *reason195(R92P kernel,R92U why,R92P b){
 if(why==P195_BUSY||why==P195_CLEARED_TODAY)return lang195(kernel,"guoce_busy","上一道国策的影响还没过去，先等等。",b);
 if(why==P195_SHORT)return lang195(kernel,"guoce_need_resource","资源不足，不能颁布。",b);
 if(why==P195_ACTOR)return lang195(kernel,"guoce_no_actor","场上没有带将领的己方部队，不能颁布。",b);
 if(why==P195_TURN)return lang195(kernel,"guoce_need_turn","非本国回合，不能颁布。",b);
 return status_text92(0);
}
/* 面板可用：玩家国家、本国正常回合、场景可操作、模式允许。 */
static R92P policy_country195(R92P kernel,R92P scene,R92P b){
 if(!policy_mode195(kernel,b))return 0;
 R92P c=roster_country149(kernel,b);
 if(!c||*(unsigned char *)(c+0x138))return 0;
 if(!((int (*)(R92P))(b+0x1e8ae4))(scene))return 0;
 return c;
}
/* 规则按钮/弹窗（界面 2026-11-24 规格）。按模式切换：国策模式显示按钮、标题宽 490、提示行高 52；战法模式隐藏按钮、标题宽 660、提示行高 48。
 * 宽度用原版控件 setWidth（b+0x2e5c90，ui54.c 已在用）。 */
static void width195(R92P form,const char *name,float w,R92P b){
 R92P control=child92(form,name,b);if(control)((void (*)(R92P,float))(b+0x2e5c90))(control,w);
}
/* 高度用原版 setHeight（b+0x2e5cbc，ui54.c/tooltips176.c 已在用，单位与 layout 一致）。 */
static void height195(R92P form,const char *name,float h,R92P b){
 R92P control=child92(form,name,b);if(control)((void (*)(R92P,float))(b+0x2e5cbc))(control,h);
}
static void policy_chrome195(R92P form,R92P kernel,int policy,R92P b){
 if(!form)return;
 show92(form,"btn_guoce_rules195",policy,b);
 width195(form,"lbl_intrinsic_target_title149",policy?490.0f:660.0f,b);
 height195(form,"lbl_intrinsic_target_hint149",policy?52.0f:48.0f,b);  /* 界面复核：国策模式提示行 52，战法模式 48 */
 if(policy)text92(form,"lbl_guoce_rules_btn195",lang195(kernel,"guoce_rules_btn","规则",b),b);
 else{show92(form,"guoce195_rules",0,b);ui92(b)->rulesOpen195=0;}  /* 列表可见性由调用方随后的 page173 / 收起面板决定 */
}
static void rules_open195(R92P kernel,R92P element,R92P scene){
 (void)element;R92P b=ui_base50();ActiveUi92 *u=ui92(b);R92P f=scene?ptr92(scene,0x60):0;
 if(!f||!u->policyMode195||u->pin.scene!=scene)return;
 kernel=ptr92(scene,8);
 text92(f,"guoce195_rules_title",lang195(kernel,"guoce_title","国策",b),b);
 text92(f,"guoce195_rules_text",lang195(kernel,"guoce_rules","颁布国策后，加成持续[#FFFF09#3]个己方回合，颁布当回合计算在内。加成结束后陷入负面状态：普通国家持续[#FFFF09#3]回合，对任意己方部队使用「晋升」战术卡牌，可解除这道国策余下的负面状态；弱国持续[#FFFF09#4]回合，不可净化。同时只能有一道国策在生效。解除的当回合，不能再颁布新的国策。有对应战法的将领在场时，该国策花费降低[#FFFF09#25%]（向下取整）。花费含多种资源的，每种各自按 −25% 向下取整。例如「犒赏三军」花费[#FFFF09#60]经济，折后为[#FFFF09#45]经济。",b),b);
 text92(f,"lbl_guoce_rules_close195",lang195(kernel,"rogue_close","关闭",b),b);
 /* 界面复核：790×440 的弹窗盖不住 720×500 的列表，打开时把列表整个藏起来（翻页状态不动）。 */
 show92(f,"gbox_intrinsic_targets92",0,b);
 show92(f,"guoce195_rules",1,b);u->rulesOpen195=1;
}
/* 关闭规则：关闭按钮、遮罩、返回键都走这里（后两者经 cancel92）。恢复列表可见，页码与列表内容不变。 */
static void rules_close195(R92P kernel,R92P element,R92P scene){
 (void)kernel;(void)element;R92P b=ui_base50();ActiveUi92 *u=ui92(b);R92P f=scene?ptr92(scene,0x60):0;
 if(!f)return;
 show92(f,"guoce195_rules",0,b);
 if(u->rulesOpen195&&u->policyMode195&&u->pin.scene==scene)show92(f,"gbox_intrinsic_targets92",1,b);
 u->rulesOpen195=0;
}
static void policy_list195(R92P kernel,R92P scene,R92P b){
 ActiveUi92 *u=ui92(b);R92P f=ptr92(scene,0x60),c=policy_country195(kernel,scene,b);if(!f||!c)return;
 PolicyState195 st;R92U seq=0;policy_state195(c,&st,&seq,b);
 R92U weak=policy_weak_now195(kernel,c,b),left=0,phase=policy_phase195(&st,seq,&left);
 u->policyMode195=1;u->rosterMode149=0;u->count=0;u->chosen=0;
 if(u->policyPage195>1)u->policyPage195=0;
 show92(f,"gbox_intrinsic92",1,b);show92(f,"btn_intrinsic_commit92",0,b);show92(f,"btn_intrinsic_retarget92",0,b);
 page173(f,2,b);
 text92(f,"lbl_intrinsic_target_title149",lang195(kernel,"guoce_title","国策",b),b);
 /* 标题下提示（660×48，最多两行）：国策模式不显示战法的提示；弱国改显示 guoce_weak_hint。
  * 正在生效的国策和剩余回合显示在它自己那一行里。 */
 text92(f,"lbl_intrinsic_target_hint149",weak?lang195(kernel,"guoce_weak_hint","国小兵寡，国策代价更重，负面状态不可净化。",b):
  lang195(kernel,"guoce_list_hint","花费资源颁布国策，先得加成，后受负面状态。同时只能有一道国策生效。",b),b);
 policy_chrome195(f,kernel,1,b);
 for(R92U i=0;i<6;i++){
  R92U p=u->policyPage195*6+i+1;
  if(p>P195_POLICY_COUNT){show92(f,target_buttons92[i],0,b);continue;}
  char *dst=u->targetText[i];R92U n=sizeof(u->targetText[i]),k=0,cost[3];
  k=append92(dst,k,n,lang_n195(kernel,"guoce_name_p",p,"",policy_name195(p),b),1);
  k=append92(dst,k,n,"\n",0);
  if(phase!=P195_NONE&&st.policy==p)left_line195(dst,k,n,kernel,phase,left,b);
  else{policy_cost195(p,weak,policy_discount195(c,p,b),cost);cost_line195(dst,k,n,kernel,p,cost,b);}
  u->count++;show92(f,target_buttons92[i],1,b);text92(f,target_labels92[i],dst,b);
 }
 show92(f,"btn_intrinsic_prev149",u->policyPage195>0,b);
 show92(f,"btn_intrinsic_next149",(u->policyPage195+1)*6<P195_POLICY_COUNT,b);
}
static int policy_open195(R92P kernel,R92P scene,R92P form,R92P b){
 ActiveUi92 *u=ui92(b);
 if(!form)return 0;
 if(!policy_country195(kernel,scene,b)){
  /* 需求H：国策模式下本国不在自己的回合（phase!=2）时，用原版 notice 页明确提示，不退回「尚未选择部队」。 */
  R92P c=policy_mode195(kernel,b)?roster_country149(kernel,b):0;
  if(!c||*(unsigned char *)(c+0x138)||turns_native92(c,182,0,b)==2)return 0;
  notice173(form,lang195(kernel,"guoce_title","国策",b),lang195(kernel,"guoce_need_turn","非本国回合，不能颁布。",b),b);
  return 1;
 }
 u->pin=(ActivePin92){.scene=scene,.kernel=kernel,.form=form,.opened=1};
 u->policyPage195=0;u->policyChosen195=0;
 policy_list195(kernel,scene,b);return 1;
}
static void policy_button2917(R92P kernel,R92P element,R92P scene){
 (void)element;R92P b=ui_base50();kernel=ptr92(scene,8);
 R92P form=ptr92(scene,0x60);if(!form||!policy_mode195(kernel,b))return;
 ActiveUi92 *u=ui92(b);u->pin=(ActivePin92){.scene=scene,.kernel=kernel,.form=form};
 u->count=u->chosen=u->rosterMode149=u->policyMode195=u->rulesOpen195=0;
 policy_chrome195(form,kernel,0,b);
 show92(form,"btn_intrinsic_retarget92",0,b);show92(form,"btn_intrinsic_roster149",0,b);
 policy_open195(kernel,scene,form,b);
}
static void policy_page195(R92P scene,int delta,R92P b){
 ActiveUi92 *u=ui92(b);if(!scene||u->pin.scene!=scene)return;
 R92U next=delta<0?(u->policyPage195?u->policyPage195-1:0):u->policyPage195+1;
 if(next*6>=P195_POLICY_COUNT)return;
 u->policyPage195=next;policy_list195(ptr92(scene,8),scene,b);
}
static void policy_choose195(R92P scene,R92U index,R92P b){
 ActiveUi92 *u=ui92(b);R92P kernel=ptr92(scene,8),f=ptr92(scene,0x60),c=policy_country195(kernel,scene,b);
 R92U p=u->policyPage195*6+index+1;
 if(!f||u->pin.scene!=scene||u->pin.form!=f||index>=u->count||p>P195_POLICY_COUNT)return;
 page173(f,1,b);show92(f,"btn_intrinsic_retarget92",1,b);show92(f,"btn_intrinsic_roster149",0,b);
 text92(f,"lbl_intrinsic_title92",lang_n195(kernel,"guoce_name_p",p,"",policy_name195(p),b),b);
 if(!c){show92(f,"btn_intrinsic_commit92",0,b);text92(f,"lbl_intrinsic_status92",reason195(kernel,P195_TURN,b),b);return;}
 R92U weak=policy_weak_now195(kernel,c,b);
 text92(f,"lbl_intrinsic_description92",lang_n195(kernel,"guoce_desc_p",p,weak?"_weak":"",policy_name195(p),b),b);
 PolicyState195 st;R92U seq=0;int known=policy_state195(c,&st,&seq,b);
 R92U left=0,phase=policy_phase195(&st,seq,&left),why=known?policy_can_enact195(&st,seq):P195_TURN,cost[3];
 int discount=policy_discount195(c,p,b);policy_cost195(p,weak,discount,cost);
 if(!why)for(R92U i=0;i<3;i++)if(((*(R92U *)(c+0x70+i*4))^0x7ead3u)<cost[i])why=P195_SHORT;
 if(!why&&turns_native92(c,182,0,b)!=2)why=P195_TURN;
 if(!why&&!policy_actor_ready195(c,b))why=P195_ACTOR;
 char *dst=u->selectionText;R92U n=sizeof(u->selectionText),at=0;dst[0]=0;
 if(phase!=P195_NONE&&st.policy==p){
  at=left_line195(dst,at,n,kernel,phase,left,b);
  if(phase==P195_DEBUFF){
   at=append92(dst,at,n,"\n",0);
   append92(dst,at,n,st.weak?lang195(kernel,"guoce_uncleansable","这道命令的负面状态不可净化",b):
    lang195(kernel,"guoce_cleanse_hint","对任意己方部队使用「晋升」战术卡牌，可解除这道国策余下的负面状态。",b),0);
  }
 }else{
  at=cost_line195(dst,at,n,kernel,p,cost,b);
  if(why){at=append92(dst,at,n,"\n",0);append92(dst,at,n,reason195(kernel,why,b),0);}
 }
 text92(f,"lbl_intrinsic_status92",dst,b);
 u->policyChosen195=why?0:p;
 show92(f,"btn_intrinsic_commit92",!why,b);
}
static void policy_commit195(R92P scene,R92P b){
 ActiveUi92 *u=ui92(b);R92P kernel=ptr92(scene,8),f=ptr92(scene,0x60),c=policy_country195(kernel,scene,b);
 R92U p=u->policyChosen195;u->policyChosen195=0;
 if(!f||u->pin.scene!=scene||!p)return;
 show92(f,"btn_intrinsic_commit92",0,b);
 R92U result=c?policy_enact195(c,p,policy_weak_now195(kernel,c,b),policy_discount195(c,p,b),b):P195_TURN;
 char *dst=u->selectionText;dst[0]=0;
 if(result==P195_OK)left_line195(dst,0,sizeof(u->selectionText),kernel,P195_BONUS,P195_BONUS_TURNS_UI,b);
 else append92(dst,0,sizeof(u->selectionText),reason195(kernel,result,b),0);
 text92(f,"lbl_intrinsic_status92",dst,b);
}
#pragma clang section text="" rodata=""
static void target_choose92(R92P kernel,R92P scene,R92U index){
 R92P b=ui_base50();ActiveUi92 *u=ui92(b);
 if(u->policyMode195){policy_choose195(scene,index,b);return;}
 if(u->rosterMode149){roster_choose149(kernel,scene,index,b);return;}
 if(!scene||!u->pin.opened||u->pin.scene!=scene||u->pin.kernel!=kernel||u->pin.form!=ptr92(scene,0x60)||index>=u->count)return;
 R92P a=selected92(kernel,scene,b);int ok=0;
 const ActiveDefinition92 *def=a?definition92(a,b):0;
 if(def&&target_family92(def->family)){
  ActivePin92 current=snapshot92(kernel,scene,a,b);
  ok=same92(&u->pin,&current)&&active_status92(a,b)==1&&
   (def->family==10?harbor_target92(a,u->targets+index,b):
    morale_same92(u->targets+index,b)&&target_ready92(a,u->targets[index].army,b));
 }
 page173(u->pin.form,1,b);
 show92(u->pin.form,"btn_intrinsic_commit92",ok,b);
 if(!ok){u->pin.opened=0;text92(u->pin.form,"lbl_intrinsic_status92","目标状态已变化，未扣费。请重新选择战法。",b);return;}
 u->chosen=index+1;char *dst=u->selectionText;R92U size=sizeof(u->selectionText),at=0;
 if(def->family==10){
  at=append92(dst,at,size,"已选择：",0);at=append92(dst,at,size,u->targetText[index],1);
  append92(dst,at,size,"。\n确认后支付12文化，获得8经济，结束本回合行动。",0);
  text92(u->pin.form,"lbl_intrinsic_status92",dst,b);return;
 }
 at=append92(dst,at,size,"已选择：",0);at=append92(dst,at,size,target_name92(u->targets+index,b),1);
 at=append92(dst,at,size,"，恢复至多",0);at=number92(dst,at,size,def->gain);at=append92(dst,at,size,"士气。\n",0);
 at=append92(dst,at,size,"确认后",0);at=phrase_pay92(dst,at,size,def);
 append92(dst,at,size,def->actionMode==3?"，本回合不能主动攻击，保留移动。":"，结束该部队行动。",0);
 text92(u->pin.form,"lbl_intrinsic_status92",dst,b);
}
#define TARGET92(N) static void target##N##92(R92P k,R92P e,R92P s){(void)e;target_choose92(k,s,N);}
TARGET92(0) TARGET92(1) TARGET92(2) TARGET92(3) TARGET92(4) TARGET92(5)
static void cancel92(R92P kernel,R92P element,R92P scene){
 (void)kernel;(void)element;R92P b=ui_base50();ActiveUi92 *u=ui92(b);
 if(scene&&u->pin.scene==scene&&u->rulesOpen195&&u->policyMode195){rules_close195(kernel,0,scene);return;}  /* 规则弹窗开着：遮罩/返回只关弹窗 */
 if(scene&&u->pin.scene==scene){show92(ptr92(scene,0x60),"gbox_intrinsic92",0,b);u->pin.opened=0;u->rosterMode149=0;u->policyMode195=0;policy_chrome195(ptr92(scene,0x60),0,0,b);}
}
static void open92(R92P kernel,R92P element,R92P scene){
 (void)element;R92P b=ui_base50();kernel=ptr92(scene,8);
 R92P a=viewed148(kernel,scene,b),form=scene?ptr92(scene,0x60):0;
 if(!form)return;
 page173(form,1,b);show92(form,"btn_intrinsic_retarget92",0,b);
 ActiveUi92 *u=ui92(b);u->pin=(ActivePin92){.scene=scene,.kernel=kernel,.form=form};u->count=u->chosen=0;u->rosterMode149=0;u->policyMode195=0;
 policy_chrome195(form,0,0,b);
 show92(form,"btn_intrinsic_roster149",1,b);
 const ActiveDefinition92 *def=a?definition92(a,b):0;
 int status=!a?33:!ptr92(a,0x30)?34:!def?2:permission148(a,scene,b);
 if(status==33||status==34||status==2){
  /* 战法入口不再根据当前选择悄悄切到国策。 */
  notice173(form,status==33?"尚未选择部队":status==34?"尚未任命将领":"被动技能自动生效",status_text92(status),b);
  return;
 }
 if(status==1){active_freeze_origin92(a,b);status=active_status92(a,b);}
 text92(form,"lbl_intrinsic_title92",def?def->name:"将领战法",b);
 text92(form,"lbl_intrinsic_description92",def?def->description:"主动战法由将领发动。选中部队后，这里会列出效果、消耗和使用条件；满足条件即可确认发动。普通技能与被动效果无需在这里操作。",b);
 if(status==1&&def){ready_text92(u->selectionText,sizeof(u->selectionText),def);text92(form,"lbl_intrinsic_status92",u->selectionText,b);}
 else text92(form,"lbl_intrinsic_status92",status_text92(status),b);
 if(status==1)u->pin=snapshot92(kernel,scene,a,b);
 show92(form,"btn_intrinsic_commit92",status==1,b);
 show92(form,"gbox_intrinsic92",1,b);
 if(status==1&&def&&target_family92(def->family)){
  show92(form,"btn_intrinsic_retarget92",1,b);targets_open92(u,b);
 }
}
static void commit92(R92P kernel,R92P element,R92P scene){
 (void)element;R92P b=ui_base50();ActiveUi92 *u=ui92(b);
 if(u->policyMode195){if(scene&&u->pin.scene==scene&&u->pin.form==ptr92(scene,0x60))policy_commit195(scene,b);return;}
 if(!scene||u->pin.scene!=scene||u->pin.kernel!=kernel||u->pin.form!=ptr92(scene,0x60)||!u->pin.opened)return;
 R92P a=selected92(kernel,scene,b);int ok=0;
 if(a&&definition92(a,b)){
  ActivePin92 current=snapshot92(kernel,scene,a,b);
  if(same92(&u->pin,&current)){
   const ActiveDefinition92 *d=definition92(a,b);
   u->pin.opened=0; /* Close before callbacks; reentry cannot consume twice. */
   if(d->family==10){
    if(u->chosen&&u->chosen<=u->count&&harbor_target92(a,u->targets+u->chosen-1,b))
     ok=active_commit_target92(a,u->targets[u->chosen-1].tile+1,b);
   }else if(target_family92(d->family)){
    if(u->chosen&&u->chosen<=u->count&&morale_same92(u->targets+u->chosen-1,b))
     ok=active_commit_target92(a,u->targets[u->chosen-1].army,b);
   }else ok=active_commit92(a,b);
  }
 }
 u->pin.opened=0;show92(u->pin.form,"btn_intrinsic_commit92",0,b);
 show92(u->pin.form,"gbox_intrinsic_targets92",0,b);show92(u->pin.form,"btn_intrinsic_retarget92",0,b);
 const ActiveDefinition92 *def=a?definition92(a,b):0;
 const char *result="状态已变化，未扣费。请关闭后重新选择。";
 if(ok&&def){success_text92(u->selectionText,sizeof(u->selectionText),def);result=u->selectionText;}
 text92(u->pin.form,"lbl_intrinsic_status92",result,b);
}
void active_bind92(R92P scene,R92P b){
 if(!scene)return;
 extern void dispatch_bind162(R92P,R92P);
 dispatch_bind162(scene,b);
 extern void drawer_bind2925(R92P,R92P);
 drawer_bind2925(scene,b);
 void (*bind)(R92P,int,const char *,void (*)(R92P,R92P,R92P))=(void *)(b+0x1e5ba0);
 bind(scene,0,"btn_intrinsic_open92",open92);
 bind(scene,0,"btn_policy_open2917",policy_button2917);
 bind(scene,0,"btn_intrinsic_cancel92",cancel92);
 bind(scene,0,"btn_intrinsic_notice_close173",cancel92);
 bind(scene,0,"btn_intrinsic_mask92",cancel92);
 bind(scene,0,"btn_intrinsic_commit92",commit92);
 bind(scene,0,"btn_intrinsic_target0_92",target092);
 bind(scene,0,"btn_intrinsic_target1_92",target192);
 bind(scene,0,"btn_intrinsic_target2_92",target292);
 bind(scene,0,"btn_intrinsic_target3_92",target392);
 bind(scene,0,"btn_intrinsic_target4_92",target492);
 bind(scene,0,"btn_intrinsic_target5_92",target592);
 bind(scene,0,"btn_intrinsic_target_cancel92",cancel92);
 bind(scene,0,"btn_intrinsic_retarget92",open92);
 bind(scene,0,"btn_intrinsic_roster149",roster_open149);
 bind(scene,0,"btn_intrinsic_prev149",roster_prev149);
 bind(scene,0,"btn_intrinsic_next149",roster_next149);
 bind(scene,0,"btn_guoce_rules195",rules_open195);
 bind(scene,0,"btn_guoce_rules_close195",rules_close195);
 active_clear92(b);
 show92(ptr92(scene,0x60),"btn_policy_open2917",policy_mode195(ptr92(scene,8),b),b);
 /* r95: a scene re-init never leaves a stale panel on screen. */
 show92(ptr92(scene,0x60),"gbox_intrinsic92",0,b);
 policy_chrome195(ptr92(scene,0x60),0,0,b);  /* 需求H：重进场景也回到战法态（按钮隐藏、660/48、弹窗收起） */
}
/* r95: Android back closes the open intrinsic panel first. */
int active_back95(R92P scene,R92P kernel,R92P b){
 extern int drawer_back2925(R92P,R92P);
 if(drawer_back2925(scene,b))return 1;
 ActiveUi92 *u=ui92(b);
 if(u->pin.scene!=scene||u->pin.kernel!=kernel||!u->pin.form||ptr92(scene,0x60)!=u->pin.form)return 0;
 R92P box=child92(u->pin.form,"gbox_intrinsic92",b);
 if(!box||!*(unsigned char *)(box+0x154))return 0;
 cancel92(kernel,0,scene);return 1;
}
