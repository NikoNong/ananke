/* Read-only selected-unit supply. State lives solely in the current widgets;
 * no UID creation, receipt mutation, retained Army pointer or cross-world cache. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "realism_supply_ui2918.h"
#include "realism_visibility_ui2918.h"
#include "realism2918.h"
#include "difficulty2918.h"
#include "faction_details2913.h"
typedef unsigned long P;
extern void music_battle_tick2925(P,P,P);
extern P create_menu_widget(P,P,const char*,unsigned,const char*);
static const char supply_xml[]="<Label id=\"realism2918_supply\" string=\"\" visible=\"false\" touch=\"false\" halign=\"left\" valign=\"top\" margin=\"6,114,0,0\" width=\"326\" height=\"96\" font=\"font_text_3\" color=\"#FFE1A0\" breakwords=\"true\" htextalign=\"left\" vtextalign=\"center\"/>";
typedef struct {P army,area,form;unsigned revision;char text[288];} SupplyUi2922;
_Static_assert(sizeof(SupplyUi2922)<=0x800,"supply UI scratch boundary");
static SupplyUi2922*su(P b){return(void*)(b+JL_FACTION_RUNTIME2913+0x800);}
static unsigned app(char*d,unsigned n,const char*s){while(*s&&n<287)d[n++]=*s++;d[n]=0;return n;}
static unsigned num(char*d,unsigned n,unsigned v){d[n++]=(char)('0'+(v<=9?v:9));d[n]=0;return n;}
static P clean(P p){return p&0x00fffffffffffffful;}
/* GUI links and engine this pointers must retain their Android heap tag.
 * Element::ArrangeChild (2e6640) compares child.parent against this exactly;
 * constructing a child with a canonical parent corrupts that invariant. */
static P raw(P p,unsigned o){return p?*(P*)(clean(p)+o):0;}
static P ptr(P p,unsigned o){return clean(raw(p,o));}
static float number(P p,unsigned o){return *(float*)(clean(p)+o);}
static P child(P p,const char*id,P b){return p?((P(*)(P,const char*))(b+0x2e51c4))(p,id):0;}
static int shown(P p){return p&&*(unsigned char*)(clean(p)+0x154);}
static int same(float a,float v){float d=a-v;return d>-.02f&&d<.02f;}
static void height(P p,float h,P b){if(p&&!same(number(p,0x40),h))((void(*)(P,float))(b+0x2e5cbc))(p,h);}
static void show(P p,int v,P b){if(p&&shown(p)!=!!v)((void(*)(P,int))(b+0x2e5740))(p,v);}
static void margin(P p,float y,P b){
 if(!p||same(number(p,0x60),y))return;
 float m[4]={number(p,0x5c),y,number(p,0x64),number(p,0x68)};
 ((void(*)(P,const float*))(b+0x2e4e64))(p,m);
}
static void caption(P label,const char*s,P b){
 P p=clean(label)+0x180;const char*old=*(unsigned char*)p&1?(const char*)ptr(p,16):(const char*)(p+1);
 unsigned i=0;for(;i<287&&old[i]==s[i]&&s[i];i++){}
 if(old[i]==s[i])return;
 ((void(*)(P,const char*))(b+0x2eb5b4))(label,s);
}
static void restore(P panel,P label,P scroll,P b){
 if(!label)return;
 int changed=shown(label)||!same(number(scroll,0x60),114.f);
 show(label,0,b);margin(scroll,114.f,b);
 /* Re-enter the actual author's status-height routine. It recomputes count,
  * repeater/viewport height, quick panel and enclosing information height. */
 if(changed)((void(*)(P))(b+0x1e923b0))(panel);
}
__attribute__((used)) void realism_supply_manager_tick2918(P kernel,P b){
 if(!kernel)return;
 P scene=((P(*)(P,const char*))(b+0x1df63c))(kernel,"SceneBattle");
 if(!scene||ptr(scene,0)!=b+0x8c1178||ptr(scene,8)!=clean(kernel))return;
 music_battle_tick2925(kernel,scene,b);
 faction_battle_tick2922(scene,b);
 P form=raw(scene,0x60),panel=raw(scene,0x2e0),info=child(form,"gbox_areainfo",b);
 P quick=child(info,"gbox_unit_quick",b),scroll=child(quick,"sclv_unit_status",b);
 P list=child(scroll,"rpt_unit_status",b),label=child(quick,"realism2918_supply",b);
 if(!panel||!quick||!scroll||!list)return;
 const char *message=0;
 if(difficulty2918_ai_profile(b)==3&&shown(info)&&shown(quick)){
  P map=ptr(scene,0x2b8),area=ptr(map,0x60),army=ptr(area,0x128),player=clean(realism_visibility_ui_player2918(b));
  if(army&&ptr(army,0xd0)==area&&ptr(army,0x28)==player&&player){
   if(!realism2918_enabled(b))message="关卡补给 · 沿用原关卡规则\n此模式不启用远征补给与扎营";
   else {
    SupplyUi2922*s=su(b);unsigned revision=((Receipts92*)(b+JL_RECEIPTS92))->live.revision;
    if(s->army!=army||s->area!=area||s->form!=form||s->revision!=revision||!s->text[0]){
     s->army=army;s->area=area;s->form=form;s->revision=revision;s->text[0]=0;RealismSupply2922 q;
     if(realism2918_status(*(P*)(area+0x128),&q,b)){
      unsigned n=app(s->text,0,"补给 ");n=num(s->text,n,q.carry);n=app(s->text,n,"/2 · ");
      static const char source[][32]={"","本土 / 本国沿岸","友方据点","野外扎营","舰载应急储备","远洋停航节用","野外行军"};
      n=app(s->text,n,source[q.source<=6?q.source:0]);n=app(s->text,n,"\n");
      if(q.source==1||q.source==2)n=app(s->text,n,"回合末补1；静止士气+5");
      else if(q.source==4){n=app(s->text,n,"停航补1；储备余");n=num(s->text,n,q.reserve);}
      else if(q.source==5)n=app(s->text,n,"停航节用；港/本国沿岸补1");
      else {n=app(s->text,n,"扎营");n=num(s->text,n,q.acted?0:q.camp);n=app(s->text,n,"/2；满2回合起补1");}
      n=app(s->text,n,"\n");
      if(!q.carry)n=app(s->text,n,q.dry?"行动：士气-10 / 减员5%":"行动：士气-10，首轮不减员");
      else n=app(s->text,n,"野外行动耗1；移/攻中断扎营");
     }else if(realism2918_supply(*(P*)(area+0x128),b)==REALISM2918_SUPPLY_CAPACITY)app(s->text,0,"补给记录容量已满；未新增补给惩罚");
     else app(s->text,0,"远征补给待正常回合建立记录\n本土 / 据点补给；野外可连续扎营");
    }
    message=s->text;
   }
  }
 }
 if(!message){restore(panel,label,scroll,b);return;}
 if(!label){create_menu_widget(quick,b,supply_xml,sizeof(supply_xml),"Label");label=child(quick,"realism2918_supply",b);if(!label)return;}
 caption(label,message,b);show(label,1,b);
 P begin=ptr(list,0x1d0),end=ptr(list,0x1d8);unsigned count=0;
 if(end>=begin&&(end-begin)%8==0&&(end-begin)<=4096)count=(unsigned)((end-begin)/8);
 float raw=(float)count*88.f,status=raw<168.f?raw:168.f;
 /* Keep the old maximum quick height (378). On shorter layouts, retain
  * all effects in a smaller scroll viewport above the lower-left controls. */
 P dispatch=child(form,"dispatch162_open",b);
 if(dispatch&&*(unsigned*)(clean(dispatch)+0x58)==2){
  float room=number(dispatch,0x60)-8.f-number(info,0x60)-number(quick,0x60)-210.f;
  if(room>=0.f&&room<status)status=room;
 }
 margin(scroll,210.f,b);height(list,raw,b);height(scroll,status,b);show(scroll,count>0,b);
 height(quick,210.f+status,b);height(info,number(quick,0x60)+210.f+status,b);
}
