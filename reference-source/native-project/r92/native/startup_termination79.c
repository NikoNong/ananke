/* Observe termination calls from two exact, pinned game libraries.
 * Every call is forwarded unchanged to its original function. No validation,
 * signal, exit decision, game value, or save is bypassed or replaced.
 */
typedef unsigned long U79;
typedef struct { unsigned type,flags; U79 offset,vaddr,paddr,filesz,memsz,align; } Ph79;
typedef struct { U79 addr; const char *name; const Ph79 *phdr; unsigned short phnum; } Dl79;
extern int dl_iterate_phdr(int (*)(Dl79 *,U79,void *),void *);
extern int mprotect(void *,U79,int),getpagesize(void),fsync(int);
extern int *__errno(void);
extern long write(int,const void *,U79);
typedef int (*Kill79)(int,int);
static Kill79 originals79[2];
static U79 bases79[2];
static int fd79=-1;
static volatile unsigned records79;
static int equal79(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
typedef struct {char bytes[320];unsigned n;} Line79;
static void text79(Line79 *l,const char *s){while(*s&&l->n<319)l->bytes[l->n++]=*s++;}
static void hex79(Line79 *l,U79 v){text79(l,"0x");int started=0;for(int k=60;k>=0;k-=4){unsigned d=(v>>k)&15;if(d||started||!k){if(l->n<319)l->bytes[l->n++]="0123456789abcdef"[d];started=1;}}}
static void output79(Line79 *l){text79(l,"\n");unsigned p=0;while(p<l->n){long n=write(fd79,l->bytes+p,l->n-p);if(n<=0)break;p+=(unsigned)n;}fsync(fd79);}
static void record79(int which,int pid,int sig,U79 caller){
 int *error=__errno(),before=*error;
 if(__atomic_fetch_add(&records79,1,__ATOMIC_RELAXED)<16){
  Line79 l={{0},0};text79(&l,"termination79 library=");text79(&l,which?"greenbox":"game");
  text79(&l," base=");hex79(&l,bases79[which]);text79(&l," caller=");hex79(&l,caller);
  text79(&l," relative=");hex79(&l,caller-bases79[which]);text79(&l," pid=");hex79(&l,(unsigned)pid);
  text79(&l," signal=");hex79(&l,(unsigned)sig);output79(&l);
 }
 *error=before;
}
__attribute__((noinline)) static int game_kill79(int pid,int sig){record79(0,pid,sig,(U79)__builtin_return_address(0));return originals79[0](pid,sig);}
__attribute__((noinline)) static int green_kill79(int pid,int sig){record79(1,pid,sig,(U79)__builtin_return_address(0));return originals79[1](pid,sig);}
static int inspect79(Dl79 *info,U79 size,void *out){
 (void)size;unsigned *mask=out;if(!info->name)return 0;
 const char *name=info->name;for(const char *p=name;*p;p++)if(*p=='/')name=p+1;
 int which=equal79(name,"libeuropean-war-6w.so")?0:equal79(name,"libgreenbox.so")?1:-1;
 if(which<0||originals79[which])return 0;
 if(info->phnum!=(which?100:236))return 0;
 U79 slotva=which?0x28c548ul:0x8ed320ul;int protection=0,relro=0;
 for(unsigned i=0;i<info->phnum;i++){
  const Ph79 *p=info->phdr+i;
  if(p->type==1&&slotva>=p->vaddr&&slotva+8<=p->vaddr+p->memsz&&(p->flags&4)&&!(p->flags&1))protection=1|((p->flags&2)?2:0);
  if(p->type==0x6474e552&&slotva>=p->vaddr&&slotva+8<=p->vaddr+p->memsz)relro=1;
 }
 if(!protection)return 0;if(relro)protection=1;
 int page=getpagesize();if(page!=4096&&page!=16384&&page!=65536)return 0;
 Kill79 *slot=(Kill79 *)(info->addr+slotva);Kill79 original=*slot;
 if(!original||original==game_kill79||original==green_kill79)return 0;
 U79 start=(U79)slot&~((U79)page-1);
 if(mprotect((void *)start,(U79)page,protection|2))return 0;
 originals79[which]=original;bases79[which]=info->addr;
 __atomic_store_n(slot,which?green_kill79:game_kill79,__ATOMIC_RELEASE);
 if(mprotect((void *)start,(U79)page,protection)){
  __atomic_store_n(slot,original,__ATOMIC_RELEASE);mprotect((void *)start,(U79)page,protection);originals79[which]=0;return 0;
 }
 *mask|=1u<<which;return 0;
}
void install_termination79(int fd){
 if(fd<0)return;fd79=fd;int *error=__errno(),before=*error;unsigned mask=0;
 dl_iterate_phdr(inspect79,&mask);
 Line79 l={{0},0};text79(&l,"termination-observer79 mask=");hex79(&l,mask);output79(&l);
 *error=before;
}
