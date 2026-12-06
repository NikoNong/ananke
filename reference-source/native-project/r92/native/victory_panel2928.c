#pragma clang section text=".textpresentation2928" rodata=".ropresentation2928"
#include "victories2928.h"
#include "east95_route_tiles.h"
#include "ui50.h"
extern unsigned append92(char *,unsigned,unsigned,const char *);
extern unsigned number92(char *,unsigned,unsigned,unsigned);
extern int victory_choice_state2928(VPtr2928,VPtr2928);
extern int victory_choice_action2928(VPtr2928,VPtr2928,unsigned);
typedef unsigned long P;
typedef unsigned U;
static P clean(P p){return p&0x00ffffffffffffffUL;}
static P ptr(P p,U o){return p?clean(*(const P*)(clean(p)+o)):0;}
static U word(P p,U o){return *(const U*)(clean(p)+o);}
static void add(char *s,U *n,U cap,const char *v){*n=append92(s,*n,cap,v);}
static void digit(char *s,U *n,U cap,U value){*n=number92(s,*n,cap,value);}
unsigned victory_format2928(const VictoryProgress2928 *v,U en,U preview,U page,U rows,char *s,U cap){
 if(!v||!cap||!s)return 0;
 s[0]=0;en=!!en;U n=0;
 add(s,&n,cap,en?"Military victory: cities ":"军事终局：城市 ");
 if(!preview){digit(s,&n,cap,v->ownedCities);add(s,&n,cap,"/");}digit(s,&n,cap,v->minCities);
 add(s,&n,cap,en?"; foreign captures ":"；新拓 ");if(!preview){digit(s,&n,cap,v->capturedForeign);add(s,&n,cap,"/");}digit(s,&n,cap,v->minCaptures);add(s,&n,cap,"\n");
 add(s,&n,cap,en?"Strategic centres ":"战略中心 ");if(!preview){digit(s,&n,cap,v->heldAnchors);add(s,&n,cap,"/");}digit(s,&n,cap,v->needCities);
 add(s,&n,cap,en?"; listed powers defeated ":"；击败名单势力 ");if(!preview){digit(s,&n,cap,v->defeatedOpponents);add(s,&n,cap,"/");}digit(s,&n,cap,v->needOpponents);add(s,&n,cap,"\n");
 add(s,&n,cap,en?"Hold ":"连续稳固 ");if(!preview){digit(s,&n,cap,v->hold);add(s,&n,cap,"/");}digit(s,&n,cap,v->needHold);
 add(s,&n,cap,en?" own turns; earliest turn ":" 个本人回合；最早第 ");digit(s,&n,cap,v->minTurn);if(!en)add(s,&n,cap," 回合");add(s,&n,cap,"\n");
 add(s,&n,cap,en?"Nearby-city goals are milestones only.":"附近城镇仅作阶段目标，不结算。");
 if(!preview&&v->stageComplete)add(s,&n,cap,en?" Achieved.":" 已达成。");add(s,&n,cap,"\n");
 if(!preview){add(s,&n,cap,en?"Military campaign score: ":"军事战役评分：");digit(s,&n,cap,v->strategicScore);add(s,&n,cap,en?" (rechecked on settlement)\n":"（结算时重算）\n");}
 if(v->oldMap){add(s,&n,cap,en?"Required cities are unavailable; this route cannot settle yet.":"所需城市当前不可用，本路线暂不能结算。");add(s,&n,cap,"\n");}
 if(v->unsupportedIdentity){add(s,&n,cap,en?"This country's saved identity does not match this route or its legal declarations.":"当前存档国家身份不符合本路线及其合法宣称，暂不能结算。");add(s,&n,cap,"\n");}
 if(!rows)rows=1;U total=v->anchorCount;
 for(U i=0;i<v->claimCount;i++)total+=2+v->claims[i].coreCount;
 U pages=total?(total+rows-1)/rows:1;
 if(page>=pages)page=pages-1;
 U first=page*rows;
 for(U i=first;i<v->anchorCount&&i-first<rows;i++){
  add(s,&n,cap,(v->requiredMask&(1u<<i))?(en?"Required · ":"必守 · "):(v->strategicMask&(1u<<i))?(en?"Centre · ":"中心 · "):(en?"Milestone · ":"阶段 · "));
  if(!preview){
   const char *status=v->heldMask&(1u<<i)?(en?"Held  ":"已控制　"):v->availableMask&(1u<<i)?(en?"To take  ":"待控制　"):(en?"Off map  ":"旧图暂无　");
   add(s,&n,cap,status);
  }else add(s,&n,cap,"· ");
  add(s,&n,cap,v->cities[i][en]);
  add(s,&n,cap,"  (");digit(s,&n,cap,east95_x(v->tiles[i]));add(s,&n,cap,", ");digit(s,&n,cap,east95_y(v->tiles[i]));add(s,&n,cap,")");
  add(s,&n,cap,"\n");
 }
 U line=v->anchorCount;
 for(U j=0;j<v->claimCount;j++){
  const VictoryClaim2936*q=v->claims+j;
  if(line>=first&&line-first<rows){add(s,&n,cap,en?"Alternative formation: ":"建国/复兴路线：");add(s,&n,cap,q->title[en]);
   if(!preview)add(s,&n,cap,q->completedClaim?(en?" [declared]":"（已宣称）"):(en?" [not declared]":"（待宣称）"));add(s,&n,cap,"\n");}line++;
  if(line>=first&&line-first<rows){add(s,&n,cap,en?"Cities ":"城市 ");digit(s,&n,cap,q->minCities);add(s,&n,cap,en?", captures ":"，新拓 ");digit(s,&n,cap,q->minCaptures);
   add(s,&n,cap,en?", listed powers ":"，击败名单势力 ");digit(s,&n,cap,q->needOpponents);add(s,&n,cap,en?"; all cores + hold ":"；全核心 + 稳固 ");
   if(!preview){digit(s,&n,cap,q->hold);add(s,&n,cap,"/");}digit(s,&n,cap,v->needHold);add(s,&n,cap,"\n");}line++;
  for(U k=0;k<q->coreCount;k++,line++)if(line>=first&&line-first<rows){
   add(s,&n,cap,en?"Core · ":"核心 · ");if(!preview)add(s,&n,cap,(q->heldMask&(1u<<k))?(en?"Held  ":"已控制　"):(en?"To take  ":"待控制　"));
   add(s,&n,cap,q->cities[k][en]);add(s,&n,cap,"\n");
  }
 }
 return pages;
}
static P find(P b,P parent,const char *id){return parent?((P(*)(P,const char*))(b+0x2e51c4))(parent,id):0;}
static int shown(P p){return p&&*(unsigned char*)(clean(p)+0x154);}
static int visible(P b,P p,int value){if(!p||shown(p)==!!value)return 0;((void(*)(P,int))(b+0x2e5740))(p,value);return 1;}
static int equal(float a,float b){float d=a-b;return d>-.02f&&d<.02f;}
static int place(P b,P p,float x,float y,float w,float h){
 if(!p)return 0;P q=clean(p);
 if(equal(*(float*)(q+0x5c),x)&&equal(*(float*)(q+0x60),y)&&equal(*(float*)(q+0x3c),w)&&equal(*(float*)(q+0x40),h)&&!word(q,0x54)&&word(q,0x58)==2)return 0;
 float margin[4]={x,y,0,0};
 ((void(*)(P,float,float))(b+0x2e5ce8))(p,w,h);((void(*)(P,int))(b+0x2e5c1c))(p,0);
 ((void(*)(P,int))(b+0x2e5c68))(p,2);((void(*)(P,const float*))(b+0x2e4e64))(p,margin);return 1;
}
static void text(P b,P p,const char *value){
 if(!p)return;
 U h=2166136261u;for(const unsigned char*s=(const unsigned char*)value;*s;s++)h=(h^*s)*16777619u;
 U *old=(U*)(clean(p)+0x1a0);if(*old==h)return;
 ((void(*)(P,const char*))(b+0x2eb5b4))(p,value);*old=h;
}
static P *state(P p){return (P*)(clean(p)+0x1a0);}
static int english(P b){return *(const unsigned char*)(b+JL_PLATE_LANG110)==2;}
static unsigned long now(P b){
 long t[2]={0,0};if(((int(*)(int,long*))(b+0x159520))(1,t))return 0;
 return (P)t[0]*1000+(P)t[1]/1000000;
}
static void refresh(P form,P w,P b,U rows,int force,U choice,int failed){
 P panel=find(b,form,"victory2928_panel"),readout=find(b,panel,"victory2928_details");
 if(!panel||!readout||!shown(panel))return;
 P data=find(b,panel,"victory2928_page"),stamp=find(b,panel,"victory2928_clock"),scope=find(b,panel,"victory2928_world");
 if(!data||!stamp||!scope)return;
 if(*state(scope)!=w){visible(b,panel,0);return;}
 int en=english(b);
 P time=now(b);P old=*state(stamp);
 U page=(U)*state(data),lastRows=(U)(*state(data)>>32);
 if(!force&&lastRows==rows&&old&&time>=old&&time-old<400)return;
 *state(stamp)=time;char buffer[2048];VictoryProgress2928 view;
 U pages=1;
 if(choice==1||choice==2){
  U len=0;buffer[0]=0;
  if(victory_progress2928(w,b,&view)){
   const char*achieved=view.qualifiedKind>1&&view.qualifiedKind-2<view.claimCount?view.claims[view.qualifiedKind-2].title[en]:view.title[en];
   add(buffer,&len,sizeof(buffer),achieved);add(buffer,&len,sizeof(buffer),"\n\n");
  }
  if(failed)add(buffer,&len,sizeof(buffer),en?"Could not save your choice. Please try again.":"这次没能保存选择。请再点一次。");
  else add(buffer,&len,sizeof(buffer),en?"Claim victory to end this game. Continue campaign to stay on the map. You can claim later from Conquest objectives.":"结算胜利会结束本局。想接着打，就选「继续战役」。之后可以回到「征服目标」结算。");
  text(b,find(b,panel,"victory2928_title"),en?"Conquest objective achieved":"征服目标已达成");
  text(b,find(b,panel,"victory2928_continue_text"),en?"Continue campaign":"继续战役");
  text(b,find(b,panel,"victory2928_claim_text"),en?"Claim victory":"结算胜利");
 }else if(victory_progress2928(w,b,&view)){
  pages=victory_format2928(&view,en,0,page,rows,buffer,sizeof(buffer));
  text(b,find(b,panel,"victory2928_title"),view.title[en]);
 }else{
  text(b,find(b,panel,"victory2928_title"),en?"Conquest objectives":"征服目标");
  const char *unavailable=en?"This save uses the original conquest victory conditions.":"这个战局沿用原有征服胜利条件。";
  append92(buffer,0,sizeof(buffer),unavailable);
 }
 if(!pages)pages=1;if(page>=pages)page=pages-1;
 *state(data)=page|((P)rows<<32);
 text(b,readout,buffer);
 text(b,find(b,panel,"victory2928_help"),en?"Captures count foreign opening cities. Defeat listed centre owners, including all their corps, and hold their centres.":"新拓只计开局他国城市。击败名单势力须控制下列中心，并消灭其所属国家全部军团。");
 text(b,find(b,panel,"victory2928_prev_text"),en?"Previous":"上一页");
 text(b,find(b,panel,"victory2928_next_text"),en?"Next":"下一页");
 text(b,find(b,panel,"victory2928_close_text"),en?"Close":"关闭");
 visible(b,find(b,panel,"victory2928_prev"),page>0);
 visible(b,find(b,panel,"victory2928_next"),page+1<pages);
 char pager[32]={0};U n=number92(pager,0,sizeof(pager),page+1);n=append92(pager,n,sizeof(pager)," / ");number92(pager,n,sizeof(pager),pages);
 P pagerLabel=find(b,panel,"victory2928_pager");text(b,pagerLabel,pager);visible(b,pagerLabel,pages>1);
}
static float smaller(float a,float b){return a<b?a:b;}
int victory_panel_fit2928(P root,P kernel,P b,float left,float top,float right,float bottom,int blocked){
 P source=find(b,root,"victory2928_open");if(!source)return 0;
 P w=clean(((P(*)(P,const char*))(b+0x1dd674))(kernel,"Battle"));
 int available=w&&ptr(w,8)==clean(kernel)&&word(w,0x1f4)==2&&!*(unsigned char*)(w+0x254)&&!*(unsigned char*)(w+0x255);
 int change=visible(b,source,available);
 P panel=find(b,root,"victory2928_panel");if(!panel)return change;
 if(!available)return visible(b,panel,0)|change;
 int open=shown(panel);
 if(!open&&blocked)return change;
 P poll=find(b,panel,"victory2928_poll");if(!poll)return change;
 P tick=now(b),last=*state(poll);
 if(!open&&last&&tick>=last&&tick-last<600)return change;
 P flag=find(b,panel,"victory2928_choice"),scope=find(b,panel,"victory2928_world");
 P page=find(b,panel,"victory2928_page"),clock=find(b,panel,"victory2928_clock");
 if(!flag||!scope||!page||!clock)return change;
 if(*state(scope)!=w){
  if(open){change|=visible(b,panel,0);open=0;}
  *state(scope)=w;*state(flag)=0;last=0;*state(clock)=0;
 }
 U phase=(U)(*state(flag)&7u);
 if(!last||!tick||tick<last||tick-last>=600){
  *state(poll)=tick;
  U next=(U)victory_choice_state2928(w,b);
  if(next!=phase){*state(flag)=next;*state(clock)=0;}
  if(open&&(((phase==1||phase==2)&&!next)||next>=3))return visible(b,panel,0)|change;
  phase=next;
  if(!open&&phase==1){*state(page)=0;*state(clock)=0;change|=visible(b,panel,1);open=1;}
 }
 if(!open)return change;
 int offer=phase==1||phase==2;
 float gw=(float)word(kernel,0x68),gh=(float)word(kernel,0x6c);
 change|=place(b,panel,0,0,gw,gh);
 change|=place(b,find(b,panel,"victory2928_mask"),0,0,gw,gh);
 change|=place(b,find(b,panel,"victory2928_dim"),0,0,gw,gh);
 float width=smaller(810,right-left),height=smaller(514,bottom-top);
 float x=left+(right-left-width)*.5f,y=top+(bottom-top-height)*.5f;
 P board=find(b,panel,"victory2928_board");change|=place(b,board,x,y,width,height);
 change|=place(b,find(b,board,"victory2928_background"),0,0,width,height);
 change|=place(b,find(b,board,"victory2928_shield"),0,0,width,height);
 float pad=width<500?12:22;
 change|=place(b,find(b,board,"victory2928_title"),pad,8,width-2*pad-72,38);
 change|=place(b,find(b,board,"victory2928_close"),width-78,8,68,38);
 int compact=height<329;
 float detailHeight=height-(offer?118:(compact?98:143));
 if(detailHeight<36)detailHeight=36;
 change|=place(b,find(b,board,"victory2928_details"),pad,49,width-2*pad,detailHeight);
 change|=visible(b,find(b,board,"victory2928_help"),!offer&&!compact);
 change|=place(b,find(b,board,"victory2928_help"),pad,height-89,width-2*pad,38);
 change|=place(b,find(b,board,"victory2928_prev"),pad,height-45,82,37);
 change|=place(b,find(b,board,"victory2928_next"),width-pad-82,height-45,82,37);
 change|=place(b,find(b,board,"victory2928_pager"),(width-80)*.5f,height-45,80,37);
 const char *const buttons[]={"victory2928_continue","victory2928_claim"};
 const char *const captions[]={"victory2928_continue_text","victory2928_claim_text"};
 float bw=smaller(194,(width-pad*2-12)*.5f),start=(width-2*bw-12)*.5f;
 for(U i=0;i<2;i++){
  P btn=find(b,board,buttons[i]);change|=visible(b,btn,offer);
  if(offer){
   change|=place(b,btn,start+i*(bw+12),height-56,bw,44);
   change|=place(b,find(b,btn,captions[i]),3,1,bw-6,42);
  }
 }
 U lines=detailHeight>28?(U)((detailHeight-7)/27):1;
 /* Set aside space for both count headings and the historical-map note. */
 U rows=lines>7?lines-7:1;if(rows>8)rows=8;
 refresh(root,w,b,rows,0,phase,(*state(flag)&8u)!=0);return change;
}
static int matches(const char *s,const char *t){while(*s&&*s==*t){s++;t++;}return *s==*t;}
static const char *id(P w){P p=clean(w)+0xd0;return *(unsigned char*)p&1?(const char*)ptr(p,16):(const char*)(p+1);}
static void choose(P panel,P scene,P b,U decision){
 P flag=find(b,panel,"victory2928_choice"),scope=find(b,panel,"victory2928_world"),clock=find(b,panel,"victory2928_clock"),poll=find(b,panel,"victory2928_poll");
 if(!flag||!scope||!clock||!poll||!shown(panel))return;
 P w=ptr(scene,0x2d0);
 if(!w||w!=*state(scope)){visible(b,panel,0);return;}
 U phase=(U)(*state(flag)&7u);
 if(decision==2&&phase!=1&&phase!=2)return;
 if(phase==1||(phase==2&&decision==2)){
  if(!victory_choice_action2928(scene,b,decision)){
   *state(flag)=phase|8u;*state(clock)=0;*state(poll)=0;return;
  }
 }
 visible(b,panel,0);*state(poll)=0;*state(flag)=0;
}
int victory_panel_close2928(P root,P scene,P b){
 P panel=find(b,root,"victory2928_panel");if(!shown(panel))return 0;
 choose(panel,scene,b,1);return 1;
}
static void event(P k,P source,P scene){
 P b=ui_base50(),form=ptr(scene,0x60);
 if(!form||!k||ptr(scene,8)!=clean(k)||!source)return;
 P p=find(b,form,"victory2928_panel"),data=find(b,p,"victory2928_page"),clock=find(b,p,"victory2928_clock"),scope=find(b,p,"victory2928_world");
 if(!p||!data||!clock||!scope)return;
 const char *key=id(source);
 if(matches(key,"victory2928_close")||matches(key,"victory2928_mask")||matches(key,"victory2928_continue")){victory_panel_close2928(form,scene,b);return;}
 if(matches(key,"victory2928_claim")){choose(p,scene,b,2);return;}
 P w=ptr(scene,0x2d0);
 if(!w||w!=clean(((P(*)(P,const char*))(b+0x1dd674))(k,"Battle"))||word(w,0x1f4)!=2)return;
 if(matches(key,"victory2928_open")){
  P flag=find(b,p,"victory2928_choice"),poll=find(b,p,"victory2928_poll");if(!flag||!poll)return;
  *state(flag)=0;*state(poll)=0;*state(data)=0;*state(scope)=w;visible(b,p,1);
 }
 else if(shown(p)&&*state(scope)==w){
  U page=(U)*state(data);if(matches(key,"victory2928_prev")){if(page)page--;}else if(matches(key,"victory2928_next"))page++;else return;
  *state(data)=page;
 }else return;
 *state(clock)=0;extern int battle_hud_fit176(P,P);battle_hud_fit176(form,b);
}
void victory_panel_bind2928(P scene,P b){
 static const char ids[][23]={"victory2928_open","victory2928_prev","victory2928_next","victory2928_mask","victory2928_close","victory2928_continue","victory2928_claim"};
 for(U i=0;i<sizeof(ids)/sizeof(*ids);i++)((void(*)(P,U,const char*,void(*)(P,P,P)))(b+0x1e5ba0))(scene,0,ids[i],event);
}
