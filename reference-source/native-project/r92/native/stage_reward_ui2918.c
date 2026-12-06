#pragma clang section text=".text2913" rodata=".rodata2913"
/* Scene-owned result feedback: no global/RW cache, no polling disk and no
 * automatic award retry. The stock full-screen close target remains usable
 * everywhere outside this small retry button. */
#include "stage_reward_ui2918.h"
#include "stage_reward2918.h"
typedef R92P P;typedef R92U U;
extern P ui_base50(void);
extern P create_menu_widget(P,P,const char*,unsigned,const char*);
static const char layout[]=
 "<GroupBox id='sr2918_bar' width='1000' height='78' halign='center' valign='top' margin='0,16' unsafemargin='0,1,0,0' visible='false' touch='false'>"
 "<Image image='bg_alpha.png' drawmode='stretch' touch='false'/>"
 "<Label id='sr2918_status' width='770' height='62' margin='16,8,0,0' font='font_text_3' color='#F8EBAF' htextalign='left' vtextalign='center' breakwords='true' touch='false'/>"
 "<Button id='sr2918_retry' width='180' height='58' halign='right' valign='center' margin='0,0,16,0' normaltexture='ui/grok2926/field_normal.png' pressedtexture='ui/grok2926/field_pressed.png' drawmode='stretch' touch='true'>"
 "<Label id='sr2918_retry_label' margin='8' font='font_text_3' color='#F8EBAF' htextalign='center' vtextalign='center' touch='false'/></Button></GroupBox>";
static P clean(P p){return p&0x00fffffffffffffful;}
/* Canonicalize only address reads/comparisons, never engine-owned links. */
static P ptr(P p,U off){return p?*(P*)(clean(p)+off):0;}
static P child(P p,const char*id,P b){return p?((P(*)(P,const char*))(b+0x2e51c4))(p,id):0;}
static int visible(P p){return p&&*(unsigned char*)(p+0x154);}
static void show(P p,int v,P b){if(p&&visible(p)!=v)((void(*)(P,int))(b+0x2e5740))(p,v);}
static void text(P p,const char*s,P b){
 if(!p||ptr(p,0)!=b+0x8d1f28)return;
 /* Native CLabel owns a libc++ string at +0x180. Compare it in place so
  * steady manager ticks do not rebuild text/font objects or dirty layout. */
 const unsigned char*q=(const void*)(p+0x180);
 const char*old=(q[0]&1)?(const char*)ptr((P)q,16):(const char*)q+1;
 U i=0;if(old){while(s[i]&&old[i]==s[i])i++;if(old[i]==s[i])return;}
 ((void(*)(P,const char*))(b+0x2eb868))(p,s);
}
static P scene_for(P k,P b){
 P s=k?((P(*)(P,const char*))(b+0x1df63c))(k,"SceneVictory"):0;
 return s&&clean(ptr(s,8))==clean(k)&&ptr(s,0x60)?s:0;
}
static const char*message(U status){
 /* Fixed-width rows stay PC-relative at both supported image bases. */
 static const char rows[4][160]={
  "奖励还没发放。请在本页点“重试领取”。",
  "奖励已计入，这次保存还没完成。请点“重试保存”。",
  "奖励已保存，领取记录还差一步。请点“重试保存”。",
  "正在保存，请稍候。"};
 return rows[status>=1&&status<=4?status-1:3];
}
static void paint(P f,U status,P b){
 P bar=child(f,"sr2918_bar",b);if(!bar)return;
 if(!status||status>4){show(bar,0,b);return;}
 text(child(bar,"sr2918_status",b),message(status),b);
 text(child(bar,"sr2918_retry_label",b),status==1?"重试领取":"重试保存",b);
 show(child(bar,"sr2918_retry",b),status<4,b);show(bar,1,b);
}
static void retry_click(P kernel,P button,P scene){
 P b=ui_base50(),k=kernel,s=scene;if(!k||clean(scene_for(k,b))!=clean(s))return;
 P f=ptr(s,0x60),bar=child(f,"sr2918_bar",b),retry=child(bar,"sr2918_retry",b);
 if(!visible(f)||!visible(bar)||!visible(retry)||clean(button)!=clean(retry)||!*(unsigned char*)(retry+0x155))return;
 U before=stage_reward_status_for2918(k,b);if(before<1||before>3){paint(f,before,b);return;}
 /* Suppress a nested/repeated callback while the synchronous transaction
  * owns the retry. Revalidate live context before any display refresh. */
 /* CButton::Input checks its native touch-enabled byte at +0x155
  * (2e2020). Visibility toggles reset +0x214 debounce; disabling touch
  * instead preserves the original 100ms repeated-tap protection. */
 *(unsigned char*)(retry+0x155)=0;U answer=stage_reward_retry2918(k,b);
 if(clean(scene_for(k,b))!=clean(s)||clean(ptr(s,0x60))!=clean(f))return;
 *(unsigned char*)(retry+0x155)=1;
 if(before==1&&(answer==0||answer==2||answer==3)){
  P world=((P(*)(P,const char*))(b+0x1dd674))(k,"Battle");
  P result=ptr(s,0x278),rewards=child(f,"group_rewards",b);
  if(world&&clean(ptr(world,8))==clean(k)&&*(U*)(world+0x1f4)==1&&clean(result)==clean(world)+0x220&&rewards)
   /* Original SceneVictory::showRewards, called by Open at 264af8. Pure
    * temporary-vector/repeater rendering; no settlement or persistence. */
   ((void(*)(P,P,P))(b+0x264e5c))(s,rewards,result);
 }
 paint(f,stage_reward_status_for2918(k,b),b);
}
__attribute__((used)) void stage_reward_ui_tick2918(P kernel,P b){
 P k=kernel,s=scene_for(k,b);if(!s)return;
 P f=ptr(s,0x60);if(!visible(f))return;
 P grade=child(f,"grok_grade_scope",b);
 if(grade&&visible(ptr(grade,0x118))){
  int english=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
  if(ptr(grade,0x1a0)!=(P)(english+1)){
   text(grade,english?"A higher grade also qualifies for lower goals in the same group. Claim rewards in Achievements.":"高评级也计入同组的低评级成就。各档的奖励可以在成就里查看。",b);
   *(P*)(grade+0x1a0)=(P)(english+1);
  }
 }
 U status=stage_reward_status_for2918(k,b);P bar=child(f,"sr2918_bar",b);
 if(!bar&&status&&status<=4){
  bar=create_menu_widget(f,b,layout,sizeof(layout),"GroupBox");
  if(bar)((void(*)(P,int,const char*,void(*)(P,P,P)))(b+0x1e5ba0))(s,0,"sr2918_retry",retry_click);
 }
 paint(f,status,b);
}
