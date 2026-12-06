/* Bounded application-owned breadcrumbs, on the game thread only.
 * No signal-time reads, font execution, dynamic text or private memory scan.
 * A file descriptor is open for two GUI passes after entry/a speed click.
 * Each complete ASCII record is one small write; normal frames write nothing.
 */
#pragma clang section text=".text147" rodata=".rodata147"
#include "ui50.h"
#include "perf_q.h"
/* Q-e: a speed click (any arm other than the engine161 world load, reason 1)
 * writes a bounded summary: the arm record, the rate52 marks 6/7/8, phase 3/4/5
 * records only for top-level widgets (GUI root and forms) and the speed key
 * widgets lbl_rate52 / speed_panel90, and one phase-2 record per GUI pass whose
 * spare fields carry that pass's phase 3/4/5 counts and the unwritten count.
 * At most SUMMARY_RECORDS171 records per click, same file and record format.
 * Per-widget records for a speed click exist only in a build compiled with
 * CROWNLESS_LAYOUT_DETAIL171=1. There is no runtime switch: no property, file
 * or setting is read. The world-load trace (reason 1) is unchanged. */
#ifndef CROWNLESS_LAYOUT_DETAIL171
#define CROWNLESS_LAYOUT_DETAIL171 0
#endif
#define SUMMARY_RECORDS171 16u
#define KEY_LBL_RATE52 0xd0a6eb2bu    /* FNV-1a("lbl_rate52") */
#define KEY_SPEED_PANEL90 0x8e78b574u /* FNV-1a("speed_panel90") */
typedef unsigned long A;
typedef unsigned U;
#define MAGIC171 0x1711a701u
_Static_assert(sizeof(Ui50)<=0x19000,"UI state must end before campaign state");
static LayoutTrace171 *state171(A b){return &((Ui50*)(b+UI50_OFFSET))->layout_trace171;}
static A clean171(A p){return p&0x00fffffffffffffful;}
static int *error171(A b){return ((int*(*)(void))(*(A*)(b+0x8f0ea8)))();}
static void close171(LayoutTrace171*s,A b){
 int fd=s->fd;s->fd=-1;s->budget=0;s->frames=0;
 if(fd>=0)((int(*)(int))(*(A*)(b+0x8ec018)))(fd);
}
static U hash171(A widget){
 if(!widget)return 0;
 const unsigned char *str=(void*)(clean171(widget)+0xd0);
 str=(*str&1)?*(const unsigned char**)(str+16):str+1;
 U hash=2166136261u;
 if(str)for(U i=0;i<96&&str[i];i++)hash=(hash^str[i])*16777619u;
 return hash;
}
static void hex171(char*out,U value){
 static const char digits[]="0123456789abcdef";
 for(U i=0;i<8;i++)out[i]=digits[(value>>(28-4*i))&15];
}
/* seq phase id parent vtable width-bits height-bits flags density-bits, 81 bytes.
 * All addresses are reduced to module-relative type identifiers. */
static void emit171(LayoutTrace171*s,U phase,U id,U parent,U kind,U width,U height,U flags,A b){
 if(s->fd<0||!s->budget||s->busy)return;
 s->busy=1;U density=*(U*)clean171(*(A*)(b+0x8f3ce8));
 U fields[9]={++s->sequence,phase,id,parent,kind,width,height,flags,density};
 char line[81];for(U i=0;i<9;i++){hex171(line+i*9,fields[i]);line[i*9+8]=i==8?'\n':' ';}
 long n=((long(*)(int,const void*,A))(*(A*)(b+0x8eb3c8)))(s->fd,line,sizeof(line));
 if(n!=(long)sizeof(line)||!--s->budget)close171(s,b);
 s->busy=0;
}
void layout_trace_arm171(U reason,A b){
 int*err=error171(b),saved=*err;LayoutTrace171*s=state171(b);
 if(s->magic==MAGIC171&&s->fd>=0)close171(s,b);
 *s=(LayoutTrace171){MAGIC171,0,0,0,-1,0};
 TraceQ*q=trace_q(b);q->summary=!CROWNLESS_LAYOUT_DETAIL171&&reason!=1;
 q->count[0]=q->count[1]=q->count[2]=0;q->suppressed=0;
 const char*root=(const char*)(b+0x9600e0);char path[320];U n=0;
 if(root[0]!='/')goto done;
 while(root[n]&&n<255){if((unsigned char)root[n]<32)goto done;path[n]=root[n];n++;}
 if(root[n])goto done;if(path[n-1]!='/')path[n++]='/';
 static const char leaf[]="crownless-layout171.log";
 for(U i=0;i<sizeof(leaf);i++)path[n+i]=leaf[i];
 s->fd=((int(*)(const char*,int,int))(*(A*)(b+0x8eb6b8)))(path,0xa0241,0600);
 if(s->fd<0)goto done;
 s->budget=q->summary?SUMMARY_RECORDS171:4096;s->frames=2;
 /* pid comes from the existing engine import, not /proc. */
 U pid=((U(*)(void))(*(A*)(b+0x8eff30)))();
 emit171(s,1,reason,pid,0,0,0,0,b);
done:*err=saved;
}
void layout_trace_cancel171(A b){
 LayoutTrace171*s=state171(b);if(s->magic!=MAGIC171||s->fd<0)return;
 int*err=error171(b),saved=*err;close171(s,b);*err=saved;
}
void layout_trace_mark171(U phase,U value,A b){
 LayoutTrace171*s=state171(b);if(s->magic!=MAGIC171||!s->frames||s->fd<0)return;
 /* Summary: keep one record per remaining GUI pass in reserve. */
 if(trace_q(b)->summary&&s->budget<=s->frames)return;
 int*err=error171(b),saved=*err;emit171(s,phase,value,0,0,0,0,0,b);*err=saved;
}
void layout_trace_done171(A b){
 LayoutTrace171*s=state171(b);if(s->magic!=MAGIC171||!s->frames||s->fd<0)return;
 int*err=error171(b),saved=*err;TraceQ*q=trace_q(b);
 if(q->summary){
  emit171(s,2,s->frames,q->count[0],q->count[1],q->count[2],q->suppressed,0,b);
  q->count[0]=q->count[1]=q->count[2]=0;q->suppressed=0;
 }else emit171(s,2,s->frames,0,0,0,0,0,b);
 if(s->frames&&!--s->frames)close171(s,b);*err=saved;
}
void widget_trace171(A widget,const float*size,U phase){
 A b=ui_base50();LayoutTrace171*s=state171(b);
 if(s->magic!=MAGIC171||!s->frames||s->fd<0)return;
 int*err=error171(b),saved=*err;
 A w=clean171(widget),vt=clean171(*(A*)w),parent=clean171(*(A*)(w+0x118));
 U id=hash171(w);
 TraceQ*q=trace_q(b);
 if(q->summary){
  if(phase>=3&&phase<=5)q->count[phase-3]++;
  A grand=parent?clean171(*(A*)(parent+0x118)):0;
  int key=!parent||!grand||id==KEY_LBL_RATE52||id==KEY_SPEED_PANEL90;
  if(!key||s->budget<=s->frames){q->suppressed++;*err=saved;return;}
 }
 U p=hash171(parent),kind=vt>=b&&vt-b<0x10000000ul?(U)(vt-b):0;
 U width=((const U*)size)[0],height=((const U*)size)[1];
 U flags=(U)*(unsigned char*)(w+0x7c)|((U)*(unsigned char*)(w+0x154)<<8)|((U)*(unsigned char*)(w+0x35)<<16);
 emit171(s,phase,id,p,kind,width,height,flags,b);*err=saved;
}
