#pragma clang section text=".text147" rodata=".rodata147"
#include "menu_theme2922.h"
#include "cw_menu_catalog.h"
#include "identity92.h"
#include "native_layout72.h"
typedef MenuThemePtr2922 P;typedef unsigned U;
extern P ui_base50(void);
extern P create_menu_widget(P,P,const char*,unsigned,const char*);
extern void menu_fit104(P,P);
#define THEME_MAGIC2922 0x324d5443u
typedef struct {U magic,selected,displayed,serial,saveFailures,fallbackSequence;P menuScene;} Theme2922;
_Static_assert(sizeof(Theme2922)<=256,"menu theme reservation");
static P clean(P p){return p&0x00fffffffffffffful;}
static P raw(P p,U off){return p?*(P*)(clean(p)+off):0;}
static P child(P p,const char*n,P b){return p?((P(*)(P,const char*))(b+0x2e51c4))(p,n):0;}
static void show(P p,int on,P b){if(p)((void(*)(P,int))(b+0x2e5740))(p,on);}
static Theme2922*pref(P b){
 Theme2922*s=(void*)(b+JL_MENU_THEME2922);if(s->magic==THEME_MAGIC2922)return s;
 *s=(Theme2922){.magic=THEME_MAGIC2922};
 P f=((P(*)(const char*,const char*))(b+0x1757438))("crownless-theme2922.dat","rb");
 if(f){U d[5]={0};P n=((P(*)(void*,P,P,P))raw(b,0x8efe50))(d,1,sizeof(d),f);
  ((int(*)(P))(b+0x163740))(f);
  if(n==16&&d[0]==THEME_MAGIC2922&&d[1]==1&&d[2]<CW_NUM_THEMES&&d[3]==(d[0]^d[1]^d[2]))s->selected=d[2];
 }
 s->displayed=s->selected;return s;
}
static void save(P b,Theme2922*s){
 U d[4]={THEME_MAGIC2922,1,s->selected,THEME_MAGIC2922^1u^s->selected};
 P f=((P(*)(const char*,const char*))(b+0x1757438))("crownless-theme2922.dat","wb");
 if(!f){s->saveFailures++;return;}
 P n=((P(*)(const void*,P,P,P))(b+0x160820))(d,1,sizeof(d),f);
 int ok=((int(*)(P))(b+0x163740))(f);if(n!=sizeof(d)||ok)s->saveFailures++;
}
/* Called by the game's main-scene Open before it requests begin.mp3. Layout,
 * settings and the theme arrows never draw a new random number. */
_Static_assert(R92_MAX % CW_NUM_THEMES == 0, "all menu themes need equal odds");

static U fallback_theme2930(P base, Theme2922 *state) {
    long now[2] = {0, 0};
    int (*clock_read)(int, long *) = (void *)raw(base, 0x8ecef8);
    if (clock_read) clock_read(1, now); /* Android CLOCK_MONOTONIC */
    U bits = (U)now[0] ^ (U)now[1] ^ (U)(base >> 12);
    U first = (0u - CW_NUM_THEMES) % CW_NUM_THEMES;
    do {
        state->fallbackSequence += 0x9e3779b9u;
        U value = bits + state->fallbackSequence;
        value = (value ^ (value >> 16)) * 0x85ebca6bu;
        value = (value ^ (value >> 13)) * 0xc2b2ae35u;
        value ^= value >> 16;
        if (value >= first) return value % CW_NUM_THEMES;
    } while (1);
}

void menu_theme_open2930(P base) {
    Theme2922 *state = pref(base);
    U entropy[2];
    /* The existing OS helper returns a uniform number in [1, R92_MAX]
     * without touching battle, store, or save-game PRNG state. */
    state->selected = identity_random92(entropy)
        ? (entropy[0] - 1u) % CW_NUM_THEMES : fallback_theme2930(base, state);
}

unsigned menu_theme_selected2922(P b){return pref(b)->selected;}
static void name(P form,P b,U choice){
 P label=child(form,"menu2922_theme_name",b);if(!label)return;
 int en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 const char*text=cw_names[choice<CW_NUM_THEMES?choice:0][en];
 ((void(*)(P,const char*))(b+0x2eb5b8))(label,text);
}
static void choose(P kernel,P sender,P scene,int step){
 P b=ui_base50();if(!scene||clean(kernel)!=clean(raw(scene,8)))return;
 Theme2922*s=pref(b);if(clean(scene)!=s->menuScene)return;
 P form=raw(scene,0x60);if(!form)return;
 P expected=child(form,step<0?"menu2922_theme_prev":"menu2922_theme_next",b);
 if(!expected||clean(sender)!=clean(expected))return;
 s->selected=cw_step(s->selected,step);s->serial++;save(b,s);
 menu_fit104(scene,b);
 music_menu_theme155(kernel,s->selected);
 ((void(*)(P))(b+0x2e7e00))(form);
}
static void previous(P k,P e,P s){choose(k,e,s,-1);}
static void next(P k,P e,P s){choose(k,e,s,1);}
void menu_theme_register2922(P scene){
 if(!scene)return;P b=ui_base50();
 pref(b)->menuScene=clean(scene);
 void(*bind)(P,int,const char*,void(*)(P,P,P))=(void*)(b+0x1e5ba0);
 bind(scene,0,"menu2922_theme_prev",previous);bind(scene,0,"menu2922_theme_next",next);
}
static void rect(P p,float x,float y,float w,float h,P b){
 if(!p)return;float m[4]={x,y,0,0};
 ((void(*)(P,float,float))(b+0x2e5ce8))(p,w,h);
 ((void(*)(P,int))(b+0x2e5c1c))(p,0);((void(*)(P,int))(b+0x2e5c68))(p,2);
 ((void(*)(P,const float*))(b+0x2e4e64))(p,m);
}
void menu_theme_controls2922(P form,P b,float ui){
 if(!form||!(ui>.1f&&ui<10.f))return;
 static const char xml[]=
 "<GroupBox id='menu2922_theme_controls' width='420' height='76' halign='left' valign='bottom' unsafemargin='0,0,0,0'>"
 "<Image id='cw_theme_tab' width='420' height='76' margin='0' halign='left' valign='bottom' texture='image/crownless/menu_normal104.png' drawmode='stretch' touch='false'/>"
 "<Button id='menu2922_theme_prev' width='62' height='76' normalimage='' darkpressed='true'><Label string='‹' font='font_text_3' color='#F0E2C4' htextalign='center' vtextalign='center' touch='false'/></Button>"
 "<Label id='menu2922_theme_name' string='帝都余烬' width='272' height='76' margin='74,0,0,0' font='font_text_2' color='#F0E2C4' htextalign='center' vtextalign='center' touch='false'/>"
 "<Button id='menu2922_theme_next' width='62' height='76' margin='358,0,0,0' normalimage='' darkpressed='true'><Label string='›' font='font_text_3' color='#F0E2C4' htextalign='center' vtextalign='center' touch='false'/></Button>"
 "</GroupBox>";
 P group=child(form,"menu2922_theme_controls",b);
 if(!group)group=create_menu_widget(form,b,xml,sizeof(xml),"GroupBox");if(!group)return;
 const float*safe=(void*)(b+0x94f888);float margin[4]={52.f*ui+safe[0],0,0,62.f*ui+safe[3]};
 ((void(*)(P,float,float))(b+0x2e5ce8))(group,420.f*ui,76.f*ui);
 ((void(*)(P,const float*))(b+0x2e4e64))(group,margin);
 rect(child(group,"menu2922_theme_prev",b),0,0,62.f*ui,76.f*ui,b);
 rect(child(group,"menu2922_theme_name",b),74.f*ui,0,272.f*ui,76.f*ui,b);
 rect(child(group,"menu2922_theme_next",b),358.f*ui,0,62.f*ui,76.f*ui,b);
 Theme2922*s=pref(b);
 /* The light seventh theme needs ink text, just like its mode buttons. */
 static const char *const captions[]={"menu2922_theme_prev","menu2922_theme_name","menu2922_theme_next"};
 for(unsigned i=0;i<3;i++){
  P w=child(group,captions[i],b);if(!w)continue;
  if(i!=1)w=raw(w,0x120);
  if(w)((void(*)(P,unsigned))(b+0x2eba34))(w,cw_label_colors[s->selected]);
 }
 P tab=child(group,"cw_theme_tab",b);
 if(tab){char path[]="image/crownless/cwtheme/0/normal.png";path[24]='0'+s->selected;
  ((void(*)(P,const char*))(b+0x2ea57c))(tab,path);
  /* CImage keeps its texture's intrinsic dimensions unless explicitly
     fitted; the tab must follow the controls on viewport/theme changes. */
  rect(tab,0,0,420.f*ui,76.f*ui,b);}
 name(form,b,s->selected);
}
/* Selected child owns both authored effect tracks. DeleteChild detaches and destroys its native
 * subtree; stopping a hidden track alone leaves both large atlas references live. */
static const char scene_xml[] =
 "<Image id='cw_back_%u' texture='image/crownless/cwtheme/t%u.png' touch='false' halign='center' valign='center' drawmode='stretch' margin='0'>"
 "<Animation id='cw_upper' res='anim_cw_t%u_0' animvec='anim_cw_t%u_0' play='true' loop='true' touch='false' halign='center' valign='center'/>"
 "<Animation id='cw_lower' res='anim_cw_t%u_1' animvec='anim_cw_t%u_1' play='true' loop='true' touch='false' halign='center' valign='center'/></Image>";
static P theme_image(P background,U choice,P b){
 char id[]="cw_back_0";id[8]=(char)('0'+choice);return child(background,id,b);
}
static P create_theme(P background,U choice,P b){
 char xml[620];
 int size=((int(*)(char*,P,const char*,...))(b+0x158f10))(xml,sizeof(xml),scene_xml,choice,choice,choice,choice,choice,choice);
 return size>0&&(U)size<sizeof(xml)?create_menu_widget(background,b,xml,(U)size+1,"Image"):0;
}
static P track(P image,const char*id,P b){
 P fx=child(image,id,b),player=raw(fx,0x1b8);
 return player&&raw(player,0)?fx:0;
}
int menu_theme_background2922(P background,P*effects,float width,float height,P form,P b){
 if(!background||!effects||!form)return 0;
 Theme2922*s=pref(b);U choice=s->selected;
 /* Release before creating the next pair of pages. Only our named children may be deleted. */
 for(U i=0;i<7;i++)if(i!=choice){
  P old=theme_image(background,i,b);
  if(old&&raw(old,0x118)==background)((void(*)(P,P))(b+0x2e5030))(background,old);
 }
 P image=theme_image(background,choice,b);
 if(!image)image=create_theme(background,choice,b);
 P upper=track(image,"cw_upper",b),lower=track(image,"cw_lower",b);
 if(!raw(image,0x1c0)||!upper||!lower){
  show(image,0,b);
  if(*effects)show(*effects,1,b);
  name(form,b,choice);return 0;
 }
 show(image,1,b);if(*effects)show(*effects,0,b);
 ((void(*)(P,int))(b+0x2e5c1c))(background,0);
 ((void(*)(P,int))(b+0x2e5c68))(background,2);
 ((void(*)(P,float,float))(b+0x2e5ce8))(image,width,height);
 ((void(*)(P,float))(b+0x2e0e28))(lower,width/1280.f);
 *effects=upper;s->displayed=choice;name(form,b,choice);return 1;
}
