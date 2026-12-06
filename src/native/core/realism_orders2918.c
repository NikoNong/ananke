/* Last normal move/attack submission gate. Never writes the pending command,
 * unit, resources, RNG or receipt. Route advancement belongs to the planner. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "realism_orders2918.h"
#include "difficulty2918.h"
#include "vision2918.h"
typedef unsigned long P;
static P clean(P p){return p&0x00fffffffffffffful;}
static P ptr(P p,unsigned o){return p?clean(*(P*)(clean(p)+o)):0;}
__attribute__((used)) int realism_orders_allow2918(P country,P command,P b){
 if(!vision2918_active(b))return 1;
 country=clean(country);command=clean(command);
 if(!country||!command)return 1; /* Original author null-input checks. */
 unsigned kind=*(unsigned*)command;
 if(kind!=1&&kind!=3)return 1; /* Non-move/attack commands retain original dispatch. */
 P kernel=((P(*)(void))(b+0x1dcb3c))();
 P world=kernel?clean(((P(*)(P,const char*))(b+0x1dd674))(kernel,"Battle")):0;
 P map=ptr(world,0x288);
 if(!world||!map||ptr(world,8)!=clean(kernel)||ptr(country,0x3e0)!=map)return 1;
 int source=*(int*)(command+4),target=*(int*)(command+8);
 if(source<0||target<0)return 0;
 P from=clean(((P(*)(P,int))(b+0x1b9948))(*(P*)(world+0x288),source));
 P to=clean(((P(*)(P,int))(b+0x1b9948))(*(P*)(world+0x288),target));
 if(!from||!to||ptr(from,0x1d0)!=map||ptr(to,0x1d0)!=map)return 0;
 P army=ptr(from,0x128);
 if(!army||ptr(army,0xd0)!=from||ptr(army,0x28)!=country||*(int*)(army+0x44)<=0)return 0;
 if(vision2918_visible(country,to,b))return 1;
 /* The human may march beyond present observation using only the existing
  * selected army's legal empty destination. Blind attacks and AI orders
  * retain their observation gate, including replay/nonselected commands. */
 if(kind!=1||ptr(to,0x128)||ptr(map,0x60)!=from)return 0;
 P manager=ptr(world,0x290);
 return manager&&clean(((P(*)(P))(b+0x1b7578))(manager))==country&&
        clean(((P(*)(P))(b+0x1b74dc))(manager))==country&&
        ((int(*)(P,int))(b+0x1bba40))(map,target);
}

extern P ui_base50(void);
__attribute__((used)) int conquest_population_capacity2925(P country,int current){
 if(!country||current<=0)return current;
 P b=ui_base50(),kernel=((P(*)(void))(b+0x1dcb3c))();
 P world=kernel?clean(((P(*)(P,const char*))(b+0x1dd674))(kernel,"Battle")):0;
 P map=ptr(world,0x288);
 if(!world||*(int*)(world+0x1f4)!=2||*(unsigned char*)(world+0x254)||
    !map||ptr(country,0x3e0)!=map)return current;
 int bonus=current/6+(current%6!=0);
 if(bonus>32)bonus=32;
 return current>2147483647-bonus?2147483647:current+bonus;
}

/* Called only by the author-controlled AI-turn overview, after its current
 * world, observer, skip mode and viewport checks. Manual pinch and campaign
 * cameras never enter this branch. The input rectangle contains atlas padding. */
__attribute__((used)) void overview_bounds2925(P camera,float out[4],const float authored[4]){
 for(unsigned i=0;i<4;i++)out[i]=authored[i];
 P b=ui_base50();
 P world=ptr(b+0x20a0000,0x10),map=ptr(world,0x288);
 if(!world||!map||ptr(map,0x1d8)!=clean(camera)||*(int*)(world+0x1f4)!=2)return;
 int x=*(int*)(world+0x30),y=*(int*)(world+0x34);
 int w=*(int*)(world+0x38),h=*(int*)(world+0x3c);
 int mw=*(int*)(map+0x178),mh=*(int*)(map+0x17c);
 if(x<0||y<0||w<3||h<3||mw<1||mw>4096||mh<1||mh>4096||x>mw-w||y>mh-h)return;
 float left=1.e9f,top=1.e9f,right=-1.e9f,bottom=-1.e9f;
 int ys[4]={y,y+1,y+h-2,y+h-1};
 for(unsigned j=0;j<4;j++)for(unsigned side=0;side<2;side++){
  P a=clean(((P(*)(P,int,int))(b+0x1b9ca8))(map,side?x+w-1:x,ys[j]));
  if(!a||ptr(a,0x1d0)!=map)return;
  float px=(float)*(int*)(a+0xc),py=(float)*(int*)(a+0x10);
  if(px<left)left=px;if(px>right)right=px;
  if(py<top)top=py;if(py>bottom)bottom=py;
 }
 float oldRight=authored[0]+authored[2],oldBottom=authored[1]+authored[3];
 if(left<authored[0])left=authored[0];if(right>oldRight)right=oldRight;
 if(top<authored[1])top=authored[1];if(bottom>oldBottom)bottom=oldBottom;
 if(!(right-left>=108.f&&bottom-top>=96.f))return;
 out[0]=left;out[1]=top;out[2]=right-left;out[3]=bottom-top;
}
