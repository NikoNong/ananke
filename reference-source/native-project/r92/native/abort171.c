/* Observe only this ELF's existing termination imports, before forwarding
 * unchanged to bionic. Normal call context only; no signal-stack walk, /proc,
 * allocation, logging service, unwind library or recovery path. */
#pragma clang section text=".text147" rodata=".rodata147"
typedef unsigned long A171;
typedef unsigned U171;

static U171 put171(char *out,U171 n,U171 cap,const char *s){
 while(*s&&n<cap)out[n++]=*s++;
 return n;
}
static U171 hex171(char *out,U171 n,U171 cap,A171 value){
 n=put171(out,n,cap,"0x");int started=0;
 for(int shift=60;shift>=0;shift-=4){
  unsigned digit=(unsigned)(value>>shift)&15;
  if(digit||started||!shift){
   if(n<cap)out[n++]="0123456789abcdef"[digit];started=1;
  }
 }
 return n;
}

/* kind: 1=abort, 2=android_set_abort_message, 3=__stack_chk_fail.
 * Two truncating, fixed-size snapshots avoid an unbounded append log. PID and
 * monotonic time keep an older message distinguishable from the current abort.
 * The original nullable message remains intact and is still passed to bionic;
 * at most 512 bytes are read from that documented argument in this observer. */
__attribute__((used))
void abort_record171(U171 kind,A171 caller,const char *message,A171 base){
 if(kind<1||kind>3)return;
 const char *root=(const char *)(base+0x9600e0);
 char path[352];U171 n=0;
 if(root[0]!='/')return;
 while(n<255&&root[n]){
  if((unsigned char)root[n]<32)return;
  path[n]=root[n];n++;
 }
 if(root[n])return;
 if(path[n-1]!='/')path[n++]='/';
 if(kind==2)n=put171(path,n,sizeof(path)-1,"crownless-abort-message171.log");
 else n=put171(path,n,sizeof(path)-1,"crownless-abort-origin171.log");
 path[n]=0;

 int *error=((int *(*)(void))(*(A171 *)(base+0x8f0ea8)))();
 int saved_error=*error;
 char out[768];n=put171(out,0,sizeof(out),"Crownless native abort R171\npid=");
 int pid=((int (*)(void))(*(A171 *)(base+0x8eff30)))();
 n=hex171(out,n,sizeof(out),(unsigned)pid);
 long time[2]={0,0};
 int clock_result=((int (*)(int,long *))(base+0x159520))(1,time);
 n=put171(out,n,sizeof(out)," monotonic_ms=");
 n=hex171(out,n,sizeof(out),clock_result?0:(A171)time[0]*1000+(A171)time[1]/1000000);
 n=put171(out,n,sizeof(out)," kind=");
 if(kind==1)n=put171(out,n,sizeof(out),"abort");
 if(kind==2)n=put171(out,n,sizeof(out),"android_set_abort_message");
 if(kind==3)n=put171(out,n,sizeof(out),"__stack_chk_fail");
 n=put171(out,n,sizeof(out)," caller_offset=");
 if(caller>=base&&caller-base<0x10000000ul)
  n=hex171(out,n,sizeof(out),caller-base);
 else n=put171(out,n,sizeof(out),"outside-library");
 n=put171(out,n,sizeof(out),"\n");
 if(kind==2){
  n=put171(out,n,sizeof(out),"message=");
  U171 count=0;
  if(!message)n=put171(out,n,sizeof(out),"(null)");
  else for(;count<512;count++){
   unsigned char c=(unsigned char)message[count];if(!c)break;
   /* Keep a fatal message from injecting extra diagnostic records. */
   if(c<32||c==127)c=' ';
   if(n<sizeof(out))out[n++]=(char)c;
  }
  n=put171(out,n,sizeof(out),"\nmessage_limit_reached=");
  n=put171(out,n,sizeof(out),count==512?"1\n":"0\n");
 }
 /* Same private-file APIs as the existing engine161 snapshot. O_NOFOLLOW,
  * O_CLOEXEC, O_TRUNC | O_CREAT | O_WRONLY; no new platform import. */
 int fd=((int (*)(const char *,int,...))(base+0x1564a0))(path,0xa0241,0600);
 if(fd>=0){
  U171 written=0;
  for(U171 attempts=0;written<n&&attempts<8;attempts++){
   long got=((long (*)(int,const void *,A171))(base+0x155ec0))(fd,out+written,n-written);
   if(got<=0||got>(long)(n-written))break;
   written+=(U171)got;
  }
  ((int (*)(int))(base+0x157760))(fd);
 }
 *error=saved_error;
}
