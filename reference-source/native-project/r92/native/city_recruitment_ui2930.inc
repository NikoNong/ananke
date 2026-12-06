/* The project reserves the presentation section for new battlefield UI. */
#pragma clang section text=".textpresentation2928" rodata=".ropresentation2928"
#include "city_recruit_map2930.h"
#include "city_geometry2932.h"
#include "city_recruitment_text2930.h"
#include "city_recruitment_roster2930.h"
#include "city_recruitment_tags2930.h"
#include "recommend_widgets106.h"
#include "realism_visibility_ui2918.h"

extern A create_menu_widget(A,A,const char*,unsigned,const char*);
extern char *raven_asset108(A,const char*,unsigned long,unsigned long*);
extern const char *crownless_text92(const char *,A);

static const char cr_cost_caption[] __attribute__((section(".ropresentation2928"))) =
 "<Label id='cr2930_receipt' height='36' width='518' halign='left' valign='top' margin='6,46,0,0' font='font_ad124_small' color='#392C23' breakwords='true' adaptive='true' htextalign='left' vtextalign='center' touch='false'/>";
static const char cr_tags_widget[] __attribute__((section(".ropresentation2928"))) =
 "<GroupBox id='cr2930_tags' halign='stretch' valign='stretch' touch='false'/>";
static const char cr_tag_widget[] __attribute__((section(".ropresentation2928"))) =
 "<GroupBox id='cr2930_tag@' touch='false' visible='false'><Image color='#ba373838' touch='false' halign='stretch' valign='stretch'/><Label id='cr2930_cap@' font='font_ad124_body' color='#f4e6be' touch='false' htextalign='center' vtextalign='center' halign='stretch' valign='stretch'/></GroupBox>";
static const char cr_open_widget[] __attribute__((section(".ropresentation2928"))) =
 "<Button id='cr2930_open' width='76' height='76' normalimage='act_recruit.png' drawmode='stretch'>"
 "<Label id='cr2930_open_text' visible='false' touch='false'/></Button>";
static const char cr_row_widget[] __attribute__((section(".ropresentation2928"))) =
 "<Button id='cr2930_row@' drawmode='extend' clipped='true'>"
 "<Image id='cr2930_selected@' texture='ui/ad124map/recruit_selected.png' drawmode='stretch' halign='stretch' valign='stretch' touch='false' visible='false'/>"
 "<Image id='cr2930_group_bg@' texture='ui/ad124map/recruit_header.png' drawmode='stretch' touch='false'/>"
 "<Label id='cr2930_group@' font='font_ad124_small' color='#F5E8CA' htextalign='left' vtextalign='center' breakwords='true' adaptive='true' touch='false'/>"
 "<GroupBox id='cr124_portrait@' clipped='true' touch='false'><Image id='cr2930_icon@' drawmode='stretch' touch='false'/></GroupBox>"
 "<Label id='cr2930_text@' font='font_ad124_small' color='#392C23' htextalign='left' vtextalign='center' breakwords='true' adaptive='true' touch='false'/>"
 "<Label id='cr2930_cost@' visible='false' font='font_ad124_small' color='#54412C' htextalign='left' vtextalign='center' breakwords='true' adaptive='true' touch='false'/>"
 "<Image id='cr2930_fee0@' image='icon_gold.png' drawmode='stretch' touch='false'/><Label id='cr2930_value0@' font='font_ad124_small' color='#54412C' htextalign='left' vtextalign='center' adaptive='true' touch='false'/>"
 "<Image id='cr2930_fee1@' image='icon_res_ind.png' drawmode='stretch' touch='false'/><Label id='cr2930_value1@' font='font_ad124_small' color='#54412C' htextalign='left' vtextalign='center' adaptive='true' touch='false'/>"
 "<Image id='cr2930_fee2@' texture='ui/ad124map/recruit_people.png' drawmode='stretch' touch='false'/><Label id='cr2930_value2@' font='font_ad124_small' color='#54412C' htextalign='left' vtextalign='center' adaptive='true' touch='false'/>"
 "<Label id='cr2930_lock@' font='font_ad124_small' color='#943E2E' htextalign='right' vtextalign='center' breakwords='true' adaptive='true' touch='false'/>"
 "<Label id='cr2930_busy@' font='font_ad124_small' color='#943E2E' htextalign='right' vtextalign='center' breakwords='true' adaptive='true' touch='false'/>"
 "</Button>";
static const char cr_panel_widget[] __attribute__((section(".ropresentation2928"))) =
 "<GroupBox id='cr2930_panel' visible='false' halign='stretch' valign='stretch'>"
 "<Button id='cr2930_mask' halign='stretch' valign='stretch'><Image color='#18000000' halign='stretch' valign='stretch' touch='false'/></Button>"
 "<GroupBox id='cr2930_board' halign='left' valign='top' width='760' height='600'>"
 "<PlaceHolder templateid='ad124_map_panel' halign='stretch' valign='stretch' touch='false'/>"
 "<PlaceHolder id='cr2930_heading' templateid='ad124_map_title' halign='left' valign='top' touch='false'/>"
 "<Label id='cr2930_title' font='font_ad124_title' color='#F5E8CA' htextalign='center' vtextalign='center' breakwords='true' adaptive='true' touch='false'/>"
 "<Label id='cr2930_scan' font='font_ad124_small' color='#392C23' htextalign='left' vtextalign='center' adaptive='true' touch='false'/>"
 "<Button id='cr2930_close' normaltexture='ui/ad124/close.png' drawmode='stretch' darkpressed='true'/>"
 "<Button id='cr2930_prev' normaltexture='ui/ad2932/button_red.png' drawmode='extend'><Label string='‹' font='font_ad124_body' color='#F5E8CA' touch='false'/></Button>"
 "<Label id='cr2930_page' font='font_ad124_small' color='#392C23' htextalign='center' vtextalign='center' touch='false'/>"
 "<Button id='cr2930_next' normaltexture='ui/ad2932/button_red.png' drawmode='extend'><Label string='›' font='font_ad124_body' color='#F5E8CA' touch='false'/></Button>"
 "<Image id='cr124_separator' texture='ui/ad124/separator.png' drawmode='stretch' touch='false'/><GroupBox id='cr2930_summary' clipped='true'><GroupBox id='cr124_portrait' clipped='true' touch='false'><Image id='cr2930_portrait' drawmode='stretch' touch='false'/></GroupBox><Label id='cr2930_detail' font='font_ad124_small' color='#392C23' htextalign='left' vtextalign='center' breakwords='false' adaptive='true' touch='false'/>"
 "<PlaceHolder id='cr124_stats' templateid='ad124_recruit_summary_stats' visible='false' touch='false'/>"
 "<Label id='cr124_price' font='font_ad124_small' color='#54412C' htextalign='left' vtextalign='center' adaptive='true' touch='false'/></GroupBox>"
 "<Button id='cr2930_cancel'><PlaceHolder templateid='ad124_map_button_red' halign='stretch' valign='stretch' touch='false'/><Label text='cancel' font='font_ad124_body' color='#F5E8CA' touch='false'/></Button>"
 "<Button id='cr2930_confirm'><PlaceHolder templateid='ad124_map_button_blue' halign='stretch' valign='stretch' touch='false'/><Label text='recruit' font='font_ad124_body' color='#F5E8CA' touch='false'/></Button>"
 "</GroupBox></GroupBox>";


/* Share common widget lookups and geometry setters across every row. */
static __attribute__((noinline,minsize)) A cr_find2930(A b,A p,const char *key){return find(b,p,key);}
static __attribute__((noinline,minsize)) int cr_visible2930(A b,A p,int show){return visible(b,p,show);}
static __attribute__((noinline,minsize)) int cr_rect2930(A b,A w,float x,float y,float width,float height){
    return rect(b,w,x,y,width,height);
}
static __attribute__((noinline,minsize)) unsigned cr_append2930(char *line,unsigned at,unsigned cap,const char *s){
    return append92(line,at,cap,s);
}
static __attribute__((noinline,minsize)) unsigned cr_num2930(char *line,unsigned at,unsigned cap,unsigned n){
    return number92(line,at,cap,n);
}
#define append92 cr_append2930
#define number92 cr_num2930
#define find cr_find2930
#define visible cr_visible2930
#define rect cr_rect2930
static __attribute__((noinline,minsize)) A cr_create_panel(A root,A b){
    A panel=create_menu_widget(root,b,cr_panel_widget,sizeof(cr_panel_widget),cr_group_type_2930);
    A board=find(b,panel,cr_board_2930);if(!board)return 0;
    for(unsigned i=0;i<6;i++){
        char row[sizeof(cr_row_widget)];
        for(unsigned j=0;j<sizeof(row);j++)row[j]=cr_row_widget[j]=='@'?(char)('0'+i):cr_row_widget[j];
        A child=create_menu_widget(board,b,row,sizeof(row),cr_button_type_2930);
        char key[20];unsigned pos=0;while(cr_row_2930[pos]){key[pos]=cr_row_2930[pos];++pos;}
        key[pos++]=(char)('0'+i);key[pos]=0;
        if(!child||clean(find(b,board,key))!=clean(child)){visible(b,panel,0);return 0;}
    }
    *du(board)=1;return panel;
}
typedef struct { A map, country, center; unsigned count, city; } CRWorld2930;
/* Widget and ownership comparisons use untagged addresses. The original
 * Country methods compare their this pointer with Area::owner verbatim,
 * so their ABI must receive the same tagged handle stored by the engine. */
static A cr_engine_country2938(A country,A center){
    if(!country||!center)return 0;
    A owner=*(const A*)(clean(center)+0x120);
    return clean(owner)==clean(country)?owner:0;
}
/* These labels carry recruitment state in +0x1a0 (unit ID / occupant).
 * The drawer's dtext helper uses that same field as its string hash cache.
 * Compare the actual label string here without overwriting its state. */
static void cr_state_text2938(A b,A widget,const char *value){
    if(!widget||dmatch(name(clean(widget)+0x180),value))return;
    ((void(*)(A,const char*))(b+0x2eb5b4))(widget,value);
}
static int cr_building_type(A area) { return (int)cr_word2930(cr_ptr2930(cr_ptr2930(area,0xe8),8),4); }
static int cr_facility(A area) {
    switch (cr_building_type(area)) {
        case 9: return 1; case 1: return 2; case 2: return 3; case 3: return 4; case 18: return 7;
        default: return 0;
    }
}
static __attribute__((noinline)) int cr_world(A scene,A root,A b,CRWorld2930 *w) {
    if (!scene || clean(dform(scene))!=clean(root) || !((int(*)(A))(b+0x1e8ae4))(scene)) return 0;
    w->map=cr_ptr2930(scene,0x2b8); w->country=clean(realism_visibility_ui_player2918(b));
    w->count=cr_cells2930(w->map);
    if (!w->count || !w->country || cr_ptr2930(w->country,0x3e0)!=w->map) return 0;
    A area=cr_ptr2930(w->map,0x60);
    if (!area || cr_ptr2930(area,0x1d0)!=w->map) return 0;
    w->center=cr_building_type(area)==9?area:cr_ptr2930(area,0x18);
    if (!w->center || cr_ptr2930(w->center,0x1d0)!=w->map || cr_building_type(w->center)!=9 ||
        cr_ptr2930(w->center,0x120)!=w->country) return 0;
    w->city=cr_word2930(w->center,8);
    return w->city<w->count && cr_area2930(w->map,w->city,b)==w->center;
}
static int cr_site(const CRWorld2930 *w,A area) {
    if (!area || cr_ptr2930(area,0x120)!=w->country) return 0;
    if (area==w->center) return 1;
    if (cr_ptr2930(area,0x18)!=w->center) return 0;
    int type=cr_facility(area);
    return type==1?0:type;
}
/* The map pass asks for the center once per rendered frame. An unrelated
 * battle scene or a different selected district cannot keep old highlights. */
A city_recruit_marked_center2930(A map,A kernel,A b){
    A scene=((A(*)(A,const char*))(b+0x1df63c))(kernel,cr_battle_scene_2930),root=dform(scene);
    if(!root||cr_ptr2930(scene,0x2b8)!=clean(map))return 0;
    A selected=cr_ptr2930(map,0x60);if(!selected)return 0;
    A center=cr_building_type(selected)==9?selected:cr_ptr2930(selected,0x18);
    if(!center||cr_building_type(center)!=9||cr_ptr2930(center,0x1d0)!=clean(map)||
       cr_ptr2930(center,0x120)!=clean(realism_visibility_ui_player2918(b)))return 0;
    if(selected==center)return center;
    A panel=find(b,root,cr_panel_2930);
    if(!panel||*du(panel)!=cr_word2930(center,8)+1u)return 0;
    if(shown(panel))return center;
    A stock=((A(*)(A,const char*))(b+0x1df63c))(kernel,cr_stock_scene_2930),form=dform(stock);
    return shown(form)&&dmatch(name(clean(form)+0xd0),cr_stock_form_2930)?center:0;
}
/* SceneBuildArmy owns the selected card and the ready-to-draw atlas sprite.
 * The live repeater vector is also consumed by the existing campaign forms. */
static __attribute__((noinline,minsize)) A cr_selected_button(A form,A b){
    A rpt=find(b,form,cr_army_list_2930),first=cr_ptr2930(rpt,0x1d0);
    A end=cr_ptr2930(rpt,0x1d8),cap=cr_ptr2930(rpt,0x1e0);
    if(!first||end<first||cap<end||((end-first)&7u)||end-first>512u*8u)return 0;
    A selected=0;
    for(unsigned i=0;i<(end-first)/8u;i++){
        A cell=clean(((A*)first)[i]);
        if(!shown(cell)||!shown(find(b,cell,cr_army_selected_2930)))continue;
        if(selected)return 0;
        selected=cell;
    }
    return selected;
}
__attribute__((noinline)) A city_recruit_card_sprite2930(A map,A center,A kernel,A b){
    A scene=((A(*)(A,const char*))(b+0x1df63c))(kernel,cr_battle_scene_2930),root=dform(scene);
    A page=find(b,root,cr_page_2930),panel=find(b,root,cr_panel_2930),area=cr_ptr2930(map,0x60);
    if(!page||!panel||!area||*du(panel)!=cr_word2930(center,8)+1u||
       *du(page)!=cr_word2930(area,8)+1u||cr_ptr2930(area,0x128))return 0;
    A stock=((A(*)(A,const char*))(b+0x1df63c))(kernel,cr_stock_scene_2930),form=dform(stock);
    if(!shown(form)||!dmatch(name(clean(form)+0xd0),cr_stock_form_2930))return 0;
    A cell=cr_selected_button(form,b),image=cell?find(b,cell,cr_army_image_2930):0;
    return cr_ptr2930(image,0x1b8)?cr_ptr2930(image,0x1c0):0;
}
static __attribute__((noinline,minsize)) void cr_key(char id[20],const char *prefix,unsigned slot) {
    unsigned i=0; while (prefix[i]) {id[i]=prefix[i];++i;}
    id[i++]=(char)('0'+slot);id[i]=0;
}
static const char *cr_group(int kind,int en) {
    static const char labels[5][2][32]={{"城市 · 步兵","City · Infantry"},{"马厩 · 骑兵","Stable · Cavalry"},
        {"靶场 · 远程","Range · Ranged"},{"军港 · 海军","Port · Navy"},{"工坊 · 器械","Workshop · Engines"}};
    return labels[kind>=1&&kind<=4?kind-1:4][!!en];
}
static A cr_tag(A layer,unsigned i,A b,int create){
    char key[32];unsigned n=append92(key,0,sizeof(key),cr_tag_prefix_2930);
    key[n]=(char)('A'+i);key[n+1]=0;A tag=find(b,layer,key);
    if(!tag&&create){char xml[sizeof(cr_tag_widget)];for(unsigned j=0;j<sizeof(xml);j++)
                 xml[j]=cr_tag_widget[j]=='@'?(char)('A'+i):cr_tag_widget[j];
             tag=create_menu_widget(layer,b,xml,sizeof(xml),cr_group_type_2930);}
    return tag;
}
static __attribute__((noinline,minsize)) A cr_tags_init(A root,A b){
    A layer=find(b,root,cr_tags_id_2930);if(layer)return layer;
    layer=create_menu_widget(root,b,cr_tags_widget,sizeof(cr_tags_widget),cr_group_type_2930);
    if(layer)for(unsigned i=0;i<CR_TAGS2930;i++)cr_tag(layer,i,b,1);
    return layer;
}
static const char *cr_direction(int x,int y,int en){
    static const char directions[9][2][12]={{"城内","city"},{"城北","north"},{"城南","south"},
        {"城西北","northwest"},{"城西南","southwest"},{"城东北","northeast"},{"城东南","southeast"},
        {"城西","west"},{"城东","east"}};
    unsigned index=x<0?(y<0?3u:y>0?4u:7u):x>0?(y<0?5u:y>0?6u:8u):(y<0?1u:y>0?2u:0u);
    return directions[index][!!en];
}
__attribute__((noinline,minsize)) void city_recruit_tags2930(A map,A kernel,const CRTags2930 *tags,A b){
    A scene=((A(*)(A,const char*))(b+0x1df63c))(kernel,cr_battle_scene_2930),layer=find(b,dform(scene),cr_tags_id_2930);
    if(!layer)return;
    /* The approved AD map uses the real gold district outlines and existing
     * facility nameplates. Spawn occupancy/direction belongs in the panel;
     * repeating a 188/240-wide sentence on every tile obscures both the map
     * and its left information card. This removes only that duplicate layer. */
    (void)map;(void)tags;*du(layer)=0;visible(b,layer,0);
}
static const CRCatalogue2930 *cr_catalogue(A b){
    unsigned long bytes=0;CRCatalogue2930 *cat=(void*)raven_asset108(b,cr_unit_file_2930,1u<<20,&bytes);
    if(!cat)return 0;
    if(bytes<sizeof(*cat)||cat->signature!=0x43523530u||cat->count>20000||
       sizeof(*cat)+cat->count*sizeof(*cat->fees)!=bytes){
        ((void(*)(void*))(b+0x1580f0))(cat);return 0;
    }
    return cat;
}
static void cr_catalogue_release(A b,const CRCatalogue2930 *cat){
    if(cat)((void(*)(const void*))(b+0x1580f0))(cat);
}
static unsigned cr_fee_variant(A row){
    const unsigned char *s=(const unsigned char*)string92(clean(row)+8);
    unsigned hash=2166136261u;if(!s)return 0;
    while(*s)hash=(hash^*s++)*16777619u;
    return hash;
}
static const CRUnitCost2930 *cr_fee(const CRCatalogue2930 *cat,const CRListedArmy2930 *army){
    if(!cat||!army)return 0;
    unsigned lo=0,hi=cat->count;
    while(lo<hi){unsigned mid=lo+(hi-lo)/2u;if(cat->fees[mid].id<army->id)lo=mid+1u;else hi=mid;}
    if(lo>=cat->count||cat->fees[lo].id!=army->id)return 0;
    if(!cat->fees[lo].variant)return cat->fees+lo;
    unsigned name=cr_fee_variant(army->row);
    while(lo<cat->count&&cat->fees[lo].id==army->id){
        if(cat->fees[lo].variant==name)return cat->fees+lo;
        ++lo;
    }
    return 0;
}
static int cr_contain2932(A b,A image,float x,float y,float w,float h){
    if(!image)return 0;
    A atlas=cr_ptr2930(image,0x1c0),texture=cr_ptr2930(image,0x1b8);
    float sw=atlas?*(float*)(atlas+0x30):(float)cr_word2930(texture,0x18);
    float sh=atlas?*(float*)(atlas+0x34):(float)cr_word2930(texture,0x1c);
    CRCBox2932 box=cr_contain_geometry2932((CRCBox2932){x,y,w,h},sw,sh);
    return rect(b,image,box.x,box.y,box.w,box.h);
}
static int cr_cover124(A b,A host,A image,float x,float y,float w,float h){
    if(!host||!image)return 0;
    A atlas=cr_ptr2930(image,0x1c0),texture=cr_ptr2930(image,0x1b8);
    float sw=atlas?*(float*)(atlas+0x30):(float)cr_word2930(texture,0x18);
    float sh=atlas?*(float*)(atlas+0x34):(float)cr_word2930(texture,0x1c);
    int changed=rect(b,host,x,y,w,h);
    if(sw>0&&sh>0&&sw<32768&&sh<32768){
        float scale=maxf(w/sw,h/sh),iw=sw*scale,ih=sh*scale;
        return changed|rect(b,image,(w-iw)*.5f,(h-ih)*.5f,iw,ih);
    }
    return changed|rect(b,image,0,0,w,h);
}
static void cr_model124(A b,A image,A row){
    if(!image||!row)return;
    char path[64];unsigned n=append92(path,0,sizeof(path),"image/units/unit_");
    n=number92(path,n,sizeof(path),cr_word2930(row,0x5c));append92(path,n,sizeof(path),".png");
    /* Same stock renderer wrapper, including its Model=0 fallback. */
    ((int(*)(A,const char*,A))(b+0x7c51440))(image,path,row);
    *du(image)=row;
}
static int cr_stock_images2932(A form,A b){
    A rpt=find(b,form,cr_army_list_2930),first=cr_ptr2930(rpt,0x1d0);
    A end=cr_ptr2930(rpt,0x1d8),cap=cr_ptr2930(rpt,0x1e0);
    if(!first||end<first||cap<end||((end-first)&7u)||end-first>512u*8u)return 0;
    int changed=0;
    for(unsigned i=0;i<(end-first)/8u;i++){
        A cell=clean(((A*)first)[i]);if(!cell)continue;
        /* img_unit is a 458x150 battlefield formation, not a square portrait.
         * Retain its native texture for the map preview. The original row
         * renderer also supplies the separate square unit_icon_<ArmyPic>. */
        changed|=visible(b,find(b,cell,cr_army_image_2930),0);
        A group=find(b,cell,"group_name"),icon=find(b,group,"img_item_icon");
        changed|=cr_contain2932(b,icon,0,2,48,48);
    }
    return changed;
}
typedef struct {int gold,industry,knowledge;} CRQuote124;
static CRQuote124 cr_quote124(A b,A area,unsigned unit){
    return ((CRQuote124(*)(A,unsigned))(b+0x1fc56c))(cr_ptr2930(area,0xe8),unit);
}
static unsigned cr_population124(A b,A country,A row){
    int base=(int)cr_word2930(row,0xa4);
    int reduction=((int(*)(A,A))(b+0x1cdca0))(cr_ptr2930(country,0x198),row);
    return (unsigned)(base>reduction?base-reduction:0);
}
static int cr_city_level(A center){
    return (int)cr_word2930(cr_ptr2930(cr_ptr2930(center,0xe8),8),0x20);
}
static const char*cr_city_name124(A b,A kernel,A area){
    /* Original Area::SetCityName (1f4230) and BTL loader (1f4500) both
     * store the signed town ID at +198 and use this exact localized key. */
    int city=(int)cr_word2930(area,0x198);if(city<=0||city>65535)return 0;
    char key[40];unsigned n=append92(key,0,sizeof(key),"battle_cityname_");
    if(city<100)n=append92(key,n,sizeof(key),"0");
    if(city<10)n=append92(key,n,sizeof(key),"0");
    number92(key,n,sizeof(key),(unsigned)city);
    const char*text=((const char*(*)(A,const char*))(b+0x1de71c))(kernel,key);
    return text&&*text&&!dmatch(text,key)?text:0;
}
static __attribute__((noinline)) void cr_row(A root,A b,unsigned slot,unsigned kind,int tile,A area,
            const CRListedArmy2930 *army,const CRWorld2930 *world){
    char id[20],line[420];int en=den(b);A occupied=cr_ptr2930(area,0x128);
    cr_key(id,cr_row_2930,slot);A button=find(b,root,id);if(!button)return;
    *du(button)=tile<0?0:1u+(unsigned)tile;
    cr_key(id,cr_text_2930,slot);A label=find(b,root,id);
    cr_key(id,cr_lock_2930,slot);A locked=find(b,root,id);if(!label||!locked)return;
    *du(label)=army?army->id:0;*du(locked)=occupied;
    cr_key(id,cr_icon_prefix_2930,slot);A image=find(b,root,id);
    if(image){
        if(army&&*du(image)!=army->row)cr_model124(b,image,army->row);
        visible(b,image,army&&(cr_ptr2930(image,0x1c0)||cr_ptr2930(image,0x1b8)));
    }
    line[0]=0;unsigned n=0;
    if(army)city_recruit_label2930(b,army->id,line,sizeof(line));
    else append92(line,0,sizeof(line),en?"No recruitment building":"未建造招募建筑");
    cr_state_text2938(b,label,line);visible(b,label,1);
    int dx=area?(int)cr_word2930(area,0xc)-(int)cr_word2930(world->center,0xc):0;
    int dy=area?(int)cr_word2930(area,0x10)-(int)cr_word2930(world->center,0x10):0;
    n=append92(line,0,sizeof(line),cr_group((int)kind,en));
    if(tile>=0){
        int cityLevel=cr_city_level(world->center);
        if(kind==1&&cityLevel>0&&cityLevel<=6){
            static const char levels[][5]={""," I"," II"," III"," IV"," V"," VI"};
            n=append92(line,n,sizeof(line),levels[cityLevel]);
        }
        const char*cityName=cr_city_name124(b,cr_ptr2930(world->map,8),world->center);
        const char *location=cityName?cityName:(dx||dy?cr_direction(dx,dy,en):0);
        if(location){n=append92(line,n,sizeof(line),cr_group_separator_2930);
            n=append92(line,n,sizeof(line),location);}
    }
    cr_key(id,"cr2930_group",slot);A group=find(b,root,id);dtext(b,group,line);
    if(group)*du(group)=tile>=0?(A)tile+1u:0;
    n=0;line[0]=0;
    CRQuote124 quote={0,0,0};unsigned pop=0;
    if(army&&area){quote=cr_quote124(b,area,army->id);pop=cr_population124(b,world->country,army->row);}
    if(army&&area){
        n=append92(line,n,sizeof(line),en?"Cost  Gold ":"花费  金币 ");n=number92(line,n,sizeof(line),(unsigned)quote.gold);
        n=append92(line,n,sizeof(line),en?" · Industry ":" · 工业 ");n=number92(line,n,sizeof(line),(unsigned)quote.industry);
        n=append92(line,n,sizeof(line),en?" · Pop +":" · 人口 +");n=number92(line,n,sizeof(line),pop);
        if(quote.knowledge){n=append92(line,n,sizeof(line),en?" · Knowledge ":" · 知识 ");n=number92(line,n,sizeof(line),(unsigned)quote.knowledge);}
    }
    cr_key(id,"cr2930_cost",slot);dtext(b,find(b,root,id),line);
    const unsigned prices[3]={(unsigned)quote.gold,(unsigned)quote.industry,pop};
    for(unsigned pi=0;pi<3;pi++){
      char prefix[]="cr2930_value0";prefix[sizeof(prefix)-2]=(char)('0'+pi);cr_key(id,prefix,slot);
      char number[20];number92(number,0,sizeof(number),prices[pi]);dtext(b,find(b,root,id),number);visible(b,find(b,root,id),army!=0&&area!=0);
      char iconPrefix[]="cr2930_fee0";iconPrefix[sizeof(iconPrefix)-2]=(char)('0'+pi);cr_key(id,iconPrefix,slot);visible(b,find(b,root,id),army!=0&&area!=0);
    }
    unsigned tech=army?city_recruit_tech2930(army->row,world->country,b):0;
    unsigned needLevel=army?cr_word2930(army->row,0xc0):0;
    int tier=cr_city_level(world->center),level=army&&needLevel>(unsigned)tier;
    A engineCountry=cr_engine_country2938(world->country,world->center);
    int allowed=army&&area&&engineCountry&&((int(*)(A,unsigned,unsigned,int))(b+0x201c7c))(engineCountry,army->id,(unsigned)tile,1);
    int disabled=tile<0||occupied||tech||level||!allowed;line[0]=0;n=0;
    if(tile<0)n=append92(line,0,sizeof(line),en?"Not built":"未建造");
    else if(occupied)n=append92(line,0,sizeof(line),en?"Spawn occupied":"出兵格有部队");
    else if(tech){char techName[128];city_recruit_tech_name2930(b,tech,techName,sizeof(techName));
      n=append92(line,0,sizeof(line),en?"Needs tech: ":"需科技：");n=append92(line,n,sizeof(line),techName);}
    else if(level){n=append92(line,0,sizeof(line),en?"City Lv ":"需城市等级 ");n=number92(line,n,sizeof(line),needLevel);}
    else if(!allowed)n=append92(line,0,sizeof(line),en?"Requirements unmet":"资源或招募条件不足");
    else n=append92(line,0,sizeof(line),en?"Recruitable":"可招募");
    cr_key(id,cr_busy_prefix_2930,slot);A busy=find(b,root,id);
    dtext(b,busy,line); /* Keep the complete condition in the row; summary is one line. */
    cr_state_text2938(b,locked,line);
    ((void(*)(A,unsigned))(b+0x2eba34))(locked,disabled?0xff943e2eu:0xff3d6336u);
    ((void(*)(A,unsigned))(b+0x2eba34))(label,disabled?0xff807665u:0xff392c23u);
    visible(b,locked,1);visible(b,busy,0);visible(b,button,1);
    /* The quote and eligibility above are the original SceneBuildArmy calls;
     * the command handler repeats eligibility immediately before enqueue. */
    cr_key(id,"cr2930_cost",slot);A costLabel=find(b,root,id);if(costLabel)*du(costLabel)=disabled?1u:0u;

}
static void cr_close(A root,A b){visible(b,find(b,root,cr_panel_2930),0);}

static __attribute__((noinline)) int cr_back(A root,A b){
    A panel=find(b,root,cr_panel_2930);
    if(!shown(panel))return 0;
    visible(b,panel,0);return 1;
}

static void cr_paint(A scene,A root,A b) {
    CRWorld2930 w;A panel=find(b,root,cr_panel_2930),prev=find(b,root,cr_prev_2930);
    if(!panel||!prev||!cr_world(scene,root,b,&w)||*du(panel)!=w.city+1u){cr_close(root,b);return;}
    CRRoster2930 roster;unsigned mask=city_recruit_roster2930(cr_ptr2930(scene,8),w.country,b,&roster);
    A close=find(b,panel,cr_close_2930);unsigned rows=close&&*du(close)==3?3u:6u;
    unsigned page=(unsigned)*du(prev),start=page*rows,n=0,sites[8]={0},units[8]={0},offset[8]={0};
    for(unsigned i=0;i<roster.count;i++)units[roster.army[i].kind]++;
    for(unsigned tile=0;tile<w.count;tile++){
        A a=cr_area2930(w.map,tile,b);unsigned kind=(unsigned)cr_site(&w,a);
        if(kind&&(mask&(1u<<kind)))++sites[kind];
    }
    for(unsigned kind=1;kind<=7;kind++)if(mask&(1u<<kind)){
        offset[kind]=n;
        if(!sites[kind]&&n>=start&&n-start<rows)cr_row(root,b,n-start,kind,-1,0,0,&w);
        n+=sites[kind]?sites[kind]*units[kind]:1;
    }
    for(unsigned tile=0;tile<w.count;tile++){
        A a=cr_area2930(w.map,tile,b);unsigned kind=(unsigned)cr_site(&w,a);
        if(!kind||!(mask&(1u<<kind)))continue;
        unsigned at=offset[kind];offset[kind]+=units[kind];
        if(at>=start+rows||at+units[kind]<=start)continue;
        for(unsigned i=0;i<roster.count;i++){
            const CRListedArmy2930 *army=roster.army+i;if(army->kind!=kind)continue;
            if(at>=start&&at-start<rows)cr_row(root,b,at-start,kind,(int)tile,a,army,&w);
            ++at;
        }
    }
    unsigned siteCount=0;for(unsigned k=1;k<8;k++)siteCount+=sites[k];
    char scan[100];unsigned sn=append92(scan,0,sizeof(scan),den(b)?"District recruitment sites  ":"本城辖区招募建筑  ");
    number92(scan,sn,sizeof(scan),siteCount);dtext(b,find(b,panel,"cr2930_scan"),scan);
    A confirm=find(b,panel,"cr2930_confirm");if(confirm)*du(confirm)=0;
    visible(b,confirm,0);visible(b,find(b,panel,"cr2930_portrait"),0);
    visible(b,find(b,panel,"cr124_stats"),0);dtext(b,find(b,panel,"cr124_price"),"");
    dtext(b,find(b,panel,"cr2930_detail"),den(b)?"Select a unit.":"选择兵种。");
    for(unsigned j=0;j<6;j++){char key[20];cr_key(key,"cr2930_selected",j);visible(b,find(b,panel,key),0);}

    if(start>=n&&page){*du(prev)=0;cr_paint(scene,root,b);return;}
    for(unsigned slot=n>start?(n-start<rows?n-start:rows):0;slot<6;slot++){
        char key[20];cr_key(key,cr_row_2930,slot);visible(b,find(b,root,key),0);
    }
    visible(b,prev,page>0);visible(b,find(b,root,cr_next_2930),start+rows<n);
    char line[48];unsigned p=number92(line,0,sizeof(line),n?page+1:0);
    p=append92(line,p,sizeof(line),cr_page_separator_2930);number92(line,p,sizeof(line),(n+rows-1)/rows);
    dtext(b,find(b,root,cr_page_2930),line);
}

/* These are the dispatch panel's normal map selection and the action drawer's
 * original widget event. The BuildArmy page retains its own army roster,
 * live quotation, technology, population, confirmation and transaction. */
/* A stock unit row is selected only on a unique localized name, using
 * the same event as a tap. Ties leave ordinary stock selection available. */
static __attribute__((noinline)) int cr_select_stock(A form,A b,unsigned id){
    if(!shown(form)||!dmatch(name(clean(form)+0xd0),cr_stock_form_2930))return 0;
    A list=find(b,form,cr_army_list_2930),first=cr_ptr2930(list,0x1d0);
    A end=cr_ptr2930(list,0x1d8),cap=cr_ptr2930(list,0x1e0);
    if(!first||end<first||cap<end||((end-first)&7)||end-first>4096u)return 0;
    char target[160];city_recruit_label2930(b,id,target,sizeof(target));A chosen=0;
    for(unsigned i=0;i<(end-first)/8u;i++){
        A cell=clean(((A*)first)[i]);if(!shown(cell))continue;
        A label=find(b,cell,cr_stock_item_label_2930);
        const char *printed=label?string92(clean(label)+0x180):0;
        if(!printed||!dmatch(printed,target))continue;
        A btn=dmatch(name(cell+0xd0),cr_stock_item_button_2930)?cell:find(b,cell,cr_stock_item_button_2930);
        if(!eligibleD(btn,form)||chosen)return -1;
        chosen=btn;
    }
    if(!chosen)return end==first?0:-1;
    A event[4]={0,0,chosen,0};((A(*)(A,A*))(b+0x2e596c))(chosen,event);return 1;
}
static __attribute__((noinline,minsize)) void cr_caption(A form,A area,A center,A b){
    A group=find(b,form,cr_stock_cost_2930),caption=find(b,group,cr_summary_2930);
    A cell=cr_selected_button(form,b),label=cell?find(b,cell,cr_stock_item_label_2930):0;
    const char *printed=label?string92(clean(label)+0x180):0;
    if(!group||!printed||!*printed){if(caption)visible(b,caption,0);return;}
    if(!caption)caption=create_menu_widget(group,b,cr_cost_caption,sizeof(cr_cost_caption),cr_label_type_2930);
    if(!caption)return;
    rect(b,caption,6,46,518,36);
    int en=den(b),dx=(int)cr_word2930(area,0xc)-(int)cr_word2930(center,0xc);
    int dy=(int)cr_word2930(area,0x10)-(int)cr_word2930(center,0x10);
    char line[240];unsigned n=append92(line,0,sizeof(line),printed);n=append92(line,n,sizeof(line),cr_arrow_2930);
    n=append92(line,n,sizeof(line),cr_group(cr_facility(area),en));n=append92(line,n,sizeof(line),cr_group_separator_2930);
    append92(line,n,sizeof(line),cr_direction(dx,dy,en));
    const char *prior=string92(clean(caption)+0x180);
    if(!prior||!dmatch(prior,line))dtext(b,caption,line);
    visible(b,caption,1);
}
/* The stock form can finish populating its repeater after it opens. Process
 * the pending preselection during the ordinary form-layout pass, once only. */
__attribute__((noinline)) int city_recruit_stock_fit2930(A form,A b){
    if(!shown(form)||!dmatch(name(clean(form)+0xd0),cr_stock_form_2930))return 0;
    A kernel=((A(*)(void))(b+0x1dcb3c))();
    A stock=kernel?((A(*)(A,const char*))(b+0x1df63c))(kernel,cr_stock_scene_2930):0;
    if(clean(dform(stock))!=clean(form))return 0;
    int imageChanged=cr_stock_images2932(form,b);
    A scene=((A(*)(A,const char*))(b+0x1df63c))(kernel,cr_battle_scene_2930),root=dform(scene);
    A panel=find(b,root,cr_panel_2930),title=find(b,panel,cr_title_2930),page=find(b,panel,cr_page_2930);
    A retry=find(b,panel,cr_next_2930);unsigned id=title?(unsigned)*du(title):0;
    if(!page||!retry)return imageChanged;
    A map=cr_ptr2930(scene,0x2b8),area=cr_ptr2930(map,0x60);
    A center=area?(cr_building_type(area)==9?area:cr_ptr2930(area,0x18)):0;
    if(!area||!center||*du(panel)!=cr_word2930(center,8)+1u||*du(page)!=cr_word2930(area,8)+1u||
       cr_ptr2930(area,0x128)||cr_ptr2930(center,0x120)!=clean(realism_visibility_ui_player2918(b))){
        A caption=find(b,form,cr_summary_2930);if(caption)visible(b,caption,0);return imageChanged;
    }
    if(!id){cr_caption(form,area,center,b);return imageChanged;}
    *du(title)=0;int result=cr_select_stock(form,b,id);
    cr_caption(form,area,center,b);
    if(!result&&++*du(retry)<8u)*du(title)=id;
    return imageChanged||result==1;
}
static void cr_try_opened_stock(A kernel,A b){
    if(!kernel)return;
    A stock=((A(*)(A,const char*))(b+0x1df63c))(kernel,cr_stock_scene_2930);
    city_recruit_stock_fit2930(dform(stock),b);
}
static void cr_pick(A scene,A root,A source,A b) {
    CRWorld2930 w;A panel=find(b,root,cr_panel_2930);unsigned stored=(unsigned)*du(source);
    if(!shown(panel)||!cr_world(scene,root,b,&w)||*du(panel)!=w.city+1u){cr_close(root,b);return;}
    if(!stored||stored-1>=w.count){cr_paint(scene,root,b);return;}
    unsigned tile=stored-1;A area=cr_area2930(w.map,tile,b);
    if(!cr_site(&w,area)||cr_ptr2930(area,0x128)||!cr_ptr2930(w.map,0x1e0)){
        cr_paint(scene,root,b);return;
    }
    const char *rowName=name(clean(source)+0xd0);unsigned index=0;
    while(rowName[index])++index;
    if(!index||rowName[index-1]<'0'||rowName[index-1]>'5')return;
    char key[20];cr_key(key,cr_text_2930,(unsigned)(rowName[index-1]-'0'));
    A label=find(b,panel,key);if(!label||!*du(label))return;
    unsigned unit=(unsigned)*du(label);CRRoster2930 roster;
    city_recruit_roster2930(cr_ptr2930(scene,8),w.country,b,&roster);
    unsigned i=0;while(i<roster.count&&roster.army[i].id!=unit)++i;
    if(i==roster.count||roster.army[i].kind!=(unsigned)cr_site(&w,area)||
       city_recruit_tech2930(roster.army[i].row,w.country,b))return;
    if(cr_word2930(roster.army[i].row,0xc0)>(unsigned)cr_city_level(w.center))return;
    /* SceneBuildArmy::OnBuild (0x2b7654) validates this exact combination,
     * then queues command 10 through Country::Command. Keep that transaction:
     * no copied prices, manual balance writes, or second confirmation page. */
    A engineCountry=cr_engine_country2938(w.country,w.center);
    if(!engineCountry||!((int(*)(A,unsigned,unsigned,int))(b+0x201c7c))(engineCountry,unit,tile,1)){
        cr_paint(scene,root,b);return;
    }
    unsigned command[6]={10,tile,tile,unit,0,0};
    cr_close(root,b); /* repeated queued click cannot submit twice */
    ((void(*)(A,const unsigned*,int,int))(b+0x204b4c))(engineCountry,command,0,0);
}
static void cr_select2932(A scene,A root,A source,A b){
 const char*row=name(clean(source)+0xd0);unsigned count=0;while(row[count])++count;
 if(!count||row[count-1]<'0'||row[count-1]>'5')return;
 unsigned slot=(unsigned)(row[count-1]-'0');A panel=find(b,root,cr_panel_2930);
 char key[20],line[640];cr_key(key,cr_text_2930,slot);A nameLabel=find(b,source,key);
 cr_key(key,"cr2930_cost",slot);A costLabel=find(b,source,key);
 if(!nameLabel||!costLabel||!*du(nameLabel))return;
 CRWorld2930 world;unsigned stored=(unsigned)*du(source);
 if(!cr_world(scene,root,b,&world)||!stored||stored-1>=world.count)return;
 A area=cr_area2930(world.map,stored-1,b);if(!cr_site(&world,area))return;
 CRRoster2930 roster;city_recruit_roster2930(cr_ptr2930(scene,8),world.country,b,&roster);
 unsigned index=0;while(index<roster.count&&roster.army[index].id!=(unsigned)*du(nameLabel))++index;
 if(index==roster.count||roster.army[index].kind!=(unsigned)cr_site(&world,area))return;
 A stats=find(b,panel,"cr124_stats");
 A engineCountry=cr_engine_country2938(world.country,world.center);
 if(stats&&engineCountry){((void(*)(A,A,A))(b+0x1d19f0))(stats,roster.army[index].row,engineCountry);visible(b,stats,1);}
 unsigned n=append92(line,0,sizeof(line),string92(clean(nameLabel)+0x180));
 n=append92(line,n,sizeof(line),cr_arrow_2930);
 n=append92(line,n,sizeof(line),cr_group(cr_site(&world,area),den(b)));
 dtext(b,find(b,panel,"cr124_price"),string92(clean(costLabel)+0x180));
 /* The row already shows the actual recruitment condition. This 28-high
  * summary must stay one line so it cannot overlap the statistics below. */
 dtext(b,find(b,panel,"cr2930_detail"),line);
 cr_key(key,cr_icon_prefix_2930,slot);A icon=find(b,source,key),portrait=find(b,panel,"cr2930_portrait");
 if(icon&&portrait&&*du(icon)){
  cr_model124(b,portrait,roster.army[index].row);visible(b,portrait,1);
 }else visible(b,portrait,0);
 A confirm=find(b,panel,"cr2930_confirm");if(confirm)*du(confirm)=slot+1u;
 visible(b,confirm,!*du(costLabel));
 for(unsigned i=0;i<6;i++){cr_key(key,"cr2930_selected",i);visible(b,find(b,panel,key),i==slot);}
}
static void cr_action(A kernel,A source,A scene){
    A b=ui_base50(),root=dform(scene);if(!root||!source||cr_ptr2930(scene,8)!=clean(kernel))return;
    const char *id=name(clean(source)+0xd0);A panel=find(b,root,cr_panel_2930);
    if(dmatch(id,cr_open_2930)){
        CRWorld2930 w;if(dmodal(b,root)||!cr_world(scene,root,b,&w))return;
        if(!panel)panel=cr_create_panel(root,b);
        A prev=find(b,panel,cr_prev_2930),board=find(b,panel,cr_board_2930);if(!panel||!prev||!board||*du(board)!=1)return;
        A page=find(b,panel,cr_page_2930);if(page)*du(page)=0;
        *du(panel)=w.city+1u;*du(prev)=0;
        char title[160];const char*city=cr_city_name124(b,kernel,w.center);
        unsigned at=append92(title,0,sizeof(title),den(b)?"Recruit":"招募");
        if(city){at=append92(title,at,sizeof(title)," · ");append92(title,at,sizeof(title),city);}
        dtext(b,find(b,panel,cr_title_2930),title);
        visible(b,panel,1);cr_paint(scene,root,b);
        extern int battle_hud_fit176(A,A);battle_hud_fit176(root,b);return;
    }
    if(!shown(panel))return;
    if(dmatch(id,cr_close_2930)||dmatch(id,cr_mask_2930)||dmatch(id,"cr2930_cancel")){cr_close(root,b);return;}
    if(dprefix(id,cr_row_2930)){cr_select2932(scene,root,source,b);return;}
    if(dmatch(id,"cr2930_confirm")){
        unsigned slot=(unsigned)*du(source);if(slot<1||slot>6)return;
        char key[20];cr_key(key,cr_row_2930,slot-1);A selected=find(b,panel,key);
        if(selected&&shown(selected))cr_pick(scene,root,selected,b);return;
    }
    A prev=find(b,panel,cr_prev_2930);if(!prev)return;
    if(dmatch(id,cr_next_2930))++*du(prev);else if(dmatch(id,cr_prev_2930)&&*du(prev))--*du(prev);
    cr_paint(scene,root,b);
}
static __attribute__((noinline)) void cr_bind(A scene,A b){
    void(*bind)(A,int,const char*,void(*)(A,A,A))=(void*)(b+0x1e5ba0);
    static const char ids[][16]={"cr2930_open","cr2930_mask","cr2930_close","cr2930_prev","cr2930_next",
                                "cr2930_row0","cr2930_row1","cr2930_row2","cr2930_row3","cr2930_row4","cr2930_row5","cr2930_cancel","cr2930_confirm"};
    for(unsigned i=0;i<sizeof(ids)/sizeof(*ids);i++)bind(scene,0,ids[i],cr_action);
}
static __attribute__((noinline)) int cr_fit(A root,A kernel,A b,float left,float top,float right,float bottom){
    A scene=((A(*)(A,const char*))(b+0x1df63c))(kernel,cr_battle_scene_2930);
    if(!scene||clean(dform(scene))!=clean(root))return 0;
    A actions=find(b,root,cr_action_group_2930),open=find(b,actions,cr_open_2930);
    if(!open&&actions)open=create_menu_widget(actions,b,cr_open_widget,sizeof(cr_open_widget),cr_button_type_2930);
    if(!open)return 0;
    CRWorld2930 w;int selected=cr_world(scene,root,b,&w),changed=0;
    A panel=find(b,root,cr_panel_2930);
    /* Native qualification owns the source button's own visibility. Only
     * its presentation host is exchanged with the district action, so the
     * action bar has one recruitment entry and no stale eligibility copy. */
    A stockButton=find(b,actions,cr_stock_recruit_2930);
    changed|=visible(b,find(b,actions,"drawer2925_src_btn_recruit_army"),!selected&&shown(stockButton));
    if(selected&&city_recruit_marked_center2930(w.map,kernel,b))cr_tags_init(root,b);
    else {A tags=find(b,root,cr_tags_id_2930);if(tags)changed|=visible(b,tags,0);}
    changed|=visible(b,open,selected&&!shown(panel));
    if(selected)dtext(b,find(b,open,cr_open_text_2930),den(b)?cr_open_en_2930:cr_title_zh_2930);
    if(!shown(panel))return changed;
    if(!selected||*du(panel)!=w.city+1u){cr_close(root,b);return 1;}
    CRRecruitGeometry2932 g;
    if(!cr_recruit_geometry2932(left,top,right,bottom,&g)){cr_close(root,b);return 1;}
    A close=find(b,panel,cr_close_2930);
    if(close&&*du(close)!=g.row_count){
        *du(close)=g.row_count;A prev=find(b,panel,cr_prev_2930);if(prev)*du(prev)=0;
        cr_paint(scene,root,b);changed=1;
    }
#define CR_BOX2932(key,r) changed|=rect(b,find(b,panel,key),(r).x,(r).y,(r).w,(r).h)
    CR_BOX2932(cr_board_2930,g.board);CR_BOX2932(cr_title_2930,g.title);
    CR_BOX2932("cr2930_heading",g.title);CR_BOX2932(cr_close_2930,g.close);CR_BOX2932("cr2930_scan",g.scan);
    CR_BOX2932(cr_prev_2930,g.prev);CR_BOX2932(cr_page_2930,g.page);CR_BOX2932(cr_next_2930,g.next);
    CR_BOX2932("cr2930_summary",g.summary);CR_BOX2932("cr2930_cancel",g.cancel);CR_BOX2932("cr2930_confirm",g.confirm);
    float scale=g.board.h/548.f;
    changed|=rect(b,find(b,panel,"cr124_separator"),22*scale,438*scale,g.board.w-44*scale,2*scale);
    changed|=cr_cover124(b,find(b,panel,"cr124_portrait"),find(b,panel,"cr2930_portrait"),0,0,72*scale,72*scale);
    changed|=rect(b,find(b,panel,"cr2930_detail"),84*scale,0,g.summary.w-84*scale,28*scale);
    changed|=rect(b,find(b,panel,"cr124_stats"),84*scale,30*scale,430*scale,28*scale);
    changed|=rect(b,find(b,panel,"cr124_price"),84*scale,56*scale,358*scale,20*scale);
    A statGroup=find(b,panel,"cr124_stats"),basic=find(b,statGroup,"group_basic");
    changed|=rect(b,basic,0,0,430*scale,28*scale);
    static const char statids[][16]={"group_atk","group_def","group_move","group_range"};
    for(unsigned si=0;si<4;si++){
        A stat=find(b,basic,statids[si]);changed|=rect(b,stat,si*106*scale,0,104*scale,28*scale);
        changed|=rect(b,find(b,stat,"img_value"),0,3*scale,22*scale,22*scale);
        changed|=rect(b,find(b,stat,"lbl_value"),26*scale,0,76*scale,28*scale);
    }
    changed|=visible(b,find(b,basic,"group_hp"),0);
    changed|=visible(b,find(b,statGroup,"group_atk_type"),0);
    changed|=visible(b,find(b,statGroup,"group_def_type"),0);
    changed|=visible(b,find(b,statGroup,"group_feats"),0);
#undef CR_BOX2932
    unsigned previous=~0u,headers=0,shownRows=0;
    for(unsigned i=0;i<g.row_count;i++){
        char key[20];cr_key(key,cr_row_2930,i);A row=find(b,panel,key);if(!shown(row))continue;
        unsigned stored=(unsigned)*du(row);if(stored!=previous||!stored)headers++;
        previous=stored;shownRows++;
    }
    float headerHeight=headers?minf(34*scale,(336*scale-shownRows*g.row_height)/headers):0;
    float cursor=98*scale;previous=~0u;
    for(unsigned i=0;i<6;i++){
        char key[20];cr_key(key,cr_row_2930,i);A button=find(b,panel,key);
        if(i>=g.row_count){changed|=visible(b,button,0);continue;}
        if(!shown(button))continue;
        CRCBox2932 r=g.rows[i];
        unsigned stored=button?(unsigned)*du(button):0;int header=stored!=previous||!stored;previous=stored;
        float gh=header?headerHeight:0.f;r.y=cursor;r.h=g.row_height+gh;cursor+=r.h;
        changed|=rect(b,button,r.x,r.y,r.w,r.h);
        cr_key(key,"cr2930_selected",i);changed|=rect(b,find(b,button,key),0,gh,r.w,r.h-gh);
        cr_key(key,"cr2930_group_bg",i);changed|=rect(b,find(b,button,key),0,0,r.w,gh);changed|=visible(b,find(b,button,key),header);
        cr_key(key,"cr2930_group",i);changed|=rect(b,find(b,button,key),6*scale,0,r.w-12*scale,gh);changed|=visible(b,find(b,button,key),header);
        float content=r.h-gh,iconSize=cr_geo_min2932(32*scale,content-3),indent=iconSize+14*scale;
        cr_key(key,cr_icon_prefix_2930,i);A icon=find(b,button,key);
        cr_key(key,"cr124_portrait",i);
        changed|=cr_cover124(b,find(b,button,key),icon,4*scale,gh+scale,iconSize,iconSize);
        cr_key(key,cr_text_2930,i);changed|=rect(b,find(b,button,key),indent,gh,r.w*.32f-indent,content);
        float costY=gh,costH=content;
        float costStart=r.w*.38f,lane=r.w*.10f;
        for(unsigned pi=0;pi<3;pi++){
          char prefix[]="cr2930_fee0";prefix[sizeof(prefix)-2]=(char)('0'+pi);cr_key(key,prefix,i);
          float iconH=cr_geo_min2932(20.f*scale,costH-2.f*scale);
          changed|=rect(b,find(b,button,key),costStart+pi*lane,costY+(costH-iconH)*.5f,iconH,iconH);
          char value[]="cr2930_value0";value[sizeof(value)-2]=(char)('0'+pi);cr_key(key,value,i);
          changed|=rect(b,find(b,button,key),costStart+pi*lane+iconH+4*scale,costY,lane-iconH-6*scale,costH);
        }
        cr_key(key,cr_lock_2930,i);changed|=rect(b,find(b,button,key),r.w*.71f,gh,r.w*.28f,content);
        if(shown(button)&&stored){
            A a=stored-1<w.count?cr_area2930(w.map,stored-1,b):0;int kind=cr_site(&w,a);
            if(!kind){cr_paint(scene,root,b);break;}
            cr_key(key,cr_lock_2930,i);A lock=find(b,button,key);
            if(!lock||*du(lock)!=cr_ptr2930(a,0x128)){cr_paint(scene,root,b);break;}
        }
    }
    return changed;
}
#undef append92
#undef number92
#undef find
#undef visible
#undef rect
#pragma clang section text=".text147" rodata=".rodata147"
