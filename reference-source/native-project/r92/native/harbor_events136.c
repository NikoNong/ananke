/* Immediate world observations for the existing 113xxx harbor rule. In
 * particular, enemy entry followed by exit cannot be hidden by a snapshot
 * at the next turn. These callbacks never invoke a Lua mutation while an
 * original movement/owner store is in progress. */
#include "harbor_events136.h"
#include "entities92.h"
#include "battle72.h"
#include "history92.h"
extern unsigned crownless_observed_definition136(R92P cfg,R92P base);
static R92P clean136(R92P p){return p&0x00fffffffffffffful;}
static R92P ptr136(R92P p,R92U off){return clean136(*(R92P *)(p+off));}
static Receipts92 *store136(R92P b){return (void *)(b+JL_RECEIPTS92);}
static const Receipt92 *row136(const ReceiptBank92 *s,R92U d,R92U e){
 return receipts_lookup92(s,(ReceiptKey92){d,e,0,1});
}
static int put136(Receipts92 *s,R92U d,R92U e,R92U lo,R92U hi){
 return receipts_command92(s,d,162,1)==1&&receipts_command92(s,e,163,0)==1&&
        receipts_command92(s,lo,166,hi)==1;
}
int harbor_observing136(R92P b){
 Receipts92 *s=store136(b);if(s->loading)return 0;
 const Receipt92 *r=row136(&s->live,H136_OBSERVATION,0);
 return r&&r->lo==1&&!r->hi;
}
int harbor_gap136(R92U reason,R92P b){
 Receipts92 *s=store136(b);if(s->loading||!reason||reason>16)return 0;
 /* This single preallocated record is a monotonic fault latch. Unlike a
  * gameplay transaction, losing an observation MUST survive abort/reload.
  * It cannot allocate or invalidate hash slots. A concurrent transaction is
  * rejected by the normal revision/error checks, and can then abort normally.
  * Original saves remain available once that transaction has unwound. */
 Receipt92 *r=(Receipt92 *)row136(&s->live,H136_OBSERVATION,0);
 if(!r||r->lo<1||r->lo>2)return 0;
 if(r->lo==2)return 1;
 r->lo=2;r->hi=reason;
 if(s->live.revision<R92_MAX)s->live.revision++;
 if(s->activeToken)s->error=1;
 return 1;
}
int harbor_valid_bank136(const ReceiptBank92 *bank){
 if(!bank||bank->count>R92_CAPACITY)return 0;
 for(R92U i=0;i<bank->count;i++){
  const Receipt92 *r=bank->rows+i;
  if(r->key.domain==H136_OBSERVATION){
   if(r->key.entity||r->key.subject||r->key.field!=1||
      !((r->lo==1&&!r->hi)||(r->lo==2&&r->hi>=1&&r->hi<=16)))return 0;
  }else if(r->key.domain==H136_ORIGIN){
   if(!r->key.entity||r->key.subject||r->key.field!=1||!r->lo||r->lo>1048576||r->hi!=10137||
      !receipts_lookup92(bank,(ReceiptKey92){E92_DOMAIN,r->key.entity,0,2}))return 0;
  }else if(r->key.domain==H136_SHIP||r->key.domain==H136_PORT){
   if(!r->key.entity||r->key.subject||r->key.field!=1||!r->lo||r->hi)return 0;
   if(r->key.domain==H136_SHIP&&
      !receipts_lookup92(bank,(ReceiptKey92){E92_DOMAIN,r->key.entity,0,2}))return 0;
  }
 }
 return 1;
}
static R92U character136(R92P a,R92P b){
 Identity92 unit,id;Receipts92 *s=store136(b);
 if(!a||!identity_get92(a,&unit,b))return 0;
 const Receipt92 *run=row136(&s->live,E92_DOMAIN,0);
 const Receipt92 *u=receipts_lookup92(&s->live,(ReceiptKey92){E92_UNIT_DOMAIN,unit.entity,0,2});
 if(!run||!u||unit.runLo!=run->lo||unit.runHi!=run->hi||u->lo!=unit.origin||u->hi!=unit.flags)return 0;
 R92P g=ptr136(a,0x30);
 if(!g||ptr136(g,0xd0)!=a||!identity_get92(g,&id,b))return 0;
 const Receipt92 *r=receipts_lookup92(&s->live,(ReceiptKey92){E92_DOMAIN,id.entity,0,2});
 return r&&id.runLo==run->lo&&id.runHi==run->hi&&r->lo==id.origin&&r->hi==id.flags?id.entity:0;
}
R92U harbor_origin136(R92P a,R92P b){
 a=clean136(a);R92U actor=character136(a,b);if(!actor)return 0;
 const Receipt92 *r=row136(&store136(b)->live,H136_ORIGIN,actor);
 return r&&r->hi==10137?r->lo:0;
}
int harbor_freeze_origin136(R92P a,R92P b){
 a=clean136(a);Receipts92 *s=store136(b);
 if(s->loading||s->activeToken||a<65536||(a&7))return 0;
 R92P g=ptr136(a,0x30);
 if(!g||ptr136(g,0xd0)!=a||crownless_observed_definition136(ptr136(g,0x78),b)!=10137)return 0;
 /* Proven regular deployment only. Never infer an imported/summoned unit's
  * origin from its current owner. A first observation after a transfer is
  * unknown unless this character already has its frozen record. */
 if(entities_native92(a,214,0,b)!=1)return 0;
 R92U actor=entities_native92(a,186,0,b);
 if(actor&&row136(&s->live,H136_ORIGIN,actor))return 1;
 if(history_native92(a,259,0,b)!=1)return 0;
 R92P c=ptr136(a,0x28);if(!c||*(R92U *)c>=1048576)return 0;
 if(!actor)actor=entities_native92(a,186,1,b);if(!actor)return 0;
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 if(put136(s,H136_ORIGIN,actor,*(R92U *)c+1,10137)&&receipts_command92(s,token,168,0)==1)return 1;
 receipts_command92(s,token,169,0);return 0;
}
static int bump136(R92U domain,R92U entity,R92P b){
 Receipts92 *s=store136(b);if(!harbor_observing136(b))return 0;
 const Receipt92 *r=row136(&s->live,domain,entity);if(!r)return 1;
 R92U prior=r->lo;
 if(!entity||!prior||prior>=R92_MAX||r->hi||s->activeToken)goto gap;
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)goto gap;
 if(put136(s,domain,entity,prior+1,0)&&receipts_command92(s,token,168,0)==1)return 1;
 receipts_command92(s,token,169,0);
gap:
 harbor_gap136(1,b);return 0;
}
int harbor_stage_source136(Receipts92 *s,R92U character){
 const Receipt92 *o=row136(&s->live,H136_OBSERVATION,0);
 if(!o||o->lo!=1||o->hi)return 1;
 const Receipt92 *r=row136(&s->live,H136_SHIP,character);if(!r)return 1;
 return r->lo&&r->lo<R92_MAX&&!r->hi&&put136(s,H136_SHIP,character,r->lo+1,0);
}
void harbor_source136(R92P a,R92P b){
 if(!harbor_observing136(b))return;
 R92U id=character136(clean136(a),b);if(id)bump136(H136_SHIP,id,b);
}
static int touches136(R92P port,R92P area){
 if(!area)return 0;
 if(port==area)return 1;
 for(R92U i=0;i<6;i++)if(ptr136(port,0x20+8*i)==area)return 1;
 return 0;
}
static void rings136(R92P a,R92P nextArea,R92P nextOwner,int pendingAlive,R92P b){
 if(!harbor_observing136(b)||!a||(!pendingAlive&&*(int *)(a+0x44)<=0))return;
 R92P area=ptr136(a,0xd0),map=area?ptr136(area,0x1d0):0;
 if(!map&&nextArea)map=ptr136(nextArea,0x1d0);
 if(!map)return;
 Receipts92 *s=store136(b);R92U count=s->live.count;
 for(R92U i=0;i<count;i++){
  const Receipt92 *r=s->live.rows+i;
  if(r->key.domain!=H136_PORT||r->key.subject||r->key.field!=1||!r->lo)continue;
  R92U tile=r->key.entity;
  if(!tile){harbor_gap136(2,b);return;}
  R92P port=((R92P (*)(R92P,int))(b+0x1b9948))(map,(int)tile-1);
  if(!port){harbor_gap136(2,b);return;}
  if(!touches136(port,area)&&!touches136(port,nextArea))continue;
  /* Building-body armies never occupy Area.army. Even when a placement is
   * between backlink stores, the body's explicit Building.army is decisive. */
  R92P building=area?ptr136(area,0xe8):0;
  if(building&&ptr136(building,0xd8)==a)continue;
  R92P owner=ptr136(port,0x120),old=ptr136(a,0x28);
  R92P countries[2]={old,nextOwner};int hostile=0;
  for(R92U j=0;j<2&&!hostile;j++){
   R92P c=countries[j];if(!c||c==owner||(j&&c==old))continue;
   if(!owner){harbor_gap136(3,b);return;}
   B72P args[2]={owner,c};int ok=0;
   long relation=battle_readonly105("EW6_CrownlessRelation136",args,2,&ok,b);
   if(!ok||relation<0||relation>2){harbor_gap136(3,b);return;}
   hostile=relation==2;
  }
  if(hostile&&!bump136(H136_PORT,tile,b))return;
 }
}
void harbor_move136(R92P a,R92P next,R92P b){
 a=clean136(a);next=clean136(next);
 if(!harbor_observing136(b)||!a||ptr136(a,0xd0)==next)return;
 harbor_source136(a,b);rings136(a,next,0,0,b);
}
void harbor_owner136(R92P a,R92P next,R92P b){
 a=clean136(a);next=clean136(next);
 if(!harbor_observing136(b)||!a||ptr136(a,0x28)==next)return;
 harbor_source136(a,b);rings136(a,0,next,0,b);
}
void harbor_health136(R92P a,R92U previous,R92U next,R92P b){
 if((!previous||previous>=2147483648u)&&next&&next<2147483648u)
  rings136(clean136(a),0,0,1,b);
}
void harbor_port136(R92P area,R92P b){
 area=clean136(area);if(!harbor_observing136(b)||!area)return;
 R92U tile=*(R92U *)(area+8);if(tile>=R92_MAX)return;
 if(row136(&store136(b)->live,H136_PORT,tile+1))bump136(H136_PORT,tile+1,b);
}
/* A published diplomacy change can make a stationary unit hostile. Scan the
 * complete rings of tracked ports immediately, before peace can hide it.
 * Scratch states used for previews/AI have different addresses and do not
 * participate. Publication hooks run after each complete original mutation. */
extern void rep_published(R92P state,R92P b);
void harbor_diplomacy136(R92P state,R92P b){
 rep_published(state,b);
 if(clean136(state)!=b+0x39ffa50||!harbor_observing136(b))return;
 R92P kernel=ptr136(b,0x94edc0);
 R92P map=kernel?((R92P (*)(R92P,const char *))(b+0x1dd674))(kernel,"Map"):0;
 if(!map){harbor_gap136(2,b);return;}
 Receipts92 *s=store136(b);R92U count=s->live.count;
 for(R92U i=0;i<count;i++){
  const Receipt92 *r=s->live.rows+i;
  if(r->key.domain!=H136_PORT||!r->key.entity)continue;
  R92U tile=r->key.entity;
  R92P port=((R92P (*)(R92P,int))(b+0x1b9948))(map,(int)tile-1);
  if(!port){harbor_gap136(2,b);return;}
  R92P owner=ptr136(port,0x120);int hostile=0;
  for(R92U j=0;j<7&&!hostile;j++){
   R92P area=j?ptr136(port,0x20+8*(j-1)):port;
   R92P army=area?ptr136(area,0x128):0;if(!army||*(int *)(army+0x44)<=0)continue;
   R92P body=ptr136(area,0xe8);
   if(body&&ptr136(body,0xd8)==army)continue;
   R92P country=ptr136(army,0x28);if(country&&country==owner)continue;
   B72P args[2]={owner,country};int ok=0;
   long relation=battle_readonly105("EW6_CrownlessRelation136",args,2,&ok,b);
   if(!ok||relation<0||relation>2){harbor_gap136(3,b);return;}
   hostile=relation==2;
  }
  if(hostile&&!bump136(H136_PORT,tile,b))return;
 }
}
/* Lua's generic numeric writes bypass the original Army setter. Recognize a
 * port body by comparing it with tracked, engine-resolved Building.army
 * pointers; never treat an arbitrary Lua object as an Army. */
static R92P body_port136(R92P a,R92P b){
 if(!harbor_observing136(b)||!a)return 0;
 const ReceiptBank92 *s=&store136(b)->live;int tracked=0;
 for(R92U i=0;i<s->count;i++)if(s->rows[i].key.domain==H136_PORT){tracked=1;break;}
 if(!tracked)return 0;
 R92P kernel=ptr136(b,0x94edc0);if(!kernel)return 0;
 R92P map=((R92P (*)(R92P,const char *))(b+0x1dd674))(kernel,"Map");if(!map)return 0;
 for(R92U i=0;i<s->count;i++){
  const Receipt92 *r=s->rows+i;if(r->key.domain!=H136_PORT||!r->key.entity)continue;
  R92P area=((R92P (*)(R92P,int))(b+0x1b9948))(map,(int)r->key.entity-1);
  R92P building=area?ptr136(area,0xe8):0;
  if(building&&ptr136(building,0xd8)==a)return area;
 }
 return 0;
}
static int health_target136(R92P a,R92P b){
 if(!a||!harbor_observing136(b))return 0;
 R92U actor=character136(a,b);
 if(actor&&row136(&store136(b)->live,H136_SHIP,actor))return 1;
 const ReceiptBank92 *s=&store136(b)->live;
 R92P kernel=ptr136(b,0x94edc0);
 R92P map=kernel?((R92P (*)(R92P,const char *))(b+0x1dd674))(kernel,"Map"):0;
 if(!map)return 0;
 for(R92U i=0;i<s->count;i++){
  const Receipt92 *r=s->rows+i;if(r->key.domain!=H136_PORT)continue;
  R92P port=((R92P (*)(R92P,int))(b+0x1b9948))(map,(int)r->key.entity-1);
  if(!port)continue;
  R92P building=ptr136(port,0xe8);if(building&&ptr136(building,0xd8)==a)return 1;
  for(R92U j=0;j<7;j++){
   R92P area=j?ptr136(port,0x20+8*(j-1)):port;
   if(area&&ptr136(area,0x128)==a)return 1;
  }
 }
 return 0;
}
static int threatened136(R92P port,R92P b){
 if(!port)return -1;
 R92P owner=ptr136(port,0x120);if(!owner)return -1;
 for(R92U j=0;j<7;j++){
  R92P area=j?ptr136(port,0x20+8*(j-1)):port;
  R92P army=area?ptr136(area,0x128):0;
  if(!army||*(int *)(army+0x44)<=0)continue;
  R92P building=ptr136(area,0xe8);
  if(building&&ptr136(building,0xd8)==army)continue;
  R92P country=ptr136(army,0x28);if(country==owner)continue;
  B72P args[2]={owner,country};int ok=0;
  long relation=battle_readonly105("EW6_CrownlessRelation136",args,2,&ok,b);
  if(!ok||relation<0||relation>2)return -1;
  if(relation==2)return 1;
 }
 return 0;
}
int harbor_eligible136(R92P a,R92U portId,R92P b){
 a=clean136(a);R92U actor=character136(a,b);
 if(!actor||!portId||portId>R92_MAX||!harbor_origin136(a,b))return 0;
 R92P general=ptr136(a,0x30);
 if(crownless_observed_definition136(ptr136(general,0x78),b)!=10137||
    entities_native92(a,214,0,b)!=1||ptr136(a,0x20)||*(int *)(a+0x44)<=0)return 0;
 R92P info=ptr136(a,8),area=ptr136(a,0xd0),country=ptr136(a,0x28);
 if(!info||!area||!country||ptr136(area,0x128)!=a||*(unsigned char *)(area+0x6c)!=1||
    ((int (*)(R92P))(b+0x6f006a4))(info)!=4)return 0;
 R92P map=ptr136(area,0x1d0);if(!map)return 0;
 R92P port=((R92P (*)(R92P,int))(b+0x1b9948))(map,(int)portId-1);
 if(!port||port==area||ptr136(port,0x1d0)!=map||ptr136(port,0x120)!=country)return 0;
 int adjacent=0;for(R92U j=0;j<6;j++)if(ptr136(area,0x20+8*j)==port)adjacent=1;
 if(!adjacent)return 0;
 R92P building=ptr136(port,0xe8),cfg=building?ptr136(building,8):0;
 R92P body=building?ptr136(building,0xd8):0;
 if(!cfg||*(R92U *)(cfg+4)!=3||!body||*(int *)(body+0x44)<=0)return 0;
 int threat=threatened136(port,b);
 if(threat<0)harbor_gap136(3,b);
 return threat==0;
}
static int write136(Receipts92 *s,R92U domain,R92U entity,R92U subject,R92U field,R92U lo,R92U hi){
 return receipts_command92(s,domain,162,field)==1&&receipts_command92(s,entity,163,subject)==1&&
        receipts_command92(s,lo,166,hi)==1;
}
static int capture136(R92P a,R92U port,R92U owner,R92U serial,R92P b){
 if(!harbor_eligible136(a,port,b))return harbor_observing136(b);
 Receipts92 *s=store136(b);R92U actor=character136(a,b),origin=harbor_origin136(a,b);
 R92U unit=entities_native92(a,210,0,b),tile=*(R92U *)(ptr136(a,0xd0)+8)+1;
 if(!actor||!origin||!unit||!tile||tile>R92_MAX)return 0;
 const Receipt92 *ship=row136(&s->live,H136_SHIP,actor),*harbor=row136(&s->live,H136_PORT,port);
 R92U sv=ship?ship->lo:1,pv=harbor?harbor->lo:1;
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 R92U f=1+4*(serial%2);
 int ok=(ship||put136(s,H136_SHIP,actor,sv,0))&&(harbor||put136(s,H136_PORT,port,pv,0))&&
  write136(s,113004,actor,port,f,serial,owner)&&
  write136(s,113004,actor,port,f+1,origin,unit)&&
  write136(s,113004,actor,port,f+2,sv,pv)&&
  write136(s,113004,actor,port,f+3,tile,0);
 if(ok&&receipts_command92(s,token,168,0)==1)return 1;
 receipts_command92(s,token,169,0);return 0;
}
/* Regular units cannot satisfy the harbor rule until a participating
 * character has an origin record. Check the current bank each slot; this
 * sees newly recruited and transferred holders without a persistent cache. */
static int harbor_has_origin136(const ReceiptBank92 *bank){
 for(R92U i=0;i<bank->count;i++){
  const Receipt92 *r=bank->rows+i;
  if(r->key.domain==H136_ORIGIN&&r->key.subject==0&&r->key.field==1&&r->key.entity&&r->lo&&r->hi==10137)return 1;
 }
 return 0;
}
void harbor_normal_slot136(R92P country,R92P b){
 Receipts92 *s=store136(b);country=clean136(country);
 if(s->loading||!country||*(R92U *)country>=1048576)return;
 R92U owner=*(R92U *)country+1;
 const Receipt92 *prior=row136(&s->live,113001,owner);
 int ok=0;long ready=battle_lua92("EW6_CrownlessHarborReady136",0,0,&ok,b);
 if((!ok||ready!=1)&&!prior)return;
 R92U serial=prior?prior->lo:0;
 if(s->activeToken||serial>=R92_MAX){harbor_gap136(4,b);return;}
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token){harbor_gap136(4,b);return;}
 int staged=(row136(&s->live,H136_OBSERVATION,0)||put136(s,H136_OBSERVATION,0,1,0))&&
            put136(s,113001,owner,serial+1,0);
 if(!staged||receipts_command92(s,token,168,0)!=1){
  receipts_command92(s,token,169,0);harbor_gap136(4,b);return;
 }
 /* Even a missing Lua feed cannot extend an existing frozen-owner lock. */
 if(!ok||ready!=1){harbor_gap136(6,b);return;}
 if(!harbor_observing136(b)||!harbor_has_origin136(&s->live))return;
 const Receipt92 *unitRun=entities_unit_scan_run92(b);
 R92U count=s->live.count;
 for(R92U i=0;i<count;i++){
  const Receipt92 *r=s->live.rows+i;
  if(r->key.domain!=E92_UNIT_DOMAIN||r->key.field!=2||r->hi!=1)continue;
  R92P a=entities_resolve_live_unit_row92(unitRun,r,b);
  if(!a||ptr136(a,0x28)!=country||!harbor_origin136(a,b))continue;
  R92P area=ptr136(a,0xd0);if(!area)continue;
  for(R92U j=0;j<6;j++){
   R92P port=ptr136(area,0x20+j*8);if(!port)continue;
   R92U tile=*(R92U *)(port+8)+1;
   if(!capture136(a,tile,owner,serial+1,b)){harbor_gap136(1,b);return;}
  }
 }
}
/* Country.command (0x154) is installed before dispatch and cleared only after
 * ActionFinish. Fight.pendingAnimation (0x149) covers the deferred native
 * resolution. Lua's staged counter/after-hit queue is checked independently.
 * This is a readiness query; it never drains or cancels an upstream command. */
int harbor_queues136(R92P b){
 if(store136(b)->loading||!battle_idle72(b))return 0;
 R92P kernel=ptr136(b,0x94edc0);if(!kernel)return 0;
 R92P (*object)(R92P,const char *)=(void *)(b+0x1dd674);
 R92P manager=object(kernel,"Country"),fight=object(kernel,"Fight");
 if(!manager||!fight||*(unsigned char *)(fight+0x149))return 0;
 R92P first=ptr136(manager,0x28),last=ptr136(manager,0x30);
 if(!first||last<=first||last-first>8192||(last-first)%8)return 0;
 for(R92P p=first;p<last;p+=8){
  R92P c=ptr136(p,0);if(!c||*(R92U *)(c+0x154))return 0;
 }
 B72P args[2]={0,0};int ok=0;
 return battle_readonly105("EW6_CrownlessQueueSettled136",args,2,&ok,b)==1&&ok;
}
int harbor_native136(R92P army,R92U op,R92U value,R92P b){
 if(op==273)return !army&&!value?13601:0;
 if(op==274){if(value)return 0;harbor_source136(army,b);return harbor_observing136(b);}
 if(op==275)return !army&&!value?harbor_observing136(b):0;
 if(op==276)return !army?harbor_gap136(value,b):0;
 if(op==277){
  if(value||!harbor_observing136(b))return 0;
  R92U id=character136(clean136(army),b);
  return id&&row136(&store136(b)->live,H136_SHIP,id)?1:0;
 }
 if(op==278)return !value&&body_port136(clean136(army),b)?1:0;
 if(op==279){
  if(value)return 0;
  harbor_source136(army,b);
  R92P area=body_port136(clean136(army),b);if(area)harbor_port136(area,b);
  return harbor_observing136(b);
 }
 if(op==280)return !army&&!value?harbor_queues136(b):0;
 if(op==281)return harbor_eligible136(army,value,b);
 if(op==282)return !value?(int)harbor_origin136(army,b):0;
 if(op==283){
  if(army||!value||value>R92_MAX)return -1;
  R92P kernel=ptr136(b,0x94edc0);
  R92P map=kernel?((R92P (*)(R92P,const char *))(b+0x1dd674))(kernel,"Map"):0;
  R92P port=map?((R92P (*)(R92P,int))(b+0x1b9948))(map,(int)value-1):0;
  int result=threatened136(port,b);if(result<0)harbor_gap136(3,b);return result;
 }
 if(op==285)return !army&&!value?13603:0;
 if(op==286)return !value&&health_target136(clean136(army),b)?1:0;
 if(op==287){
  army=clean136(army);if(!health_target136(army,b))return 0;
  harbor_health136(army,value,*(R92U *)(army+0x44),b);return harbor_observing136(b);
 }
 return 0;
}
