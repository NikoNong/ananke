/* Fit complete sheets through the engine's existing GUI density. The same
 * density is used for measurement, painting and scroll input; cached render
 * rectangles therefore remain the real hit areas. Full-screen forms keep
 * their existing responsive layouts. No XML IDs or event bindings change. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "ui50.h"
#include "perf_q.h"
typedef unsigned long A;
typedef struct {A form;float density;unsigned pad;} Fit165;
typedef struct {unsigned magic,next;Fit165 entries[128];A checkpointPress01,checkpointFailed01;unsigned checkpointFinger01,checkpointCancelled01;} Fits165;
_Static_assert(sizeof(Fits165)<=0x3000,"Menu viewport reservation");
static A clean(A p){return p&0x00fffffffffffffful;}
static float *density165(A b){return (float*)clean(*(A*)(b+0x8f3ce8));}
static Fits165 *fits165(A b){
 Fits165*s=(void*)(b+JL_MENU135+0x100);
 if(s->magic!=0x165f175u){unsigned char*p=(void*)s;for(unsigned i=0;i<sizeof(*s);i++)p[i]=0;s->magic=0x165f175u;}
 return s;
}
static Fit165 *entry165(A form,A b,int create){
 Fits165*s=fits165(b);form=clean(form);
 for(unsigned i=0;i<128;i++)if(s->entries[i].form==form)return &s->entries[i];
 if(!create)return 0;
 Fit165*f=&s->entries[s->next++%128];f->form=form;f->density=0;return f;
}
static int sheet165(A f,A b){A vt=clean(*(A*)f);return vt==b+0x8d14f0||vt==b+0x8c08c8||vt==b+0x8d07d8;}
static float bounded165(float n){return n>=0.f&&n<2048.f?n:0.f;}
extern int detail_ui166(A,A);
extern int country_fit2912(A,A);
extern int navigation_layout124(A,A);
extern void rep_ui_tick124(A,A);
extern int campaign_fit166(A,A);
extern int conquest_fit166(A,A);
extern int reward_tip_fit176(A,A);
extern int reward_tip_input176(A,A,A);
extern int battle_hud_fit176(A,A);
extern int diplomacy_hud_fit2932(A,A);
extern int backpack_layout2928(A,A);
extern int claims_fit176(A,A);
extern void collection_bounds176(A,A,float*,float*);
static A find165(A b,A p,const char *id){return p?((A(*)(A,const char*))(b+0x2e51c4))(p,id):0;}
static int full_country2915(A f,A b){
 A surface=find165(b,f,"kb2915_country_surface"),map=find165(b,f,"kb2912_country_picker");
 return (surface&&*(unsigned char*)(surface+0x154))||
        (surface&&map&&*(unsigned char*)(map+0x154));
}
static int named165(A f,const char *expected){
 A str=clean(f)+0xd0;
 const char *s=*(unsigned char*)str&1?(const char*)clean(*(A*)(str+16)):(const char*)(str+1);
 while(*expected&&*s==*expected){s++;expected++;}return !*s&&!*expected;
}
#include "ui_scale2930.inc"
#include "facility_layout2924.inc"
#include "common_toolbar2925.inc"
#include "general_roster_ui2937.inc"
#include "common_theme2932.inc"
#include "reward_readability2935.inc"
#include "skin_catalog2926.inc"
#include "acquisition2928.inc"
/* Both pause forms lay out a separate checkpoint button below the objectives. */
#pragma clang section text=".textpresentation2928" rodata=".ropresentation2928"
static int checkpoint_open01(A b,int english){
 char path[1024];
 if(!((int(*)(const char*,char*))(b+0x175821c))("cw-checkpoint-menu.request",path)||path[0]!='/')return 0;
 A file=((A(*)(const char*,const char*))(b+0x15e660))(path,"wb");
 if(!file)return 0;
 char language=english?'E':'C';
 int ok=((A(*)(const void*,A,A,A))(b+0x160820))(&language,1,1,file)==1;
 int closed=((int(*)(A))(b+0x163740))(file);
 return ok&&!closed;
}
__attribute__((noinline)) static void checkpoint_caption01(A form,A b,int visible){
 if(!visible)return;
 A label=find165(b,form,"lbl_checkpoint01");
 if(!label)return;
 int en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 const char *text=fits165(b)->checkpointFailed01==clean(form)?
    (en?"Could not open. Tap to retry":"未打开，点此重试"):(en?"Battle checkpoints":"战局保存点");
 A str=clean(label)+0x180;
 const char *shown=*(unsigned char*)str&1?(const char*)clean(*(A*)(str+16)):(const char*)(str+1);
 const char *p=shown,*q=text;if(p)while(*p&&*p==*q){p++;q++;}
 if(!p||*p!=*q)ward_text(label,text,b);
}
__attribute__((noinline)) static int checkpoint_input01(A form,A event,A b){
 if(!form||!event||(!named165(form,"form_pause")&&!named165(form,"form_pause_conquest")))return 0;
 A e=clean(event);if(*(unsigned*)e!=1)return 0;
 unsigned phase=*(unsigned*)(e+8),finger=*(unsigned*)(e+20);
 if(phase>3)return 0;
 A btn=find165(b,form,"btn_checkpoint01"),slots=find165(b,form,"conquest_manual_save_overlay"),confirm=find165(b,form,"manual_overwrite_overlay");
 Fits165 *s=fits165(b);
 if(!btn||!slots||!confirm||*(unsigned char*)(clean(slots)+0x154)||*(unsigned char*)(clean(confirm)+0x154)){
  s->checkpointPress01=0;return 0;
 }
 float x=*(float*)(e+12),y=*(float*)(e+16);int hit=ward_hit(btn,x,y);
 if(phase==0){
  if(!hit){s->checkpointPress01=0;return 0;}
  s->checkpointPress01=clean(form);s->checkpointFinger01=finger;s->checkpointCancelled01=0;return 1;
 }
 if(s->checkpointPress01!=clean(form)||s->checkpointFinger01!=finger)return 0;
 if(!hit)s->checkpointCancelled01=1;
 if(phase==2||phase==3){
  int chosen=phase==2&&!s->checkpointCancelled01;
  s->checkpointPress01=0;
  if(chosen)s->checkpointFailed01=checkpoint_open01(b,*(unsigned char*)(b+JL_PLATE_LANG110)==2)?0:clean(form);
 }
 return 1;
}
#pragma clang section text=".text147" rodata=".rodata147"

/* Rank/nobility cards are rendered into fixed 205x250 targets (410x500 at
 * the engine's 2x texture scale). They must use target-local density 1,
 * independently of the phone/tablet window density. CImage then displays
 * the complete cached texture at the enclosing sheet's density. */
static int upgrade_card165(A f,A b,float *density){
 if(!named165(f,"form_group_rank")&&!named165(f,"form_group_nobility"))return 0;
 float old=*density,rect[4]={0.f,0.f,205.f,250.f};
 Fit165 *entry=entry165(f,b,1);
 if(entry->density!=1.f){
  ((void(*)(A))(b+0x2e4f08))(f);entry->density=1.f;
 }
 *density=1.f;
 ((void(*)(A,const float*))(b+0x2e5f0c))(f,rect+2);
 ((void(*)(A,const float*,int))(b+0x2e6168))(f,rect+2,0);
 ((void(*)(A,const float*,int))(b+0x2e6478))(f,rect,0);
 *density=old;return 1;
}
/* The stock Repeater measures and positions its children in design units.
 * Each scene keeps its scrolling and hit calculations in these units
 * and adapts the final texture scale using its measured viewport. */
extern void entry_phase170(A,unsigned,A);
extern void entry_gui_done170(A);
extern int profile_modal_layout2922(A,A);
static void dirty165(A root,A b){
 A p=root;unsigned visits=0;
 while(p&&visits++<16384){
  /* Preserve CWidget's valid/dirty state transition. Raw writes at +0x34
   * left old valid flags set and also dirtied unrelated position flags. */
  ((void(*)(A))(b+0x2e4f08))(p);
  /* Native parent/child checks compare the complete pointer, including the
   * Android allocation tag. Keep links intact when calling the engine. */
  A child=*(A*)(clean(p)+0x120);if(child){p=child;continue;}
  while(p&&p!=root&&!*(A*)(clean(p)+0x138))p=*(A*)(clean(p)+0x118);
  if(!p||p==root)break;p=*(A*)(clean(p)+0x138);
 }
}
/* TmpWindow adds its own close button and title after parsing the children.
 * Save slots and the overwrite dialog each supply their own navigation. */
static void pause_header165(A form,A b){
 if(!named165(form,"form_pause")&&!named165(form,"form_pause_conquest"))return;
 A slots=find165(b,form,"conquest_manual_save_overlay");
 A confirm=find165(b,form,"manual_overwrite_overlay");
 A frame=find165(b,form,"inner_title_frame");
 if(!slots||!confirm||!frame)return;
 int show=!(*(unsigned char*)(clean(slots)+0x154)||*(unsigned char*)(clean(confirm)+0x154));
 checkpoint_caption01(form,b,show);
 if(!!*(unsigned char*)(clean(frame)+0x154)!=show)
  ((void(*)(A,int))(b+0x2e5740))(frame,show);
}
static void layout_current_canvas2930(A form){
 if(!form)return;
 A b=ui_base50(),k=clean(((A(*)(void))(b+0x1dcb3c))());if(!k)return;
 float width=(float)*(int*)(k+0x68),height=(float)*(int*)(k+0x6c);
 if(!(width>0.f&&height>0.f&&width<32768.f&&height<32768.f))return;
 float*d=density165(b),old=*d,s=1.f,rect[4]={0,0,width,height};
 pause_header165(form,b);
 if(named165(form,"form_country_tech")){
  extern void technology_layout2928(A,float,float,A);
  technology_layout2928(form,width-bounded165(*(float*)(k+0x70))-bounded165(*(float*)(k+0x78))-24.f,
                         height-bounded165(*(float*)(k+0x74))-bounded165(*(float*)(k+0x7c))-24.f,b);
 }
 if(upgrade_card165(form,b,d))return;
 int city_full=named165(form,"form_city");
 float cityInset=city_full?0.f:24.f;
 int facility=facility_layout(form,b,width-bounded165(*(float*)(k+0x70))-bounded165(*(float*)(k+0x78))-cityInset,
                 height-bounded165(*(float*)(k+0x74))-bounded165(*(float*)(k+0x7c))-cityInset);
 int country_full=full_country2915(form,b)||city_full;
 if(country_full){
  /* These are full-window screens, not fitted sheets. Legacy TmpForm/body
   * dimensions must never scale the opaque surface down to reveal the map. */
  float fullWidth=width,fullHeight=height;
  if(city_full){
   fullWidth-=bounded165(*(float*)(k+0x70))+bounded165(*(float*)(k+0x78));
   fullHeight-=bounded165(*(float*)(k+0x74))+bounded165(*(float*)(k+0x7c));
  }
  if(*(float*)(form+0x3c)!=fullWidth||*(float*)(form+0x40)!=fullHeight)
   ((void(*)(A,float,float))(b+0x2e5ce8))(form,fullWidth,fullHeight);
 }
 entry_phase170(form,8,b);
 float baseDensity=*(float*)(k+0x9c);if(!(baseDensity>=.20f&&baseDensity<=2.41f))baseDensity=old;
 if(sheet165(form,b)&&old>0.f){
  if(!country_full){
  float fw=*(float*)(form+0x3c),fh=*(float*)(form+0x40);
  collection_bounds176(form,b,&fw,&fh);
  if(named165(form,"form_itembank")){
   A wp=find165(b,form,"wardrobe_panel"),ap=find165(b,form,"acquisition_panel");
   if(!(wp&&*(unsigned char*)(clean(wp)+0x154))&&!(ap&&*(unsigned char*)(clean(ap)+0x154))){
    if(!(fw>0.f))fw=0.f;if(!(fh>0.f))fh=0.f;
   }
  }
  /* Full-screen TmpForm headers stay full-screen. Fit an oversized fixed
   * body/popup inside them, rather than fitting decorative backdrop art. */
  if(clean(*(A*)form)==b+0x8d07d8){
   A child=clean(*(A*)(form+0x120));
   for(unsigned count=0;child&&count<512;count++){
    A vt=clean(*(A*)child);
    if(*(unsigned char*)(child+0x154)&&clean(*(A*)(child+0x120))&&
       (vt==b+0x8d15f8||vt==b+0x8d1e28)){
     float w=*(float*)(child+0x3c),h=*(float*)(child+0x40);
     if(w>0.f&&w<32768.f){w+=bounded165(*(float*)(child+0x5c))+bounded165(*(float*)(child+0x64));if(w>fw)fw=w;}
     if(h>0.f&&h<32768.f){h+=bounded165(*(float*)(child+0x60))+bounded165(*(float*)(child+0x68));if(h>fh)fh=h;}
    }
    A next=clean(*(A*)(child+0x138));if(next==child)break;child=next;
   }
  }
  float l=bounded165(*(float*)(k+0x70)),t=bounded165(*(float*)(k+0x74));
  float r=bounded165(*(float*)(k+0x78)),bt=bounded165(*(float*)(k+0x7c));
  /* The final AD title overhangs the paper by 12 design units. Reserve
   * that space before fitting so it never clips against the screen top. */
  float topPad=clean(*(A*)form)==b+0x8d07d8?12.f:28.f;
  float aw=width-l-r-24.f,ah=height-t-bt-topPad-12.f;
  if(aw>160.f&&ah>160.f){
   if(fw>aw&&fw<32768.f)s=aw/fw;
   if(fh>ah&&fh<32768.f&&ah/fh<s)s=ah/fh;
   int options=named165(form,"form_option");
   int roster=named165(form,"form_generalbank");
   int skins=named165(form,"form_skin_select");
   if(options||roster||skins){
    A body=(roster||skins)?find165(b,form,"tmp_body"):0;
    int browsing=1;
    if(roster){
     const char *panels[]={"wardrobe_panel","acquisition_panel","skinshop_panel","luck_panel","cooperation_panel","sort63_panel"};
     for(unsigned i=0;i<sizeof(panels)/sizeof(panels[0]);i++){
      A panel=find165(b,form,panels[i]);
      if(panel&&*(unsigned char*)(clean(panel)+0x154))browsing=0;
     }
    }
    if(skins){
     A overlay=find165(b,form,"skin_full_overlay");
     if(overlay&&*(unsigned char*)(clean(overlay)+0x154))browsing=0;
    }
    float bw=options?fw:(body?*(float*)(clean(body)+0x3c):0.f);
    float bh=options?fh:(body?*(float*)(clean(body)+0x40):0.f);
    if(browsing&&bw>0.f&&bh>0.f){
     float target=1.22f;
     float ww=aw/(bw+(roster?84.f:0.f)),hh=ah/(bh+(options?0.f:80.f));
     if(ww<target)target=ww;
     if(hh<target)target=hh;
     if(target>0.f)s=target;
    }
   }
   if(s!=1.f){rect[0]=(l+12.f)/s;rect[1]=(t+topPad)/s;rect[2]=aw/s;rect[3]=ah/s;}
  }
  }
  Fit165*f=entry165(form,b,1);float next=baseDensity*s;
  /* A newly registered form was constructed at the current GUI density.
   * Do not invalidate the whole battlefield merely to populate this cache. */
  float previous=f->density>0.f?f->density:old;
  if(previous!=next){entry_phase170(form,14,b);dirty165(form,b);}
  f->density=next;
  *d=next;
 }
 /* Full-page TmpForm keeps a full viewport even when its fixed body uses
  * fitted density. Insetting the root exposed the previous scene's title and
  * Back control along the top; only the contained body needs a safe margin. */
 if(!country_full&&clean(*(A*)form)==b+0x8d07d8){
  rect[0]=rect[1]=0.f;rect[2]=width/s;rect[3]=height/s;
 }
 if(facility&&!city_full){
  float l=bounded165(*(float*)(k+0x70)),t=bounded165(*(float*)(k+0x74));
  float r=bounded165(*(float*)(k+0x78)),bt=bounded165(*(float*)(k+0x7c));
  rect[0]=(l+12.f)/s;rect[1]=(t+12.f)/s;
  rect[2]=(width-l-r-24.f)/s;rect[3]=(height-t-bt-24.f)/s;
 }
 if(city_full){
  rect[0]=bounded165(*(float*)(k+0x70));rect[1]=bounded165(*(float*)(k+0x74));
  rect[2]=width-rect[0]-bounded165(*(float*)(k+0x78));
  rect[3]=height-rect[1]-bounded165(*(float*)(k+0x7c));
 }
 ((void(*)(A,const float*))(b+0x2e5f0c))(form,rect+2);
 entry_phase170(form,9,b);
 ((void(*)(A,const float*,int))(b+0x2e6168))(form,rect+2,0);
 entry_phase170(form,10,b);
 /* Some upstream fixed sheets also carry negative entrance margins (the
  * general window has y=-25). Keep the complete final rectangle reachable
  * instead of preserving an off-screen offset after fitting its size. */
 if(!country_full&&sheet165(form,b)&&*(float*)(form+0x3c)>0.f&&*(float*)(form+0x40)>0.f){
  float pos[2]={rect[0]+*(float*)(form+0xa0)+*(float*)(form+0x95),
                rect[1]+*(float*)(form+0xa4)+*(float*)(form+0x99)};
  float size[2]={*(float*)(form+0x8d),*(float*)(form+0x91)};
  float lo[2]={bounded165(*(float*)(k+0x70))/s,bounded165(*(float*)(k+0x74))/s};
  float hi[2]={(width-bounded165(*(float*)(k+0x78)))/s,
               (height-bounded165(*(float*)(k+0x7c)))/s};
  for(unsigned i=0;i<2;i++){
   if(size[i]>0.f&&size[i]<=hi[i]-lo[i]){
    float target=pos[i];if(target<lo[i])target=lo[i];if(target+size[i]>hi[i])target=hi[i]-size[i];
    rect[i]+=target-pos[i];
   }
  }
 }
 ((void(*)(A,const float*,int))(b+0x2e6478))(form,rect,0);
 entry_phase170(form,11,b);
 /* 2.9.34 has one diplomacy workspace. Legacy form enrichment is retired. */
 int again=detail_ui166(form,b);
 again|=country_fit2912(form,b);
 again|=campaign_fit166(form,b);
 again|=conquest_fit166(form,b);
 again|=reward_tip_fit176(form,b);
 again|=battle_hud_fit176(form,b);
 again|=diplomacy_hud_fit2932(form,b);
 again|=common_theme2932(form,b);
 again|=ad_city_material2937(form,b);
 again|=reward_readability2935(form,b);
 again|=backpack_layout2928(form,b);
 again|=claims_fit176(form,b);
 again|=profile_modal_layout2922(form,b);
 again|=common_toolbar2925(form,b,k);
 again|=navigation_layout124(form,b);
 again|=general_roster_chrome2937(form,b);
 if(named165(form,"form_battle"))gold_sync_deployed2928(k,b);
 int wardrobeChanged2928=wardrobe_layout2926(form,b,k);
 again|=wardrobeChanged2928;
 again|=acquisition_layout2928(form,b,k,wardrobeChanged2928);
 if(again){
  ((void(*)(A,const float*))(b+0x2e5f0c))(form,rect+2);
  ((void(*)(A,const float*,int))(b+0x2e6168))(form,rect+2,0);
  ((void(*)(A,const float*,int))(b+0x2e6478))(form,rect,0);
 }
 if(acquisition_finish2928(form,b)){
  ((void(*)(A,const float*))(b+0x2e5f0c))(form,rect+2);
  ((void(*)(A,const float*,int))(b+0x2e6168))(form,rect+2,0);
  ((void(*)(A,const float*,int))(b+0x2e6478))(form,rect,0);
 }
 *d=old;
 entry_phase170(form,12,b);
}
__attribute__((used)) void form_layout165(A form){
 A b=ui_base50();UiCanvas2930 saved={0};
 enter_ui_canvas2930(&saved,form,b);layout_current_canvas2930(form);leave_ui_canvas2930(&saved,b);
}
extern void turn_timing_busy2930(unsigned,int,unsigned long);
__attribute__((used)) void gui_layout165(A guiSystem,A kernel){
 (void)guiSystem;(void)kernel;A b=ui_base50();
 /* Q: a non-final speed sub-step consumes its one skip; the last sub-step
  * (and every other caller) lays out as before. */
 PerfQ *q=perf_q(b);
 if(q->skip_layout){q->skip_layout=0;q->skipped++;return;}
 q->layouts++;
 turn_timing_busy2930(1,1,b);
 A gui=clean(((A(*)(void))(b+0x2e8ef4))());if(!gui){turn_timing_busy2930(1,0,b);return;}
 /* CWidget's hidden layout compares child->parent against this exact value.
  * Stripping the allocation tag here makes an attached child look detached. */
 A p=*(A*)(gui+0x120);
 for(unsigned count=0;p&&count<512;count++){
  A next=*(A*)(clean(p)+0x138);form_layout165(p);if(next==p)break;p=next;
 }
 entry_gui_done170(b);
 turn_timing_busy2930(1,0,b);
}
extern A form_input_stock165(A,A);
extern int battle_drawer_chrome2937(A,A);
static A input_current_canvas2930(A form,A event){
 A b=ui_base50();float*d=density165(b),old=*d;
 pause_header165(form,b);
 battle_drawer_chrome2937(form,b);
 general_roster_chrome2937(form,b);
 Fit165*f=entry165(form,b,0);if(f&&f->density>0.f)*d=f->density;
 extern int rep_terms_input(A,A,A);
 if(checkpoint_input01(form,event,b)||rep_terms_input(form,event,b)||acquisition_input2928(form,event,b)||wardrobe_input2926(form,event,b)||reward_tip_input176(form,event,b)){*d=old;return 1;}
 A result=form_input_stock165(form,event);*d=old;return result;
}
__attribute__((used)) A form_input165(A form,A event){
 A b=ui_base50();UiCanvas2930 saved={0};enter_ui_canvas2930(&saved,form,b);
 A result=input_current_canvas2930(form,event);leave_ui_canvas2930(&saved,b);return result;
}
__attribute__((used)) void form_draw165(A form){
 A b=ui_base50();float*d=density165(b),old=*d;
 UiCanvas2930 saved={0};enter_ui_canvas2930(&saved,form,b);
 pause_header165(form,b);
 Fit165*f=entry165(form,b,0);if(f&&f->density>0.f)*d=f->density;
 rep_ui_tick124(form,b);
 ((void(*)(A))(b+0x6f09b7c))(form);*d=old;leave_ui_canvas2930(&saved,b);
}
