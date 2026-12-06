/* One live objective guide for all 24 Ember Chronicle scenarios. The panel
 * reads the current World and persisted stage event rows; it never advances
 * a round, creates troops, awards a star or rewrites an old save. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "campaign_mission2922.h"
#include "campaign_mission_data2922.h"
#include "raven_extract140.h"
#include "raven_routes139.h"
#include "raven_orders138.h"
#include "raven_story137.h"
#include "native_layout72.h"
typedef unsigned long P;
extern P ui_base50(void);
extern P create_menu_widget(P,P,const char*,unsigned,const char*);
extern unsigned append92(char*,unsigned,unsigned,const char*);
extern unsigned number92(char*,unsigned,unsigned,unsigned);
static P clean(P p){return p&0x00fffffffffffffful;}
static P ptr(P p,unsigned o){return p?*(P*)(clean(p)+o):0;}
static unsigned val(P p,unsigned o){return p?*(unsigned*)(clean(p)+o):0;}
static P find(P p,const char*n,P b){return p?((P(*)(P,const char*))(b+0x2e51c4))(p,n):0;}
static void show(P p,int on,P b){if(p)((void(*)(P,int))(b+0x2e5740))(p,on);}
static void text(P p,const char*s,P b){if(p)((void(*)(P,const char*))(b+0x2eb5b4))(p,s);}
static const Mission2922*spec(unsigned id){for(unsigned i=0;i<sizeof(mission_data2922)/sizeof(*mission_data2922);i++)if(mission_data2922[i].stage==id)return mission_data2922+i;return 0;}
int campaign_mission_supported2922(unsigned id){return spec(id)!=0;}
static P world(P k,P b){return k?((P(*)(P,const char*))(b+0x1dd674))(k,"Battle"):0;}
static P event(P w,unsigned id){
 P manager=ptr(w,0x2a0),first=clean(ptr(manager,0x28)),last=clean(ptr(manager,0x30));
 if(!first||last<first||(last-first)%8||last-first>4096*8)return 0;
 for(P p=first;p<last;p+=8){P e=ptr(p,0);if(val(e,0)==id)return e;}return 0;
}
static int ctx(P scene,P k,P b,P*out){
 if(!scene||!k||clean(ptr(scene,8))!=clean(k))return 0;
 P w=world(k,b);unsigned mode=val(w,0x1f4);
 if((mode!=1&&mode!=2)||!spec(val(w,0x1f8)))return 0;
 if(out)*out=w;return 1;
}
static unsigned add(char*s,unsigned n,unsigned cap,const char*t){return append92(s,n,cap,t);}
static unsigned num(char*s,unsigned n,unsigned cap,unsigned x){return number92(s,n,cap,x);}
static const char*lookup(P k,const char*key,P b){
 const char*t=((const char*(*)(P,const char*))(b+0x1de71c))(k,key);return t&&*t?t:key;
}
static unsigned keynum(char*s,unsigned n,unsigned cap,P k,P b,const char*prefix,unsigned id){
 char key[64];unsigned p=add(key,0,sizeof(key),prefix);num(key,p,sizeof(key),id);return add(s,n,cap,lookup(k,key,b));
}
static unsigned condition(char*s,unsigned n,unsigned cap,P k,P b,unsigned packed){
 unsigned kind=packed&0xffff,value=packed>>16;if((kind==14||kind==15)&&value)value--;
 char key[48];unsigned p=add(key,0,sizeof(key),"star_condition_");num(key,p,sizeof(key),kind);
 const char*t=lookup(k,key,b);
 while(*t&&n+8<cap){if(t[0]=='{'&&t[1]=='0'&&t[2]=='}'){if(kind==13)n=keynum(s,n,cap,k,b,"nobility_",value);else n=num(s,n,cap,value);t+=3;}else{s[n++]=*t++;s[n]=0;}}
 return n;
}
static const char layout[]=
 "<GroupBox id=\"campaign_mission2922\" visible=\"false\" z=\"200\">"
 "<Button id=\"mission2922_mask\"/>"
 "<Image id=\"mission2922_body\" image=\"back_groud_tip.png\" drawmode=\"extend\" width=\"860\" height=\"550\" halign=\"center\" valign=\"center\">"
 "<Button id=\"mission2922_swallow\"/>"
 "<Label id=\"mission2922_title\" margin=\"28,14,28,0\" height=\"38\" font=\"font_text_2\" color=\"#F5DDA8\" htextalign=\"left\" breakwords=\"true\" vtextalign=\"center\"/>"
 "<Label id=\"mission2926_round\" margin=\"28,14,28,0\" height=\"38\" font=\"font_text_2\" color=\"#F5DDA8\" htextalign=\"right\" vtextalign=\"center\"/>"
 "<Button id=\"mission2926_close\" width=\"54\" height=\"44\" normalimage=\"genbtn2.png\" drawmode=\"extend\"><Label string=\"×\" font=\"font_text_4\" color=\"#FFF4DA\" htextalign=\"center\" vtextalign=\"center\"/></Button>"
 "<Label id=\"mission2922_summary\" margin=\"28,53,28,0\" height=\"44\" font=\"font_text_2\" color=\"#F5DDA8\" breakwords=\"true\" vtextalign=\"center\"/>"
 "<ScrollViewer id=\"mission2922_scroll\" margin=\"28,103,28,0\" height=\"374\" scrollmode=\"vertical\" clipped=\"true\" touch=\"true\" scrollbars=\"true\">"
 "<GroupBox id=\"mission2922_content\" width=\"804\" height=\"1000\">"
 "<Label id=\"mission2922_text\" width=\"776\" height=\"1000\" margin=\"8,0,0,0\" font=\"font_text_2\" color=\"#FFF4DA\" breakwords=\"true\" vtextalign=\"top\"/>"
 "<Label id=\"mission2926_detail\" width=\"776\" height=\"1000\" margin=\"8,0,0,0\" font=\"font_text_2\" color=\"#F5DDA8\" breakwords=\"true\" vtextalign=\"top\"/>"
 "<Label id=\"mission2926_optional\" width=\"776\" height=\"1000\" margin=\"8,0,0,0\" font=\"font_text_2\" color=\"#FFF4DA\" breakwords=\"true\" vtextalign=\"top\"/>"
 "<Label id=\"mission2926_opt_title\" width=\"776\" height=\"1000\" margin=\"8,0,0,0\" font=\"font_text_2\" color=\"#F5DDA8\" breakwords=\"true\" vtextalign=\"top\"/>"
 "</GroupBox></ScrollViewer>"
 "<Button id=\"mission2922_orders\" width=\"256\" height=\"44\" margin=\"28,492,0,0\" normalimage=\"genbtn2.png\" drawmode=\"extend\">"
 "<Label id=\"mission2922_orders_label\" font=\"font_text_2\" color=\"#FFF4DA\" htextalign=\"center\" vtextalign=\"center\"/></Button>"
 "<Button id=\"mission2922_close\" width=\"256\" height=\"44\" margin=\"576,492,0,0\" normalimage=\"genbtn2.png\" drawmode=\"extend\">"
 "<Label id=\"mission2922_close_label\" font=\"font_text_2\" color=\"#FFF4DA\" htextalign=\"center\" vtextalign=\"center\"/></Button>"
 "<Button id=\"mission2922_finish\" width=\"256\" height=\"44\" margin=\"302,492,0,0\" normalimage=\"genbtn2.png\" drawmode=\"extend\">"
 "<Label id=\"mission2922_finish_label\" font=\"font_text_2\" color=\"#FFF4DA\" htextalign=\"center\" vtextalign=\"center\"/></Button>"
 "</Image></GroupBox>";
int campaign_mission_modal2922(P scene,P b){P pane=find(ptr(scene,0x60),"campaign_mission2922",b);return pane&&*(unsigned char*)(clean(pane)+0x154);}
int campaign_mission_back2922(P scene,P k,P b){
 if(!ctx(scene,k,b,0)||!campaign_mission_modal2922(scene,b))return 0;
 show(find(ptr(scene,0x60),"campaign_mission2922",b),0,b);return 1;
}
static void close_ui(P k,P e,P s){(void)e;campaign_mission_back2922(s,k,ui_base50());}
static void orders_ui(P k,P e,P s){
 (void)e;P b=ui_base50();if(!campaign_mission_back2922(s,k,b))return;
 if(!raven_extract_open140(s,k,b)&&!raven_routes_open139(s,k,b))raven_orders_open138(s,k,b);
}
static void finish_ui2922(P k,P e,P scene){
 (void)e;P b=ui_base50(),w;if(!ctx(scene,k,b,&w)||!campaign_mission_modal2922(scene,b))return;
 P pane=find(ptr(scene,0x60),"campaign_mission2922",b),button=find(pane,"mission2922_finish",b);
 if(!button)return;int en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 if(!raven_complete_ready2922(w,b)){
  *(P*)(clean(button)+0x1a0)=0;show(button,0,b);
  text(find(pane,"mission2922_summary",b),en?"The primary objective is not complete. The battle continues.":"主要目标尚未满足或战况已变化，未结束战斗。",b);return;
 }
 if(ptr(button,0x1a0)!=clean(w)){
  *(P*)(clean(button)+0x1a0)=clean(w);
  text(find(pane,"mission2922_finish_label",b),en?"Confirm completion":"确认完成战役",b);
  text(find(pane,"mission2922_summary",b),en?"Finish now with the stars currently earned? Confirm below, or return to keep fighting.":"按当前战果结束本关？再次确认即进入结局；也可返回继续争取其他星级。",b);return;
 }
 if(raven_complete_request2922(w,b))campaign_mission_back2922(scene,k,b);
}
int campaign_mission_open2922(P scene,P k,P b){
 P w;if(!ctx(scene,k,b,&w))return 0;P form=ptr(scene,0x60);if(!form)return 1;
 P pane=find(form,"campaign_mission2922",b);
 if(!pane)pane=create_menu_widget(form,b,layout,sizeof(layout),"GroupBox");if(!pane)return 1;
 const Mission2922*r=spec(val(w,0x1f8));int en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 unsigned round=((unsigned(*)(P,const char*))(b+0x1ddc9c))(k,"GameRound"),limit=val(w,0x60);
 char title[160],summary[256],body[8192];unsigned n=keynum(title,0,sizeof(title),k,b,"stage_name_",r->stage);
 if(title[0]=='s'&&title[1]=='t')add(title,0,sizeof(title),r->name);
 text(find(pane,"mission2922_title",b),title,b);
 n=add(summary,0,sizeof(summary),en?"Round ":"第 ");n=num(summary,n,sizeof(summary),round);n=add(summary,n,sizeof(summary)," / ");n=num(summary,n,sizeof(summary),limit);
 if(!en)add(summary,n,sizeof(summary)," 轮");
 text(find(pane,"mission2926_round",b),summary,b);
 text(find(pane,"mission2922_summary",b),en?"Objectives and site control for the current battle":"本关的目标和据点归属会随战况更新。",b);
 P mark=event(w,30000);int current=mark&&val(mark,24)==292201&&val(mark,20)==r->stage;
 n=add(body,0,sizeof(body),en?"PRIMARY OBJECTIVE\n":"主要目标\n");
 if(current)n=add(body,n,sizeof(body),en?r->goalsEn:r->goals);
 else{
  n=add(body,n,sizeof(body),en?"This saved battle keeps its original deployment and conditions.\n":"这份进行中的战局保留开局时的部署与条件；重制布置用于新开关卡。\n");
  for(unsigned i=0;i<3;i++){n=add(body,n,sizeof(body),"★ ");n=condition(body,n,sizeof(body),k,b,val(w,0x8c+i*4));n=add(body,n,sizeof(body),"\n");}
 }
 unsigned lead=n;
 if(current){
  n=add(body,n,sizeof(body),en?"\n\nBATTLE PLAN\n":"\n\n行动与路线\n");n=add(body,n,sizeof(body),en?r->tacticsEn:r->tactics);
  if(!en){n=add(body,n,sizeof(body),"\n\n敌情与结算\n");n=add(body,n,sizeof(body),r->events);}
  P map=ptr(w,0x288),countries=ptr(w,0x290),player=((P(*)(P,int))(b+0x1b7468))(countries,1);
  n=add(body,n,sizeof(body),en?"\n\nNAMED SITES\n":"\n\n地图同名据点\n");
  for(unsigned i=0;i<12;i++){
   P e=event(w,30001+i);if(!e)break;P area=((P(*)(P,int))(b+0x1b9948))(map,(int)val(e,24));if(!area)continue;
   n=keynum(body,n,sizeof(body),k,b,"battle_cityname_",val(e,20));P own=ptr(area,0x120);
   n=add(body,n,sizeof(body),en?(own&&val(own,0x20)==val(player,0x20)?" — friendly\n":" — hostile / unheld\n"):(own&&val(own,0x20)==val(player,0x20)?"：己方或友方控制\n":"：敌方或未控制\n"));
  }
 }
 if(r->stage==27931||r->stage==27424){
  unsigned saved=0,waiting=0;for(unsigned i=0;i<64;i++){P e=event(w,14100+i*3);waiting+=val(e,24)==1;saved+=val(e,24)==2;}
  n=add(body,n,sizeof(body),en?"\nExtracted: ":"\n已安全撤离：");n=num(body,n,sizeof(body),saved);n=add(body,n,sizeof(body),en?"  Waiting: ":"  等待接应：");n=num(body,n,sizeof(body),waiting);
  n=add(body,n,sizeof(body),en?"\nUse Extraction Orders below for enable/pause and manual completion.":"\n点下方“撤离接应”可以启停接应；埃克塞特已救出两支后可主动完成。三支目标可以分批达成。");
 }
 if(!en){n=add(body,n,sizeof(body),"\n\n历史与情景\n");n=add(body,n,sizeof(body),r->period);n=add(body,n,sizeof(body),"\n");n=add(body,n,sizeof(body),r->history);}
 P intervention=event(w,30102);
 if(intervention){
  n=add(body,n,sizeof(body),en?"\n\nREINFORCEMENTS\n":"\n\n增援时机\n");
  n=add(body,n,sizeof(body),en?r->orderEn:r->order);
  unsigned outcome=val(intervention,24);
  n=add(body,n,sizeof(body),en?(outcome==1?"\nArrival changed.":outcome==2?"\nThe original arrival stands.":"\nAwaiting the checkpoint."):
    (outcome==1?"\n已改变这批援军的到达回合。":outcome==2?"\n该批援军仍按原定回合抵达。":"\n尚未到判定回合。"));
 }
 char*tail=body+lead;
 if(*tail){
  const char*start=tail;while(*start=='\n')start++;
  text(find(pane,"mission2926_detail",b),start,b);
  *tail=0;
 }else text(find(pane,"mission2926_detail",b),"",b);
 /* The first configured star is the primary objective. A saved battle uses
  * its own condition array. The other configured stars keep their own column. */
 char*secondary=0;unsigned stars=0;
 for(char*p=body;*p;p++){
  if((p==body||p[-1]=='\n')&&(unsigned char)p[0]==0xe2u&&(unsigned char)p[1]==0x98u&&(unsigned char)p[2]==0x85u&&++stars==2){
   secondary=p;p[-1]=0;break;
  }
 }
 P optional=find(pane,"mission2926_optional",b),optTitle=find(pane,"mission2926_opt_title",b);
 text(optional,secondary?secondary:"",b);show(optional,secondary!=0,b);
 text(optTitle,en?"ADDITIONAL STARS":"额外星级",b);show(optTitle,secondary!=0,b);
 text(find(pane,"mission2922_text",b),body,b);
 int special=(r->stage>=27401&&r->stage<=27404)||r->stage==27412||r->stage==27424||r->stage==27931;
 show(find(pane,"mission2922_orders",b),special,b);
 text(find(pane,"mission2922_orders_label",b),r->stage==27424||r->stage==27931?(en?"Extraction orders":"撤离接应"):r->stage==27412?(en?"Route progress":"路线进度"):(en?"Field orders":"战场调度"),b);
 text(find(pane,"mission2922_close_label",b),en?"Return to battle":"返回战场",b);
 P finish=find(pane,"mission2922_finish",b);if(finish)*(P*)(clean(finish)+0x1a0)=0;
 show(finish,raven_complete_ready2922(w,b),b);
 text(find(pane,"mission2922_finish_label",b),en?"Complete battle":"完成战役",b);
 void(*bind)(P,int,const char*,void*)=(void*)(b+0x1e5ba0);
 bind(scene,0,"mission2922_mask",close_ui);bind(scene,0,"mission2926_close",close_ui);bind(scene,0,"mission2922_close",close_ui);bind(scene,0,"mission2922_orders",orders_ui);bind(scene,0,"mission2922_finish",finish_ui2922);
 show(pane,1,b);return 1;
}
