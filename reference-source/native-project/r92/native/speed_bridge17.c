/* JNI transports settings directly to this build's writable runtime page.
 * No raw memory scanning, package path assumptions, or file polling. */
#include "speed_protocol17.h"
typedef unsigned long uptr;
typedef unsigned long usize;
typedef unsigned short half;
typedef struct { jl_u32 type,flags; uptr offset,vaddr,paddr,filesz,memsz,align; } Phdr;
typedef struct { uptr addr; const char *name; const Phdr *phdr; half phnum; } DlInfo;
extern int dl_iterate_phdr(int (*callback)(DlInfo *,usize,void *),void *);
static int same(const char *a,const char *b) { while(*a&&*a==*b){a++;b++;}return *a==*b; }
static int locate(DlInfo *info,usize size,void *out) {
    (void)size;
    if(!info->name)return 0;
    const char *name=info->name;
    for(const char *p=name;*p;p++)if(*p=='/')name=p+1;
    if(!same(name,"libeuropean-war-6w.so"))return 0;
    for(half i=0;i<info->phnum;i++){
        const Phdr *p=info->phdr+i;
        if(p->type!=1 || !(p->flags&2) || p->vaddr>JUNLUE_SPEED_OFFSET ||
           p->vaddr+p->memsz<JUNLUE_SPEED_OFFSET+sizeof(JunlueSpeed))continue;
        JunlueSpeed *s=(void *)(info->addr+JUNLUE_SPEED_OFFSET);
        if(s->magic==JUNLUE_SPEED_MAGIC&&s->version==JUNLUE_SPEED_VERSION){*(JunlueSpeed **)out=s;return 1;}
    }
    return 0;
}
static JunlueSpeed *state(void) {
    JunlueSpeed *result=0;dl_iterate_phdr(locate,&result);return result;
}
/* Read-only startup result from the exact pinned 11.14 guard. No validator
 * or termination rule is changed. INT_MIN means the library is not loaded. */
static int guard_error77(DlInfo *info,usize size,void *out) {
    (void)size;
    if(!info->name)return 0;
    const char *name=info->name;
    for(const char *p=name;*p;p++)if(*p=='/')name=p+1;
    if(!same(name,"libew6guard.so"))return 0;
    for(half i=0;i<info->phnum;i++){
        const Phdr *p=info->phdr+i;
        if(p->type==1 && (p->flags&4) && p->vaddr<=0x22338ul &&
           p->vaddr+p->memsz>=0x2233cul){
            *(int *)out=__atomic_load_n((int *)(info->addr+0x22338ul),__ATOMIC_RELAXED);
            return 1;
        }
    }
    return 0;
}
__attribute__((visibility("default")))
int Java_cn_lucian_ttzl_patch_SpeedBridge_nativeGuardError(void *env,void *clazz){
    (void)env;(void)clazz;int error=(-2147483647-1);
    dl_iterate_phdr(guard_error77,&error);return error;
}
__attribute__((visibility("default")))
long long Java_cn_lucian_ttzl_patch_SpeedBridge_nativeApply(void *env,void *clazz,int percent,int token) {
    (void)env;(void)clazz;
    JunlueSpeed *s=state();if(!s || !junlue_valid_rate((jl_u32)percent) || token<=0)return 0;
    __atomic_store_n(&s->requested_percent,(jl_u32)percent,__ATOMIC_RELAXED);
    __atomic_store_n(&s->requested_token,(jl_u32)token,__ATOMIC_RELEASE);
    return 1;
}
__attribute__((visibility("default")))
long long Java_cn_lucian_ttzl_patch_SpeedBridge_nativeStatus(void *env,void *clazz) {
    (void)env;(void)clazz;JunlueSpeed *s=state();if(!s)return 0;
    jl_u32 token=__atomic_load_n(&s->applied_token,__ATOMIC_ACQUIRE);
    return ((unsigned long long)token<<32)|__atomic_load_n(&s->applied_percent,__ATOMIC_RELAXED);
}
__attribute__((visibility("default")))
long long Java_cn_lucian_ttzl_patch_SpeedBridge_nativeFrames(void *env,void *clazz) {
    (void)env;(void)clazz;JunlueSpeed *s=state();if(!s)return -1;
    return __atomic_load_n(&s->frames,__ATOMIC_RELAXED);
}
__attribute__((visibility("default")))
long long Java_cn_lucian_ttzl_patch_SpeedBridge_nativeClocks(void *env,void *clazz) {
    (void)env;(void)clazz;JunlueSpeed *s=state();if(!s)return -1;
    return __atomic_load_n(&s->clock_reads,__ATOMIC_RELAXED);
}

__attribute__((visibility("default")))
long long Java_cn_lucian_ttzl_patch_SpeedBridge_nativeSyncStatus(void *env,void *clazz){
 (void)env;(void)clazz;JunlueSpeed *s=state();if(!s)return 0;
 jl_u32 seq=__atomic_load_n(&s->sync_seq,__ATOMIC_ACQUIRE);
 return ((unsigned long long)seq<<32)|((s->sync_skipped&65535u)<<16)|(s->sync_changed&65535u);
}
__attribute__((visibility("default")))
long long Java_cn_lucian_ttzl_patch_SpeedBridge_nativeSyncDetail(void *env,void *clazz){
 (void)env;(void)clazz;JunlueSpeed *s=state();if(!s)return -1;
 return ((unsigned long long)s->sync_status<<32)|s->sync_failed;
}

/* The stock save-path resolver at 0x16d4f8 reads this exact writable buffer
 * via GOT[0x8f3238]. Read it only after the matching runtime was located. */
__attribute__((visibility("default")))
void *Java_cn_lucian_ttzl_patch_SpeedBridge_nativeSaveDirectory(void *env,void *clazz){
 (void)clazz;JunlueSpeed *s=state();if(!s||!env)return 0;
 const char *root=(const char *)((uptr)s-JUNLUE_SPEED_OFFSET+0x9600e0ul);
 if(root[0]!='/')return 0;
 char copy[256];usize i=0;
 for(;i<255&&root[i];i++){if((unsigned char)root[i]<32)return 0;copy[i]=root[i];}
 if(i==255&&root[i])return 0;copy[i]=0;
 const void **functions=*(const void ***)env;
 void *(*newStringUTF)(void *,const char *)=(void *)functions[167];
 return newStringUTF(env,copy);
}
__attribute__((visibility("default")))
long long Java_cn_lucian_ttzl_patch_SpeedBridge_nativeSyncSample(void *env,void *clazz,int index,unsigned char identity){
 (void)env;(void)clazz;JunlueSpeed *s=state();if(!s||index<0||index>=8||!__atomic_load_n(&s->sample_ready,__ATOMIC_ACQUIRE))return 0;
 if(identity)return ((unsigned long long)s->samples[index].id<<32)|((s->samples[index].before&65535u)<<16)|(s->samples[index].after&65535u);
 return s->samples[index].signature;
}
