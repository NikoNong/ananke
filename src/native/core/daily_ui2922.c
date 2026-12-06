/* A successful original clock recovery rebuilds the board, but leaves its
 * previous clock-error message visible. Clear only that exact localized wait
 * prefix after the original data/clock/error guards say recovery succeeded.
 * No task generation, wallet, reward, timer or disk operation is replaced. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "daily_ui2922.h"
typedef unsigned long P;
typedef unsigned U;
static P clean(P p){return p&0x00fffffffffffffful;}
static P ptr(P p,U off){return p?*(P*)(clean(p)+off):0;}
static int visible(P p){return p&&*(unsigned char*)(clean(p)+0x154);}
static const char*str(P p){
 const unsigned char*q=(const void*)clean(p);
 return (q[0]&1)?(const char*)ptr(p,16):(const char*)q+1;
}
static int prefix(const char*s,const char*p){
 if(!s||!p||!p[0])return 0;
 for(U i=0;i<512;i++){if(!p[i])return 1;if(s[i]!=p[i])return 0;}
 return 0;
}
__attribute__((used)) void daily_ui_tick2922(P kernel,P b){
 if(!kernel||*(U*)(b+0x78046dc)!=2||!*(unsigned char*)(b+0x9516f1c)||
    *(U*)(b+0x9800004)||*(U*)(b+0x780225c)!=0x32334c43u)return;
 P scene=*(P*)(b+0x9516f10),form=*(P*)(b+0x9516f28);
 if(!scene||!form||clean(ptr(scene,8))!=clean(kernel)||
    clean(ptr(scene,0x60))!=clean(form)||!visible(form))return;
 P label=((P(*)(P,const char*))(b+0x2e51c4))(form,"sen84_message");
 if(!label||!visible(label)||clean(ptr(label,0))!=b+0x8d1f28)return;
 const char*text=str(clean(label)+0x1f0);
 if(!text||!text[0])return;
 const char*(*lookup)(const char*)=(void*)(b+0x8010000);
 const char*wait=lookup("repair137.task5");
 int pending=!prefix(wait,"repair137.task5")&&prefix(text,wait);
 if(!pending){
  wait=lookup("senate.message7");
  pending=!prefix(wait,"senate.message7")&&prefix(text,wait);
 }
 if(!pending)return;
 /* Uses only the original server/monotonic clock, never device wall time. */
 if(!((int(*)(void))(b+0x80903b4))())return;
 const char*ready=lookup("senate.message1");
 ((void(*)(P,const char*))(b+0x2eb5b4))(label,
    ready&&!prefix(ready,"senate.message1")?ready:"");
}
