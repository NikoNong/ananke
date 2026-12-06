/* Dedicated UI transport; the established speed ABI and startup chain stay intact. */
#include "ui50.h"
#include "campaign63.h"
typedef struct {qs_u32 type,flags;qs_uptr offset,vaddr,paddr,filesz,memsz,align;} UIPhdr50;
typedef struct {qs_uptr addr;const char *name;const UIPhdr50 *phdr;unsigned short phnum;} UIInfo50;
extern int dl_iterate_phdr(int (*)(UIInfo50 *,qs_uptr,void *),void *);
static int locate50(UIInfo50 *info,qs_uptr bytes,void *out){
 (void)bytes;if(!info->name)return 0;const char *name=info->name;
 for(const char *p=name;*p;p++)if(*p=='/')name=p+1;
 const char *want="libeuropean-war-6w.so";while(*name&&*name==*want){name++;want++;}if(*name!=*want)return 0;
 for(unsigned j=0;j<info->phnum;j++){const UIPhdr50 *p=info->phdr+j;
  if(p->type!=1||!(p->flags&2)||p->vaddr>UI50_OFFSET||p->vaddr+p->memsz<UI50_OFFSET+sizeof(Ui50))continue;
  Ui50 *s=(void *)(info->addr+UI50_OFFSET);if(s->magic==UI50_MAGIC&&s->version==UI50_VERSION){*(Ui50 **)out=s;return 1;}
 }
 return 0;
}
__attribute__((visibility("default")))
void *Java_cn_lucian_ttzl_patch_GameControls50_nativeCommand(void *env,void *clazz){
 (void)clazz;Ui50 *s=0;dl_iterate_phdr(locate50,&s);if(!env||!s)return 0;
 qs_u32 n=__atomic_load_n(&s->command_seq,__ATOMIC_ACQUIRE);if(!n||(n&1))return 0;
 int values[7]={(int)n,(int)s->command,(int)s->command_id,(int)s->command_context,(int)s->command_epoch,(int)s->command_unit,(int)s->command_battle};
 __atomic_thread_fence(__ATOMIC_ACQUIRE);if(n!=__atomic_load_n(&s->command_seq,__ATOMIC_ACQUIRE))return 0;
 const void **fn=*(const void ***)env;void *(*create)(void *,int)=(void *)fn[179];void (*put)(void *,void *,int,int,const int *)=(void *)fn[211];
 void *array=create(env,7);if(array)put(env,array,0,7,values);return array;
}
__attribute__((visibility("default")))
long long Java_cn_lucian_ttzl_patch_GameControls50_nativeRate(void *env,void *clazz){
 (void)env;(void)clazz;Ui50 *s=0;dl_iterate_phdr(locate50,&s);if(!s)return 0;
 qs_u32 n=__atomic_load_n(&s->rate_seq52,__ATOMIC_ACQUIRE);if(!n||(n&1))return 0;
 qs_u32 p=__atomic_load_n(&s->rate_requested52,__ATOMIC_RELAXED);
 __atomic_thread_fence(__ATOMIC_ACQUIRE);if(n!=__atomic_load_n(&s->rate_seq52,__ATOMIC_ACQUIRE))return 0;
 return ((unsigned long long)n<<32)|p;
}
__attribute__((visibility("default")))
int Java_cn_lucian_ttzl_patch_GameControls50_nativeCountry(void *env,void *clazz,int epoch,int mode,int id){
 (void)env;(void)clazz;Ui50 *u=0;dl_iterate_phdr(locate50,&u);
 if(!u||!__atomic_load_n(&u->country_owner52,__ATOMIC_ACQUIRE)||u->country_epoch52!=(qs_u32)epoch||u->country_mode52!=(qs_u32)mode||id<1||id>=1000000)return 0;
 qs_u32 seq=(__atomic_load_n(&u->country_request52,__ATOMIC_RELAXED)+2u)&0x7ffffffeu;if(!seq)seq=2;
 __atomic_store_n(&u->country_request52,seq-1,__ATOMIC_RELEASE);
 u->country_request_epoch52=epoch;u->country_request_mode52=mode;u->country_id52=id;
 __atomic_store_n(&u->country_request52,seq,__ATOMIC_RELEASE);return (int)seq;
}
__attribute__((visibility("default")))
long long Java_cn_lucian_ttzl_patch_GameControls50_nativeCountryStatus(void *env,void *clazz){
 (void)env;(void)clazz;Ui50 *u=0;dl_iterate_phdr(locate50,&u);if(!u)return 0;
 qs_u32 seq=__atomic_load_n(&u->country_ack52,__ATOMIC_ACQUIRE),result=u->country_result52;
 return ((unsigned long long)seq<<32)|result;
}
__attribute__((visibility("default")))
void *Java_cn_lucian_ttzl_patch_CampaignUi63_nativeSnapshot(void *env,void *clazz){
 (void)clazz;Ui50 *u=0;dl_iterate_phdr(locate50,&u);if(!env||!u)return 0;
 C63U values[C63_WORDS+1];if(!campaign_snapshot63(campaign_state63((C63P)u-UI50_OFFSET),values))return 0;
 const void **fn=*(const void ***)env;void *(*create)(void *,int)=(void *)fn[179];void (*put)(void *,void *,int,int,const int *)=(void *)fn[211];
 void *array=create(env,C63_WORDS+1);if(array)put(env,array,0,C63_WORDS+1,(const int *)values);return array;
}
__attribute__((visibility("default")))
int Java_cn_lucian_ttzl_patch_CampaignUi63_nativeAction(void *env,void *clazz,int epoch,int action,int choice){
 (void)env;(void)clazz;Ui50 *u=0;dl_iterate_phdr(locate50,&u);if(!u||epoch<1||action<1||action>12||choice<1||choice>3)return 0;
 return campaign_action63(campaign_state63((C63P)u-UI50_OFFSET),epoch,action,choice);
}
