/* Battle controls use raw Android object identities. Persistent state remains
 * in the runtime ledger; this bounded cache only owns widget context. */
#ifndef CROWNLESS_FACTION_DETAILS_HOST
#include "faction_runtime2913.h"
#include "campaign_mission2922.h"
#include "realism_visibility_ui2918.h"
#include "turns92.h"
typedef FDAddr2913 FA;
typedef struct {FA scene,form,player,selected;unsigned revision,seq,country,era,open,rules;float width,height,density; } FactionUi2922;
_Static_assert(sizeof(FactionUi2922)<=0x400,"faction UI scratch boundary");
static FactionUi2922*fu_state(FA b){return (void*)(b+JL_FACTION_RUNTIME2913+0x400);}
static FA fu_clean(FA p){return p&0x00fffffffffffffful;}
static FA fu_raw(FA p,unsigned o){return p?*(FA*)(fu_clean(p)+o):0;}
static FA fu_child(FA p,const char*s,FA b){return p?((FA(*)(FA,const char*))(b+0x2e51c4))(p,s):0;}
static void fu_show(FA p,int y,FA b){if(p&&!!*(unsigned char*)(fu_clean(p)+0x154)!=!!y)((void(*)(FA,int))(b+0x2e5740))(p,y);}
static void fu_label(FA f,const char*id,const char*s,FA b){FA p=fu_child(f,id,b);if(p)((void(*)(FA,const char*))(b+0x2eb5b4))(p,s);}
static void fu_rect(FA p,float x,float y,float w,float h,FA b){if(p){float m[4]={x,y,0,0};((void(*)(FA,const float*))(b+0x2e4e64))(p,m);((void(*)(FA,float,float))(b+0x2e5ce8))(p,w,h);}}
extern FA create_menu_widget(FA,FA,const char*,unsigned,const char*);
extern void kb2912_contain_rect(const float*,float*);
static const char fu_button[]="<Button id='faction2922_open' width='184' height='64' normalimage='genbtn2.png' drawmode='extend' halign='left' valign='top' unsafemargin='0,0,0,0'><Image id='faction2923_icon' image='act_infantry.png' width='44' height='44' margin='8,10,0,0' halign='left' valign='top' drawmode='stretch' touch='false'/><Label id='faction2922_badge' string='国家军制' width='124' height='64' margin='54,0,0,0' halign='left' valign='top' htextalign='center' vtextalign='center' font='font_text_3' color='#fff1d0' touch='false'/></Button>";
static const char fu_panel[]=
 "<GroupBox id='faction2922_panel' visible='false' halign='stretch' valign='stretch'>"
 "<Button id='faction2922_block' halign='stretch' valign='stretch' normalimage=' '><Image color='#b0000000' halign='stretch' valign='stretch'/></Button>"
 "<GroupBox id='faction2922_board' width='960' height='620' halign='left' valign='top'>"
 "<Image image='genbtn2.png' drawmode='extend' halign='stretch' valign='stretch'/>"
 "<Label id='faction2922_title' margin='24,14,0,0' width='720' height='50' font='font_text_1' color='#fff1d0'/>"
 "<Button id='faction2922_close' margin='838,14,0,0' width='98' height='50' normalimage='genbtn2.png' drawmode='extend'><Label string='关闭' font='font_text_3'/></Button>"
 "<ScrollViewer id='faction2922_scroll' margin='24,80,0,0' width='912' height='408' scrollmode='vertical'><Label id='faction2922_body' width='884' height='1000' breakwords='true' font='font_text_3' color='#fff1d0' htextalign='left' vtextalign='top'/></ScrollViewer>"
 "<Label id='faction2922_hint' margin='24,494,0,0' width='912' height='48' font='font_text_3' color='#ffe1a0' htextalign='left'/>"
 "<Button id='faction2922_priority' margin='24,550,0,0' width='276' height='54' normalimage='genbtn2.png' drawmode='extend'><Label id='faction2922_priority_text' string='优先整补选中部队' font='font_text_3'/></Button>"
 "<Button id='faction2922_recruit' margin='312,550,0,0' width='204' height='54' normalimage='genbtn2.png' drawmode='extend'><Label string='定位征募据点' font='font_text_3'/></Button>"
 "<Button id='faction2922_port' margin='528,550,0,0' width='192' height='54' normalimage='genbtn2.png' drawmode='extend'><Label string='定位贸易港口' font='font_text_3'/></Button>"
 "<Button id='faction2922_rules' margin='732,550,0,0' width='204' height='54' normalimage='genbtn2.png' drawmode='extend'><Label id='faction2922_rules_text' string='完整规则' font='font_text_3'/></Button>"
 "</GroupBox></GroupBox>";
static int fu_context(FA scene,FA b,FA*country,FA*army){
 if(!scene||fu_clean(fu_raw(scene,0))!=b+0x8c1178)return 0;
 *country=realism_visibility_ui_player2918(b);FA a=fu_raw(fu_raw(scene,0x2b8),0x60);*army=fu_raw(a,0x128);
 return *country&&faction_runtime_profile2913(*country,b)!=0;
}
static void fu_fit(FA scene,FA b){
 FA k=fu_raw(scene,8),form=fu_raw(scene,0x60);if(!k||!form)return;FactionUi2922*s=fu_state(b);
 float in[8]={(float)*(int*)(fu_clean(k)+0x58),(float)*(int*)(fu_clean(k)+0x5c),0,0,0,0,960,620},out[5];
 float density=*(float*)(fu_clean(k)+0x9c);if(!(density>.01f&&density<=8))density=1;
 for(unsigned i=0;i<4;i++){float v=*(float*)(fu_clean(k)+0x70+i*4);in[2+i]=v>=0&&v<2048?v:0;}
 if(s->width==in[0]&&s->height==in[1]&&s->density==density)return;
 s->width=in[0];s->height=in[1];s->density=density;kb2912_contain_rect(in,out);float q=out[4]/density;
 fu_rect(fu_child(form,"faction2922_board",b),out[0]/density,out[1]/density,out[2]/density,out[3]/density,b);
 static const struct {char id[32];float x,y,w,h;} g[]={
  {"faction2922_title",24,14,720,50},{"faction2922_close",838,14,98,50},{"faction2922_scroll",24,80,912,408},
  {"faction2922_body",0,0,884,1000},{"faction2922_hint",24,494,912,48},{"faction2922_priority",24,550,276,54},
  {"faction2922_recruit",312,550,204,54},{"faction2922_port",528,550,192,54},{"faction2922_rules",732,550,204,54}};
 for(unsigned i=0;i<sizeof(g)/sizeof(*g);i++)fu_rect(fu_child(form,g[i].id,b),g[i].x*q,g[i].y*q,g[i].w*q,g[i].h*q,b);
}
__attribute__((used)) int faction_battle_modal2922(FA scene,FA b){FactionUi2922*s=fu_state(b);return s->open&&fu_clean(s->scene)==fu_clean(scene)&&fu_clean(s->form)==fu_clean(fu_raw(scene,0x60));}
__attribute__((used)) int faction_battle_back2922(FA scene,FA b){if(!faction_battle_modal2922(scene,b))return 0;fu_show(fu_child(fu_raw(scene,0x60),"faction2922_panel",b),0,b);fu_state(b)->open=0;return 1;}
static void fu_paint(FA scene,FA b){
 FA country,army;if(!fu_context(scene,b,&country,&army)){faction_battle_back2922(scene,b);return;}
 FactionStatus2922 q;if(!faction_status2922(country,army,&q,b))return;
 FactionUi2922*s=fu_state(b);FA form=fu_raw(scene,0x60);char title[128],body[4096];
 if(!faction_ops_details_ui_copy(q.era,q.country,title,sizeof(title),s->rules?body:0,s->rules?sizeof(body):0))return;
 fu_label(form,"faction2922_title",title,b);
 if(!s->rules){
  const FactionProfile2913*p=faction_profile_id2913(q.profile);FDText2913 t=fd_text(body,sizeof(body));
  fd_add(&t,q.ready?"当前己回合 · 军制执行中\n":"当前不可下令；军制在正常己回合结算。\n");
  if(p->recruit_army_count){fd_add(&t,"征募名额 ");fd_num(&t,q.quota);fd_add(&t," / ");fd_num(&t,p->recruit_bank_cap);fd_add(&t,"　经济支出 ");fd_percent(&t,p->recruit_economy_q);fd_add(&t,"\n");
   if(q.bound_tile){fd_add(&t,"支援券绑定已占城市，限该城使用。\n");}
   else if(p->recruit_every){fd_add(&t,"下次到账还需 ");fd_num(&t,q.next_in);fd_add(&t," 个正常己回合。\n");}
   fd_add(&t,"定位据点后使用原招募按钮；原科技、兵种和资源条件仍生效。\n");}
  if(p->rest_hp){fd_add(&t,"驻守整补：每国 ");fd_num(&t,p->rest_country_slots);fd_add(&t," 个名额，每部队最多恢复 ");fd_num(&t,p->rest_hp);fd_add(&t," 兵力。\n");
   fd_add(&t,q.rest_ready==2?"选中部队可安排优先整补；本回合继续驻守且不移动/攻击。\n":q.rest_ready==1?"选中部队在适用据点；尚缺完整回合证明、已有行动或兵力已满。\n":"先选中适用兵种，并在其军制要求的城市、要塞或港口驻守。\n");
   if(q.priority){fd_add(&t,"优先整补已安排；下个己回合复核，不增加总名额。\n");}}
  if(p->capture_hp||p->capture_recruit_slots){fd_add(&t,"待守住的占城记录 ");fd_num(&t,q.capture_pending);if(q.capture_pending){fd_add(&t,"，最近需再守 ");fd_num(&t,q.capture_in);fd_add(&t," 个己回合");}fd_add(&t,"。\n");}
  if(p->trade_economy_q<1000)fd_add(&t,q.trade_q<1000?"港口贸易已启用：基础价格 5→4，原行情保留。\n":"港口贸易待启用：需稳定持有港口一个完整己回合。\n");
  fd_add(&t,"\n最近真实执行（按己方回合）：\n");static const char names[][32]={"征募名额到账","优惠招募成功","驻守整补兵力","占城整补兵力"};unsigned any=0;
  for(unsigned i=0;i<4;i++)if(q.event_seq[i]){any=1;fd_add(&t,"第 ");fd_num(&t,q.event_seq[i]);fd_add(&t," 回合 · ");fd_add(&t,names[i]);fd_add(&t," ");fd_num(&t,q.event_amount[i]);fd_add(&t,"\n");}
  if(!any)fd_add(&t,"尚无新记录；旧档未记录的过去效果不补发。\n");
  if(t.failed)body[0]=0;
 }
 fu_label(form,"faction2922_body",body,b);
 fu_label(form,"faction2922_priority_text",q.priority&&q.priority==q.selected_uid?"取消当前优先整补":"优先整补选中部队",b);
 fu_label(form,"faction2922_rules_text",s->rules?"实时状态":"完整规则",b);
 fu_show(fu_child(form,"faction2922_priority",b),faction_profile_id2913(q.profile)->rest_hp!=0,b);
 fu_show(fu_child(form,"faction2922_recruit",b),faction_profile_id2913(q.profile)->recruit_army_count!=0,b);
 fu_show(fu_child(form,"faction2922_port",b),faction_profile_id2913(q.profile)->trade_economy_q<1000,b);
 s->revision=((Receipts92*)(b+JL_RECEIPTS92))->live.revision;s->selected=army;s->player=country;s->seq=q.seq;s->country=q.country;s->era=q.era;
 fu_fit(scene,b);
}
static void fu_close(FA k,FA e,FA scene){(void)k;(void)e;faction_battle_back2922(scene,ui_base50());}
static void fu_block(FA k,FA e,FA scene){(void)k;(void)e;(void)scene;}
static void fu_click(FA k,FA e,FA scene){
 FA b=ui_base50(),country,army;FactionUi2922*s=fu_state(b);FA form=fu_raw(scene,0x60);
 if(!faction_battle_modal2922(scene,b)||fu_clean(fu_raw(scene,8))!=fu_clean(k)||!fu_context(scene,b,&country,&army))return;
 if(e==fu_child(form,"faction2922_rules",b)){s->rules=!s->rules;fu_paint(scene,b);return;}
 if(e==fu_child(form,"faction2922_priority",b)){int done=faction_priority2922(country,army,b);fu_paint(scene,b);fu_label(form,"faction2922_hint",done==1?"已安排：完整驻守至下个己回合才会复核整补。":done==2?"已取消优先；仍按原伤损排序自动整补。":"条件已变化；未下令、未扣费，请查看实时状态。",b);return;}
 unsigned kind=e==fu_child(form,"faction2922_recruit",b)?1:e==fu_child(form,"faction2922_port",b)?2:0;
 FA area=kind?faction_action_area2922(country,kind,b):0,map=fu_raw(scene,0x2b8),camera=fu_raw(map,0x1d8);
 if(!area||!camera||!((int(*)(FA))(b+0x1e8ae4))(scene)){fu_paint(scene,b);fu_label(form,"faction2922_hint","暂没有符合条件的据点，或当前正在结算。",b);return;}
 float zoom=*(float*)(fu_clean(camera)+0x30);if(!(zoom>0&&zoom<100))return;
 faction_battle_back2922(scene,b);((void(*)(FA,FA))(b+0x1e8b90))(scene,area);
 ((void(*)(FA,int,float))(b+0x1b9d6c))(map,*(int*)(fu_clean(area)+8),zoom);
}
static void fu_open(FA k,FA e,FA scene){
 (void)e;FA b=ui_base50(),country,army;if(fu_clean(fu_raw(scene,8))!=fu_clean(k)||!fu_context(scene,b,&country,&army))return;
 FA f=fu_raw(scene,0x60);if(!fu_child(f,"faction2922_panel",b))create_menu_widget(f,b,fu_panel,sizeof(fu_panel),"GroupBox");
 if(!fu_child(f,"faction2922_panel",b))return;
 FactionUi2922*s=fu_state(b);s->scene=scene;s->form=f;s->open=1;s->rules=0;s->width=0;
 FA gesture=fu_raw(scene,0x2b0);if(gesture)((void(*)(FA))(b+0x274f40))(gesture);
 *(unsigned short*)(fu_clean(scene)+0x274)=0;*(unsigned long*)(fu_clean(scene)+0x288)=0;
 void(*bind)(FA,int,const char*,void(*)(FA,FA,FA))=(void*)(b+0x1e5ba0);
 bind(scene,0,"faction2922_close",fu_close);bind(scene,0,"faction2922_block",fu_block);
 bind(scene,0,"faction2922_priority",fu_click);bind(scene,0,"faction2922_recruit",fu_click);bind(scene,0,"faction2922_port",fu_click);bind(scene,0,"faction2922_rules",fu_click);
 fu_label(f,"faction2922_hint","操作前重新核对真实条件；查看和定位不消耗资源。",b);fu_paint(scene,b);fu_show(fu_child(f,"faction2922_panel",b),1,b);
}
__attribute__((used)) void faction_battle_tick2922(FA scene,FA b){
 FA c,a,form=fu_raw(scene,0x60);if(!form)return;FactionUi2922*s=fu_state(b);
 if(fu_clean(s->scene)!=fu_clean(scene)||fu_clean(s->form)!=fu_clean(form)){*s=(FactionUi2922){.scene=scene,.form=form};fu_show(fu_child(form,"faction2922_panel",b),0,b);}
 FA button=fu_child(form,"faction2922_open",b);int available=fu_context(scene,b,&c,&a);
 if(!available){fu_show(button,0,b);faction_battle_back2922(scene,b);return;}
 if(!button){FA origin=fu_child(form,"drawer2925_src_faction2922_open",b);button=create_menu_widget(origin?origin:form,b,fu_button,sizeof(fu_button),"Button");if(button)((void(*)(FA,int,const char*,void(*)(FA,FA,FA)))(b+0x1e5ba0))(scene,0,"faction2922_open",fu_open);}
 fu_show(button,1,b);
 /* Creation/visibility invalidates the form. battle_hud_fit176 owns the
  * complete visible utility stack; a hidden rg_open reserves no empty row. */
 unsigned rev=((Receipts92*)(b+JL_RECEIPTS92))->live.revision,seq=turns_native92(c,181,0,b),cid=*(unsigned*)fu_clean(fu_raw(c,8));
 if(s->open){if(s->player!=c||s->country!=cid){faction_battle_back2922(scene,b);return;}if(s->revision!=rev||s->selected!=a||s->seq!=seq)fu_paint(scene,b);fu_fit(scene,b);}
}
/* These five call sites are the actual pan/zoom/down/move/up readiness gates,
 * not the global simulation readiness function. Closing still processes input. */
__attribute__((used)) int faction_battle_ready2922(FA scene){FA b=ui_base50();return (faction_battle_modal2922(scene,b)||campaign_mission_modal2922(scene,b))?0:((int(*)(FA))(b+0x1e8ae4))(scene);}
#endif
