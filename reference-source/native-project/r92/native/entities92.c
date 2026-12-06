/* Real General-object allocation, joined to the world receipt allocator and
 * to original per-unit archive records. Origin is deliberately UNKNOWN (0)
 * until a verified recruitment/clone/summon adapter identifies it; consumers
 * must not infer "not summoned" from an unknown provenance. */
#include "entities92.h"
#include "raven_flow141.h"
#include "active92.h"
#include "progression104.h"
#include "harbor_events136.h"
typedef struct {R92U fault,loadErrors,mask,reserved;R92P army;Identity92 staged;R92P referenceArmy,referenceValidated;R92U referenceLo;} EntityRuntime92;
static EntityRuntime92 *runtime92(R92P b){return (void *)(b+JL_ENTITIES92);}
static Receipts92 *store92(R92P b){return (void *)(b+JL_RECEIPTS92);}
static const ReceiptBank92 *bank92(R92P b){Receipts92 *s=store92(b);return s->loading?&s->pending:&s->live;}
static R92P clean92(R92P a){return a&0x00fffffffffffffful;}
static R92P pointer92(R92P a,R92U off){return clean92(*(R92P *)(a+off));}
static const Receipt92 *row92(const ReceiptBank92 *bank,R92U domain,R92U entity,R92U field){
 return receipts_lookup92(bank,(ReceiptKey92){domain,entity,0,field});
}
static int put92(Receipts92 *s,R92U domain,R92U entity,R92U field,R92U lo,R92U hi){
 return receipts_command92(s,domain,162,field)==1&&receipts_command92(s,entity,163,0)==1&&receipts_command92(s,lo,166,hi)==1;
}
static const Receipt92 *reference_row92(const ReceiptBank92 *bank,const GeneralReference92 *ref){
 return receipts_lookup92(bank,(ReceiptKey92){E92_REFERENCE_DOMAIN,ref->lo,ref->hi,2});
}
static int reference_put92(Receipts92 *s,const GeneralReference92 *ref,R92U uid){
 return receipts_command92(s,E92_REFERENCE_DOMAIN,162,2)==1&&
  receipts_command92(s,ref->lo,163,ref->hi)==1&&receipts_command92(s,uid,166,0)==1&&
  put92(s,E92_REVERSE_DOMAIN,uid,2,ref->lo,ref->hi)&&
  (row92(&s->live,E92_REFERENCE_DOMAIN,0,1)||put92(s,E92_REFERENCE_DOMAIN,0,1,E92_ABI,0));
}
static R92P army92(R92P army){
 army=clean92(army);return army>=65536&&!(army&7)&&pointer92(army,8)?army:0;
}
static R92P general92(R92P army){
 army=army92(army);if(!army)return 0;
 R92P g=pointer92(army,0x30);if(!g||pointer92(g,0xd0)!=army||!pointer92(g,0x78))return 0;
 return g;
}
/* Scenario officers can point at the headquarters GeneralManager without
 * belonging to its owned roster. Only an actual member can acquire a new
 * cross-world key from the primary and backup HQ checkpoint. Preserve keys
 * already confirmed by the existing persistence or import paths. */
static int headquarters_member92(R92P g,R92P b){
 if(!g)return 0;
 R92P manager=pointer92(g,0xc8);if(!manager)return 0;
 if(manager<65536||(manager&7))return -1;
 if(identity_reference_ready92(g,b))return 1;
 R92P first=pointer92(manager,0x10),last=pointer92(manager,0x18),capacity=pointer92(manager,0x20);
 if((first|last|capacity)&7 || last<first || capacity<last ||
    (first&&first<65536) || (!first&&capacity) || (last-first)/sizeof(R92P)>I92_SLOTS)return -1;
 for(R92P p=first;p<last;p+=sizeof(R92P))if(pointer92(p,0)==g)return 1;
 return 0;
}
static int matches92(const ReceiptBank92 *bank,const Identity92 *id,R92U domain){
 if(!identity_valid92(id)||id->entity>bank->nextEntity)return 0;
 const Receipt92 *run=row92(bank,E92_DOMAIN,0,1),*entity=row92(bank,domain,id->entity,2);
 return run&&entity&&run->lo==id->runLo&&run->hi==id->runHi&&entity->lo==id->origin&&entity->hi==id->flags;
}
const Receipt92 *entities_unit_scan_run92(R92P b){
 Receipts92 *s=store92(b);
 if(s->loading||runtime92(b)->fault)return 0;
 return row92(&s->live,E92_DOMAIN,0,1);
}
/* The caller is already visiting the canonical row in the committed bank,
 * in its original order. Keep the exact identity index and fault checks.
 * No live pointers or ownership observations survive the synchronous scan. */
R92P entities_resolve_live_unit_row92(const Receipt92 *run,const Receipt92 *unit,R92P b){
 if(!run||!unit||store92(b)->loading||runtime92(b)->fault)return 0;
 if(unit->key.domain!=E92_UNIT_DOMAIN||unit->key.subject||unit->key.field!=2)return 0;
 Identity92 id={I92_SCHEMA,run->lo,run->hi,unit->key.entity,unit->lo,unit->hi};
 return identity_resolve92(&id,b);
}
R92P entities_resolve_unit92(R92U unit,R92P b){
 Receipts92 *s=store92(b);if(s->loading||runtime92(b)->fault)return 0;
 const Receipt92 *run=row92(&s->live,E92_DOMAIN,0,1),*entity=row92(&s->live,E92_UNIT_DOMAIN,unit,2);
 if(!unit||!run||!entity)return 0;
 Identity92 id={I92_SCHEMA,run->lo,run->hi,unit,entity->lo,entity->hi};
 return identity_resolve92(&id,b);
}
__attribute__((used)) int entities_valid_bank92(const ReceiptBank92 *bank){
 if(!bank||bank->count>R92_CAPACITY)return 0;
 if(progression_bank104(bank)<0)return 0;
 const Receipt92 *run=row92(bank,E92_DOMAIN,0,1),*units=row92(bank,E92_UNIT_DOMAIN,0,1),*refs=row92(bank,E92_REFERENCE_DOMAIN,0,1);
 R92U count=0;
 for(R92U i=0;i<bank->count;i++){
  const Receipt92 *r=bank->rows+i;R92U domain=r->key.domain;
  if(domain==E92_REFERENCE_DOMAIN||domain==E92_REVERSE_DOMAIN){
   count++;if(!run||!refs||refs->lo!=E92_ABI||refs->hi)return 0;
   if(domain==E92_REFERENCE_DOMAIN&&!r->key.entity){
    if(r!=refs||r->key.subject||r->key.field!=1)return 0;
   }else if(domain==E92_REFERENCE_DOMAIN){
    if(r->key.field!=2||!r->key.subject||r->key.entity>R92_MAX||r->key.subject>R92_MAX||r->hi||!r->lo||r->lo>bank->nextEntity)return 0;
    const Receipt92 *reverse=row92(bank,E92_REVERSE_DOMAIN,r->lo,2);
    if(!row92(bank,E92_DOMAIN,r->lo,2)||!reverse||reverse->lo!=r->key.entity||reverse->hi!=r->key.subject)return 0;
   }else{
    if(!r->key.entity||r->key.entity>bank->nextEntity||r->key.subject||r->key.field!=2||!r->lo||!r->hi||r->lo>R92_MAX||r->hi>R92_MAX)return 0;
    GeneralReference92 ref={r->lo,r->hi};const Receipt92 *forward=reference_row92(bank,&ref);
    if(!forward||forward->lo!=r->key.entity||forward->hi)return 0;
   }
   continue;
  }
  if(domain!=E92_DOMAIN&&domain!=E92_UNIT_DOMAIN)continue;
  count++;
  if(r->key.subject)return 0;
  if(domain==E92_UNIT_DOMAIN&&!units)return 0;
  if(!r->key.entity){
   if(r->key.field!=1)return 0;
   if(domain==E92_DOMAIN){if(!r->lo||!r->hi||r->lo>R92_MAX||r->hi>R92_MAX)return 0;}
   else if(r->lo!=E92_VERSION||r->hi)return 0;
  }
  else{
   if(r->key.field!=2||r->key.entity>bank->nextEntity||!r->lo||r->lo>r->key.entity||r->hi>7||(r->hi&&!(r->hi&1)))return 0;
   const Receipt92 *root=row92(bank,domain,r->lo,2);
   if(!root||root->lo!=r->lo||(!(r->hi&6)&&r->lo!=r->key.entity))return 0;
   if(row92(bank,domain==E92_DOMAIN?E92_UNIT_DOMAIN:E92_DOMAIN,r->key.entity,2))return 0;
  }
 }
 return !count||run!=0;
}
static int lookup92(R92P army,int create,Identity92 *out,R92P b,R92U domain,R92U birthFlags){
 Receipts92 *s=store92(b);R92P g=domain==E92_DOMAIN?general92(army):army92(army);
 if(!g||runtime92(b)->fault||identity_status92(g,b)==2)return 0;
 Identity92 old;int have=identity_get92(g,&old,b);
 const ReceiptBank92 *bank=bank92(b);
 GeneralReference92 ref={0,0};int managed=domain==E92_DOMAIN?headquarters_member92(g,b):0;
 if(managed<0)return 0;
 if(managed){
  if(create&&!s->loading&&!s->activeToken){if(!identity_reference_prepare92(g,&ref,b))return 0;}
  else if(!identity_reference_ready92(g,b)||!identity_reference_get92(g,&ref,b)){
   /* Read-only inspection of a legacy in-world association is harmless;
    * minting/mapping one still requires the durable HQ preflight. */
   if(!create&&have&&matches92(bank,&old,domain)){*out=old;return 1;}
   return 0;
  }
  const Receipt92 *mapped=reference_row92(bank,&ref);
  if(mapped){
   const Receipt92 *run=row92(bank,E92_DOMAIN,0,1),*entity=row92(bank,E92_DOMAIN,mapped->lo,2);
   const Receipt92 *reverse=row92(bank,E92_REVERSE_DOMAIN,mapped->lo,2);
   if(!run||!entity||!reverse||mapped->hi||reverse->lo!=ref.lo||reverse->hi!=ref.hi)return 0;
   Identity92 id={I92_SCHEMA,run->lo,run->hi,mapped->lo,entity->lo,entity->hi};
   if(!matches92(bank,&id,domain)||(birthFlags&&id.flags!=birthFlags))return 0;
   if(have&&old.runLo==id.runLo&&old.runHi==id.runHi&&old.entity==id.entity&&old.origin==id.origin&&old.flags==id.flags){*out=old;return 1;}
   if(s->loading)return 0;
   if(have)identity_detach92(g,b);
   if(!identity_bind92(g,&id,b)){
    identity_detach92(g,b);if(have)identity_bind92(g,&old,b);return 0;
   }
   *out=id;return 1;
  }
 }
 int current=have&&matches92(bank,&old,domain);
 if(current){
  if(birthFlags&&old.flags!=birthFlags)return 0;
  if(managed&&row92(bank,E92_REVERSE_DOMAIN,old.entity,2))return 0;
  if(!managed||!create){*out=old;return 1;}
 }
 if(!create||s->loading||s->activeToken)return 0;
 if(receipts_command92(s,R92_VERSION,160,0)!=R92_VERSION)return 0;
 const Receipt92 *run=row92(&s->live,E92_DOMAIN,0,1);R92U nonce[2];
 if(run){
  nonce[0]=run->lo;nonce[1]=run->hi;
  /* A known current-run General cannot acquire a fresh ID if its receipt
   * was lost, even if the old entity is no longer attached to a unit. */
  if(have&&!current&&!managed&&old.runLo==nonce[0]&&old.runHi==nonce[1])return 0;
 }else if(!identity_random92(nonce))return 0;
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 R92U uid=current?old.entity:receipts_command92(s,token,170,0);
 Identity92 id=current?old:(Identity92){I92_SCHEMA,nonce[0],nonce[1],uid,uid,birthFlags};
 int staged=uid&&(run||put92(s,E92_DOMAIN,0,1,nonce[0],nonce[1]));
 if(staged&&domain==E92_UNIT_DOMAIN&&!row92(&s->live,domain,0,1))
  staged=put92(s,domain,0,1,E92_VERSION,0);
 staged=staged&&(current||put92(s,domain,uid,2,uid,birthFlags));
 if(staged&&managed)staged=reference_put92(s,&ref,uid);
 if(!staged){receipts_command92(s,token,169,0);return 0;}
 if(have)identity_detach92(g,b);
 int bound=identity_bind92(g,&id,b);
 int committed=bound&&receipts_command92(s,token,168,0)==1;
 if(!committed){
  receipts_command92(s,token,169,0);identity_detach92(g,b);
  if(have)identity_bind92(g,&old,b);
  return 0;
 }
 *out=id;return 1;
}
void entities_clear92(R92P b){
 EntityRuntime92 *r=runtime92(b);r->fault=r->mask=r->reserved=0;r->army=0;
 r->referenceArmy=0;r->referenceLo=r->referenceValidated=0;
 r->loadErrors=identity_errors92(b);
}
int entities_save_allowed92(R92P b){return !runtime92(b)->fault&&!runtime92(b)->mask&&!runtime92(b)->referenceArmy&&entities_valid_bank92(&store92(b)->live);}
int entities_begin_load92(R92P b){
 if(!entities_valid_bank92(&store92(b)->pending))return 0;
 entities_clear92(b);return 1;
}
/* R177 read-only detail for the load log: runtime flags and new identity errors. */
R92U entities_load_detail92(R92P b){
 EntityRuntime92 *r=runtime92(b);R92U e=identity_errors92(b)-r->loadErrors;if(e>0xffffffu)e=0xffffffu;
 return (r->fault?1u:0u)|(r->mask?2u:0u)|(r->referenceArmy?4u:0u)|e<<8;
}
int entities_load_ok92(R92P b){
 EntityRuntime92 *r=runtime92(b);
 return !r->fault&&!r->mask&&!r->referenceArmy&&r->loadErrors==identity_errors92(b);
}
/* Called only after CEntityCountry's original army factory BL at 0x2031d4.
 * Its normal path is mode 0; modes 1/2 restore reserve/template records and
 * must not be reclassified as fresh recruits. Other engine/script factories
 * retain UNKNOWN provenance until their own source adapters are verified. */
int entities_recruit92(R92P army,R92P country,R92U mode,R92P b){
 if(mode||!army||store92(b)->loading)return 0;
 army=army92(army);country=clean92(country);
 if(!army||!country||pointer92(army,0x28)!=country)return 0;
 Identity92 id;
 int ok=lookup92(army,1,&id,b,E92_UNIT_DOMAIN,1);
 if(!ok)runtime92(b)->fault=1;
 if(ok){active_freeze_origin92(army,b);harbor_freeze_origin136(army,b);}
 return ok;
}
/* The stock world reader has a second, independent birth path at 1b0264..
 * 1b0334. It constructs authored deployment records without calling the
 * country recruitment factory. Mode bit 0 selects the compact 0x114-country
 * scenario format (1af6f4..1af70c); ordinary saved worlds use 0x1c4 records.
 * Classify these births only after the complete scenario load has succeeded
 * and its receipt bank is published. Restored worlds never enter this path. */
extern void crownless_trace161(unsigned,unsigned,unsigned);
static int birth_fail138(R92U step,R92U detail){crownless_trace161(16,40+step,detail);return 0;}
int entities_stage_birth138(R92P world,R92U mode,R92P b){
 if(!(mode&1))return 1;
 Receipts92 *s=store92(b);
 if(s->loading||s->activeToken||runtime92(b)->fault||!world)return birth_fail138(1,(s->loading?1u:0u)|(s->activeToken?2u:0u)|(runtime92(b)->fault?4u:0u));
 R92P manager=pointer92(world,0x290);if(!manager)return birth_fail138(2,0);
 R92P first=pointer92(manager,0x28),last=pointer92(manager,0x30);
 if(!first||last<first||(last-first)%8||last-first>1024*8)return birth_fail138(3,(R92U)((last-first)/8));
 for(R92P p=first;p<last;p+=8){
  R92P country=pointer92(p,0);if(!country)continue;
  R92P end=country+0x50,node=pointer92(country,0x58),prior=end,count=*(R92P *)(country+0x60);
  if(count>1048576)return birth_fail138(4,(R92U)((p-first)/8));
  for(R92P i=0;i<count;i++){
   if(!node||node==end||pointer92(node,0)!=prior)return birth_fail138(5,(R92U)((p-first)/8));
   R92P area=pointer92(node,0x10),a=area?pointer92(area,0x128):0;
   if(a&&pointer92(a,0x28)==country&&pointer92(a,0xd0)==area&&pointer92(a,8)){
    if(!entities_recruit92(a,country,0,b))return birth_fail138(6,(R92U)((p-first)/8)|(R92U)(i>0xffff?0xffff:i)<<16);
   }
   prior=node;node=pointer92(node,8);
  }
  if(node!=end||pointer92(end,0)!=prior)return birth_fail138(7,(R92U)((p-first)/8));
 }
 if(!raven_flow_birth141(world,b))return birth_fail138(8,0);
 return 1;
}
/* The original WU21 reinforcement command creates a fresh Army at the checked
 * 0x56801c0 BL, with its live source area in x20 and owner in x21. This labels
 * only the unit lineage; it does not invent a General recruitment reference.
 * Failed factories do nothing, and existing unknown units are never relabeled. */
int entities_summon92(R92P army,R92P source,R92P country,R92P b){
 if(!army||store92(b)->loading)return 0;
 army=army92(army);source=army92(source);country=clean92(country);
 if(!army||!source||army==source||!country||pointer92(army,0x28)!=country||
    pointer92(source,0x28)!=country)return 0;
 R92P area=pointer92(army,0xd0),from=pointer92(source,0xd0);
 if(!area||!from||area==from||pointer92(area,0x128)!=army||pointer92(from,0x128)!=source)return 0;
 Receipts92 *s=store92(b);Identity92 parent,old;
 if(!lookup92(source,1,&parent,b,E92_UNIT_DOMAIN,0))goto fail;
 R92U flags=3u|(parent.flags&4u);
 if(identity_get92(army,&old,b)){
  if(matches92(&s->live,&old,E92_UNIT_DOMAIN)&&old.origin==parent.origin&&old.flags==flags)return 1;
  goto fail;
 }
 if(identity_status92(army,b))goto fail;
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)goto fail;
 R92U uid=receipts_command92(s,token,170,0);
 Identity92 id={I92_SCHEMA,parent.runLo,parent.runHi,uid,parent.origin,flags};
 if(!uid||!put92(s,E92_UNIT_DOMAIN,uid,2,id.origin,id.flags)||!identity_bind92(army,&id,b)){
  receipts_command92(s,token,169,0);goto fail;
 }
 if(receipts_command92(s,token,168,0)!=1){
  receipts_command92(s,token,169,0);identity_detach92(army,b);goto fail;
 }
 return 1;
fail:
 runtime92(b)->fault=1;return 0;
}
int entities_native92(R92P army,R92U op,R92U value,R92P b){
 EntityRuntime92 *r=runtime92(b);Receipts92 *s=store92(b);
 R92U domain=E92_DOMAIN;
 if(op==194)return value?0:E92_ABI;
 if(op==195)return value?0:(row92(bank92(b),E92_DOMAIN,0,1)!=0);
 if(op==196){if(army!=1||value)return 0;r->fault=1;return 1;}
 if(op==220)return value?0:(row92(bank92(b),E92_UNIT_DOMAIN,0,1)!=0);
 if(op==226)return value?0:(row92(bank92(b),E92_REFERENCE_DOMAIN,0,1)!=0);
 if(op>=221&&op<=225){
  R92P g=general92(army);
  int managed=headquarters_member92(g,b);
  if(op==223)return !value&&managed!=0;
  GeneralReference92 ref;
  int valid=managed>0&&identity_reference_ready92(g,b)&&identity_reference_get92(g,&ref,b);
  if(op==221||op==222)return !value&&valid?(int)(op==221?ref.lo:ref.hi):0;
  if(!s->loading||r->fault)return 0;
  if(op==224){
   if(!valid||r->mask||r->referenceArmy||!value||value>R92_MAX){r->fault=1;return 0;}
   r->referenceArmy=clean92(army);r->referenceLo=value;r->referenceValidated=0;return 1;
  }
  valid=valid&&r->referenceArmy==clean92(army)&&r->referenceLo==ref.lo&&value==ref.hi;
  r->referenceArmy=0;r->referenceLo=0;r->referenceValidated=valid?clean92(army):0;
  if(!valid)r->fault=1;
  return valid;
 }
 if(op>=210&&op<=217){domain=E92_UNIT_DOMAIN;op-=24;}
 if(op>=191&&op<=193){
  if(!s->loading||r->fault)return 0;
  if(op==191){
   R92P object=domain==E92_DOMAIN?general92(army):army92(army);
   if(r->mask||r->referenceArmy||value!=I92_SCHEMA||!object){r->fault=1;return 0;}
   r->reserved=domain;
   r->army=clean92(army);r->staged=(Identity92){I92_SCHEMA,0,0,0,0,0};r->mask=1;return 1;
  }
  if(op==192){
   if(r->reserved!=domain||!r->mask||army<1||army>5||value>R92_MAX||(r->mask&(1u<<army))){r->fault=1;return 0;}
   ((R92U *)&r->staged)[army]=value;r->mask|=1u<<army;return 1;
  }
  R92P g=domain==E92_DOMAIN?general92(army):army92(army);
  int valid=!value&&g&&r->reserved==domain&&r->army==clean92(army)&&r->mask==63&&matches92(&s->pending,&r->staged,domain);
  int referenceBound=0;
  int managed=valid&&domain==E92_DOMAIN?headquarters_member92(g,b):0;
  if(managed<0)valid=0;
  if(valid&&managed){
   GeneralReference92 ref;
   if(identity_reference_ready92(g,b)&&identity_reference_get92(g,&ref,b)){
    const Receipt92 *mapped=reference_row92(&s->pending,&ref);
    referenceBound=mapped&&mapped->lo==r->staged.entity&&!mapped->hi&&r->referenceValidated==clean92(army);
    if(row92(&s->pending,E92_REFERENCE_DOMAIN,0,1)&&!referenceBound)valid=0;
   }else if(row92(&s->pending,E92_REFERENCE_DOMAIN,0,1))valid=0;
  }
  if(valid){
   Identity92 old;int have=identity_get92(g,&old,b);
   int previousRun=have&&(old.runLo!=r->staged.runLo||old.runHi!=r->staged.runHi||(referenceBound&&old.entity!=r->staged.entity));
   if(previousRun)identity_detach92(g,b);
   valid=identity_bind92(g,&r->staged,b);
   if(!valid&&previousRun){identity_detach92(g,b);identity_bind92(g,&old,b);}
  }
  r->mask=0;r->army=0;
  if(domain==E92_DOMAIN)r->referenceValidated=0;
  if(!valid)r->fault=1;
  return valid;
 }
 if(op<186||op>190||(op!=186&&value)||(op==186&&value>1))return 0;
 Identity92 id;if(!lookup92(army,op==186&&value,&id,b,domain,0))return 0;
 if(op==186)return (int)id.entity;
 if(op==187)return (int)id.runLo;
 if(op==188)return (int)id.runHi;
 if(op==189)return (int)id.origin;
 return (int)id.flags;
}
