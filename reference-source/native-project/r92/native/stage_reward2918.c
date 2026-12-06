#pragma clang section text=".text2913" rodata=".rodata2913"
/* Ordinary campaign first-clear transaction. The original reward arithmetic,
 * star gates and author wrappers remain authoritative. Never consume the
 * author's per-World nonce before both native HQ files were checkpointed.
 * A failed post-grant save retains the full in-memory award and retries SAVE
 * ONLY. On restart each checksum-valid HQ contains either the old complete
 * profile or the awarded complete profile; its native stars prevent regrant.
 * The existing 16-byte claims format and nonce-only duplicate semantics stay
 * unchanged. Special Type6/random/prize wrappers are intentionally untouched. */
#include "stage_reward2918.h"
#include "save_sync.h"
typedef R92P P;typedef R92U U;
extern P stage_reward_original2918(P,U,U,P);
extern P stage_reward_gate_original2918(U,U);
extern int equipment_checkpoint107(P,P);
typedef struct { P nonce;U kind,id; } Claim2918;
typedef struct { U magic,busy,active,used,status,pending,id,stars,decision;P kernel,manager,record,nonce,world,result;Claim2918 claim;U request_id,request_stars; } State2918;
_Static_assert(sizeof(Claim2918)==16,"author claim format");
_Static_assert(sizeof(State2918)<=4096,"stage reward state exceeds assigned page");
static P clean(P p){return p&0x00fffffffffffffful;}
static P ptr(P p,unsigned off){return p?clean(*(P*)(p+off)):0;}
static State2918*state(P b){State2918*s=(void*)(b+JL_STAGE_REWARD2918);if(s->magic!=0x53523218u){unsigned char*p=(void*)s;for(U i=0;i<sizeof(*s);i++)p[i]=0;s->magic=0x53523218u;}return s;}
static P open_file(P b,const char*name,const char*mode){return ((P(*)(const char*,const char*))(b+0x1757438))(name,mode);}
static P read_file(P b,P f,void*out,P n){return ((P(*)(void*,P,P,P))(b+0x15f3d0))(out,1,n,f);}
static P write_file(P b,P f,const void*data,P n){return ((P(*)(const void*,P,P,P))(b+0x160820))(data,1,n,f);}
static int close_file(P b,P f){return ((int(*)(P))(b+0x163740))(f);}
static int file_error(P b,P f){return ((int(*)(P))(b+0x163e90))(f);}
static int*error_pointer(P b){return ((int*(*)(void))(*(P*)(b+0x8f0ea8)))();}
/* Return -1 on I/O, 0 absent nonce, 1 exact original duplicate, or 2
 * for a final 1..15-byte interrupted append. An incomplete record cannot have
 * authorized an original grant: 17707c8 requires fwrite == 16 first. Keep the
 * whole original file in an atomically written backup before removing a tail. */
static int scan(P b,P nonce,P*size,P*hash){
 *size=0;*hash=0xcbf29ce484222325ul;*error_pointer(b)=0;
 P f=open_file(b,"ew6claims_v1.bin","rb");if(!f)return *error_pointer(b)==2?0:-1;
 Claim2918 row;int result=0;
 for(;;){P n=read_file(b,f,&row,sizeof(row));if(!n){if(file_error(b,f))result=-1;break;}
  if(n==sizeof(row)&&row.nonce==nonce){result=1;break;}
  *size+=n;const unsigned char*p=(void*)&row;for(U i=0;i<n;i++)*hash=(*hash^p[i])*0x100000001b3ul;
  if(n!=sizeof(row)){result=file_error(b,f)?-1:2;break;}
 }
 if(close_file(b,f))result=-1;return result;
}
static int finish_file(P b,P file){
 int flushed=((int(*)(P))(b+0x161930))(file),fd=((int(*)(P))(b+0x161220))(file);
 long synced=save_sync_fd((long(*)(long))(b+0x175a46c),fd);
 int closed=close_file(b,file);return !flushed&&!synced&&!closed;
}
/* The native checkpoint confirms both write/close paths, but a buffered
 * close alone is not a power-loss durability boundary. Sync the actual two
 * profile files before publishing the separately fsynced claim nonce. */
static int sync_hq_file(P b,const char*name){
 P f=open_file(b,name,"rb");if(!f)return 0;
 int fd=((int(*)(P))(b+0x161220))(f);
 long synced=save_sync_fd((long(*)(long))(b+0x175a46c),fd);
 int closed=close_file(b,f);return !synced&&!closed;
}
static int checkpoint(P k,P b){return equipment_checkpoint107(k,b)&&sync_hq_file(b,"headquarter.sav")&&sync_hq_file(b,"headquarter.bak");}
static int rename_file(P b,const char*old,const char*next){return ((int(*)(const char*,const char*))(b+0x17582fc))(old,next)!=0;}
/* Streaming, fixed-memory atomic append. Recheck the input bytes between the
 * read pass and commit; a failed or short write never corrupts the live log.
 * A torn legacy tail is saved WITH every complete record to .bak before the
 * live log is repaired. No complete nonce or reward record is removed. */
static int commit(P b,const Claim2918*claim){
 P expected=0,want=0;int found=scan(b,claim->nonce,&expected,&want);if(found<0)return 0;if(found==1)return 1;
 *error_pointer(b)=0;P in=open_file(b,"ew6claims_v1.bin","rb");if(!in&&*error_pointer(b)!=2)return 0;
 P out=open_file(b,"ew6claims_v1.tmp","wb");if(!out){if(in)close_file(b,in);return 0;}
 P backup=found==2?open_file(b,"ew6claims_v1.baktmp","wb"):0;
 P size=0,hash=0xcbf29ce484222325ul;Claim2918 row;int ok=found!=2||backup;
 if(in){for(;;){P n=read_file(b,in,&row,sizeof(row));if(!n){if(file_error(b,in))ok=0;break;}
   const unsigned char*p=(void*)&row;for(U i=0;i<n;i++)hash=(hash^p[i])*0x100000001b3ul;size+=n;
   if(backup&&write_file(b,backup,&row,n)!=n)ok=0;
   if(n!=sizeof(row)){if(found!=2||file_error(b,in))ok=0;break;}
   if(ok&&write_file(b,out,&row,sizeof(row))!=sizeof(row))ok=0;
  }if(close_file(b,in))ok=0;}
 if(size!=expected||hash!=want)ok=0;
 if(backup){int saved=finish_file(b,backup);if(!saved||!ok||!rename_file(b,"ew6claims_v1.baktmp","ew6claims_v1.bak"))ok=0;}
 if(ok&&write_file(b,out,claim,sizeof(*claim))!=sizeof(*claim))ok=0;
 int saved=finish_file(b,out);if(!ok||!saved)return 0;
 return rename_file(b,"ew6claims_v1.tmp","ew6claims_v1.bin");
}
/* Shared, original per-World nonce and durable claim file. */
__attribute__((used,noinline,section(".text"))) int victory_profile_receipt2928(P b,P nonce,U id,int write){
 P size=0,hash=0;int found=scan(b,nonce,&size,&hash);if(found<0)return -1;if(found==1)return 1;
 if(!write)return 0;Claim2918 row={nonce,2,id};return commit(b,&row)?1:-1;
}
static void empty_result(P result){if(!result)return;U*p=(void*)clean(result);for(U i=0;i<6;i++)p[i]=0;P*q=(void*)clean(result);q[4]=q[3];}
static int pending_valid(State2918*s,P k,P m,P b){
 if(!s->pending||s->kernel!=k||s->manager!=m)return 0;
 P row=clean(((P(*)(P,U))(b+0x235280))(m,s->id));
 return row&&row==s->record&&*(U*)row==s->id&&*(U*)(row+4)>=s->stars;
}
__attribute__((used)) U stage_reward_status2918(P b){return state(b)->status;}
__attribute__((used)) P stage_reward_gate2918(U kind,U id,P b,P caller){
 State2918*s=state(b);
 if(s->active&&!s->used&&kind==1&&id==s->id&&clean(caller)==b+0x17a5728){s->used=1;return s->decision;}
 return stage_reward_gate_original2918(kind,id);
}
__attribute__((used)) P stage_reward_complete2918(P manager,U id,U stars,P result,P b){
 State2918*s=state(b);P m=clean(manager),k=ptr(m,0x10),db=ptr(k,0x168);
 if(!m||!k||!db||!result||stars<1||stars>3)return stage_reward_original2918(manager,id,stars,result);
 P cfg=clean(((P(*)(P,U))(b+0x196618))(db,id));
 P row=clean(((P(*)(P,U))(b+0x235280))(manager,id));
 if(!cfg||*(U*)(cfg+0x44)!=1||!row||*(U*)row!=id||*(U*)(row+4)>3)return stage_reward_original2918(manager,id,stars,result);
 if(s->busy){empty_result(result);return 0;}
 s->busy=1;s->status=0;P nonce=((P(*)(void))(b+0x1770000))();
 /* Keep the current result-window request separate from an older pending
  * award. If the player continued after a failed save, retry must first
  * persist that award, then settle this new result exactly once. */
 s->request_id=id;s->request_stars=stars;s->nonce=nonce;s->result=clean(result);
 P world=clean(((P(*)(P,const char*))(b+0x1dd674))(k,"Battle"));
 s->world=world&&ptr(world,8)==k&&*(U*)(world+0x1f4)==1&&*(U*)(world+0x1f8)==id&&world+0x220==clean(result)?world:0;
 /* A pending RAM award survives a failed checkpoint; never rerun its grant.
  * Loading another profile invalidates this ephemeral pending association. */
 if(s->pending){
  if(pending_valid(s,k,m,b)){
   int same=s->claim.nonce==nonce&&s->id==id;
   if(!checkpoint(k,b)){s->status=same?2:1;goto refused;}
   if(!commit(b,&s->claim)){s->status=same?3:1;goto refused;}
   s->pending=0;if(same){s->busy=0;empty_result(result);return 0;}
  }else s->pending=0;
 }
 s->kernel=k;s->manager=m;s->record=row;s->id=id;s->stars=stars;
 P ignored_size,ignored_hash;int duplicate=scan(b,nonce,&ignored_size,&ignored_hash);
 if(duplicate<0){s->status=1;goto refused;}
 /* Keep a complete pre-award checkpoint. Failure changes no star or item. */
 if(!checkpoint(k,b)){s->status=1;goto refused;}
 s->kernel=k;s->manager=m;s->record=row;s->id=id;s->stars=stars;s->nonce=nonce;s->decision=duplicate==1?0u:1u;s->used=0;s->active=1;
 P answer=stage_reward_original2918(manager,id,stars,result);s->active=0;
 if(!s->used){s->busy=0;return answer;}
 if(duplicate!=1){s->claim=(Claim2918){nonce,1,id};s->pending=1;}
 /* Checkpoint contains native award AND native stars. Only then may the
  * separate author log declare this World settled. No RAM rollback over a
  * possibly completed primary/backup file is safe after this point. */
 if(!checkpoint(k,b)){s->status=2;s->busy=0;return answer;}
 if(s->pending&&!commit(b,&s->claim)){s->status=3;s->busy=0;return answer;}
 s->pending=0;s->busy=0;return answer;
refused:s->active=0;s->busy=0;empty_result(result);return 0;
}

/* Explicit result-window retry. Resolve every live owner again; never use a
 * saved pointer after a profile/World replacement. Pending awards only retry
 * the checkpoint/log, while a pre-award failure reruns the normal settlement. */
__attribute__((used)) U stage_reward_retry2918(P kernel,P b){
 State2918*s=state(b);P k=clean(kernel);if(s->busy||!s->status||s->kernel!=k)return s->busy?4:s->status;
 P iface=clean(((P(*)(P,const char*))(b+0x1dd674))(k,"Stage"));P m=iface?iface-8:0;
 P world=clean(((P(*)(P,const char*))(b+0x1dd674))(k,"Battle"));
 if(!m||m!=s->manager||!world||world!=s->world||ptr(world,8)!=k||*(U*)(world+0x1f4)!=1||*(U*)(world+0x1f8)!=s->request_id||world+0x220!=s->result)return 4;
 if(s->pending){
  if(!pending_valid(s,k,m,b))return 4;s->busy=1;
  int same=s->claim.nonce==s->nonce&&s->id==s->request_id;
  if(!checkpoint(k,b)){s->status=same?2:1;s->busy=0;return s->status;}
  if(!commit(b,&s->claim)){s->status=same?3:1;s->busy=0;return s->status;}
  s->pending=s->status=s->busy=0;if(same)return 0;
 }
 stage_reward_complete2918(m,s->request_id,s->request_stars,world+0x220,b);return s->status;
}

__attribute__((used)) U stage_reward_status_for2918(P kernel,P b){
 State2918*s=state(b);P k=clean(kernel);if(!s->status||s->kernel!=k)return 0;
 P iface=clean(((P(*)(P,const char*))(b+0x1dd674))(k,"Stage"));
 P world=clean(((P(*)(P,const char*))(b+0x1dd674))(k,"Battle"));
 if(!iface||iface-8!=s->manager||!world||world!=s->world||ptr(world,8)!=k||*(U*)(world+0x1f4)!=1||*(U*)(world+0x1f8)!=s->request_id||world+0x220!=s->result)return 0;
 return s->status;
}

/* Ordinary and diplomatic victories share a grade table. The diplomacy
 * score writer previously saved only its best score. Feed the same grade
 * and starting-country star class to the original achievement service.
 * Its matching conquest rows keep max(previous, grade); repeated requests
 * and completed claims cannot grant additional equipment or currency. */
__attribute__((used)) int diplomacy_grade_record(int result,P kernel,P world,P country,int score,P b){
 if(result<0)return result;
 P k=clean(kernel),w=clean(world),c=clean(country);
 if(!k||!w||!c||ptr(w,8)!=k||*(U*)(w+0x1f4)!=2||score<0)return result;
 P db=*(P*)(k+0x168),country_cfg=ptr(c,8);
 if(!db||!country_cfg)return -1;
 U era=*(U*)(w+0x1f8),id=*(U*)country_cfg;
 P era_cfg=clean(((P(*)(P,U))(b+0x19e810))(db,era));
 P slot=clean(((P(*)(P,U,U))(b+0x19eb5c))(db,era,id));
 P prize=clean(((P(*)(P,int))(b+0x19ed54))(db,score));
 if(!era_cfg||!slot||!prize)return -1;
 U type=*(U*)(era_cfg+0x44),star=*(U*)(slot+0xc),grade=*(U*)prize;
 if(!type||!star||star>3||!grade)return result;
 P iface=((P(*)(P,const char*))(b+0x1dd674))(kernel,"Achievement");
 if(!iface)return -1;
 ((void(*)(P,U,U,U))(b+0x22ffa4))(iface-8,type,grade,star);
 /* A failed write remains retryable even when a previous attempt already
  * persisted the high score and the next native score result is zero. */
 return equipment_checkpoint107(k,b)?result:-1;
}

/* Early revisions paid the four chapter items through a history-only path.
 * Prior three-star progress can therefore exist without an award. Reuse
 * the existing per-stage receipt, including after the item has been sold.
 * The stock caller checks stored/equipped items before invoking this hook
 * and writes the receipt after a successful inventory checkpoint. */
__attribute__((used)) P unique_gear_chance(P cleared,P slope,P initial,U stage,U gear,P b){
 P configured=cleared*slope+initial;
 if(initial!=100 || slope!=(P)-100)return configured;
 U expected;
 switch(stage){
 case 27401: expected=26012;break;
 case 27402: expected=26014;break;
 case 27403: expected=26011;break;
 case 27411: expected=26013;break;
 default:return configured;
 }
 if(gear!=expected)return configured;
 P receipt=clean(((P(*)(U,U))(b+0x1b4c000))(stage|0x78000000u,0));
 if(receipt&&*(U*)(receipt+4)==1&&*(U*)(receipt+8)==gear)return 0;
 return 100;
}

/* The old gate suppresses a guaranteed item when ANY other reward ID is
 * present, even if its configured amount and chance are both zero. Preserve
 * every active/unrecognized alternate list and malformed vector. */
typedef struct { P first,end; } GearRange;
__attribute__((used)) GearRange unique_gear_alternates(P cfg){
 GearRange ids=*(const GearRange*)(cfg+0x168);
 GearRange qty=*(const GearRange*)(cfg+0x180);
 GearRange pct=*(const GearRange*)(cfg+0x198);
 P start=clean(ids.first),finish=clean(ids.end),q=clean(qty.first),p=clean(pct.first);
 if(!start||!q||!p||((start|q|p)&3)||finish<=start)return ids;
 P span=finish-start;
 if((span&3)||span>32768||clean(qty.end)-q!=span||clean(pct.end)-p!=span)return ids;
 int disabled=0;
 for(P i=0;i<span/4;i++){
  if(((const int*)start)[i]<=0)continue;
  if(((const int*)q)[i]||((const int*)p)[i])return ids;
  disabled=1;
 }
 return disabled?(GearRange){0,0}:ids;
}
