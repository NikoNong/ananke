/* Settings scene only. No startup, save/HQ synchronization or battle hook. */
#include "ui50.h"
#include "speed_protocol17.h"
#include "settings144.h"
#include "difficulty_ui2918.h"
extern qs_uptr create_menu_widget(qs_uptr,qs_uptr,const char *,unsigned,const char *);
extern void music_visibility165(qs_uptr,qs_uptr,int,qs_uptr);
extern void music_bind165(qs_uptr,qs_uptr);
extern void layout_trace_arm171(qs_u32,qs_uptr);
extern void layout_trace_mark171(qs_u32,qs_u32,qs_uptr);
static const qs_u32 rates52[]={100,200,300,400,500,600,800,1000};
/* This module is copied into another ELF without runtime relocations. Keep
 * inline characters, not link-time absolute pointers to string literals. */
static const char labels52[][8]={"1×","2×","3×","4×","5×","6×","8×","10×"};
static void *ptr52(void *p,qs_uptr off){return *(void **)((qs_uptr)p+off);}
static void *child52(void *p,const char *id,qs_uptr b){return p?((void *(*)(void *,const char *))(b+0x2e51c4))(p,id):0;}
static Ui50 *state52(qs_uptr b){Ui50 *u=(void *)(b+UI50_OFFSET);return u->magic==UI50_MAGIC&&u->version==UI50_VERSION?u:0;}
static int music_modal155(void *form,qs_uptr b){
 void *player=child52(form,"gbox_bgm_player_panel",b),*packs=child52(form,"gbox_bgm_pack_select_panel",b);
 return (player&&*(unsigned char *)((qs_uptr)player+0x154))||
        (packs&&*(unsigned char *)((qs_uptr)packs+0x154));
}
/* When a music modal is open, hide the settings sheet so its left-column
 * captions cannot paint beside or above the undersized 860-wide panel.
 * Stash the previous visible flags and restore them when both modals close.
 * Do not change the player/chooser chrome itself. */
static const char settings_sheet155[][32]={
 "speed_panel90","settings_audio144","gbox_music","lbl_music","lbl_sound",
 "settings_music_caption165","gbox_bgm_entry","gbox_grid","gbox_auto",
 "gbox_language","gbox_lab","gbox_scroll","gbox_adSet","tmp_okButton"
};
_Static_assert(sizeof settings_sheet155/sizeof settings_sheet155[0]==SETTINGS_SHEET155_N,
 "settings visibility snapshot must match the control list");
_Static_assert(sizeof(Ui50)<=0x19000,"settings state must end before campaign state");
static void settings_scope155(void *form,qs_uptr b){
 /* The injector maps compiled .data together with code as R-X. A writable
  * C static crashes on first settings entry; use the reserved RW Ui50 block. */
 Ui50 *u=state52(b);if(!u)return;
 SettingsSheet155 *s=&u->settings_sheet155;
 int modal=music_modal155(form,b);
 difficulty_ui2918_music_scope(form,modal,b);
 void (*vis)(void *,int)=(void *)(b+0x2e5740);
 qs_u32 i;
 if((qs_uptr)form!=s->form){
  s->stashed=0;s->form=(qs_uptr)form;
 }
 if(modal){
  if(!s->stashed){
   for(i=0;i<SETTINGS_SHEET155_N;i++){
    void *w=child52(form,settings_sheet155[i],b);
    s->saved[i]=w?*(unsigned char *)((qs_uptr)w+0x154):0;
   }
   s->stashed=1;
  }
  for(i=0;i<SETTINGS_SHEET155_N;i++){
   void *w=child52(form,settings_sheet155[i],b);
   if(w)vis(w,0);
  }
 }else if(s->stashed){
  for(i=0;i<SETTINGS_SHEET155_N;i++){
   void *w=child52(form,settings_sheet155[i],b);
   if(w)vis(w,s->saved[i]);
  }
  s->stashed=0;
 }
}
/* The edition's player/chooser are siblings, and the extra rate panel is
 * appended after them. Reconcile at the actual visibility transition, before
 * the next draw or touch; merely painting a higher background leaks input. */
void settings_music_visible155(void *modal,int visible,qs_uptr b){
 if(!modal)return;
 ((void (*)(void *,int))(b+0x2e5740))(modal,visible);
 void *form=ptr52(modal,0x118);if(form){settings_scope155(form,b);music_visibility165((qs_uptr)form,(qs_uptr)modal,visible,b);}
}
int settings_back155(qs_uptr scene,qs_uptr kernel,qs_uptr b){
 (void)kernel;
 /* Only SceneOption owns these panels; never consume another scene's Back. */
 if(*(qs_uptr *)scene!=b+0x8c65a8)return 0;
 if(difficulty_ui2918_back(scene,b))return 1;
 void *form=ptr52((void *)scene,0x60);if(!form)return 0;
 void *modal=child52(form,"gbox_bgm_pack_select_panel",b);
 if(!modal||!*(unsigned char *)((qs_uptr)modal+0x154))
  modal=child52(form,"gbox_bgm_player_panel",b);
 if(!modal||!*(unsigned char *)((qs_uptr)modal+0x154))return 0;
 settings_music_visible155(modal,0,b);return 1;
}
static qs_u32 index52(qs_uptr b){
 Ui50 *u=state52(b);JunlueSpeed *s=(void *)(b+JUNLUE_SPEED_OFFSET);qs_u32 p=100;
 if(s->magic==JUNLUE_SPEED_MAGIC&&s->version==JUNLUE_SPEED_VERSION)p=__atomic_load_n(&s->requested_percent,__ATOMIC_ACQUIRE);
 if(u&&__atomic_load_n(&u->rate_seq52,__ATOMIC_ACQUIRE))p=__atomic_load_n(&u->rate_requested52,__ATOMIC_RELAXED);
 for(qs_u32 i=0;i<8;i++)if(rates52[i]==p)return i;return 0;
}
static void paint52(void *scene,qs_uptr b,qs_u32 chosen){
 void *form=ptr52(scene,0x60);if(!form)return;
 void *label=child52(form,"lbl_rate52",b);
 if(label)((void (*)(void *,const char *))(b+0x2eb5b4))(label,labels52[chosen]);
 char id[]="rate_selected52_0";
 for(qs_u32 i=0;i<8;i++){id[16]=(char)('0'+i);void *image=child52(form,id,b);if(image)((void (*)(void *,int))(b+0x2e5740))(image,i==chosen);}
}
static void rate52(void *kernel,void *button,void *scene){
 (void)kernel;qs_uptr b=ui_base50();Ui50 *u=state52(b);if(!u||!button||!scene)return;
 /* Also reject a queued click from the settings sheet after a modal opens. */
 void *form=ptr52(scene,0x60);if(!form||music_modal155(form,b)||difficulty_ui2918_modal(form,b))return;
 qs_uptr value=(qs_uptr)ptr52(button,0x1a0);qs_u32 index=index52(b);
 if(value>=1&&value<=8)index=(qs_u32)value-1;
 else if(value==10){if(index)index--;}
 else if(value==11){if(index<7)index++;}else return;
 layout_trace_arm171(2,b);
 layout_trace_mark171(6,rates52[index],b);
 qs_u32 seq=__atomic_load_n(&u->rate_seq52,__ATOMIC_RELAXED);
 __atomic_store_n(&u->rate_seq52,seq|1u,__ATOMIC_RELEASE);
 __atomic_store_n(&u->rate_requested52,rates52[index],__ATOMIC_RELAXED);
 seq=(seq+2u)&0x7ffffffeu;if(!seq)seq=2;
 __atomic_store_n(&u->rate_seq52,seq,__ATOMIC_RELEASE);
 JunlueSpeed *speed=(void *)(b+JUNLUE_SPEED_OFFSET);
 if(speed->magic!=JUNLUE_SPEED_MAGIC||speed->version!=JUNLUE_SPEED_VERSION)return;
 __atomic_store_n(&speed->requested_percent,rates52[index],__ATOMIC_RELAXED);
 __atomic_fetch_add(&speed->requested_token,1u,__ATOMIC_RELEASE);
 /* r95: remember the choice across restarts (read back in speed_tick). */
 {
  void *(*open)(const char *,const char *)=(void *)(b+0x1757438);
  qs_uptr (*write)(const void *,qs_uptr,qs_uptr,void *)=*(void **)(b+0x8f0878);
  int (*close)(void *)=*(void **)(b+0x8f2008);
  char name[]="crownless_speed.cfg";
  char mode[]="wb";
  qs_u32 v[3]={JUNLUE_SPEED_FILE_MAGIC,rates52[index],rates52[index]^JUNLUE_SPEED_FILE_CHECK};
  void *f=open(name,mode);if(f){write(v,4,3,f);close(f);}
 }
 layout_trace_mark171(7,rates52[index],b);
 paint52(scene,b,index);
 layout_trace_mark171(8,rates52[index],b);
}
extern unsigned ui_scale_value2930(qs_uptr);
extern int ui_scale_store2930(qs_uptr,unsigned);
extern void ui_scale_show2930(qs_uptr,qs_uptr,int);
static void size_click2930(void *button,void *scene,int step){
 if(!button||!scene)return;
 qs_uptr b=ui_base50();void *f=ptr52(scene,0x60);
 if(!f||music_modal155(f,b)||difficulty_ui2918_modal(f,b))return;
 int value=step?(int)ui_scale_value2930(b)+10*step:100;
 if(value<80)value=80;
 if(value>120)value=120;
 ui_scale_show2930((qs_uptr)f,b,!ui_scale_store2930(b,(unsigned)value));
}
static void size_minus2930(void *k,void *button,void *s){(void)k;size_click2930(button,s,-1);}
static void size_plus2930(void *k,void *button,void *s){(void)k;size_click2930(button,s,1);}
static void size_reset2930(void *k,void *button,void *s){(void)k;size_click2930(button,s,0);}
void settings_bind52(void *scene,qs_uptr b){
 void (*bind)(void *,int,const char *,void (*)(void *,void *,void *))=(void *)(b+0x1e5ba0);
 char id[]="btn_rate52_0";
 for(qs_u32 i=0;i<8;i++){id[11]=(char)('0'+i);bind(scene,0,id,rate52);}
 bind(scene,0,"btn_rate52_down",rate52);bind(scene,0,"btn_rate52_up",rate52);
 bind(scene,0,"ui_size_minus2930",size_minus2930);bind(scene,0,"ui_size_plus2930",size_plus2930);
 bind(scene,0,"ui_size_reset2930",size_reset2930);
 difficulty_ui2918_bind(scene,b);
}
static void box144(void *widget,float x,float y,float width,float height,qs_uptr b){
 if(!widget)return;
 const float margin[4]={x,y,0,0};
 ((void (*)(void *,float))(b+0x2e5c90))(widget,width);
 ((void (*)(void *,float))(b+0x2e5cbc))(widget,height);
 ((void (*)(void *,int))(b+0x2e5c1c))(widget,0);
 /* Native vertical alignment: bottom=0, center=1, top=2. */
 ((void (*)(void *,int))(b+0x2e5c68))(widget,2);
 ((void (*)(void *,const float *))(b+0x2e4e64))(widget,margin);
}
static void geometry144(void *form,void *panel,qs_uptr b){
 /* Open() in the upstream edition moves some of these rows after inflating
  * XML. Apply our final geometry after that lifecycle, also on re-entry. */
 void *music=child52(form,"gbox_music",b);
 if(music){box144(ptr52(music,0x118),44,100,464,230,b);box144(music,0,0,464,230,b);}
 box144(child52(form,"lbl_music",b),20,28,96,40,b);
 box144(child52(form,"lbl_sound",b),20,108,96,40,b);
 box144(child52(form,"gbox_slider_music",b),154,46,222,16,b);
 box144(child52(form,"gbox_slider_sfx",b),154,126,222,16,b);
 box144(child52(form,"btn_musicmin",b),-44,-11,38,38,b);
 box144(child52(form,"btn_musicmax",b),228,-11,38,38,b);
 box144(child52(form,"btn_soundmin",b),-44,-11,38,38,b);
 box144(child52(form,"btn_soundmax",b),228,-11,38,38,b);
 box144(child52(form,"gbox_bgm_entry",b),198,266,252,44,b);
 box144(child52(form,"btn_bgm_player",b),0,0,252,44,b);
 void *grid=child52(form,"gbox_grid",b);
 box144(grid,536,100,460,92,b);
 box144(child52(grid,"lbl_showgrid",b),24,22,172,48,b);
 box144(child52(grid,"gbox_grid_switch2935",b),312,22,120,48,b);
 box144(child52(grid,"btn_showgrid",b),0,0,120,48,b);
 void *language=child52(form,"gbox_language",b);
 if(language){box144(ptr52(language,0x118),536,208,460,122,b);box144(language,0,0,460,122,b);}
 box144(child52(language,"btn_change_lang",b),200,37,240,48,b);
 box144(child52(form,"gbox_lab",b),44,492,464,108,b);
 box144(child52(form,"gbox_scroll",b),44,492,464,108,b);
 void *screen=child52(form,"lbl_screen",b);
 if(screen)box144(ptr52(screen,0x118),0,0,464,108,b);
 box144(screen,24,26,224,56,b);
 box144(child52(form,"btn_screen_zoom",b),276,26,164,56,b);
 box144(child52(form,"lbl_scroll",b),24,10,400,32,b);
 box144(child52(form,"gbox_slider_scroll",b),94,66,270,16,b);
 box144(child52(form,"btn_scroll_min",b),-50,-12,38,38,b);
 box144(child52(form,"btn_scroll_max",b),278,-12,38,38,b);
 void *ad=child52(form,"gbox_adSet",b),*ad_label=child52(ad,"lbl_ad",b);
 box144(ad,536,492,460,108,b);
 if(ad_label)box144(ptr52(ad_label,0x118),0,0,460,108,b);
 box144(ad_label,24,14,410,32,b);
 box144(child52(ad,"gbox_auto",b),316,58,120,34,b);
 box144(child52(form,"tmp_okButton",b),158,616,724,64,b);
 box144(panel,44,350,952,124,b);
 if(panel){
  char id[]="btn_rate52_0";
  for(qs_u32 i=0;i<8;i++){
   id[11]=(char)('0'+i);void *button=child52(panel,id,b);
   box144(button,34.f+i*112.f,54,100,52,b);
   if(button){
    ((void (*)(void *,int))(b+0x2e5740))(button,1);
    *(float *)((qs_uptr)button+0x158)=1.f;
   }
  }
 }
}
void settings_open52(void *scene,qs_uptr b){
 if(!scene)return;void *form=ptr52(scene,0x60);if(!form)return;
 if(!state52(b))ui_bind50(scene,b,4);
 if(!state52(b))return;
 /* Stock open conditionally grows the old vertically stacked sheet. The
  * new two-column sheet reserves those rows already; fix the final extent. */
 ((void (*)(void *,float))(b+0x2e5c90))(form,1040.f);
 ((void (*)(void *,float))(b+0x2e5cbc))(form,700.f);
 /* A legacy form can still be supplied by the edition's UI fallback. Build
  * the actual selectors there as well, then bind the same settings callbacks. */
 void *panel=child52(form,"speed_panel90",b);
 if(!panel)panel=(void *)create_menu_widget((qs_uptr)form,b,settings_panel144,sizeof(settings_panel144),"GroupBox");
 if(panel){
  ((void (*)(void *,int))(b+0x2e5740))(panel,1);
  *(float *)((qs_uptr)panel+0x158)=1.f;
 }
 void *old=child52(form,"gbox_speed",b);
 if(panel&&old)((void (*)(void *,int))(b+0x2e5740))(old,0);
 geometry144(form,panel,b);
 difficulty_ui2918_open(scene,b);
 settings_bind52(scene,b);
 music_bind165((qs_uptr)scene,b);
 /* The old five-step setting no longer multiplies the selected time rate. */
 *(qs_u32 *)((qs_uptr)scene+0x2a0)=3;
 void *uuid=child52(form,"img_uuidbg",b);if(uuid)((void (*)(void *,int))(b+0x2e5740))(uuid,0);
 char id[]="btn_rate52_0";
 for(qs_u32 i=0;i<8;i++){id[11]=(char)('0'+i);void *button=child52(form,id,b);if(button)*(qs_uptr *)((qs_uptr)button+0x1a0)=i+1;}
 void *button=child52(form,"btn_rate52_down",b);if(button)*(qs_uptr *)((qs_uptr)button+0x1a0)=10;
 button=child52(form,"btn_rate52_up",b);if(button)*(qs_uptr *)((qs_uptr)button+0x1a0)=11;
 paint52(scene,b,index52(b));
 ui_scale_show2930((qs_uptr)form,b,0);
 settings_scope155(form,b);
}
void skill_tip_layout52(void *scene,qs_uptr b){
 if(!scene)return;void *tip=ptr52(scene,0x318);if(!tip)return;
 void *label=child52(tip,"lbl_skill_desc",b),*content=child52(tip,"gb_skill_tip_desc_content",b),*scroll=child52(tip,"sclv_skill_tip_desc",b);
 if(!label||!content||!scroll)return;
 void *form=ptr52(scene,0x60);if(form)((void (*)(void *))(b+0x2e7e00))(form);
 float h=((float (*)(void *))(b+0x2ebbb8))(label);if(!(h>=0.f&&h<100000.f))h=350.f;
 h+=10.f;if(h<96.f)h=96.f;float visible=h>264.f?264.f:h;
 void (*height)(void *,float)=(void *)(b+0x2e5cbc);
 height(label,h);height(content,h);height(scroll,visible);height(tip,visible+64.f);
 /* This engine entry scrolls by a delta; zero does not reset the position.
  * Subtract the current offset when a different skill opens, keeping the
  * outer skill ribbon at its selected slot. */
 float delta[2]={*(float *)((qs_uptr)scroll+0x238),*(float *)((qs_uptr)scroll+0x23c)};
 ((void (*)(void *,float *,int))(b+0x2ee1e0))(scroll,delta,0);
}
