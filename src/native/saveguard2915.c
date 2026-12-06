/* World::SaveGame: write an entire candidate beside the already-resolved
 * target, synchronize and close it, then replace the target atomically.
 * The original three unchecked writes never open/truncate the live file.
 * The 84-byte header, World and extra section remain byte-for-byte original. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "ui50.h"
#include "save_sync.h"
typedef unsigned long P;typedef unsigned U;
extern void crownless_trace161(U,U,U);
typedef struct {U magic,sequence,pending,shown,busy,failure,manual_request,io_errno;} SaveGuard2922;
_Static_assert(sizeof(SaveGuard2922)==32,"save UI state reservation");
#ifdef SAVEGUARD2922_HOST
extern void *saveguard2922_host_call(U);
extern SaveGuard2922 *saveguard2922_host_state(void);
#define FN(b,o,t) ((t)saveguard2922_host_call(o))
static SaveGuard2922*storage(P b){(void)b;return saveguard2922_host_state();}
#else
#define FN(b,o,t) ((t)((b)+(o)))
static SaveGuard2922*storage(P b){return (void*)((Ui50*)(b+UI50_OFFSET))->saveguard2922;}
#endif
static SaveGuard2922*state(P b){SaveGuard2922*s=storage(b);if(s->magic!=0x53472922u){U*p=(void*)s;for(U i=0;i<8;i++)p[i]=0;s->magic=0x53472922u;}return s;}
static int claim_io(SaveGuard2922 *s){
 U idle=0;
 return __atomic_compare_exchange_n(&s->busy,&idle,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);
}
static void release_io(SaveGuard2922 *s){__atomic_store_n(&s->busy,0,__ATOMIC_RELEASE);}
static P clean(P p){return p&0x00fffffffffffffful;}
static U word(const unsigned char*p){return (U)p[0]|(U)p[1]<<8|(U)p[2]<<16|(U)p[3]<<24;}
static void failed(SaveGuard2922*s,U why,U bytes){
 if(++s->sequence==0){s->sequence=1;s->shown=0;}
 s->pending=1;s->failure=why;crownless_trace161(17,why,bytes);
}
/* 1..6 are conquest, 101..106 campaign and 201..206 chronicle. Only these
 * slot names carry a receipt; arbitrary paths remain ordinary World writes. */
static U slot_id(const char*name){
 if(!name)return 0;
 const char*part=name;
 for(const char*p=name;*p;p++)if(*p=='/')part=p+1;
 if(part[0]!='m'||part[1]!='c'||part[2]!='s')return 0;
 const char*p=part+3;U id=0,n=0;
 while(*p>='0'&&*p<='9'&&n<3){id=id*10u+(U)(*p++-'0');n++;}
 if(!n||(n>1&&part[3]=='0')||p[0]!='.'||p[1]!='s'||p[2]!='a'||p[3]!='v'||p[4])return 0;
 return id<=206u&&id%100u>=1&&id%100u<=6?id:0;
}
#define MANUAL_COMMITTED 0x80000000u
#ifndef SAVEGUARD2922_HOST
extern int victory_checkpoint_file2928(const char *,P,U);
#endif
static U io_error(P b){
#ifndef SAVEGUARD2922_HOST
 int*p=FN(b,0x161480,int*(*)(void))();return p&&*p>0?(U)*p:0;
#else
 (void)b;return 0;
#endif
}
/* All offsets below are existing bionic PLT entries, except the author's
 * fsync wrapper 175a46c. `path` already came from CFileSystem::resolve; using
 * it directly avoids a second relative-directory transformation. */
__attribute__((used)) int save_open2915(P stream,P path,P mode,P raw,U bytes,P header,P extra){
 (void)stream;P b=ui_base50();SaveGuard2922*s=state(b);U why=11;
 const char*name=(const char*)path,*access=(const char*)mode;
 const unsigned char*h=(const unsigned char*)header;
 if(!claim_io(s)){failed(s,12,bytes);return 0;}
 s->io_errno=0;
 U extraBytes=h?word(h+0x34):0;
#ifndef SAVEGUARD2922_HOST
 /* A pause form may resolve an unknown slot to a relative asset name. Android's
  * process working directory does not own game saves. The upstream private
  * writer resolves headquarter.sav first and takes its real parent; use that
  * same path for slot data, slot metadata and later reads. */
 char private_path[1024];U requested=s->manual_request;
 if((requested&&!(requested&MANUAL_COMMITTED)&&slot_id(name)==requested)||victory_checkpoint_file2928(name,b,0)){
  const char*base_name=name;
  for(const char*p=name;*p;p++)if(*p=='/')base_name=p+1;
  if(FN(b,0x175821c,int(*)(const char*,char*))(base_name,private_path)&&private_path[0]=='/')name=private_path;
  else if(!name||name[0]!='/'){why=12;goto fail;}
 }
#endif
 if(!raw||bytes<136u||bytes>50u*1024u*1024u||!h||word(h)!=0x45415359u||
    !name||!*name||!access||access[0]!='w'||access[1]!='b'||access[2]||
    extraBytes>16u*1024u*1024u||(!extra&&extraBytes))goto fail;
 char tmp[1100];U n=0;while(name[n]&&n<1024u){tmp[n]=name[n];n++;}
 if(name[n]){why=12;goto fail;}
 static const char suffix[]=".crownless-write.tmp";
 for(U i=0;i<sizeof(suffix);i++)tmp[n+i]=suffix[i];
 /* A previous interrupted attempt is never a load candidate. Reopening this
  * one deterministic path truncates only that temporary file, without scans. */
 P file=FN(b,0x15e660,P(*)(const char*,const char*))(tmp,"wb");
 if(!file){why=12;s->io_errno=io_error(b);goto remove_fail;}
 int ok=FN(b,0x160820,P(*)(const void*,P,P,P))(h,1,84,file)==84;
 if(ok)ok=FN(b,0x160820,P(*)(const void*,P,P,P))((const void*)raw,1,bytes,file)==bytes;
 if(ok&&extraBytes)ok=FN(b,0x160820,P(*)(const void*,P,P,P))((const void*)extra,1,extraBytes,file)==extraBytes;
 why=13;
 if(ok){why=14;ok=FN(b,0x161930,int(*)(P))(file)==0;}
 if(!ok)s->io_errno=io_error(b);
 if(ok){int fd=FN(b,0x161220,int(*)(P))(file);why=15;
  long sync=fd<0?-1:save_sync_fd(FN(b,0x175a46c,long(*)(long)),fd);
  if(sync)s->io_errno=fd<0?io_error(b):(U)(-sync);
  ok=sync==0;
 }
 int closed=FN(b,0x163740,int(*)(P))(file);if(ok&&closed){why=16;s->io_errno=io_error(b);ok=0;}
 if(!ok)goto remove_fail;
 /* Identical prefix means same directory and filesystem; libc rename
  * replaces an existing target atomically and leaves it intact on failure. */
 if(FN(b,0x157560,int(*)(const char*,const char*))(tmp,name)){why=17;s->io_errno=io_error(b);goto remove_fail;}
#ifndef SAVEGUARD2922_HOST
 victory_checkpoint_file2928(name,b,1);
#endif
 U slot=slot_id(name);if(slot&&s->manual_request==slot)s->manual_request=MANUAL_COMMITTED|slot;
 s->pending=0;s->failure=0;release_io(s);
 return 0; /* Candidate committed. Skip the original unchecked writes. */
 remove_fail:FN(b,0x1587d0,int(*)(const char*))(tmp);
 fail:failed(s,why,bytes);release_io(s);return 0;
}
/* Defer feedback until the manager's next normal UI refresh: SaveGame is
 * also called inside scene Close. Do not open a new scene recursively there.
 * Each failed attempt is shown once; an unavailable tip can retry next tick.
 * This never reads disk, retries saving, changes a World or claims success. */
extern void ananke_save_tick(P,P);
__attribute__((used)) void saveguard_ui_tick2922(P kernel,P b){
 SaveGuard2922*s=state(b);P k=clean(kernel);
 if(k)ananke_save_tick(k,b);
 if(!k||s->busy||!s->pending||s->shown==s->sequence)return;
 unsigned char args[0x130] __attribute__((aligned(16)));
 FN(b,0x36c8d8,void(*)(void*))(args);
 P tip=FN(b,0x1df654,P(*)(P,const char*,void*))(kernel,"SceneTip",args);
 FN(b,0x36c944,void(*)(void*))(args);
 if(!tip)return;
 int width=(int)*(U*)(k+0x58),height=(int)*(U*)(k+0x5c);
 if(width<320)width=960;if(height<180)height=540;
 int english=*(const unsigned char*)(b+JL_PLATE_LANG110)==2;
 const char*message;
 if(s->io_errno==28||s->io_errno==122)message=english?"The save storage is full. Free space and retry. Your previous save is intact.":"存档空间不足。请腾出空间后重试，原存档已保留。";
 else if(s->io_errno==13||s->io_errno==30)message=english?"The save folder is read-only or inaccessible. Your previous save is intact.":"存档目录无法写入。请检查存储权限后重试，原存档已保留。";
 else if(s->failure==19)message=english?"The slot could not be restored. Your active battle and manual save are intact.":"未能恢复这个槽位。当前战局和手动存档均已保留。";
 else if(s->failure==18)message=english?"The battle is not ready to save. Resume play, then try again.":"当前战局尚未准备好保存。请回到战场后重试。";
 else if(s->failure==11)message=english?"Battle data was incomplete. Remain in this battle and retry saving.":"战局数据尚未写完整。请留在本局，稍后重试保存。";
 else if(s->failure==12)message=english?"Could not open the save file. Retry after checking storage access.":"暂时无法打开战局存档。请确认存储可用后重试。";
 else if(s->failure==17)message=english?"Could not finish replacing the battle save. Retry saving.":"未能完成战局存档的替换。请重试保存。";
 else message=english?"The battle save could not be written. Your previous save is intact.":"写入战局存档失败。原存档已保留，请重试。";
 FN(b,0x25dff4,void(*)(P,const char*,int,int,int,int,int))(tip,message,width/2-300,height/2,1,600,100);
 s->shown=s->sequence;
}

#ifndef SAVEGUARD2922_HOST
#include "manual_slots2925.inc"
#endif
