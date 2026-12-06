/* Shared SceneOption control. Preference persistence and immutable current
 * world mode are owned by difficulty2918; this module only paints/binds UI. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "difficulty_ui2918.h"
#include "difficulty2918.h"
#include "enemy_strength2918.h"
#include "opponent2922.h"
#include "difficulty_ui2918_layout.h"
typedef unsigned long A;
extern A ui_base50(void);
extern A create_menu_widget(A,A,const char *,unsigned,const char *);
static const char names[][16]={"普通","困难","炼狱","写实","旧挑战"};
static A clean(A p){return p&0x00fffffffffffffful;}
static A child(A p,const char *id,A b){return p?((A(*)(A,const char*))(b+0x2e51c4))(p,id):0;}
static A form(A scene){scene=clean(scene);return scene?*(A*)(scene+0x60):0;}
static void show(A p,int v,A b){if(p)((void(*)(A,int))(b+0x2e5740))(p,v);}
static int visible(A p){return p&&*(unsigned char*)(clean(p)+0x154);}
static void text(A p,const char *s,A b){if(p)((void(*)(A,const char*))(b+0x2eb5b4))(p,s);}
static unsigned append(char *dst,unsigned at,unsigned cap,const char *s){
 if(!s)return at;while(*s&&at+1<cap)dst[at++]=*s++;dst[at]=0;return at;
}
static void caption(A f,const char *id,const char *prefix,unsigned value,A b){
 char buf[96];unsigned at=append(buf,0,sizeof(buf),prefix);
 append(buf,at,sizeof(buf),value<=4?names[value]:"未开始战局");text(child(f,id,b),buf,b);
}
static int music(A f,A b){return visible(child(f,"gbox_bgm_player_panel",b))||visible(child(f,"gbox_bgm_pack_select_panel",b));}
static void bottom_geometry(A f,A b){
 A p=child(f,"tmp_okButton",b);if(!p)return;
 const float margin[4]={536.f,616.f,0.f,0.f};
 ((void(*)(A,float))(b+0x2e5c90))(p,460.f);
 ((void(*)(A,float))(b+0x2e5cbc))(p,64.f);
 ((void(*)(A,int))(b+0x2e5c1c))(p,0);
 ((void(*)(A,int))(b+0x2e5c68))(p,2);
 ((void(*)(A,const float*))(b+0x2e4e64))(p,margin);
 p=child(p,"btn_ok",b);if(p){
  ((void(*)(A,float))(b+0x2e5c90))(p,460.f);
  ((void(*)(A,float))(b+0x2e5cbc))(p,64.f);
 }
}
__attribute__((used)) int difficulty_ui2918_modal(void *f,A b){return visible(child((A)f,"difficulty2918_panel",b));}
static void paint(A f,A b){
 unsigned selected=difficulty2918_setting(b);if(selected>3)selected=0;
 caption(f,"difficulty2918_open_label","游戏难度：",selected,b);
 caption(f,"difficulty2918_preference","新开局默认：",selected,b);
 caption(f,"difficulty2918_current","当前战局：",difficulty2918_current(b),b);
 text(child(f,"opponent2922_toggle_label",b),opponent2922_preference(b)?"拟人 AI：开启":"拟人 AI：关闭",b);
 text(child(f,"opponent2922_scope",b),opponent2922_enabled(b)?
      "当前征服已启用；修改开关只影响下一次新局。":
      "仅征服新局生效；战役、远征和已有旧档不额外开启。",b);
 if(enemy_strength2918_capacity(b)){
  char buf[144];unsigned n=append(buf,0,sizeof(buf),"当前战局：");
  unsigned current=difficulty2918_current(b);
  n=append(buf,n,sizeof(buf),current<=4?names[current]:"未开始战局");
  append(buf,n,sizeof(buf),"（新增敌军成长已达容量上限）");
  text(child(f,"difficulty2918_current",b),buf,b);
 }
 char id[]="difficulty2918_selected_0";
 for(unsigned i=0;i<4;i++){id[24]='0'+i;show(child(f,id,b),i==selected,b);}
}
static int valid_scene(A scene,A kernel,A b){
 scene=clean(scene);kernel=clean(kernel);
 return scene&&clean(*(A*)scene)==b+0x8c65a8&&clean(*(A*)(scene+8))==kernel&&form(scene);
}
static void open_click(void *kernel,void *button,void *scene){
 (void)button;A b=ui_base50();if(!valid_scene((A)scene,(A)kernel,b))return;
 A f=form((A)scene);if(music(f,b))return;
 paint(f,b);text(child(f,"difficulty2918_status",b),"选择后自动保存，下次新开局生效。",b);
 show(child(f,"difficulty2918_panel",b),1,b);
}
static void close_click(void *kernel,void *button,void *scene){
 (void)button;A b=ui_base50();if(!valid_scene((A)scene,(A)kernel,b))return;
 show(child(form((A)scene),"difficulty2918_panel",b),0,b);
}
static void choice_click(void *kernel,void *button,void *scene){
 A b=ui_base50();if(!button||!valid_scene((A)scene,(A)kernel,b))return;
 A f=form((A)scene);if(!difficulty_ui2918_modal((void*)f,b)||music(f,b))return;
 unsigned selected=4;char id[]="difficulty2918_choice_0";
 for(unsigned i=0;i<4;i++){id[22]='0'+i;if(child(f,id,b)==(A)button){selected=i;break;}}
 if(selected>3)return;
 int saved=difficulty2918_set_setting(b,selected);paint(f,b);
 text(child(f,"difficulty2918_status",b),saved?"已保存，下次新开局生效。当前战局保持原难度。":"保存失败，已保留原设置。请重试。",b);
}
static void blocker_click(void *kernel,void *button,void *scene){(void)kernel;(void)button;(void)scene;}
static void opponent_click(void *kernel,void *button,void *scene){
 (void)button;A b=ui_base50();if(!valid_scene((A)scene,(A)kernel,b))return;
 A f=form((A)scene);if(!difficulty_ui2918_modal((void*)f,b)||music(f,b))return;
 unsigned enabled=!opponent2922_preference(b);
 int saved=opponent2922_set_preference(b,enabled);paint(f,b);
 text(child(f,"difficulty2918_status",b),saved?
      "已保存，仅新开征服生效。当前战局规则保持不变。":
      "保存失败，已保留原开关。请重试。",b);
}
__attribute__((used)) void difficulty_ui2918_bind(void *scene,A b){
 if(!scene)return;
 void(*bind)(void*,int,const char*,void(*)(void*,void*,void*))=(void*)(b+0x1e5ba0);
 bind(scene,0,"difficulty2918_open",open_click);bind(scene,0,"difficulty2918_close",close_click);
 bind(scene,0,"difficulty2918_blocker",blocker_click);
 bind(scene,0,"opponent2922_toggle",opponent_click);
 char id[]="difficulty2918_choice_0";
 for(unsigned i=0;i<4;i++){id[22]='0'+i;bind(scene,0,id,choice_click);}
}
__attribute__((used)) void difficulty_ui2918_open(void *scene,A b){
 A f=form((A)scene);if(!f)return;
 if(!child(f,"difficulty2918_open",b))create_menu_widget(f,b,difficulty2918_entry_xml,sizeof(difficulty2918_entry_xml),"Button");
 if(!child(f,"difficulty2918_panel",b))create_menu_widget(f,b,difficulty2918_panel_xml,sizeof(difficulty2918_panel_xml),"GroupBox");
 bottom_geometry(f,b);
 show(child(f,"difficulty2918_panel",b),0,b);show(child(f,"difficulty2918_open",b),!music(f,b),b);
 difficulty_ui2918_bind(scene,b);paint(f,b);
}
__attribute__((used)) void difficulty_ui2918_music_scope(void *f0,int shown,A b){
 A f=(A)f0;show(child(f,"difficulty2918_open",b),!shown,b);
 if(shown)show(child(f,"difficulty2918_panel",b),0,b);
}
__attribute__((used)) int difficulty_ui2918_back(A scene,A b){
 scene=clean(scene);if(!scene||clean(*(A*)scene)!=b+0x8c65a8)return 0;
 A f=form(scene);if(!difficulty_ui2918_modal((void*)f,b))return 0;
 show(child(f,"difficulty2918_panel",b),0,b);return 1;
}
