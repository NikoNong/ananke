/* The menu artwork and its animated sprites share one 1280 by 720 canvas. */
#include "native_layout72.h"
#include "menu_theme2922.h"
#include "cw_menu_catalog.h"
typedef unsigned long Address;
typedef void (*Click)(Address, Address, Address);
extern Address ui_base50(void);
extern void show92(Address form,const char *id,int visible,Address base);

/* The stock widget factory copies the attributes and owns all child widgets.
   The working XML buffer can be released after the factory returns. */
typedef struct { Address overlay, document, element; } MenuNode;

Address create_menu_widget(Address parent, Address base, const char *layout, unsigned length, const char *type) {
    Address gui = ((Address (*)(void))(base + 0x2e8ef4))();
    if (!gui) return 0;
    Address factory = *(Address *)(gui + 0x1d8);
    if (!factory) return 0;
    /* XMLDocument includes the engine's inline 64 KiB node pool. */
    Address doc = ((Address (*)(Address))(base + 0x161810))(0x100b0 + length);
    if (!doc) return 0;
    char *xml = (char *)(doc + 0x100b0);
    ((void *(*)(void *, const void *, Address))(base + 0x156ca0))(xml, layout, length);
    ((void (*)(Address))(base + 0x3bc4e0))(doc);
    ((void (*)(Address, char *))(base + 0x3bc82c))(doc + 0x28, xml);
    MenuNode root = ((MenuNode (*)(Address, const MenuNode *, const char *))(base + 0x3bcc94))(doc, 0, type);
    Address result = 0;
    if (root.element) {
        Address *methods = *(Address **)factory;
        result = ((Address (*)(Address, const MenuNode *, Address))methods[2])(factory, &root, parent);
    }
    ((void (*)(Address))(base + 0x3bcd78))(doc);
    ((void (*)(Address))(base + 0x1580f0))(doc);
    return result;
}

extern void menu_theme_register2922(Address);
extern void menu_theme_controls2922(Address,Address,float);
extern int menu_theme_background2922(Address,Address*,float,float,Address,Address);
extern void ananke_save_register(Address);
extern void ananke_save_layout(Address,float,float,Address);

static void fit_menu_title(Address form, Address base, float ui) {
    static const char layout[]="<Image id='cw_scene_title' touch='false' drawmode='stretch' "
        "halign='left' valign='top' unsafemargin='0,0,0,0' unsafemarginex='0'/>";
    Address (*find)(Address,const char*)=(void*)(base+0x2e51c4);
    Address title=find(form,"img_title");
    Address logo=find(form,"cw_scene_title");
    if(!logo)logo=create_menu_widget(form,base,layout,sizeof(layout),"Image");
    if(!logo)return;
    ((void(*)(Address,const char*))(base+0x2ea57c))(logo,"image/ananke/logo.png");
    int ready=*(Address*)(logo+0x1c0)!=0;
    const float *insets = (const float *)(base + 0x94f888);
    const float margins[] = {52*ui + insets[0], 24*ui + insets[1], 0, 0};
    ((void (*)(Address,float))(base+0x2e5c90))(logo,627*ui);
    ((void (*)(Address,float))(base+0x2e5cbc))(logo,190*ui);
    ((void (*)(Address,int))(base+0x2e5c1c))(logo,0);
    ((void (*)(Address,int))(base+0x2e5c68))(logo,2);
    ((void (*)(Address, const float *))(base + 0x2e4e64))(logo, margins);
    void (*visible)(Address, int) = (void *)(base + 0x2e5740);
    visible(logo, ready);
    Address legacy=find(form,"img_crownless_logo104");
    int fallback=legacy && *(Address *)(legacy+0x1b8)!=0;
    if(title)visible(title,!ready&&!fallback);
    if(legacy){
        Address tex=*(Address *)(legacy+0x1b8);
        float tw=tex?(float)*(unsigned *)(tex+0x18):398.f;
        float th=tex?(float)*(unsigned *)(tex+0x1c):89.487421f;
        if(!(tw>0.f&&th>0.f)){tw=398.f;th=89.487421f;}
        float scale=627.f*ui/tw;
        if(190.f*ui/th<scale)scale=190.f*ui/th;
        ((void (*)(Address,float,float))(base+0x2e5ce8))(legacy,tw*scale,th*scale);
        ((void (*)(Address,int))(base+0x2e5c1c))(legacy,0);
        ((void (*)(Address,int))(base+0x2e5c68))(legacy,2);
        ((void (*)(Address,const float *))(base+0x2e4e64))(legacy,margins);
        visible(legacy,!ready&&fallback);
        Address old=find(legacy,"anim_crownless_logo104");
        if(old)visible(old,0);
        Address p=old?*(Address*)(old+0x1b8):0;
        if(p&&*(unsigned char*)(p+0x54))((void(*)(Address))(base+0x3c64b0))(p);
    }
}

static void set_menu_size121(Address widget,float w,float h,Address b) {
    ((void (*)(Address,float))(b+0x2e5c90))(widget,w);
    ((void (*)(Address,float))(b+0x2e5cbc))(widget,h);
}

static void button_art121(Address button,const char *normal,const char *pressed,Address b,int icon) {
    *(float *)(button+0x158)=1.f;
    ((void (*)(Address,int))(b+0x2e5740))(button,1);
    *(unsigned *)(button+0x198)=7;
    ((void (*)(Address,const char *,const char *,const char *))(b+0x2e19d0))(button,normal,pressed,0);
    const float centered[4]={5,0,5,0};
    for(Address child=*(Address *)(button+0x120); child; child=*(Address *)(child+0x138)) {
        if(icon || *(Address *)child==b+0x8d1e28)
            ((void (*)(Address,int))(b+0x2e5740))(child,0);
        else if(*(Address *)child==b+0x8d1f28) {
            ((void (*)(Address,const char *))(b+0x2eb980))(child,"font_text_3");
            ((void (*)(Address,unsigned))(b+0x2eba34))(child,cw_label_colors[menu_theme_selected2922(b)]);
            ((void (*)(Address,int))(b+0x2e5c1c))(child,1);
            ((void (*)(Address,int))(b+0x2e5c68))(child,1);
            ((void (*)(Address,const float *))(b+0x2e4e64))(child,centered);
        }
    }
}

static void style_modes121(Address group,Address b,float ui) {
    static const char ids[][28]={"btn_campaign","btn_conquest",
        "btn_multiplayer","btn_history","btn_domination","btn_gallery"};
    Address (*find)(Address,const char *)=(void *)(b+0x2e51c4);
    Address buttons[6];
    unsigned count=0;
    for(unsigned i=0;i<6;++i) {
        buttons[i]=find(group,ids[i]);
        if(buttons[i] && *(Address *)buttons[i]==b+0x8d0f88) count++;
        else buttons[i]=0;
    }
    if(!count)return;
    *(float *)(group+0x1c0)=8*ui;
    set_menu_size121(group,420*ui,(87*count-8)*ui,b);
    static const char zh[6][40]={"编　年　史","王 国 会 战","多 人 对 战","历　史","军 团 模 式","元　老　院"};
    static const char en[6][24]={"Chronicles","Kingdoms at War","Multiplayer","History","Legion Mode","Senate"};
    int english=*(unsigned char *)(b+JL_PLATE_LANG110)==2;
    for(unsigned i=0;i<6;++i) {
        if(!buttons[i])continue;
        button_art121(buttons[i],"image/ananke/ui/btn_red_normal.png","image/ananke/ui/btn_red_pressed.png",b,0);
        set_menu_size121(buttons[i],420*ui,79*ui,b);
        for(Address child=*(Address *)(buttons[i]+0x120);child;child=*(Address *)(child+0x138))
            if(*(Address *)child==b+0x8d1f28)
                ((void (*)(Address,const char *))(b+0x2eb5b8))(child,english?en[i]:zh[i]);
    }
}

static void fit_footer121(Address form,Address b,float ui) {
    static const char layout[]="<HGroup id='gbox_menu_controls104' width='146' height='61' gap='26' "
        "halign='right' valign='bottom' margin='0,0,137,40'/>";
    Address (*find)(Address,const char *)=(void *)(b+0x2e51c4);
    Address group=find(form,"gbox_menu_controls104");
    if(!group) {
        Address gear=find(form,"btn_option"), save=find(form,"btn_save_local");
        if(!gear || !save || *(Address *)gear!=b+0x8d0f88 || *(Address *)save!=b+0x8d0f88) return;
        Address gp=*(Address *)(gear+0x118), sp=*(Address *)(save+0x118);
        if(!gp || !sp) return;
        group=create_menu_widget(form,b,layout,sizeof(layout),"HGroup");
        if(!group) return;
        void (*detach)(Address,Address)=(void *)(b+0x2e4f30);
        void (*attach)(Address,Address,int)=(void *)(b+0x2e4e94);
        detach(gp,gear); detach(sp,save);
        attach(group,gear,0); attach(group,save,0);
    }
    Address gear=find(group,"btn_option"),save=find(group,"btn_save_local");
    if(!gear || !save)return;
    {
        /* Two equal pure-icon circular buttons (ZERO text inside or below). */
        button_art121(gear,"image/ananke/ui/icon_gear.png","image/ananke/ui/icon_gear_pressed.png",b,1);
        button_art121(save,"image/ananke/ui/icon_scroll.png","image/ananke/ui/icon_scroll_pressed.png",b,1);
        const float zero[4]={0,0,0,0};
        for(unsigned i=0;i<2;++i) {
            Address button=i?save:gear;
            set_menu_size121(button,96*ui,97*ui,b);
            ((void (*)(Address,int))(b+0x2e5c1c))(button,0);
            ((void (*)(Address,int))(b+0x2e5c68))(button,2);
            ((void (*)(Address,const float *))(b+0x2e4e64))(button,zero);
        }
    }
    set_menu_size121(group,236*ui,97*ui,b);
    *(float *)(group+0x1c0)=44*ui;
    const float *insets=(const float *)(b+0x94f888);
    const float margins[4]={0,0,218*ui+insets[2],62*ui+insets[3]};
    ((void (*)(Address,const float *))(b+0x2e4e64))(group,margins);
    show92(form,"bottom_box",0,b);
    show92(form,"btn_sound_test",0,b);
}

static void layout_modes_group121(Address form, Address base, float ui) {
    Address (*find)(Address, const char *) = (void *)(base + 0x2e51c4);
    Address group = find(form, "gbox_modes");
    if (!group || *(Address *)group != base + 0x8d2a28) return;
    const float *insets = (const float *)(base + 0x94f888);
    const float margins[] = {0, 0, 126*ui + insets[2], 175*ui + insets[3]};
    ((void (*)(Address, const float *))(base + 0x2e4e64))(group, margins);
    style_modes121(group, base, ui);
}

static int bind_night121(Address background, Address *effects, float width, float height, Address form, Address base) {
    return menu_theme_background2922(background,effects,width,height,form,base);
}

void menu_register104(Address scene) {
    menu_theme_register2922(scene);
    ananke_save_register(scene);
}

static float cw_clamp(float v,float low,float high){return v<low?low:v>high?high:v;}
static void cw_menu_crop(unsigned theme,float vw,float vh,float*scale,float*ox,float*oy){
 static const float ratios[]={4.f/3.f,1.5f,1.6f,16.f/9.f,20.f/9.f};
 float ratio=vw/vh;unsigned hi=1;
 while(hi<4&&ratios[hi]<ratio)hi++;
 unsigned lo=hi-1;
 float w=cw_clamp((ratio-ratios[lo])/(ratios[hi]-ratios[lo]),0,1);
 const unsigned short*a=cw_crops[theme][lo],*b=cw_crops[theme][hi];
 float cx=(a[0]+a[2]*.5f)*(1-w)+(b[0]+b[2]*.5f)*w;
 float cy=(a[1]+a[3]*.5f)*(1-w)+(b[1]+b[3]*.5f)*w;
 float z=1.f;
 if(ratio<16.f/9.f){z=(720.f/a[3])*(1-w)+(720.f/b[3])*w;}
 *scale=(vw/1280.f>vh/720.f?vw/1280.f:vh/720.f)*z;
 float sw=vw/(*scale),sh=vh/(*scale);
 *ox=-cw_clamp(cx-sw*.5f,0,1280.f-sw)*(*scale);
 *oy=-cw_clamp(cy-sh*.5f,0,720.f-sh)*(*scale);
}

__attribute__((section(".textpresentation2928"))) static void fit_form135(Address form,float view_width,float view_height,Address base) {
    if(!form || !(view_width>0.f && view_height>0.f))return;
    float ui=view_height/1256.f;
    fit_menu_title(form, base,ui);
    layout_modes_group121(form, base,ui);
    fit_footer121(form, base,ui);
    menu_theme_controls2922(form,base,ui);
    ananke_save_layout(form, view_width, view_height, base);
    show92(form, "btn_user", 0, base);
    show92(form, "btn_cloud", 0, base);
    show92(form, "btn_cart", 0, base);
    Address (*find)(Address, const char *) = (void *)(base + 0x2e51c4);
    Address background = find(form, "img_background");
    Address effects = find(form, "anim_mainui");
    if (!background) return;

    float scale,offset[4]={0};
    cw_menu_crop(menu_theme_selected2922(base),view_width,view_height,&scale,&offset[0],&offset[1]);
    float width=1280.f*scale,height=720.f*scale;
    const float centered[4] = {0, 0, 0, 0};
    void (*set_margin)(Address, const float *) = (void *)(base + 0x2e4e64);
    int animated=1;
    if (*(Address *)background == base+0x8d1e28)
        animated=bind_night121(background,&effects,width,height,form,base);
    ((void (*)(Address, float))(base + 0x2e5c90))(background, width);
    ((void (*)(Address, float))(base + 0x2e5cbc))(background, height);
    set_margin(background, offset);
    if(animated&&effects){
        ((void (*)(Address, float))(base + 0x2e0e28))(effects, scale);
        set_margin(effects, centered);
    }
}

void menu_fit104(Address scene, Address base) {
    if (!scene) return;
    Address form=*(Address *)(scene+0x60), kernel=*(Address *)(scene+8);
    if(!kernel || !form)return;
    const int *view=((const int *(*)(Address))(base+0x1dd9ec))(kernel);
    if(view)fit_form135(form,view[0],view[1],base);
    /* A returning scene can reuse its form after the stock initializer changed it. */
    *(Address *)(base+JL_MENU135)=0;
}

typedef struct { Address form; float width,height,insets[4]; } MenuLayout135;
void menu_layout135(Address form,const float *rect,Address base) {
    if(!form || !rect || !(rect[2]>0.f && rect[3]>0.f))return;
    MenuLayout135 *state=(void *)(base+JL_MENU135);
    const float *safe=(const float *)(base+0x94f888);
    int changed=state->form!=form || state->width!=rect[2] || state->height!=rect[3];
    for(unsigned i=0;i<4;i++)if(state->insets[i]!=safe[i])changed=1;
    if(!changed)return;
    fit_form135(form,rect[2],rect[3],base);
    state->form=form;state->width=rect[2];state->height=rect[3];
    for(unsigned i=0;i<4;i++)state->insets[i]=safe[i];
    /* This entry runs immediately before Arrange. The upstream layout pass
       already measured the old sizes, so refresh both size caches before its
       original virtual dispatch uses them. Only viewport/inset changes enter
       here; ordinary frames keep the original cached layout path. */
    ((void (*)(Address,const float *))(base+0x2e5f0c))(form,rect+2);
    ((void (*)(Address,const float *,int))(base+0x2e6168))(form,rect+2,0);
}

/* Replace the stock absolute-position entrance, not its scene lifecycle.
 * Its cached positions refer to the old groups; a later Arrange leaves the
 * old tween moving the six controls outside the viewport. Use native alpha
 * tracks instead, so resizing cannot invalidate the destination coordinates.
 */
void menu_enter145(Address scene,Address b){
    Address form=*(Address *)(scene+0x60),manager=*(Address *)(scene+0x270);
    if(!form)return;
    menu_fit104(scene,b);
    static const char ids[][28]={"btn_campaign","btn_conquest",
        "btn_multiplayer","btn_history","btn_domination","btn_gallery","btn_option","btn_save_local"};
    if(manager)((void (*)(Address,Address))(b+0x1ecddc))(manager,form);
    for(unsigned i=0;i<8;i++){
        Address button=((Address (*)(Address,const char *))(b+0x2e51c4))(form,ids[i]);
        if(!button)continue;
        /* Clear only the transient translation, preserving layout margins. */
        *(float *)(button+0xa0)=0;*(float *)(button+0xa4)=0;
        if(!manager)continue;
        ((void (*)(Address,Address))(b+0x1ecddc))(manager,button);
        Address fade=((Address (*)(Address,int,int,int,float))(b+0x1edcbc))(manager,64,255,0,.30f+.045f*i);
        Address bound=((Address (*)(Address,Address,Address))(b+0x1eda8c))(manager,button,fade);
        if(bound){
            *(float *)(button+0x158)=64.f/255.f;
            ((void (*)(Address,Address))(*(Address **)bound)[6])(bound,button);
        }
    }
}
