/* Persistent General identity association. Allocation and unit-origin
 * discovery are separate adapters; this module never invents an identity
 * from a template ID or refreshes a consumed ability budget. */
#include "identity92.h"
#include "native_layout72.h"
#include "progression104.h"
#include "progression_data104.h"
#define P104_INVALID 32u
#define I92_MAGIC 0x32444943u
#define I92_REGISTRY_VERSION 9208u
#define REF_STATUS92 3u
#define REF_DURABLE92 4u
#define REF_PRIMARY92 8u
#define REF_BACKUP92 16u
#define I92_INDEX_SLOTS 32768u
#define I92_DELETED 0xffffffffu
typedef struct {R92P general;Identity92 id;R92U status,reserved;GeneralReference92 reference;} IdentityEntry92;
typedef struct {
 R92U magic,version,errors,reserved;
 IdentityEntry92 entries[I92_SLOTS];R92U ids[I92_INDEX_SLOTS];
 R92U checkpoints[I92_SLOTS];R92P hqFrame;
 R92U epoch,phase,ioStage,ioMask,checkpointFault;
} IdentityStore92;
_Static_assert(sizeof(IdentityStore92)<=0x100000,"identity registry segment");
static R92P clean92(R92P p){return p&0x00fffffffffffffful;}
static R92P pointer92(R92P a,R92U off){return clean92(*(R92P *)(a+off));}
__attribute__((used)) int identity_valid92(const Identity92 *id){
 return id&&id->schema==I92_SCHEMA&&id->runLo&&id->runLo<=R92_MAX&&
  id->runHi&&id->runHi<=R92_MAX&&id->entity&&id->entity<=R92_MAX&&
  id->origin&&id->origin<=id->entity&&id->flags<=7&&(!id->flags||(id->flags&1));
}
static int equal92(const Identity92 *a,const Identity92 *b){
 return a->schema==b->schema&&a->runLo==b->runLo&&a->runHi==b->runHi&&
  a->entity==b->entity&&a->origin==b->origin&&a->flags==b->flags;
}
/* Android arm64 nonblocking getrandom. Saved references never use a live
 * address, template ID, game RNG or time as an entropy fallback. */
int identity_random92(R92U out[2]){
#if defined(__aarch64__)
 for(R92U attempt=0;attempt<2;attempt++){
  register R92P a0 __asm__("x0")=(R92P)out;
  register R92P a1 __asm__("x1")=8;
  register R92P a2 __asm__("x2")=1;
  register R92P nr __asm__("x8")=278;
  __asm__ volatile("svc #0" : "+r"(a0) : "r"(a1),"r"(a2),"r"(nr) : "memory","cc");
  if(a0!=8)return 0;
  out[0]&=0x7fffffffu;out[1]&=0x7fffffffu;
  if(out[0]&&out[0]<=R92_MAX&&out[1]&&out[1]<=R92_MAX)return 1;
 }
#else
 (void)out;
#endif
 return 0;
}
static int reference_valid92(const GeneralReference92 *ref){
 return ref&&ref->lo&&ref->lo<=R92_MAX&&ref->hi&&ref->hi<=R92_MAX;
}
static int reference_equal92(const GeneralReference92 *a,const GeneralReference92 *b){return a->lo==b->lo&&a->hi==b->hi;}
__attribute__((used)) int identity_reference_decode92(R92P proto,GeneralReference92 *out){
 proto=clean92(proto);if(!proto||!out)return 2;
 R92P vec=pointer92(proto,8);if(!vec)return 0;
 R92P first=pointer92(vec,0),last=pointer92(vec,8),cap=pointer92(vec,16);
 if(!first)return last||cap?2:0;
 if((first&7)||last<first||cap<last||(last-first)%16||last-first>1048576)return 2;
 R92U mask=0,values[3]={0};
 for(R92P p=first;p<last;p+=16){
  R92U tag=*(R92U *)p,number=tag&0x1fffffffu;
  if(number<I92_REFERENCE_FIELD||number>=I92_REFERENCE_FIELD+3)continue;
  R92U field=number-I92_REFERENCE_FIELD;R92P value=*(R92P *)(p+8);
  if((tag>>29)||value>R92_MAX||(mask&(1u<<field)))return 2;
  values[field]=(R92U)value;mask|=1u<<field;
 }
 if(!mask)return 0;
 GeneralReference92 ref={values[1],values[2]};
 if(mask!=7||values[0]!=I92_REFERENCE_SCHEMA||!reference_valid92(&ref))return 2;
 *out=ref;return 1;
}
__attribute__((used)) int identity_reference_encode92(R92P proto,const GeneralReference92 *ref,R92P b){
 if(!reference_valid92(ref)||!proto)return 0;
 GeneralReference92 old;int status=identity_reference_decode92(proto,&old);
 if(status)return status==1&&reference_equal92(&old,ref);
 void (*add)(R92P,int,R92P)=(void *)(b+0x66aa84);
 add(clean92(proto)+8,I92_REFERENCE_FIELD,I92_REFERENCE_SCHEMA);
 add(clean92(proto)+8,I92_REFERENCE_FIELD+1,ref->lo);
 add(clean92(proto)+8,I92_REFERENCE_FIELD+2,ref->hi);
 return 1;
}
/* GeneralArgs +8 is its inline protobuf UnknownFieldSet. Each entry is
 * {number:29,type:3,pad:32,value:64}. The original parser/serializer owns it.
 * 0=absent, 1=complete valid identity, 2=invalid/ambiguous extension. */
__attribute__((used)) int identity_decode92(R92P proto,Identity92 *out){
 proto=clean92(proto);if(!proto||!out)return 2;
 R92P vec=pointer92(proto,8);if(!vec)return 0;
 R92P first=pointer92(vec,0),last=pointer92(vec,8),cap=pointer92(vec,16);
 if(!first)return last||cap?2:0;
 if((first&7)||last<first||cap<last||(last-first)%16||last-first>1048576)return 2;
 R92U mask=0,values[6]={0};
 for(R92P p=first;p<last;p+=16){
  R92U tag=*(R92U *)p,number=tag&0x1fffffffu;
  if(number<I92_FIRST_FIELD||number>=I92_FIRST_FIELD+6)continue;
  R92U field=number-I92_FIRST_FIELD;R92P value=*(R92P *)(p+8);
  if((tag>>29)||value>R92_MAX||(mask&(1u<<field)))return 2;
  values[field]=(R92U)value;mask|=1u<<field;
 }
 if(!mask)return 0;
 Identity92 id={values[0],values[1],values[2],values[3],values[4],values[5]};
 if(mask!=63||!identity_valid92(&id))return 2;
 *out=id;return 1;
}
__attribute__((used)) int identity_encode92(R92P proto,const Identity92 *id,R92P b){
 if(!identity_valid92(id)||!proto)return 0;
 Identity92 existing;int status=identity_decode92(proto,&existing);
 if(status)return status==1&&equal92(id,&existing);
 /* No deletion or replacement of any pre-existing unknown field. */
 const R92U values[6]={id->schema,id->runLo,id->runHi,id->entity,id->origin,id->flags};
 void (*add)(R92P,int,R92P)=(void *)(b+0x66aa84);
 for(R92U i=0;i<6;i++)add(clean92(proto)+8,I92_FIRST_FIELD+i,values[i]);
 return 1;
}
static IdentityStore92 *state92(R92P b){
 IdentityStore92 *s=(void *)(b+JL_IDENTITY92);
 if(s->magic!=I92_MAGIC||s->version!=I92_REGISTRY_VERSION){
  s->magic=I92_MAGIC;s->version=I92_REGISTRY_VERSION;s->errors=s->reserved=0;
  for(R92U i=0;i<I92_SLOTS;i++){s->entries[i].general=0;s->checkpoints[i]=0;}
  for(R92U i=0;i<I92_INDEX_SLOTS;i++)s->ids[i]=0;
  s->hqFrame=0;s->epoch=s->phase=s->ioStage=s->ioMask=s->checkpointFault=0;
 }
 return s;
}
#define GEAR_FIELD107 5350030u
/* Two existing basic slots per actual HQ record. The item IDs travel with that record. */
_Static_assert(I92_SLOTS*2*sizeof(R92U)<=JL_GEAR_VIEW107-JL_GEAR_LOCKS107,"equipment lock memory");
static R92U *gear_locks92(IdentityStore92 *s,IdentityEntry92 *entry){
 return (R92U *)((R92P)s-JL_IDENTITY92+JL_GEAR_LOCKS107)+2*(entry-s->entries);
}
static IdentityEntry92 *slot92(IdentityStore92 *s,R92P general,int create){
 general=clean92(general);if(general<65536||(general&7))return 0;
 R92P h=general>>3;h^=h>>17;h*=0x9e3779b1u;h^=h>>23;
 R92U start=(R92U)h&(I92_SLOTS-1);IdentityEntry92 *empty=0;
 for(R92U i=0;i<I92_SLOTS;i++){
  IdentityEntry92 *e=s->entries+((start+i)&(I92_SLOTS-1));
  if(e->general==general)return e;
  if(e->general==1&&!empty)empty=e;
  if(!e->general){if(!empty)empty=e;break;}
 }
 if(!create||!empty)return 0;
 empty->general=general;empty->status=empty->reserved=0;
 R92U *locks=gear_locks92(s,empty);locks[0]=locks[1]=0;
 s->checkpoints[empty-s->entries]=0;
 empty->reference=(GeneralReference92){0,0};return empty;
}
static int gear_decode92(R92P proto,R92U ids[2]){
 ids[0]=ids[1]=0;
 proto=clean92(proto);if(proto<65536||(proto&7))return 0;
 R92P v=pointer92(proto,8);if(!v)return 1;
 R92P first=pointer92(v,0),end=pointer92(v,8),cap=pointer92(v,16);
 if((!first&&(end||cap))||(first&7)||end<first||cap<end||(end-first)%16||end-first>1048576)return 0;
 for(R92P p=first;p<end;p+=16){
  R92U tag=*(R92U *)p,slot=(tag&0x1fffffffu)-GEAR_FIELD107;
  if(slot>=2)continue;
  R92P value=*(R92P *)(p+8);
  if((tag>>29)||ids[slot]||!value||value>=0xffffffffu)return 0;
  ids[slot]=(R92U)value;
 }
 return 1;
}
R92U equipment_lock_get107(R92P general,unsigned slot,R92P b){
 if(slot<1||slot>2)return 0xffffffffu;
 IdentityStore92 *s=state92(b);IdentityEntry92 *e=slot92(s,general,0);
 return e?gear_locks92(s,e)[slot-1]:0;
}
int equipment_lock_set107(R92P general,unsigned slot,R92U item,R92P b){
 if(slot<1||slot>2||item==0xffffffffu)return 0;
 IdentityStore92 *s=state92(b);IdentityEntry92 *e=slot92(s,general,item!=0);
 if(!e)return !item;
 R92U *locks=gear_locks92(s,e);
 if(locks[0]==0xffffffffu||locks[1]==0xffffffffu)return 0;
 locks[slot-1]=item;return 1;
}
static void gear_load92(R92P general,R92P proto,R92P b){
 R92U ids[2];int valid=gear_decode92(proto,ids);
 IdentityStore92 *s=state92(b);IdentityEntry92 *e=slot92(s,general,!valid||ids[0]||ids[1]);
 if(e){R92U *locks=gear_locks92(s,e);locks[0]=valid?ids[0]:0xffffffffu;locks[1]=valid?ids[1]:0xffffffffu;}
}
static int gear_save92(IdentityStore92 *s,IdentityEntry92 *e,R92P proto,R92P b){
 R92U existing[2];
 if(!gear_decode92(proto,existing))return 0;
 if(!e)return !existing[0]&&!existing[1];
 R92U *locks=gear_locks92(s,e);
 void (*add)(R92P,int,R92P)=(void *)(b+0x66aa84);
 if(locks[0]==0xffffffffu||locks[1]==0xffffffffu){
  if(!existing[0]&&!existing[1])add(clean92(proto)+8,GEAR_FIELD107,0xffffffffu);
  return 0;
 }
 for(unsigned i=0;i<2;i++)if(existing[i]&&existing[i]!=locks[i])return 0;
 for(unsigned i=0;i<2;i++)if(locks[i]&&!existing[i])add(clean92(proto)+8,GEAR_FIELD107+i,locks[i]);
 return 1;
}
/* An exact reverse index avoids scanning every live army/General for each
 * first allocation. Hash collisions are resolved by the full saved key. */
static R92U id_slot92(IdentityStore92 *s,const Identity92 *id){
 R92U h=id->runLo*0x9e3779b1u;h=(h^id->runHi)*0x85ebca6bu;h=(h^id->entity)*0xc2b2ae35u;
 h^=h>>16;R92U first=I92_INDEX_SLOTS,start=h&(I92_INDEX_SLOTS-1);
 for(R92U i=0;i<I92_INDEX_SLOTS;i++){
  R92U at=(start+i)&(I92_INDEX_SLOTS-1),value=s->ids[at];
  if(!value)return first==I92_INDEX_SLOTS?at:first;
  if(value==I92_DELETED){if(first==I92_INDEX_SLOTS)first=at;continue;}
  if(value>I92_SLOTS)return I92_INDEX_SLOTS;
  IdentityEntry92 *e=s->entries+value-1;
  if(e->general>1&&e->status==1&&e->id.runLo==id->runLo&&e->id.runHi==id->runHi&&e->id.entity==id->entity)return at;
 }
 return first;
}
__attribute__((used)) int identity_bind92(R92P general,const Identity92 *id,R92P b){
 if(!identity_valid92(id))return 0;
 IdentityStore92 *s=state92(b);IdentityEntry92 *entry=slot92(s,general,1);if(!entry)return 0;
 if(entry->status)return entry->status==1&&equal92(&entry->id,id);
 R92U at=id_slot92(s,id);if(at==I92_INDEX_SLOTS)return 0;
 if(s->ids[at]&&s->ids[at]!=I92_DELETED){entry->status=2;s->errors++;return 0;}
 entry->id=*id;entry->status=1;s->ids[at]=(R92U)(entry-s->entries)+1;return 1;
}
__attribute__((used)) int identity_get92(R92P general,Identity92 *out,R92P b){
 IdentityEntry92 *e=slot92(state92(b),general,0);if(!e||!out||e->status!=1)return 0;
 *out=e->id;return 1;
}
/* Resolve only an exact, already registered identity. Old world nonces,
 * detached objects and conflicting provenance never resolve to an address. */
R92P identity_resolve92(const Identity92 *id,R92P b){
 if(!identity_valid92(id))return 0;
 IdentityStore92 *s=state92(b);R92U at=id_slot92(s,id);
 if(at==I92_INDEX_SLOTS||!s->ids[at]||s->ids[at]>I92_SLOTS)return 0;
 IdentityEntry92 *e=s->entries+s->ids[at]-1;
 return e->general>1&&e->status==1&&equal92(&e->id,id)?e->general:0;
}
__attribute__((used)) int identity_reference_get92(R92P general,GeneralReference92 *out,R92P b){
 IdentityEntry92 *e=slot92(state92(b),general,0);
 if(!e||!out||(e->reserved&REF_STATUS92)!=1)return 0;
 *out=e->reference;return 1;
}
__attribute__((used)) int identity_reference_bind92(R92P general,const GeneralReference92 *ref,R92P b){
 if(!reference_valid92(ref))return 0;
 IdentityEntry92 *e=slot92(state92(b),general,1);if(!e)return 0;
 if(e->reserved&REF_STATUS92)return (e->reserved&REF_STATUS92)==1&&reference_equal92(&e->reference,ref);
 e->reference=*ref;e->reserved=(e->reserved&~REF_STATUS92)|1;return 1;
}
__attribute__((used)) int identity_reference_create92(R92P general,GeneralReference92 *out,R92P b){
 if(!out)return 0;
 IdentityStore92 *s=state92(b);IdentityEntry92 *e=slot92(s,general,1);if(!e)return 0;
 if(e->reserved&REF_STATUS92){if((e->reserved&REF_STATUS92)!=1)return 0;*out=e->reference;return 1;}
 for(R92U attempt=0;attempt<4;attempt++){
  R92U words[2];if(!identity_random92(words))return 0;
  GeneralReference92 ref={words[0],words[1]};int seen=0;
  for(R92U i=0;i<I92_SLOTS;i++){
   IdentityEntry92 *old=s->entries+i;
   if(old->general>1&&(old->reserved&REF_STATUS92)==1&&reference_equal92(&ref,&old->reference)){seen=1;break;}
  }
  if(seen)continue;
  e->reference=ref;e->reserved=(e->reserved&~REF_STATUS92)|1;*out=ref;return 1;
 }
 return 0;
}
__attribute__((used)) int identity_reference_ready92(R92P general,R92P b){
 IdentityEntry92 *e=slot92(state92(b),general,0);
 return e&&(e->reserved&(REF_STATUS92|REF_DURABLE92))==(1|REF_DURABLE92);
}
/* A first battle use may precede autosave. Checkpoint the original HQ once
 * before issuing its reference as a persistent character key. This uses the
 * General's real manager/kernel; it does not infer ownership from its ID. */
int identity_reference_prepare92(R92P general,GeneralReference92 *out,R92P b){
 general=clean92(general);
 if(!out||general<65536||(general&7))return 0;
 if(identity_reference_ready92(general,b))return identity_reference_get92(general,out,b);
 IdentityStore92 *s=state92(b);
 if(s->hqFrame)return 0;
 R92P manager=pointer92(general,0xc8);if(manager<65536||(manager&7))return 0;
 R92P kernel=pointer92(manager,0);if(kernel<65536||(kernel&7))return 0;
 R92P (*find)(R92P,R92P)=(void *)(b+0x1dd674);
 R92P data=clean92(find(kernel,b+0x6e6877));
 if(data<65536||(data&7)||pointer92(data,8)!=kernel||!*(unsigned char *)(data+0x28)||*(unsigned char *)(data+0x29))return 0;
 void (*save)(R92P)=(void *)(b+0x17f91c);save(data);
 return identity_reference_ready92(general,b)&&identity_reference_get92(general,out,b);
}
/* The original headquarters save builds and writes primary then backup.
 * Only those exact stack frames and file calls can confirm durability. The
 * original I/O and its existing observer remain responsible for writing. */
void identity_hq_phase92(R92P data,R92P frame,R92U phase,R92P b){
 IdentityStore92 *s=state92(b);data=clean92(data);frame=clean92(frame);
 if(phase==1){
  if(++s->epoch>R92_MAX){s->epoch=1;for(R92U i=0;i<I92_SLOTS;i++)s->checkpoints[i]=0;}
  s->hqFrame=frame;s->phase=1;s->ioStage=s->ioMask=s->checkpointFault=0;
  if(data<65536||(data&7)||!*(unsigned char *)(data+0x28)||!*(unsigned char *)(data+0x29))s->checkpointFault=1;
 }else if(phase==2&&s->hqFrame==frame){
  if(s->phase!=1||s->ioStage||s->ioMask!=1)s->checkpointFault=1;
  s->phase=2;s->ioStage=0;
 }
}
void identity_hq_io92(R92U stage,R92P frame,R92P filename,R92U result,R92P b){
 IdentityStore92 *s=state92(b);frame=clean92(frame);filename=clean92(filename);
 if(!s->hqFrame||frame+0x110!=s->hqFrame)return;
 R92P name=b+(s->phase==1?0x6e6b10:0x6e6b20);
 R92P caller=b+(s->phase==1?0x17f978:0x17f9a4);
 if((s->phase!=1&&s->phase!=2)||filename!=name||pointer92(frame,0x108)!=caller){s->checkpointFault=1;return;}
 if(stage<1||stage>3||stage!=s->ioStage+1){s->checkpointFault=1;return;}
 s->ioStage=stage;
 if((stage==3&&result)||(stage!=3&&result!=1))s->checkpointFault=1;
 if(stage==3){s->ioMask|=1u<<(s->phase-1);s->ioStage=0;}
}
void identity_hq_end92(R92P frame,R92P b){
 IdentityStore92 *s=state92(b);
 if(!s->hqFrame||s->hqFrame!=clean92(frame))return;
 if(s->phase==2&&!s->checkpointFault&&!s->ioStage&&s->ioMask==3){
  s->reserved=s->epoch;
  for(R92U i=0;i<I92_SLOTS;i++){
   IdentityEntry92 *e=s->entries+i;
   if(e->general>1&&s->checkpoints[i]==s->epoch&&
      (e->reserved&(REF_STATUS92|REF_PRIMARY92|REF_BACKUP92))==(1|REF_PRIMARY92|REF_BACKUP92))e->reserved|=REF_DURABLE92;
  }
 }
 s->hqFrame=0;s->phase=s->ioStage=s->ioMask=0;
}
int equipment_checkpoint107(R92P k,R92P b){
 IdentityStore92 *s=state92(b);
 R92P data=((R92P (*)(R92P,const char *))(b+0x1dd674))(k,"Headquarters");
 if(s->hqFrame||!data||pointer92(data,8)!=k||!*(unsigned char *)(data+0x28)||*(unsigned char *)(data+0x29))return 0;
 R92U previous=s->epoch;
 ((void (*)(R92P))(b+0x17f91c))(data);
 return s->epoch!=previous && s->reserved==s->epoch;
}
R92U identity_status92(R92P general,R92P b){IdentityEntry92 *e=slot92(state92(b),general,0);return e?e->status:0;}
R92U identity_errors92(R92P b){return state92(b)->errors;}
__attribute__((used)) void identity_detach92(R92P general,R92P b){
 IdentityStore92 *s=state92(b);IdentityEntry92 *e=slot92(s,general,0);
 if(e){
  if(e->status==1){R92U at=id_slot92(s,&e->id);if(at<I92_INDEX_SLOTS&&s->ids[at]==(R92U)(e-s->entries)+1)s->ids[at]=I92_DELETED;}
  e->status=0;
 }
}
__attribute__((used)) void identity_forget92(R92P general,R92P b){
 identity_detach92(general,b);
 IdentityEntry92 *e=slot92(state92(b),general,0);if(e){e->general=1;e->reserved=0;}
}
void identity_read92(R92P general,R92P proto,R92P b){
 gear_load92(general,proto,b);
#if P104_ENABLED
 if(!progression_read104(general,proto,b)){
  IdentityStore92 *s=state92(b);IdentityEntry92 *e=slot92(s,general,1);
  if(e)e->reserved|=P104_INVALID;
  s->errors++;
 }
#endif
 GeneralReference92 ref;int rstatus=identity_reference_decode92(proto,&ref);
 if(rstatus==2||(rstatus==1&&!identity_reference_bind92(general,&ref,b))){
  IdentityStore92 *s=state92(b);IdentityEntry92 *e=slot92(s,general,1);
  if(e)e->reserved=(e->reserved&~REF_STATUS92)|2;
  s->errors++;
 }else if(rstatus==1){
  /* This hook runs in the original GeneralManager record loader. */
  IdentityEntry92 *e=slot92(state92(b),general,0);if(e)e->reserved|=REF_DURABLE92;
 }
 Identity92 id;int result=identity_decode92(proto,&id);
 if(!result)return;
 /* A managed HQ can retain world IDs from divergent saved continuations.
  * With a stable reference, only the selected world's mapping may bind a
  * live entity. Never reserve such a stale ID while loading HQ records. */
 if(result==1&&rstatus==1&&identity_reference_ready92(general,b)){
  identity_detach92(general,b);return;
 }
 if(result==1&&identity_bind92(general,&id,b))return;
 IdentityStore92 *s=state92(b);IdentityEntry92 *e=slot92(s,general,0);
 if(e&&e->status==1)identity_detach92(general,b);
 e=slot92(s,general,1);
 if(e)e->status=2;
 s->errors++;
}
int identity_write92(R92P general,R92P proto,R92P b){
 IdentityStore92 *s=state92(b);
 if(s->hqFrame&&s->phase){
  GeneralReference92 generated;
  if(!identity_reference_create92(general,&generated,b))s->checkpointFault=1;
 }
 IdentityEntry92 *entry=slot92(s,general,0);
 int valid=1;
#if P104_ENABLED
 valid=progression_write104(proto,entry&&(entry->reserved&P104_INVALID),b);
#endif
 if(!gear_save92(s,entry,proto,b))valid=0;
 void (*add)(R92P,int,R92P)=(void *)(b+0x66aa84);
 /* The original manager serializer does not return an error from this
  * boundary. Preserve an explicit invalid marker rather than dropping a bad
  * extension and making the next load appear to be a fresh character. */
 if(entry&&entry->status==2){add(clean92(proto)+8,I92_FIRST_FIELD,0);valid=0;}
 if(entry&&(entry->reserved&REF_STATUS92)==2){add(clean92(proto)+8,I92_REFERENCE_FIELD,0);valid=0;}
 Identity92 id;
 if(identity_get92(general,&id,b)&&!identity_encode92(proto,&id,b))valid=0;
 GeneralReference92 ref;
 if(identity_reference_get92(general,&ref,b)&&!identity_reference_encode92(proto,&ref,b))valid=0;
 if(s->hqFrame&&s->phase){
  if(!valid||!entry||(entry->reserved&REF_STATUS92)!=1)s->checkpointFault=1;
  else{
   R92U index=(R92U)(entry-s->entries);
   if(s->checkpoints[index]!=s->epoch){s->checkpoints[index]=s->epoch;entry->reserved&=~(REF_PRIMARY92|REF_BACKUP92);}
   entry->reserved|=s->phase==1?REF_PRIMARY92:REF_BACKUP92;
  }
 }
 return valid;
}
