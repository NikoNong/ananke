/* Early, read-only fault recording. No guard result or termination is changed.
 * Installed after the original game's libraries load and before Activity setup.
 * Android arm64 LP64 bionic ABI; signal writes only use async-signal-safe calls.
 */
typedef unsigned long U78;
typedef struct { unsigned type,flags; U78 offset,vaddr,paddr,filesz,memsz,align; } Ph78;
typedef struct { U78 addr; const char *name; const Ph78 *phdr; unsigned short phnum; } Dl78;
typedef struct { int flags; void (*handler)(int,void *,void *); U78 mask; void (*restorer)(void); } Act78;
_Static_assert(sizeof(Act78)==32,"bionic arm64 sigaction size");
_Static_assert(__builtin_offsetof(Act78,handler)==8,"bionic arm64 handler offset");
extern int dl_iterate_phdr(int (*)(Dl78 *,U78,void *),void *);
extern int sigaction(int,const Act78 *,Act78 *);
extern long write(int,const void *,U78);
extern int close(int),fsync(int),getpid(void),raise(int);
extern void install_termination79(int);
static int fd78=-1;
static volatile int handling78;
static const int signals78[6]={11,7,4,6,8,5};
static Act78 previous78[6];
static unsigned installed78;
typedef struct { char bytes[1024]; unsigned n; } Line78;
static void text78(Line78 *l,const char *s) { while(*s&&l->n<sizeof(l->bytes)-1)l->bytes[l->n++]=*s++; }
static void hex78(Line78 *l,U78 v) {
 text78(l,"0x");int started=0;
 for(int k=60;k>=0;k-=4){unsigned d=(v>>k)&15;if(d||started||k==0){if(l->n<sizeof(l->bytes)-1)l->bytes[l->n++]="0123456789abcdef"[d];started=1;}}
}
static void emit78(Line78 *l) {
 text78(l,"\n");unsigned done=0;
 while(done<l->n){long n=write(fd78,l->bytes+done,l->n-done);if(n<=0)break;done+=(unsigned)n;}
}
static int module78(Dl78 *p,U78 size,void *data) {
 (void)size;unsigned *count=data;if((*count)++>=512)return 1;
 Line78 l={{0},0};text78(&l,"module ");hex78(&l,p->addr);text78(&l," ");
 const char *name=p->name?p->name:"";for(const char *c=name;*c;c++)if(*c=='/')name=c+1;
 for(unsigned n=0;name[n]&&n<240;n++)l.bytes[l.n++]=name[n];
 emit78(&l);return 0;
}
static void fault78(int sig,void *info,void *context) {
 int index=-1;for(int i=0;i<6;i++)if(signals78[i]==sig)index=i;
 if(index<0)return;
 Act78 prior=previous78[index];
 if(!__atomic_exchange_n(&handling78,1,__ATOMIC_RELAXED)) {
  Line78 l={{0},0};text78(&l,"fault signal=");hex78(&l,(unsigned)sig);
  if(info){text78(&l," code=");hex78(&l,*(unsigned *)((char *)info+8));}
  if(context){
   /* bionic ucontext: mcontext at 176, regs at 184, sp=432, pc=440. */
   const U78 *regs=(const U78 *)((char *)context+184);
   text78(&l," pc=");hex78(&l,*(U78 *)((char *)context+440));
   text78(&l," lr=");hex78(&l,regs[30]);
   text78(&l," sp=");hex78(&l,*(U78 *)((char *)context+432));
   text78(&l," fp=");hex78(&l,regs[29]);
   text78(&l," x0=");hex78(&l,regs[0]);text78(&l," x1=");hex78(&l,regs[1]);
   text78(&l," x2=");hex78(&l,regs[2]);text78(&l," x3=");hex78(&l,regs[3]);
  }
  emit78(&l);fsync(fd78);
 }
 /* Restore all previous dispositions, then let the original handler/OS act.
  * SIGKILL cannot be caught. We only record an earlier native fault if present.
  */
 for(int i=0;i<6;i++)if(installed78&(1u<<i))sigaction(signals78[i],&previous78[i],0);
 if((U78)prior.handler==1)return;
 if(!prior.handler){raise(sig);return;}
 if((unsigned)prior.flags&0x80000000u){Act78 reset={0};sigaction(sig,&reset,0);}
 if(prior.flags&4)prior.handler(sig,info,context);
 else ((void (*)(int))prior.handler)(sig);
}
__attribute__((visibility("default")))
int Java_cn_lucian_ttzl_patch_SpeedBridge_nativeStartupRecorder(void *env,void *clazz,int fd) {
 (void)env;(void)clazz;if(fd<0)return 0;
 if(fd78>=0){close(fd);return (int)installed78;}
 fd78=fd;unsigned count=0;
 Line78 l={{0},0};text78(&l,"startup-recorder78 pid=");hex78(&l,(unsigned)getpid());emit78(&l);
 dl_iterate_phdr(module78,&count);
 for(int i=0;i<6;i++){
  Act78 old={0};if(sigaction(signals78[i],0,&old))continue;
  previous78[i]=old;Act78 next=old;next.flags=(old.flags|4)&~(int)0x80000000u;next.handler=fault78;
  if(!sigaction(signals78[i],&next,0))installed78|=1u<<i;
 }
 Line78 result={{0},0};text78(&result,"installed-mask=");hex78(&result,installed78);emit78(&result);fsync(fd78);
 if(!installed78){close(fd78);fd78=-1;}
 else install_termination79(fd78);
 return (int)installed78;
}
