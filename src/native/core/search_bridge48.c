/* Separate JNI transport: the original speed bridge/protocol stays unchanged. */
#include "search48.h"
typedef struct { qs_u32 type,flags;qs_uptr offset,vaddr,paddr,filesz,memsz,align; } QSPhdr;
typedef struct { qs_uptr addr;const char *name;const QSPhdr *phdr;unsigned short phnum; } QSInfo;
extern int dl_iterate_phdr(int (*fn)(QSInfo *,qs_uptr,void *),void *);
static int eq48(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int locate48(QSInfo *i,qs_uptr size,void *out){
 (void)size;if(!i->name)return 0;const char *n=i->name;
 for(const char *p=n;*p;p++)if(*p=='/')n=p+1;
 if(!eq48(n,"libeuropean-war-6w.so"))return 0;
 for(unsigned j=0;j<i->phnum;j++){const QSPhdr *p=i->phdr+j;
  if(p->type!=1||!(p->flags&2)||p->vaddr>QS_OFFSET||p->vaddr+p->memsz<QS_OFFSET+sizeof(Search48))continue;
  Search48 *s=(void *)(i->addr+QS_OFFSET);
  if(s->magic==QS_MAGIC&&s->version==QS_VERSION){*(Search48 **)out=s;return 1;}
 }
 return 0;
}
static Search48 *get48(void){Search48 *s=0;dl_iterate_phdr(locate48,&s);return s;}
__attribute__((visibility("default")))
void *Java_cn_lucian_ttzl_patch_GeneralSearchBridge_nativeSnapshot(void *env,void *clazz){
 (void)clazz;Search48 *s=get48();if(!env||!s||!__atomic_load_n(&s->active,__ATOMIC_ACQUIRE))return 0;
 qs_u32 seq=__atomic_load_n(&s->snapshot_seq,__ATOMIC_ACQUIRE),epoch=s->epoch,n=s->total;
 if((seq&1)||n>QS_MAX)return 0;
 int data[10+QS_MAX*3];
 data[0]=epoch;data[1]=__atomic_load_n(&s->heartbeat,__ATOMIC_ACQUIRE);data[2]=n;data[3]=s->shown;
 data[4]=__atomic_load_n(&s->applied_seq,__ATOMIC_ACQUIRE);data[5]=s->result;data[6]=s->accepted_mode;
 data[7]=__atomic_load_n(&s->request_seq,__ATOMIC_ACQUIRE);data[8]=n;data[9]=s->reserved?s->reserved:1;
 for(qs_u32 j=0;j<n;j++){data[10+j*3]=s->rows[j].id;data[11+j*3]=s->rows[j].definition;data[12+j*3]=s->rows[j].flags;}
 __atomic_thread_fence(__ATOMIC_ACQUIRE);
 if(seq!=__atomic_load_n(&s->snapshot_seq,__ATOMIC_ACQUIRE)||epoch!=s->epoch||!__atomic_load_n(&s->active,__ATOMIC_ACQUIRE))return 0;
 const void **fn=*(const void ***)env;
 void *(*create)(void *,int)=(void *)fn[179];
 void (*put)(void *,void *,int,int,const int *)=(void *)fn[211];
 void *out=create(env,10+n*3);if(out)put(env,out,0,10+n*3,data);return out;
}
__attribute__((visibility("default")))
int Java_cn_lucian_ttzl_patch_GeneralSearchBridge_nativeRequest(void *env,void *clazz,int epoch,int mode,void *array){
 (void)clazz;Search48 *s=get48();if(!env||!s||!array||mode<0||mode>1||!__atomic_load_n(&s->active,__ATOMIC_ACQUIRE)||s->epoch!=(qs_u32)epoch)return 0;
 const void **fn=*(const void ***)env;int (*length)(void *,void *)=(void *)fn[171];
 void (*read)(void *,void *,int,int,int *)=(void *)fn[203];int n=length(env,array);
 if(n<0||n>(int)QS_MAX)return 0;int ids[QS_MAX];read(env,array,0,n,ids);
 for(int j=0;j<n;j++)if(ids[j]<=0||ids[j]>=1000000||(j&&ids[j]<=ids[j-1]))return 0;
 if(!__atomic_load_n(&s->active,__ATOMIC_ACQUIRE)||s->epoch!=(qs_u32)epoch)return 0;
 qs_u32 q=__atomic_load_n(&s->request_seq,__ATOMIC_RELAXED);q=(q+2u)&0x7ffffffeu;if(!q)q=2;
 __atomic_store_n(&s->request_seq,q-1,__ATOMIC_RELEASE);
 s->request_epoch=epoch;s->request_count=n;s->request_mode=mode;
 for(int j=0;j<n;j++)s->requested[j]=(qs_u32)ids[j];
 __atomic_store_n(&s->request_seq,q,__ATOMIC_RELEASE);return (int)q;
}
