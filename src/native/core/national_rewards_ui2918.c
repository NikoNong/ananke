#pragma clang section text=".text2913" rodata=".rodata2913"
#include "national_rewards_ui2918.h"
#include "national_rewards2918.h"
#include "national_rewards_ui2918_layout.h"
typedef unsigned long A;
extern A ui_base50(void);
extern A create_menu_widget(A,A,const char*,unsigned,const char*);
typedef struct { A scene,form,lastBoard; unsigned era,country; float geometry[7]; } NRUi2918;
/* Core transaction occupies the first 256 bytes of root's 16-KiB reservation. */
static NRUi2918*st(A b){return (void*)(b+JL_NATIONAL_REWARDS2918+256);}
/* Preserve original Android tags for engine calls and child attachment. */
static A clean(A p){return p&0x00fffffffffffffful;}
static A ptr(A p,unsigned off){return p?*(A*)(clean(p)+off):0;}
static A child(A p,const char*id,A b){return p?((A(*)(A,const char*))(b+0x2e51c4))(p,id):0;}
static int visible(A p){return p&&*(unsigned char*)(p+0x154);}
static void show(A p,int yes,A b){if(p)((void(*)(A,int))(b+0x2e5740))(p,yes);}
static void text(A p,const char*s,A b){if(p&&*(A*)p==b+0x8d1f28)((void(*)(A,const char*))(b+0x2eb868))(p,s);}
static void label(A f,const char*id,const char*s,A b){text(child(f,id,b),s,b);}
static unsigned add(char*d,unsigned n,unsigned cap,const char*s){if(!s)return n;while(*s&&n+1<cap)d[n++]=*s++;d[n]=0;return n;}
static unsigned number(char*d,unsigned n,unsigned cap,unsigned v){char r[16];unsigned i=0;do{r[i++]=(char)('0'+v%10);v/=10;}while(v);while(i&&n+1<cap)d[n++]=r[--i];d[n]=0;return n;}
static void geometry(A p,float x,float y,float w,float h,A b){
 if(!p)return;float m[4]={x,y,0,0};((void(*)(A,const float*))(b+0x2e4e64))(p,m);((void(*)(A,float,float))(b+0x2e5ce8))(p,w,h);
}
static void fit(A scene,A b){
 A k=ptr(scene,8),f=ptr(scene,0x60),board=child(f,"nr2918_board",b);if(!k||!board)return;
 float in[8]={(float)*(int*)(k+0x58),(float)*(int*)(k+0x5c),0,0,0,0,1080.f,684.f},out[5];
 if(in[0]<160||in[1]<240){in[0]=1280;in[1]=720;}
 for(unsigned i=0;i<4;i++){float v=*(float*)(k+0x70+4*i);in[2+i]=v>=0&&v<2048?v:0;}
 float density=*(float*)(k+0x9c);if(!(density>.01f&&density<=8))density=1;
 NRUi2918*s=st(b);int changed=s->lastBoard!=board;
 for(unsigned i=0;i<6;i++)if(s->geometry[i]!=in[i])changed=1;
 if(s->geometry[6]!=density)changed=1;if(!changed)return;
 for(unsigned i=0;i<6;i++)s->geometry[i]=in[i];s->geometry[6]=density;s->lastBoard=board;
 kb2912_contain_rect(in,out);
 float sc=out[4]/density;geometry(board,out[0]/density,out[1]/density,out[2]/density,out[3]/density,b);
 for(unsigned i=0;i<sizeof(nr2918_geometry)/sizeof(*nr2918_geometry);i++){
  const NRGeometry2918*g=nr2918_geometry+i;geometry(child(board,g->id,b),g->x*sc,g->y*sc,g->w*sc,g->h*sc,b);
 }
}
int national_rewards_ui_modal2918(A scene,A b){return scene&&visible(child(ptr(scene,0x60),"nr2918_panel",b));}
int national_rewards_ui_back2918(A scene,A b){if(!national_rewards_ui_modal2918(scene,b))return 0;show(child(ptr(scene,0x60),"nr2918_panel",b),0,b);return 1;}
static int valid(A scene,A b){
 NRUi2918*s=st(b);unsigned era,country;
 return clean(s->scene)==clean(scene)&&clean(s->form)==clean(ptr(scene,0x60))&&national_rewards_ui_modal2918(scene,b)&&kb2912_reward_context2918(scene,&era,&country)&&era==s->era&&country==s->country;
}
static const char*status(unsigned state){
 static const char labels[7][64]={"暂不可领","可领取","已领取","重试保存","尚未首胜","请先保存前次领取","暂不可领"};
 return labels[state<=6?state:0];
}

static void paint(A scene,A b){
 NRUi2918*s=st(b);A f=ptr(scene,0x60);NationalRewardQuote2918 q;char buf[256];
 kb2912_reward_label2918(scene,buf,sizeof(buf));label(f,"nr2918_context",buf,b);
 if(national_rewards_quote2918(ptr(scene,8),s->era,s->country,0,&q,b)){
  label(f,"nr2918_title",national_rewards_title2918(q.id),b);label(f,"nr2918_description",national_rewards_description2918(q.id),b);
  unsigned n=add(buf,0,sizeof(buf),"金币 ");n=number(buf,n,sizeof(buf),q.gold);n=add(buf,n,sizeof(buf),q.item==401?" + 小型血包 ×":" + 大型血包 ×");number(buf,n,sizeof(buf),q.count);
  label(f,"nr2918_prize",buf,b);label(f,"nr2918_claim_label",status(q.state),b);
 }
 int story=s->era==19;
 label(f,"nr2918_story_description",story?"以 AD1227 当前国家取得征服首胜。旧版胜利有效，此时代所有国家合计仅领一次。":"时代奖励仅在 AD1227 开放；可在该时代国家页查看并领取。",b);
 if(story&&national_rewards_quote2918(ptr(scene,8),s->era,s->country,1,&q,b))label(f,"nr2918_story_claim_label",status(q.state),b);
 show(child(f,"nr2918_story_claim",b),story,b);show(child(f,"nr2918_story_prize",b),story,b);
}
static void close_click(A k,A button,A scene){(void)k;(void)button;national_rewards_ui_back2918(scene,ui_base50());}
static void block_click(A k,A button,A scene){(void)k;(void)button;(void)scene;}
static void stock_click(A k,A button,A scene){(void)k;(void)button;A b=ui_base50();if(!valid(scene,b))return;national_rewards_ui_back2918(scene,b);kb2912_reward_stock2918(scene,b);}
static void claim_click(A k,A button,A scene){
 A b=ui_base50();if(!valid(scene,b)||clean(ptr(scene,8))!=clean(k))return;
 A f=ptr(scene,0x60);unsigned kind;
 if(button==child(f,"nr2918_claim",b))kind=0;else if(button==child(f,"nr2918_story_claim",b))kind=1;else return;
 NRUi2918*s=st(b);int result=national_rewards_claim2918(k,s->era,s->country,kind,b);paint(scene,b);
 static const char messages[7][256]={
  "当前记录未通过核对，未新增奖励。",
  "领取与总部存档已保存。资源按原有上限入库。",
  "奖励已记入当前进度，但保存未完成。请点击“重试保存”，不会重复发奖。",
  "保存失败，本次未发奖，领取记录保持原状。请检查空间后重试。",
  "当前国家还没有征服首胜记录。任一难度胜利均可；原有首胜奖励不重发。",
  "本份军需已领取；切换国家、时代或难度不会重复发放。",
  "请先回到上次领取的国家重试保存，再领取其他军需。"
 };
 unsigned index=result==NR_SAVED2918?1:result==NR_PENDING2918?2:result==NR_SAVE_FAILED2918?3:result==NR_NOT_WON2918?4:result==NR_CLAIMED2918?5:result==NR_BUSY2918?6:0;
 const char*message=messages[index];
 label(f,"nr2918_status",message,b);
}
int national_rewards_ui_open2918(A scene,A b){
 unsigned era,country;if(!kb2912_reward_context2918(scene,&era,&country))return 0;
 A f=ptr(scene,0x60);if(!child(f,"nr2918_panel",b))create_menu_widget(f,b,nr2918_xml,sizeof(nr2918_xml),"GroupBox");
 A panel=child(f,"nr2918_panel",b);if(!panel)return 0;
 NRUi2918*s=st(b);s->scene=scene;s->form=f;s->era=era;s->country=country;
 void(*bind)(A,int,const char*,void(*)(A,A,A))=(void*)(b+0x1e5ba0);
 bind(scene,0,"nr2918_close",close_click);bind(scene,0,"nr2918_blocker",block_click);bind(scene,0,"nr2918_claim",claim_click);bind(scene,0,"nr2918_story_claim",claim_click);bind(scene,0,"nr2918_stock",stock_click);
 paint(scene,b);label(f,"nr2918_status","资源按游戏原有上限入库；领取前后均保存总部。未完成保存可重试。",b);fit(scene,b);show(panel,1,b);return 1;
}
void national_rewards_ui_tick2918(A scene,A b){
 if(!national_rewards_ui_modal2918(scene,b))return;
 if(!valid(scene,b)){national_rewards_ui_back2918(scene,b);return;}fit(scene,b);
}
