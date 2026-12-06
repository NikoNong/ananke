/* 2.9.12 王国会战选国 UI. Reads kb_eras_manifest.bin (KBM2 / v2 traits).
 * Textures: clear 0x2ea954 then set 0x2ea57c. Start reuses country_request52
 * (mode = scene+0x294, CountryId not row_id). Id 18/27 stay on the stock
 * page. start_disabled cells are grey and do not write request52. The 30th
 * "quick all" entry drives the 29-era grid popup. State lives at JL_KB2912 (~12 KiB).
 * No pointer tables in rodata; PC-relative only. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "country_compat2937.h"
#include "kb2912.h"
#include "national_rewards_ui2918.h"
#include "raven_asset108.h"
#include "faction_ops291305.h"
#include <stddef.h>
#include "ui50.h"
typedef unsigned long A;
typedef unsigned U;
#include "kb2915_save_browser.h"
extern A ui_base50(void);
extern void music_kb_theme155(A owner,int on);
extern int faction_ops_details_ui_copy(unsigned era,unsigned country,char *title,unsigned title_cap,char *body,unsigned body_cap);

#define MAGIC2912 0x32394b42u
#define PER_PAGE 66u
#define ERA_FALLBACK 1u
#define NO_TERRITORY 4u
#define FLAG_TACTICAL 0x40u
#define FLAG_MISSING 0x80u
#define NOT_IN_BTL 0x100u
#define FLAG_PICK 0x200u
#define MARKER_HIDDEN 0x20u
#define START_DISABLED 0x2000u
#define ENGINE_CAMP0 0x4000u
#define START_BLOCKED (START_DISABLED|ENGINE_CAMP0)
#define STR_NONE 0xffffffffu

typedef struct {
 char magic[4];
 unsigned short version, header_size, era_count, era_size, country_size, trait_size;
 U country_count, era_off, country_off, trait_off, str_off, str_size, file_size, crc32;
 unsigned char pad[16];
} __attribute__((packed)) KbHeader;
typedef struct {
 unsigned short conquest_id, flags, map_id, reserved;
 short window_cells[4];
 unsigned short base_w, base_h, mm_scale_1e4, pad0;
 unsigned short outer[4], inner[4];
 unsigned short minimap_w, minimap_h, view_w, view_h;
 U country_first;
 unsigned short country_count;
 unsigned char pad[10];
} __attribute__((packed)) KbEra;
typedef struct {
 U country_id, row_id;
 unsigned short conquest_id, flags;
 short capital_x, capital_y;
 unsigned short crop_x, crop_y, crop_w, crop_h;
 short marker_x, marker_y;
 unsigned short grid_index;
 unsigned char difficulty, star;
 U capital_tile_index1;
 unsigned char pad[4];
} __attribute__((packed)) KbCountry;
typedef struct { U army_id; unsigned short army_pic; unsigned char quality, type; U name, icon; } __attribute__((packed)) KbUnit;
typedef struct { U tech_id; unsigned char lv, col, army, pad; U name, exclusive_with; } __attribute__((packed)) KbTech;
typedef struct {
 U advantage, weakness, units_line, techs_line;
 unsigned char n_units, n_techs;
 unsigned short tflags;
 U row_id;
 KbUnit units[4];
 KbTech techs[4];
} __attribute__((packed)) KbTrait;
/* Parallel 3311-row side table (not part of KBM2). Leader / photo / mortal enemies. */
typedef struct {
 char magic[4];
 unsigned short version, rec_size;
 U count, rec_off, str_off, str_size, file_size, crc32;
} __attribute__((packed)) KbMetaHead;
typedef struct {
 U leader_id, leader_off, photo_off;
 unsigned char n_enemy, pad[3];
 unsigned short enemy[8];
} __attribute__((packed)) KbMeta;

typedef struct {
 A scene,form,page,current[3],previous[3],map,clip,marker,capname,portrait,previous_portrait;
 A start_ms,enter_ms,capname_bg,desc[2],desc_scroll[2];
 float capname_width,page_alpha,fade_alpha;
 A start,flag_cells[66];float start_factor,flag_factors[66];
 U initialized,era,index,animating,entering,marker_hidden,has_capname,fit_dirty;
 float from_x,from_y,to_x,to_y,x,y,from_zoom,zoom,zoom_min;
 float map_w,map_h,view_w,view_h,capital_x,capital_y;
} KbCountryAnim2912;
#include "country_picker2913_state.h"

typedef struct {
 U magic, version, n_era, n_country, ready, selected_era, selected_slot, page, selected_cell;
 U start_enabled, bound, stock_back_off, quick_open, direct_start;
 A era_form, cty_form, manifest, meta;
 U manifest_size, era_off, country_off, trait_off, str_off;
 U meta_n, meta_str_off, meta_size;
 float view_w, view_h;
 U atlas_seen;
 /* Seven recycled slots, five visible. Timers use real monotonic time. */
 A era_scene, era_cards[7][8];
 U era_card_slot[7], era_card_bound[7], era_animating, era_panel_id;
 float era_position, era_from, era_to;
 unsigned long era_start_ms, era_panel_ms;
 KbCountryAnim2912 cty_anim;
 KbCountryPicker2913 picker;
 /* Display order only: keep the manifest/trait/meta and battle IDs intact. */
 U grid_era,grid_count,default_rng;
 unsigned short grid_rows[512],grid_slots[512];
 KbSaveBrowser2915 saves;
 /* UI lifetime only; diplomacy choice remains in the upstream state. */
 A diplomacy_scene2916,diplomacy_kernel2916,diplomacy_form2916;
 U diplomacy_epoch2916,diplomacy_era2916;
 U challenge_choice2917,challenge_pending2917,challenge_era2917,challenge_country2917;
 U start_actor_plus2928,start_actor_seq2928,start_actor_epoch2928;
 struct {A kernel;U era,selectedRow,actorPlus,listRow,keepOnClose;float fraction;} countryReturn08;
} Kb2912;

_Static_assert(sizeof(KbHeader)==64, "KbHeader");
_Static_assert(sizeof(KbEra)==64, "KbEra");
_Static_assert(sizeof(KbCountry)==40, "KbCountry");
_Static_assert(sizeof(KbTrait)==152, "KbTrait");
_Static_assert(sizeof(KbMetaHead)==32, "KbMetaHead");
_Static_assert(sizeof(KbMeta)==32, "KbMeta");
_Static_assert(sizeof(Kb2912)<=(JL_ORDERS138-JL_KB2912), "kb2912 state overflows orders reservation");

static void new_country_flow08(Kb2912 *s){
 s->countryReturn08.kernel=0;s->countryReturn08.era=0;s->countryReturn08.selectedRow=0;
 s->countryReturn08.actorPlus=0;s->countryReturn08.listRow=0;s->countryReturn08.fraction=0;
 s->countryReturn08.keepOnClose=0;
}
static Kb2912 *st(A b){
 Kb2912 *s=(void*)(b+JL_KB2912);
 if(s->magic!=MAGIC2912){
  unsigned char *p=(unsigned char*)s;U i;
  for(i=0;i<sizeof(*s);i++)p[i]=0;
  s->magic=MAGIC2912;
 }
 return s;
}
static A ptr(A p,unsigned off){return p?*(A*)(p+off):0;}
static U word(A p,unsigned off){return p?*(U*)(p+off):0;}
static A child(A p,const char *id,A b){return p?((A(*)(A,const char*))(b+0x2e51c4))(p,id):0;}
static void visible(A p,int yes,A b){if(p)((void(*)(A,int))(b+0x2e5740))(p,yes);}
static int same_id(A node,const char *id);
static void bind(A scene,const char *id,void(*cb)(A,A,A),A b){
 /* Scene::Bind (0x1e5ba0) uses insert, not insert_or_assign. Its action-0
  * unordered_map has the all-node head at +0x80 and callback at node+0x28.
  * Explicitly replace an existing registration; otherwise stock btn_load
  * keeps its silent no-save callback and the wrapper is never called. */
 A node=ptr(scene,0x80);
 for(U seen=0;node&&seen<4096;seen++,node=ptr(node,0)){
  if(same_id(node,id)){*(A*)(node+0x28)=(A)cb;return;}
 }
 ((void(*)(A,int,const char*,void(*)(A,A,A)))(b+0x1e5ba0))(scene,0,id,cb);
}
static void set_tex(A image,const char *path,A b){
 if(!image)return;
 if(ptr(image,0x1b8))((void(*)(A,const char*))(b+0x2ea954))(image,0);
 if(path&&*path)((void(*)(A,const char*))(b+0x2ea57c))(image,path);
}
static void set_alpha(A p,float a){
 if(!p)return;
 /* The native virtual setter updates Image/Label colors and sprite alpha,
  * then propagates the final value to descendants. Writing +0x158 alone
  * changes state but leaves their rendered pixels at the previous opacity. */
 A fn=ptr(ptr(p,0),0x18);if(fn)((void(*)(A,float))fn)(p,a);
 *(unsigned char*)(p+0x37)=1;
}
/* Apply a resolved UTF-8 string to a CLabel. CLabel vtable +0x78 (0x2eb864)
 * is setTextKey (dictionary key), not a raw string. The raw-string entry is
 * 0x2eb868 (prologue starts there). 0x2eb8b8 is mid-function
 * (`add x1, x20, #1; bl 0x3d2328`) and treats the Label itself as a text-run
 * object: after layout, Label+0x48 holds the float +inf sentinel 0x7f800000,
 * which 0x3d220c/0x17404c then load as a pointer — SIGSEGV at 0x7f800024. */
static void text_raw(A label,const char *s,A b){
 if(!label)return;
 if(*(A*)label==b+0x8d1f28)
  ((void(*)(A,const char*))(b+0x2eb868))(label,s?s:"");
}
static void text_key(A label,const char *key,A b){
 if(label&&*(A*)label==b+0x8d1f28)
  ((void(*)(A,const char*))(*(A*)(*(A*)label+0x78)))(label,key);
}
static const char *dict(A b,const char *key){
 A k=((A(*)(void))(b+0x1dcb3c))();
 const char *t=k&&key?((const char*(*)(A,const char*))(b+0x1de71c))(k,key):0;
 return (t&&*t)?t:0;
}
static int same_str(const char *a,const char *b){
 if(!a||!b)return a==b;
 while(*a&&*a==*b){a++;b++;}
 return *a==*b;
}
/* 0x1de71c returns the key itself when the entry is missing. Never treat that as a value. */
static const char *dict_ok(A b,const char *key){
 const char *t=dict(b,key);
 if(!t||!*t||!key)return 0;
 return same_str(t,key)?0:t;
}
#include "frontier_country_words2926.inc"
static U utf8_chars(const char *s){
 U n=0;if(!s)return 0;
 while(*s){if(((unsigned char)*s&0xC0)!=0x80)n++;s++;}
 return n;
}
static U append(char *dst,U at,U cap,const char *s){
 if(!s)return at;
 while(*s&&at+1<cap)dst[at++]=*s++;
 dst[at]=0;return at;
}
static U number(char *dst,U at,U cap,U v){
 char tmp[16];U n=0,x=v;
 do{tmp[n++]=(char)('0'+x%10);x/=10;}while(x&&n<sizeof(tmp));
 while(n&&at+1<cap)dst[at++]=tmp[--n];
 dst[at]=0;return at;
}
static void keynum(char *dst,U cap,const char *prefix,U v){
 U at=append(dst,0,cap,prefix);number(dst,at,cap,v);
}
static void path_id(char *dst,U cap,const char *pref,U id,const char *suf,int pad){
 U at=append(dst,0,cap,pref);
 if(pad&&id<10)at=append(dst,at,cap,"0");
 at=number(dst,at,cap,id);
 append(dst,at,cap,suf);
}
static void set_margin(A p,float x,float y,A b){
 if(!p)return;
 float m[4]={x,y,0,0};
 ((void(*)(A,const float*))(b+0x2e4e64))(p,m);
}
static void set_size(A p,float w,float h,A b){
 if(!p)return;
 ((void(*)(A,float,float))(b+0x2e5ce8))(p,w,h);
}
static void set_margin4(A p,float l,float t,float r,float bo,A b){
 if(!p)return;
 float m[4]={l,t,r,bo};
 ((void(*)(A,const float*))(b+0x2e4e64))(p,m);
}
static int is_on(A p){return p&&*(unsigned char*)(p+0x154);}
static void canvas_size(A b,float *lw,float *lh){
 A k=((A(*)(void))(b+0x1dcb3c))()&0x00fffffffffffffful;
 float w=0,h=0;
 if(k){w=(float)*(int*)(k+0x58);h=(float)*(int*)(k+0x5c);}
 if(w<160.f||h<240.f){w=1280.f;h=720.f;}
 *lw=w;*lh=h;
}
/* Layout (0x2e7e00) multiplies stored width/margin by kernel density (k+0x9c).
 * canvas_size / read_insets are already in that canvas (density-scaled) space,
 * so set_size/set_margin must be written in design units (canvas / density)
 * or the next layout pass shrinks the block by density again (0.5 on 16:9 HD). */
static float canvas_density(A b){
 A k=((A(*)(void))(b+0x1dcb3c))()&0x00fffffffffffffful;
 float d=1.f;
 if(k){
  d=*(float*)(k+0x9c);
  if(!(d>0.01f&&d<=8.f)) d=1.f;
 }
 return d;
}
static void to_design(float density,float *x,float *y,float *w,float *h,float *sc){
 float inv=1.f/density;
 if(x) *x *= inv;
 if(y) *y *= inv;
 if(w) *w *= inv;
 if(h) *h *= inv;
 if(sc) *sc *= inv;
}
/* Cover: size the image so it fills the logical canvas, centered (XML halign/valign).
 * Art is not stretched; leftover is cropped by the parent. */
static void apply_cover(A img,float aw,float ah,A b){
 float lw,lh,sc,d;
 if(!img||aw<=0.f||ah<=0.f)return;
 canvas_size(b,&lw,&lh);
 sc=lw/aw;if(lh/ah>sc)sc=lh/ah;
 d=canvas_density(b);
 set_size(img,aw*sc/d,ah*sc/d,b);
}
/* Hidden stretch overlays still ate hits on preview5 (visible=0 was not enough).
 * Zero the box when closed; restore to the form canvas when open. */
static void popup_hit(A p,int on,A form,A b){
 float lw,lh;
 if(!p)return;
 visible(p,on,b);
 if(on){
  canvas_size(b,&lw,&lh);
  float d=canvas_density(b);
  set_margin4(p,0,0,0,0,b);
  set_size(p,lw/d,lh/d,b);
 }else{
  set_size(p,0.f,0.f,b);
 }
 (void)form;
}
/* CButton owns three texture slots through its own SetTextures entry.
 * CImage::SetTexture (0x2ea57c) writes a different object layout: using it
 * on a Button left the era controls without a painted button background.
 * This is the same stock entry used by menu104.c / CButton::Load. */
static void set_button_art(A p,const char *normal,const char *pressed,A b){
 if(!p)return;
 ((void(*)(A,const char*,const char*,const char*))(b+0x2e19d0))
  (p,normal,pressed&&*pressed?pressed:0,0);
}
static void ui_path(char *dst,U cap,const char *file){
 U at=append(dst,0,cap,"image/crownless/kb2912/ui/");
 append(dst,at,cap,file);
}
static void bind_ui(A f,const char *id,const char *file,A b){
 char path[96];
 ui_path(path,sizeof(path),file);
 set_tex(child(f,id,b),path,b);
}
static void bind_ui2(A f,const char *id,const char *normal,const char *pressed,A b){
 char np[96],pp[96];
 ui_path(np,sizeof(np),normal);
 ui_path(pp,sizeof(pp),pressed);
 set_button_art(child(f,id,b),np,pp,b);
}
static void bind_era_chrome(A f,A b){
 /* Packed name/file pairs would need two walks; unrolled calls keep rodata
  * free of pointer tables (Gate B). Every crownless webp the page shows
  * is bound through set_tex / set_button_art so XML-only loads are not relied on. */
 bind_ui(f,"kb2912_era_bg","kb_era_page_bg.webp",b);
 bind_ui(f,"kb2912_era_title_ornament","kb_era_title_ornament.webp",b);
 bind_ui(f,"kb2912_era_heading_ornament","kb_era_heading_ornament.webp",b);
 bind_ui(f,"kb2912_era_panel_bg","kb_era_panel.webp",b);
 bind_ui(f,"kb2912_era_panel_divider","kb_era_panel_divider.webp",b);
 bind_ui(f,"kb2912_era_star","kb_era_star.webp",b);
 bind_ui2(f,"kb2912_era_prev","kb_era_arrow_left.webp","kb_era_arrow_left_pressed.webp",b);
 bind_ui2(f,"kb2912_era_next","kb_era_arrow_right.webp","kb_era_arrow_right_pressed.webp",b);
 bind_ui2(f,"kb2912_era_enter","kb_era_start_btn.webp","kb_era_start_btn_pressed.webp",b);
 /* Shared AD button material is bound by the actual Button factory. */
 /* Shared AD button material is bound by the actual Button factory. */
 bind_ui(f,"img_load","kb_era_bottom_load_icon.webp",b);
 /* Shared AD button material is bound by the actual Button factory. */
 bind_ui(f,"kb2912_func_icon","kb_era_bottom_func_icon.webp",b);
 text_raw(child(f,"kb2912_load_lbl",b),"读档",b);
 text_raw(child(f,"kb2912_func_lbl",b),"功能",b);
 /* Official flag / round / 9-slice leftovers on btn_load (device 11/12). */
 visible(child(f,"img_flag",b),0,b);
 visible(child(f,"img_bg_load_l",b),0,b);
 visible(child(f,"img_bg_load_m",b),0,b);
 visible(child(f,"img_bg_load_r",b),0,b);
 visible(child(f,"load_lbl_round",b),0,b);
 bind_ui(f,"kb2912_era_card_nameplate_2","kb_era_card_nameplate.webp",b);
 {
  int i;char id[48];U at;
  for(i=0;i<5;i++){
   at=append(id,0,sizeof(id),"kb2912_era_card_frame_");number(id,at,sizeof(id),(U)i);
   bind_ui(f,id,i==2?"kb_era_card_frame_sel.webp":"kb_era_card_frame.webp",b);
   at=append(id,0,sizeof(id),"kb2912_era_period_chip_");number(id,at,sizeof(id),(U)i);
   bind_ui(f,id,"kb_era_period_chip.webp",b);
   at=append(id,0,sizeof(id),"kb2912_era_badge_ring_");number(id,at,sizeof(id),(U)i);
   bind_ui(f,id,"kb_era_badge_ring.webp",b);
  }
 }
 apply_cover(child(f,"kb2912_era_bg",b),2808.f,1456.f,b);
 visible(child(f,"btn_load",b),1,b);
 visible(child(f,"btn_conquest_quick",b),1,b);
 visible(child(f,"kb2912_era_all",b),1,b);
 visible(child(f,"btn_back",b),1,b);
 popup_hit(child(f,"kb2912_quick_popup",b),0,f,b);
 /* Official overlays on the same form: keep hidden; do not zero their size
  * because the official fire_stock open path only flips visible. */
 visible(child(f,"conquest_quick_overlay",b),0,b);
 visible(child(f,"conquest_manual_load_overlay",b),0,b);
 visible(child(f,"conquest_side_panel",b),0,b);
}
static void bind_cty_chrome(A f,A b){
 bind_ui2(f,"kb2912_cty_achievement","kb_country_chest_btn.webp","kb_country_chest_btn_pressed.webp",b);
 /* Keep the shared text-button material loaded from the final layout.
  * The old ornate image and extra save icon covered the live caption. */
 visible(child(f,"kb2912_cty_load_icon",b),0,b);
 bind_ui(f,"kb2912_cty_midbar","kb_era_card_nameplate.webp",b);
 bind_ui2(f,"kb2912_cty_start","kb_era_start_btn.webp","kb_era_start_btn_pressed.webp",b);
 text_key(child(f,"kb2912_cty_start_lbl",b),"kb2912_btn_start",b);
 text_raw(child(f,"kb2912_cty_load_lbl",b),*(const unsigned char*)(b+JL_PLATE_LANG110)==2?"Continue":"继续存档",b);
 apply_cover(child(f,"kb2912_cty_bg",b),1920.f,1080.f,b);
}
static void sync_chest_dot(A f,A b){
 /* Official red-dot lives under tmp_body/btn_achievement/img_redpoint
  * (icon_dot.png, visible starts false). We mirror that flag onto the
  * visible chest; we do not invent a second award predicate. */
 A src=child(child(f,"btn_achievement",b),"img_redpoint",b);
 A dst=child(child(f,"kb2912_cty_achievement",b),"img_redpoint",b);
 visible(dst,src&&is_on(src),b);
}
/* 5-ratio contain: defined after the generated box tables. */
static void apply_contain(A block,float dw,float dh,A b);
static void apply_era_contain(A block,A b);
static void read_insets(A b,float *il,float *it,float *ir,float *ib);
static U crc32_ieee(const unsigned char *p,U n){
 U c=~0u,i,j;
 for(i=0;i<n;i++){
  c^=p[i];
  for(j=0;j<8;j++)c=(c>>1)^(0xedb88320u&-(c&1u));
 }
 return ~c;
}

static int attach(Kb2912 *s,const unsigned char *data,U size){
 if(!data||size<64)return 0;
 const KbHeader *h=(const KbHeader*)data;
 if(h->magic[0]!='K'||h->magic[1]!='B'||h->magic[2]!='M'||h->magic[3]!='2')return 0;
 if(h->version!=2||h->header_size!=64||h->era_size!=64||h->country_size!=40||h->trait_size!=152)return 0;
 if(h->era_count!=31||h->file_size>size||h->file_size<64)return 0;
 if(h->era_off!=64)return 0;
 if(h->crc32!=crc32_ieee(data+h->header_size,h->file_size-h->header_size))return 0;
 s->manifest=(A)data;s->manifest_size=h->file_size;s->version=h->version;
 s->n_era=h->era_count;s->n_country=h->country_count;s->ready=1;
 s->era_off=h->era_off;s->country_off=h->country_off;s->trait_off=h->trait_off;s->str_off=h->str_off;
 s->selected_era=0;s->selected_slot=0;s->page=0;s->selected_cell=0;s->start_enabled=0;
 return 1;
}
/* Keep the KB-4 hook symbol in the image so post-link branch() can find it.
 * Return the address from a used function; do not store it in rodata. */
extern const char *kb4_text_entry(const char *);
__attribute__((used)) const void *kb2912_keep_kb4(void){return (const void*)kb4_text_entry;}

__attribute__((used)) int kb2912_load_bytes(const void *data,unsigned size){
 A b=ui_base50();return attach(st(b),(const unsigned char*)data,size);
}
static int attach_meta(Kb2912 *s,const unsigned char *data,U size);
#define MANIFEST_ASSET "crownless/kb2912/kb_eras_manifest.bin"
#define META_ASSET "crownless/kb2912/kb_cty_meta.bin"
#define MANIFEST_LIMIT (2u*1024u*1024u)
__attribute__((used)) int kb2912_load_file(const char *path){
 A b=ui_base50();Kb2912 *s=st(b);
 if(s->ready)return 1;
 const char *name=(path&&*path)?path:MANIFEST_ASSET;
 size_t n=0;
 char *plan=raven_asset108((uintptr_t)b,name,MANIFEST_LIMIT,&n);
 if(!plan)return 0;
 if(!attach(s,(const unsigned char*)plan,(unsigned)n)){
  ((void(*)(void*))(b+0x1580f0))(plan);
  return 0;
 }
 {
  size_t mn=0;
  char *meta=raven_asset108((uintptr_t)b,META_ASSET,MANIFEST_LIMIT,&mn);
  if(meta&&!attach_meta(s,(const unsigned char*)meta,(unsigned)mn))
   ((void(*)(void*))(b+0x1580f0))(meta);
 }
 return 1;
}
__attribute__((used)) int kb2912_load_meta_bytes(const void *data,unsigned size){
 A b=ui_base50();Kb2912*s=st(b);
 if(!s->ready)return 0;
 return attach_meta(s,(const unsigned char*)data,size);
}
__attribute__((used)) unsigned kb2912_era_count(void){A b=ui_base50();Kb2912*s=st(b);return s->ready?s->n_era:0;}
__attribute__((used)) unsigned kb2912_country_count(void){A b=ui_base50();Kb2912*s=st(b);return s->ready?s->n_country:0;}
__attribute__((used)) unsigned kb2912_loaded_version(void){A b=ui_base50();Kb2912*s=st(b);return s->ready?s->version:0;}

static const KbEra *era_at(Kb2912 *s,U i){
 if(!s->manifest||i>=s->n_era)return 0;
 return (const KbEra*)(s->manifest+s->era_off+i*64);
}
static const KbEra *era_by_id(Kb2912 *s,U id){
 if(!id||id>s->n_era)return 0;
 return era_at(s,id-1);
}
static const KbCountry *countries(Kb2912 *s,const KbEra *e,U *n){
 if(!s->manifest||!e){if(n)*n=0;return 0;}
 if(n)*n=e->country_count;
 return (const KbCountry*)(s->manifest+s->country_off+e->country_first*40);
}
static const KbTrait *trait_at(Kb2912 *s,U index){
 if(!s->manifest||!s->trait_off||index>=s->n_country)return 0;
 return (const KbTrait*)(s->manifest+s->trait_off+index*152);
}
static const char *mstr(Kb2912 *s,U off){
 if(!s->manifest||off==STR_NONE)return 0;
 if(s->str_off+off>=s->manifest_size)return 0;
 return (const char*)(s->manifest+s->str_off+off);
}
static int attach_meta(Kb2912 *s,const unsigned char *data,U size){
 if(!data||size<32)return 0;
 const KbMetaHead *h=(const KbMetaHead*)data;
 if(h->magic[0]!='K'||h->magic[1]!='B'||h->magic[2]!='X'||h->magic[3]!='M')return 0;
 if(h->version!=1||h->rec_size!=32||h->count!=s->n_country)return 0;
 if(h->rec_off!=32||h->file_size>size||h->file_size<32)return 0;
 if(h->crc32!=crc32_ieee(data+32,h->file_size-32))return 0;
 s->meta=(A)data;s->meta_n=h->count;s->meta_str_off=h->str_off;s->meta_size=h->file_size;
 return 1;
}
static const KbMeta *meta_at(Kb2912 *s,U index){
 if(!s->meta||index>=s->meta_n)return 0;
 return (const KbMeta*)(s->meta+32+index*32);
}
static const char *meta_str(Kb2912 *s,U off){
 if(!s->meta||off==STR_NONE)return 0;
 if(s->meta_str_off+off>=s->meta_size)return 0;
 return (const char*)(s->meta+s->meta_str_off+off);
}
static void fill_stars(char *dst,U cap,unsigned char n){
 U at=0,i;if(n>5)n=5;
 for(i=0;i<n&&at+3<cap;i++){dst[at++]=(char)0xE2;dst[at++]=(char)0x98;dst[at++]=(char)0x85;}
 dst[at]=0;
}
static void compose_enemies(char *dst,U cap,const unsigned short *ids,unsigned n,A b){
 const char *names[8];U count=0,i,j,use;
 for(i=0;i<n&&count<8;i++){
  char key[40];const char *nm;int dup=0;
  keynum(key,sizeof(key),"country_",ids[i]);
  nm=frontier_menu_name2926(st(b)->selected_era,ids[i],key,b);
  if(!nm||!*nm)continue;
  for(j=0;j<count;j++)if(same_str(names[j],nm))dup=1;
  if(!dup)names[count++]=nm;
 }
 if(!count){append(dst,0,cap,"无");return;}
 use=count;
 for(;;){
  U at=0,k;
  dst[0]=0;
  for(k=0;k<use;k++){
   if(k)at=append(dst,at,cap,"、");
   at=append(dst,at,cap,names[k]);
  }
  if(use<count)at=append(dst,at,cap,"等");
  if(utf8_chars(dst)<=28||use<=1){dst[at]=0;return;}
  use--;
 }
}
__attribute__((used)) unsigned kb2912_era_country_count(unsigned conquest_id){
 A b=ui_base50();Kb2912*s=st(b);const KbEra*e=era_by_id(s,conquest_id);
 return e?e->country_count:0;
}
static int era_fallback(const KbEra *e){return e&&(e->flags&ERA_FALLBACK);}
static U playable_ids(Kb2912 *s,U *out,U cap){
 U n=0,i;
 for(i=0;i<s->n_era;i++){
  const KbEra *e=era_at(s,i);
  if(!e||era_fallback(e))continue;
  if(n<cap)out[n]=e->conquest_id;
  n++;
 }
 return n;
}
__attribute__((used)) unsigned kb2912_playable_count(void){
 A b=ui_base50();Kb2912*s=st(b);U ids[32];return s->ready?playable_ids(s,ids,32):0;
}

/* These writes go into reserved JL_KB2912 state, not compiler .bss. */
__attribute__((used)) void country_arm_direct_start52(void){Kb2912 *s=st(ui_base50());s->direct_start=1;s->start_actor_plus2928=0;}
__attribute__((used)) unsigned kb2912_take_start_actor2928(A b,U seq,U epoch){
 Kb2912 *s=st(b);unsigned value=s->start_actor_seq2928==seq&&s->start_actor_epoch2928==epoch?s->start_actor_plus2928:0;s->start_actor_plus2928=0;return value;
}
__attribute__((used)) int country_peek_direct_start52(void){return st(ui_base50())->direct_start?1:0;}
__attribute__((used)) int country_start_route52(void){return st(ui_base50())->direct_start?2:1;}
__attribute__((used)) int kb2912_consume_direct_start(void){
 Kb2912 *s=st(ui_base50());int v=s->direct_start?1:0;s->direct_start=0;return v;
}
static void compose_title(char *dst,U cap,U id,A b){
 char key[40];U at;
 keynum(key,40,"conquest_",id);
 const char *lab=dict(b,key);
 at=append(dst,0,cap,lab?lab:"");
 keynum(key,40,"kb_era_subtitle_",id);
 const char *sub=dict_ok(b,key);
 if(sub&&*sub&&!same_str(lab,sub)){at=append(dst,at,cap," · ");append(dst,at,cap,sub);}
}
static void compose_count(char *dst,U cap,U n){
 U at=number(dst,0,cap,n);append(dst,at,cap,"国");
}
static void fill_all_label(A f,U n,A b){
 char s[64];const char *label=dict_ok(b,"kb2912_all_eras");
 U at=append(s,0,sizeof(s),label?label:"全部时代");
 at=append(s,at,sizeof(s)," (");
 at=number(s,at,sizeof(s),n);append(s,at,sizeof(s),")▼");
 text_raw(child(f,"kb2912_era_all_lbl",b),s,b);
}
static void fill_quick_grid(A f,Kb2912 *s,A b){
 U ids[32];U n=playable_ids(s,ids,32),i;
 popup_hit(child(f,"kb2912_quick_popup",b),s->quick_open?1:0,f,b);
 for(i=0;i<29;i++){
  char cid[48],lab[48],cnt[24];U at;
  at=append(cid,0,sizeof(cid),"kb2912_quick_cell_");number(cid,at,sizeof(cid),i);
  A cell=child(f,cid,b);
  at=append(cid,0,sizeof(cid),"kb2912_quick_year_");number(cid,at,sizeof(cid),i);
  A year=child(f,cid,b);
  at=append(cid,0,sizeof(cid),"kb2912_quick_count_");number(cid,at,sizeof(cid),i);
  A count=child(f,cid,b);
  at=append(cid,0,sizeof(cid),"kb2912_quick_hi_");number(cid,at,sizeof(cid),i);
  A hi=child(f,cid,b);
  if(i>=n){visible(cell,0,b);continue;}
  visible(cell,1,b);
  U id=ids[i];
  keynum(lab,sizeof(lab),"conquest_",id);
  const char *name=dict_ok(b,lab);
  text_raw(year,name&&*name?name:"",b);
  keynum(lab,sizeof(lab),"kb_era_subtitle_",id);
  const char *sub=dict_ok(b,lab);
  int has_sub=sub&&*sub&&!same_str(name,sub);
  text_raw(count,has_sub?sub:"",b);
  visible(count,has_sub,b);
  /* Hero assembly has one title, not a duplicated title/subtitle pair. */
  set_margin4(year,6.f,has_sub?12.f:33.f,6.f,0.f,b);
  visible(hi,(i==s->selected_slot)?1:0,b);
 }
}

static void stock_era_layer(A f,int on,A b){
 /* Leftover official / atlas147 layers that sat under the kb era page.
  * 18/27 fallback restores these in hide_kb_era.
  * Packed char list (not a pointer table) so rodata stays free of link-time
  * addresses. Written as "name" "\0" so the .c file has no embedded NULs. */
 /* gbox_conquest / rpt_conquest stay "on" but off-screen (stash_official_conquest)
  * so era_enter can still find official btn_enter cells. */
 static const char ids[]=
  "atlas147_title" "\0" "atlas147_subtitle" "\0" "atlas147_swipe" "\0"
  "atlas147_era" "\0" "atlas147_caption" "\0" "atlas147_card" "\0" "atlas147_crop" "\0"
  "bg_conquest_main" "\0"
  "conquest166_header_shade" "\0" "conquest166_footer_shade" "\0"
  "conquest173_text_backdrop" "\0"
  "img_main_conquest" "\0"
  "gbox_operation" "\0" "conquest_side_panel" "\0"
  "btn_switch" "\0" "group_vipbuff" "\0" "group_shop" "\0"
  "btn_princesses" "\0" "btn_tech" "\0";
 const char *p=ids;
 while(*p){visible(child(f,p,b),on,b);while(*p)p++;p++;}
}
/* Keep official repeater cells built (era_enter looks them up) but off the
 * canvas and non-painted as a layer so they cannot cover kb chrome. */
static void stash_official_conquest(A f,int stash,A b){
 A g=child(f,"gbox_conquest",b);
 if(!g)return;
 if(stash){
  visible(g,1,b);
  set_margin4(g,-8000.f,0.f,0.f,0.f,b);
  set_size(g,2.f,2.f,b);
 }else{
  visible(g,1,b);
 }
}
/* Pin corner chrome in design units, baking read_insets so a bad right
 * unsafemargin cannot push 全部年代 / 功能 off the tablet canvas. */
static void contain_metrics(float,float,float,float,float,float,float,float,
                            float*,float*,float*,float*,float*);
static void era_chrome_box2932(A node,float x,float y,float w,float h,A b){
 if(!node)return;
 ((void(*)(A,int))(b+0x2e5c1c))(node,0);
 ((void(*)(A,int))(b+0x2e5c68))(node,2);
 set_margin4(node,x,y,0.f,0.f,b);set_size(node,w,h,b);
}
static void place_era_chrome(A f,A b){
 float lw,lh,il,it,ir,ib,d,L,T,W,H,sc;
 A back,all,load,func,bg,op;
 if(!f)return;
 canvas_size(b,&lw,&lh);
 read_insets(b,&il,&it,&ir,&ib);
 d=canvas_density(b);
 if(d<0.01f)d=1.f;
 /* The era canvas is in submitted pixels, GameKernel's safe margins are
  * in design units. Convert to that same canvas before clamping. */
 il*=d;it*=d;ir*=d;ib*=d;
 /* A clearly broken right/bottom inset would shove buttons off-screen. */
 if(ir>lw*0.2f)ir=0.f;
 if(ib>lh*0.2f)ib=0.f;
 if(il>lw*0.2f)il=0.f;
 if(it>lh*0.2f)it=0.f;
 /* The final five-ratio reference contains the four corner controls with
  * the 1600x900 page, not with the full viewport. On 4:3 this leaves the
  * approved parchment above/below; on 20:9 it leaves parchment at the sides.
  * Use the same metrics as the card block, including the real safe area. */
 contain_metrics(lw,lh,il,it,ir,ib,1600.f,900.f,&L,&T,&W,&H,&sc);
 to_design(d,&L,&T,&W,&H,&sc);
 back=child(f,"btn_back",b);
 all=child(f,"kb2912_era_all",b);
 load=child(f,"btn_load",b);
 func=child(f,"btn_conquest_quick",b);
 bg=child(f,"kb2912_era_bg",b);
 op=child(f,"gbox_operation",b);
 if(bg){visible(bg,1,b);apply_cover(bg,2808.f,1456.f,b);}
 if(op){visible(op,0,b);set_size(op,0.f,0.f,b);}
 if(back){visible(back,1,b);era_chrome_box2932(back,L+18.f*sc,T+8.f*sc,100.f*sc,58.f*sc,b);}
 if(all){visible(all,1,b);era_chrome_box2932(all,L+W-256.f*sc,T+10.f*sc,240.f*sc,58.f*sc,b);}
 if(load){visible(load,1,b);era_chrome_box2932(load,L+345.f*sc,T+838.f*sc,230.f*sc,54.f*sc,b);}
 if(func){visible(func,1,b);era_chrome_box2932(func,L+1025.f*sc,T+838.f*sc,230.f*sc,54.f*sc,b);}
 era_chrome_box2932(child(f,"kb2912_era_all_lbl",b),0,0,240.f*sc,58.f*sc,b);
 era_chrome_box2932(child(f,"img_load",b),8.f*sc,9.f*sc,40.f*sc,40.f*sc,b);
 era_chrome_box2932(child(f,"kb2912_load_lbl",b),0,0,230.f*sc,54.f*sc,b);
 era_chrome_box2932(child(f,"kb2912_func_icon",b),8.f*sc,9.f*sc,40.f*sc,40.f*sc,b);
 era_chrome_box2932(child(f,"kb2912_func_lbl",b),0,0,230.f*sc,54.f*sc,b);
 visible(child(f,"img_load",b),0,b);
 visible(child(f,"kb2912_func_icon",b),0,b);
 /* The menu opens directly above its trigger, inside the same safe canvas. */
 A drawer=child(f,"conquest_side_panel",b);
 if(drawer){
  era_chrome_box2932(drawer,L+815.f*sc,T+540.f*sc,440.f*sc,288.f*sc,b);
  era_chrome_box2932(child(drawer,"drawer_title2935",b),28.f*sc,16.f*sc,296.f*sc,42.f*sc,b);
  era_chrome_box2932(child(drawer,"btn_conquest_side_close",b),368.f*sc,16.f*sc,52.f*sc,42.f*sc,b);
  static const char *const names[]={"btn_generals","btn_equipments","btn_achievement","btn_pass"};
  for(U i=0;i<4;i++)era_chrome_box2932(child(drawer,names[i],b),(28.f+(i%2)*200.f)*sc,(80.f+(i/2)*92.f)*sc,184.f*sc,76.f*sc,b);
 }
 visible(child(f,"img_flag",b),0,b);
 visible(child(f,"load_lbl_round",b),0,b);
}
static void hide_kb_era(A f,A b){
 visible(child(f,"kb2912_era_bg",b),0,b);
 visible(child(f,"kb2912_era_block",b),0,b);
 visible(child(f,"kb2912_era_all",b),0,b);
 visible(child(f,"btn_load",b),0,b);
 visible(child(f,"btn_conquest_quick",b),0,b);
 popup_hit(child(f,"kb2912_quick_popup",b),0,f,b);
 stash_official_conquest(f,0,b);
 stock_era_layer(f,1,b);
 /* Official 18/27 fallback uses tmp_body; put it back. */
 visible(child(f,"tmp_body",b),1,b);
}
static void show_kb_era(A f,A b){
 visible(child(f,"kb2912_era_bg",b),1,b);
 visible(child(f,"kb2912_era_block",b),1,b);
 visible(child(f,"kb2912_era_all",b),1,b);
 stock_era_layer(f,0,b);
 stash_official_conquest(f,1,b);
 /* tmp_body is a full-stretch official layer after conquest166_crop in
  * z-order, so it sat on top of the era block / cards / enter / arrows and
  * ate their hits. Preview5 "all buttons dead" on the composition (the
  * later form-level 读档/功能 still sat above tmp_body). Hide it while the
  * KB era page is up. */
 visible(child(f,"tmp_body",b),0,b);
 visible(child(f,"tmp_title",b),0,b);
 bind_era_chrome(f,b);
 place_era_chrome(f,b);
 apply_era_contain(child(f,"kb2912_era_block",b),b);
}

#include "kb2912_era_anim.inc"

/* Equate to clicking the stock era card's btn_enter (hooked entry 0x2b275c). */
static U rpt_cells(A r){
 A p=ptr(r,0x1d0),e=ptr(r,0x1d8),cap=ptr(r,0x1e0);
 return e>=p&&cap>=e&&(e-p)%8==0&&(e-p)/8<=512?(U)((e-p)/8):0;
}
static A rpt_cell(A r,U i){return i<rpt_cells(r)?((A*)ptr(r,0x1d0))[i]:0;}
static void era_enter(A k,A ev,A scene){
 (void)k;(void)ev;A b=ui_base50();Kb2912*s=st(b);
 era_finish(scene,b);
 U id=s->selected_era;if(!id)return;
 const KbEra *e=era_by_id(s,id);if(!e||era_fallback(e))return;
 A kernel=ptr(scene,8);A f=ptr(scene,0x60);A rpt=ptr(scene,0x298);if(!rpt)rpt=child(f,"rpt_conquest",b);
 U count=rpt_cells(rpt),index=count,i;
 A button=0;
 for(i=0;i<count;i++){
  A c=rpt_cell(rpt,i);A enter=child(c,"btn_enter",b);A d=ptr(enter,0x1a0);
  if(d&&word(d,0)==id){index=i;button=enter;break;}
 }
 /* Stash keeps the repeater built off-screen. If scene+0x298 was empty,
  * try the form's official repeater too (it used to live under a hidden
  * gbox_conquest and era_enter returned without starting the era). */
 if(!button){
  A rpt2=child(f,"rpt_conquest",b);
  if(rpt2&&rpt2!=rpt){
   count=rpt_cells(rpt2);rpt=rpt2;index=count;
   for(i=0;i<count;i++){
    A c=rpt_cell(rpt,i);A enter=child(c,"btn_enter",b);A d=ptr(enter,0x1a0);
    if(d&&word(d,0)==id){index=i;button=enter;break;}
   }
  }
 }
 *(U*)(scene+0x280)=id;
 if(index<count&&word(scene,0x290)!=index)((void(*)(A,int))(b+0x2b3dc8))(scene,(int)index);
 if(kernel&&button){
  /* ChangeScene can bypass the browser virtual Close. Retain the selection,
   * but stop keeping pointers into the outgoing form before dispatch. */
  s->countryReturn08.keepOnClose=1;kb2912_era_close(scene,b);
  ((void(*)(A,A,A))(b+0x2b275c))(kernel,button,scene);
 }
}

static void quick_close_ui(A scene,A b){
 Kb2912 *s=st(b);s->quick_open=0;
 A f=ptr(scene,0x60);
 popup_hit(child(f,"kb2912_quick_popup",b),0,f,b);
}
static void quick_open_ui(A scene,A b){
 Kb2912 *s=st(b);A f=ptr(scene,0x60);
 if(!f||!s->ready)return;
 visible(child(f,"conquest_side_panel",b),0,b);
 s->quick_open=1;
 fill_quick_grid(f,s,b);
}
__attribute__((used)) void kb2912_quick_all(void *scene,unsigned long b){
 if(!scene)return;
 Kb2912 *s=st(b);
 if(s->quick_open)quick_close_ui((A)scene,b);
 else quick_open_ui((A)scene,b);
}
__attribute__((used)) int kb2912_quick_jump(unsigned conquest_id){
 A b=ui_base50();Kb2912 *s=st(b);
 int n=kb2912_select_era(conquest_id);
 if(n<0)return n;
 U ids[32];U c=playable_ids(s,ids,32),i;
 s->selected_slot=0;
 for(i=0;i<c;i++)if(ids[i]==conquest_id){s->selected_slot=i;break;}
 s->quick_open=0;
 return n;
}
static void quick_toggle(A k,A ev,A scene){(void)k;(void)ev;A b=ui_base50();kb2912_quick_all((void*)scene,b);}
static void quick_close(A k,A ev,A scene){(void)k;(void)ev;A b=ui_base50();quick_close_ui(scene,b);}
static void quick_pick(A scene,U i){
 A b=ui_base50();Kb2912 *s=st(b);
 U ids[32];U n=playable_ids(s,ids,32);
 if(i>=n)return;
 quick_close_ui(scene,b);
 era_go(scene,i,b);
}
#define QPICK(I) static void quick_pick##I(A k,A e,A s){(void)k;(void)e;quick_pick(s,I);}
QPICK(0) QPICK(1) QPICK(2) QPICK(3) QPICK(4) QPICK(5) QPICK(6) QPICK(7)
QPICK(8) QPICK(9) QPICK(10) QPICK(11) QPICK(12) QPICK(13) QPICK(14)
QPICK(15) QPICK(16) QPICK(17) QPICK(18) QPICK(19) QPICK(20) QPICK(21)
QPICK(22) QPICK(23) QPICK(24) QPICK(25) QPICK(26) QPICK(27) QPICK(28)
#undef QPICK

/* Walk the scene action-0 hash (0x1e5ba0) and invoke a pre-bound stock id. */
static const char *sso_str(A node,U *len){
 if(!node)return 0;
 unsigned char flags=*(unsigned char*)(node+0x10);
 if(flags&1){if(len)*len=(U)word(node,0x18);return (const char*)ptr(node,0x20);}
 if(len)*len=(U)(flags>>1);
 return (const char*)(node+0x11);
}
static int same_id(A node,const char *id){
 U n=0;const char *s=sso_str(node,&n);U i=0;
 if(!s||!id)return 0;
 while(i<n&&id[i]&&s[i]==id[i])i++;
 return i==n&&id[i]==0;
}
static void (*bound_cb(A scene,const char *id))(A,A,A){
 A buckets=ptr(scene,0x70);A count=ptr(scene,0x78);
 if(!buckets||!count||count>4096)return 0;
 U i;
 for(i=0;i<(U)count;i++){
  A node=ptr(buckets,i*8);
  while(node){
   if(same_id(node,id))return (void(*)(A,A,A))ptr(node,0x28);
   node=ptr(node,0);
  }
 }
 return 0;
}
static void fire_stock(A scene,const char *id,A k,A ev,A b){
 void (*cb)(A,A,A)=bound_cb(scene,id);
 A btn=child(ptr(scene,0x60),id,b);
 if(cb)cb(k?k:ptr(scene,8),ev?ev:btn,scene);
}
static void cty_finish_transition(A scene,A b);
static void picker_forget(Kb2912 *s);
#include "kb2915_save_browser.inc"
static void cty_achievement(A k,A ev,A scene){
 (void)ev;A b=ui_base50();if(national_rewards_ui_modal2918(scene,b))return;
 cty_finish_transition(scene,b);
 if(!national_rewards_ui_open2918(scene,b))fire_stock(scene,"btn_achievement",k,0,b);
}
void kb2912_reward_stock2918(A scene,A b){cty_finish_transition(scene,b);fire_stock(scene,"btn_achievement",ptr(scene,8),0,b);}
static void cty_load(A k,A ev,A scene){
 if(national_rewards_ui_modal2918(scene,ui_base50()))return;
 kb2915_load_current(k,ev,scene);
}
static void era_back_wrap(A k,A ev,A scene){
 A b=ui_base50();Kb2912 *s=st(b);
 if(kb2915_save_back(scene,k?k:ptr(scene,8),b))return;
 new_country_flow08(s);
 /* Restore menu music before stock back (theme off used to only clear the flag,
  * leaving 7/19.mp3 playing and swallowing begin.mp3 / player / Senate). */
 music_kb_theme155(ptr(scene,8),0);
 if(s->stock_back_off)
  ((void(*)(A,A,A))(b+s->stock_back_off))(k,ev,scene);
 else{
  void (*cb)(A,A,A)=bound_cb(scene,"btn_back");
  if(cb&&cb!=era_back_wrap)cb(k,ev,scene);
 }
}


__attribute__((used)) void kb2912_on_atlas_open(void *scene0,unsigned long b){
 A scene=(A)scene0,f=ptr(scene,0x60);
 if(!f||!child(f,"kb2912_era_block",b))return;
 Kb2912 *s=st(b);
 if(!s->ready)kb2912_load_file(0);
 if(!s->ready){hide_kb_era(f,b);return;}
 s->era_form=f;
 U ids[32];U n=playable_ids(s,ids,32);U i,want=word(scene,0x280);
 /* First open starts at the first playable era (AD 452), even if stock
  * startup left a later id in 0x280. Returning from the country page keeps
  * the player's selected era for the rest of this process. */
 if(!s->atlas_seen){
  s->atlas_seen=1;
  want=n?ids[0]:0;
 }
 if(!want&&n)want=ids[0];
 s->selected_slot=0;
 for(i=0;i<n;i++)if(ids[i]==want){s->selected_slot=i;break;}
 bind(scene,"kb2912_era_prev",era_prev,b);
 bind(scene,"kb2912_era_next",era_next,b);
 bind(scene,"kb2912_era_enter",era_enter,b);
 bind(scene,"kb2912_era_card_0",era_card0,b);
 bind(scene,"kb2912_era_card_1",era_card1,b);
 bind(scene,"kb2912_era_card_2",era_card2,b);
 bind(scene,"kb2912_era_card_3",era_card3,b);
 bind(scene,"kb2912_era_card_4",era_card4,b);
 bind(scene,"kb2912_era_card_5",era_card5,b);
 bind(scene,"kb2912_era_card_6",era_card6,b);
 bind(scene,"kb2912_era_all",quick_toggle,b);
 bind(scene,"kb2912_quick_close",quick_close,b);
 bind(scene,"kb2912_quick_close_bg",quick_close,b);
#define BINDQ(I) bind(scene,"kb2912_quick_cell_" #I,quick_pick##I,b)
 BINDQ(0);BINDQ(1);BINDQ(2);BINDQ(3);BINDQ(4);BINDQ(5);BINDQ(6);BINDQ(7);
 BINDQ(8);BINDQ(9);BINDQ(10);BINDQ(11);BINDQ(12);BINDQ(13);BINDQ(14);
 BINDQ(15);BINDQ(16);BINDQ(17);BINDQ(18);BINDQ(19);BINDQ(20);BINDQ(21);
 BINDQ(22);BINDQ(23);BINDQ(24);BINDQ(25);BINDQ(26);BINDQ(27);BINDQ(28);
#undef BINDQ
 {
  void (*back)(A,A,A)=bound_cb(scene,"btn_back");
  if(back&&back!=era_back_wrap){
   A off=(A)back-b;
   if(off&&off<0x80000000ul)s->stock_back_off=(U)off;
  }
  if(s->stock_back_off)bind(scene,"btn_back",era_back_wrap,b);
 }
 s->quick_open=0;
 fill_era_page(scene,b);
 kb2915_save_bind(scene,b,0);
 music_kb_theme155(ptr(scene,8),1);
}

/* ---------------- country page ---------------- */
#include "kb2912_capital_names.h"
static int picker_fit(A form,A b);
static int cty_traits_fit(Kb2912*s,A b,int reset_scroll);
#include "kb2912_country_anim.inc"
#include "kb2912_traits_fit.inc"
static U row_index_of(Kb2912 *s,const KbEra *e,const KbCountry *row){
 if(!e||!row)return 0;
 return (U)(((A)row-(s->manifest+s->country_off))/40);
}
static U cty_grid_row(Kb2912 *s,U slot){
 return s->grid_era==s->selected_era&&slot<s->grid_count?s->grid_rows[slot]:slot;
}
static U cty_grid_slot(Kb2912 *s,U row){
 return s->grid_era==s->selected_era&&row<s->grid_count?s->grid_slots[row]:row;
}
static void cty_grid_build(Kb2912 *s,const KbEra *e,const KbCountry *cs,U n){
 s->grid_era=0;s->grid_count=0;
 if(!cs||n>512u)return;
 U out=0;
 /* Put the era's existing ranked recommendations on the first flag page.
  * Every other row retains its relative order, including disabled rows. */
 for(U rank=1;rank<=7;rank++)for(U i=0;i<n;i++)
  if(!(cs[i].flags&START_BLOCKED)&&((cs[i].flags>>10)&7u)==rank)
   s->grid_rows[out++]=(unsigned short)i;
 for(U i=0;i<n;i++)if((cs[i].flags&START_BLOCKED)||!((cs[i].flags>>10)&7u))
  s->grid_rows[out++]=(unsigned short)i;
 if(out!=n)return;
 for(U i=0;i<n;i++)s->grid_slots[s->grid_rows[i]]=(unsigned short)i;
 s->grid_era=e->conquest_id;s->grid_count=n;
}
static const KbCountry *current_row(Kb2912 *s,U *index_out){
 const KbEra *e=era_by_id(s,s->selected_era);
 U n=0;const KbCountry *cs=countries(s,e,&n);
 if(!cs||!n)return 0;
 U idx=cty_grid_row(s,s->page*PER_PAGE+s->selected_cell);
 if(idx>=n)idx=0;
 if(index_out)*index_out=idx;
 return cs+idx;
}
/* Reward selection belongs to the visible country page, never an old pointer
 * or the one-based live country entity id. */
int kb2912_reward_context2918(A scene,unsigned *era,unsigned *country){
 A b=ui_base50();Kb2912*s=st(b);KbCountryAnim2912*a=&s->cty_anim;
 if(!scene||!s->ready||a->scene!=scene||a->form!=ptr(scene,0x60)||s->cty_form!=a->form||!is_on(a->page)||word(scene,0x294)!=s->selected_era)return 0;
 const KbCountry*r=current_row(s,0);if(!r||(r->flags&(START_BLOCKED|NO_TERRITORY|NOT_IN_BTL)))return 0;
 if(era)*era=r->conquest_id;if(country)*country=r->country_id;return 1;
}
void kb2912_reward_label2918(A scene,char*out,unsigned cap){
 unsigned era,country;if(!out||!cap)return;out[0]=0;
 if(!kb2912_reward_context2918(scene,&era,&country))return;
 A b=ui_base50();char key[48];keynum(key,sizeof(key),"conquest_",era);unsigned n=append(out,0,cap,dict_ok(b,key));
 n=append(out,n,cap," · ");keynum(key,sizeof(key),"country_",country);append(out,n,cap,frontier_menu_name2926(era,country,key,b));
}

static void choose_default_cell(Kb2912 *s,const KbEra *e,U remembered){
 U n=0;const KbCountry *cs=countries(s,e,&n);
 U candidates[3],choices=0,mem=n,first=n,i;
 cty_grid_build(s,e,cs,n);
 for(i=0;i<n;i++){
  if(remembered&&cs[i].country_id==remembered&&mem==n)mem=i;
  if(!(cs[i].flags&START_BLOCKED)&&first==n)first=i;
 }
 /* Local UI randomness never consumes the game's battle RNG. Use the
  * three highest-ranked playable protagonists, not arbitrary small states. */
 for(U rank=1;rank<=7&&choices<3;rank++)for(i=0;i<n&&choices<3;i++)
  if(!(cs[i].flags&START_BLOCKED)&&((cs[i].flags>>10)&7u)==rank)candidates[choices++]=i;
 U rng=s->default_rng;
 if(!rng)rng=(U)cty_now_ms(ui_base50())^(e->conquest_id*0x9e3779b9u)^0x2915b731u;
 if(!rng)rng=0x6d2b79f5u;
 rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;s->default_rng=rng;
 U row=mem<n?mem:choices?candidates[rng%choices]:first<n?first:0;
 U idx=cty_grid_slot(s,row);
 s->page=n?idx/PER_PAGE:0;
 s->selected_cell=n?idx%PER_PAGE:0;
}
static void flag_path(char *dst,U cap,const KbCountry *row){
 if(row->country_id==658u||row->country_id==680u){
  path_id(dst,cap,"image/crownless/kb2912/ui/kb_flag_",row->country_id,".webp",0);return;
 }
 if(row->flags&FLAG_MISSING){append(dst,0,cap,"bg_flag.png");return;}
 if(row->flags&FLAG_TACTICAL){path_id(dst,cap,"tacticalmap/flag_",row->country_id,".png",0);return;}
 path_id(dst,cap,"flag_",row->country_id,".png",0);
}
#include "technology2928.h"
extern const char *technology_category_icon2932(unsigned id);
static int picker_actor2928(const Kb2912 *state,const KbCountry *row);
static void fill_traits(A f,Kb2912 *s,const KbCountry *row,U idx,int previous,A b){
 const KbTrait *t=trait_at(s,era_by_id(s,s->selected_era)->country_first+idx);
 int en=*(const unsigned char*)(b+JL_PLATE_LANG110)==2;
 const char *adv=t?picker_trait_words2928(s,t->advantage,en):0;
 const char *wk=t?picker_trait_words2928(s,t->weakness,en):0;
 const char *ul=t?picker_trait_words2928(s,t->units_line,en):0;
 TechnologyPreview2928 preview;
 int has_tree=technology_preview2928(row->conquest_id,picker_actor2928(s,row),row->country_id,&preview,b);
 char summary[768];summary[0]=0;
 if(has_tree){
  U pos=append(summary,0,sizeof(summary),en?preview.titleEn:preview.titleZh);
  pos=append(summary,pos,sizeof(summary)," · ");
  pos=append(summary,pos,sizeof(summary),en?preview.leftEn:preview.leftZh);
  pos=append(summary,pos,sizeof(summary)," / ");
  append(summary,pos,sizeof(summary),en?preview.rightEn:preview.rightZh);
 }else append(summary,0,sizeof(summary),en?"No research tree for this scenario.":"本剧本未配置该势力的国家科技。");
 const char *tl=summary;
 text_raw(cty_node(f,"kb2912_cty_tech_lbl",previous,b),en?"National research":"国家科技",b);
 text_raw(cty_node(f,"kb2912_cty_unit_lbl",previous,b),en?"Signature units":"特色兵种",b);
 text_raw(cty_node(f,"kb2912_cty_adv_key",previous,b),en?"Strength":"优势",b);
 text_raw(cty_node(f,"kb2912_cty_weak_key",previous,b),en?"Weakness":"短板",b);
 text_raw(cty_node(f,"kb2912_cty_adv",previous,b),adv?adv:"",b);
 text_raw(cty_node(f,"kb2912_cty_weak",previous,b),wk?wk:"",b);
 text_raw(cty_node(f,"kb2912_cty_unit_line",previous,b),ul?ul:"",b);
 text_raw(cty_node(f,"kb2912_cty_tech_line",previous,b),tl,b);
 /* kb2912_cty_unit_lbl / tech_lbl are 40px vertical headers (特色兵种 / 特色科技). */
 unsigned char nu=t?t->n_units:0,nt=has_tree?4:0,i;
 for(i=0;i<4;i++){
  char nid[48],path[96];U at;
  at=append(nid,0,sizeof(nid),"kb2912_cty_unit_icon_");number(nid,at,sizeof(nid),i);
  A icon=cty_node(f,nid,previous,b);
  at=append(nid,0,sizeof(nid),"kb2912_cty_unit_name_");number(nid,at,sizeof(nid),i);
  A name=cty_node(f,nid,previous,b);
  if(i<nu){
   visible(icon,1,b);visible(name,1,b);
   const char *nm=picker_trait_words2928(s,t->units[i].name,en);
   text_raw(name,nm?nm:"",b);
   const char *ic=mstr(s,t->units[i].icon);
   if(ic&&*ic)cty_sprite(icon,ic,b);
   else {path_id(path,sizeof(path),"unit_icon_",t->units[i].army_pic,".png",0);cty_sprite(icon,path,b);}
  }else{visible(icon,0,b);visible(name,0,b);text_raw(name,"",b);}
  at=append(nid,0,sizeof(nid),"kb2912_cty_tech_icon_");number(nid,at,sizeof(nid),i);
  icon=cty_node(f,nid,previous,b);
  at=append(nid,0,sizeof(nid),"kb2912_cty_tech_name_");number(nid,at,sizeof(nid),i);
  name=cty_node(f,nid,previous,b);
  if(i<nt){
   visible(icon,1,b);visible(name,1,b);
   at=append(nid,0,sizeof(nid),"kb2912_cty_tech_level_");number(nid,at,sizeof(nid),i);
   /* Two actual opening options, then the two end-of-tree options.
    * Side and tier follow the same tier-major ten nodes as the battle. */
   U id=preview.techIds[i<2?i:i+6];
   /* Reuse the real row's verified effect-category emblem. The displayed
    * name and tier still come from that exact preview ID. */
   cty_sprite(icon,technology_category_icon2932(id),b);
   number(path,0,sizeof(path),i<2?1u:5u);
   text_raw(cty_node(f,nid,previous,b),path,b);
   keynum(path,sizeof(path),"country_tech_name_",id);
   const char *nm=dict_ok(b,path);
   text_raw(name,nm?nm:"",b);
  }else{visible(icon,0,b);visible(name,0,b);text_raw(name,"",b);}
 }
}

static void show_kb_cty(A f,A b){
 visible(child(f,"tmp_body",b),0,b);
 /* TmpForm appends its title above the page; its stock Back must not cover
  * the first flag row. The page retains its own kb2912_cty_back action. */
 visible(child(f,"tmp_title",b),0,b);
 visible(child(f,"country147_overlay",b),0,b);
 visible(child(f,"kb2915_country_surface",b),1,b);
 visible(child(f,"kb2912_cty_page",b),1,b);
 visible(child(f,"kb2912_cty_dim",b),1,b);
 visible(child(f,"kb2912_cty_bg",b),1,b);
}
static void hide_kb_cty(A f,A b){
 Kb2912*s=st(b);cty_cancel(s);
 if(s->picker.form==f){
  visible(s->picker.map_root,0,b);visible(s->picker.list_root,0,b);visible(s->picker.faction_root,0,b);
  picker_forget(s);
 }
 visible(child(f,"kb2912_cty_page",b),0,b);
 visible(child(f,"kb2915_country_surface",b),0,b);
 visible(child(f,"tmp_body",b),1,b);
 visible(child(f,"tmp_title",b),1,b);
}

static void fmt_produce_chip(char *dst, U cap, const char *lab, unsigned q){
 int pct; U at;
 if(!dst||!cap)return;
 pct=((int)q-(int)F5_Q_ONE)/10;
 /* The approved compact chip uses its dedicated small font and keeps the
  * resource name alongside the percentage, matching the Option-A reference. */
 dst[0]=0;at=append(dst,0,cap,lab?lab:"");
 if(pct>=0)at=append(dst,at,cap,"+");
 else{at=append(dst,at,cap,"-");pct=-pct;}
 at=number(dst,at,cap,(U)pct);
 append(dst,at,cap,"%");
}

#include "picker_victory2928.inc"

#include "country_dossiers2925.h"

/* Both the original/current page and its animated predecessor use this lookup.
 * An installed translation always wins, including translations of added rows. */
__attribute__((noinline)) const char *kb2912_country_description2925(const KbCountry *row,int custom,A b){
 char key[64];
 const char *desc=0;
 if(custom){keynum(key,sizeof(key),"kb_cty_desc_",row->row_id);desc=dict_ok(b,key);}
 if(!desc){keynum(key,sizeof(key),"country_desc_",row->row_id);desc=dict_ok(b,key);}
 if(desc||row->row_id<40001u||row->row_id>40021u)return desc;
 const unsigned short *entry=dossier_entries2925[row->row_id-40001u];
 if(entry[0]!=row->conquest_id||entry[1]!=row->country_id)return 0;
 unsigned language=*(const unsigned char*)(b+JL_PLATE_LANG110);
 return dossier_text2925+entry[language==1u?2:3];
}

static void fill_country_details(A f,Kb2912 *s,const KbCountry *row,U idx,int previous,A b){
 const KbEra *e=era_by_id(s,s->selected_era);char key[64],buf[256],path[256];
 keynum(key,sizeof(key),"country_",row->country_id);
 const char *cnm=frontier_menu_name2926(row->conquest_id,row->country_id,key,b);
 text_raw(cty_node(f,"kb2912_cty_name",previous,b),cnm?cnm:"",b);
 /* ① kb_cty_desc_<row> only when tflags.bit0 (AD 1187 1016/1092/1002);
  * ② otherwise country_desc_<row>. dict() echoes the key when missing — never show that. */
 {
  const KbTrait *t=trait_at(s,e->country_first+idx);
  const char *desc=kb2912_country_description2925(row,t&&(t->tflags&1u),b);
  text_raw(cty_node(f,"kb2912_cty_desc",previous,b),desc?desc:"",b);
  {A scroll=cty_node(f,"kb2912_cty_desc_scroll",previous,b);if(scroll){
   float delta[2]={*(float*)(scroll+0x238),*(float*)(scroll+0x23c)};
   ((void(*)(A,const float*,int))(b+0x2ee1e0))(scroll,delta,1);
  }}
  visible(cty_node(f,"kb2912_cty_desc",previous,b),desc?1:0,b);
  visible(cty_node(f,"kb2912_cty_desc_scroll",previous,b),desc?1:0,b);
 }
 {
  const KbMeta *m=meta_at(s,e->country_first+idx);
  const char *leader=m?meta_str(s,m->leader_off):0;
  if(!leader||!*leader)leader=*(const unsigned char*)(b+JL_PLATE_LANG110)==2?"Local commander":"当地统帅";
  if(m&&m->leader_id&&*(const unsigned char*)(b+JL_PLATE_LANG110)==2){
   keynum(key,sizeof(key),"rg_general_name_",m->leader_id);
   const char *english=nameplate_resolved_name110(key,b);
   if(english&&*english&&!era_raw_name_code(english))leader=english;
  }
  int has_leader=leader&&*leader;
  visible(cty_node(f,"kb2912_cty_leader_key",previous,b),has_leader?1:0,b);
  visible(cty_node(f,"kb2912_cty_leader",previous,b),has_leader?1:0,b);
  text_raw(cty_node(f,"kb2912_cty_leader",previous,b),has_leader?leader:"",b);
  if(!previous){
   /* Printed names on light parchment use the same dark ink, including
    * names with a legacy whole-name [#RRGGBB#...] colour. */
   char plain[256];const char *name=has_leader?leader:"";
   if(name[0]=='['&&name[1]=='#'){
    U end=0;while(name[end]&&end<sizeof(plain)-1)end++;
    if(end>10&&name[8]=='#'&&name[end-1]==']'){
     U j=0;for(;j<end-10;j++)plain[j]=name[9+j];plain[j]=0;name=plain;
    }
   }
   text_raw(child(f,"kb2912_cty_leader_name",b),name,b);
  }
  fill_stars(buf,sizeof(buf),row->star);
  text_raw(cty_node(f,"kb2912_cty_star",previous,b),buf,b);
  if(row->difficulty>=1&&row->difficulty<=6){
   keynum(key,sizeof(key),"conquest_difficult_",row->difficulty);
   text_key(cty_node(f,"kb2912_cty_diff",previous,b),key,b);
  }else text_raw(cty_node(f,"kb2912_cty_diff",previous,b),"",b);
  if(m&&m->n_enemy)compose_enemies(buf,sizeof(buf),m->enemy,m->n_enemy,b);
  else append(buf,0,sizeof(buf),"无");
  text_raw(cty_node(f,"kb2912_cty_enemy",previous,b),buf,b);
  flag_path(path,sizeof(path),row);
  cty_sprite(cty_node(f,"kb2912_cty_badge",previous,b),path,b);
  {
   A port=cty_node(f,"kb2912_cty_portrait",previous,b);
   const char *photo=m?meta_str(s,m->photo_off):0;
   cty_photo(port,photo,path,b);
  }
 }
 keynum(key,sizeof(key),"kb_recommend_",row->row_id);
 const char *pick=dict_ok(b,key);
 if(!pick){keynum(key,sizeof(key),"kb_interesting_",row->row_id);pick=dict_ok(b,key);}
 text_raw(cty_node(f,"kb2912_cty_pick_line",previous,b),pick?pick:"",b);
 visible(cty_node(f,"kb2912_cty_pick_line",previous,b),pick&&*pick,b);
 visible(cty_node(f,"kb2912_cty_pick_head",previous,b),pick&&*pick,b);
 fill_traits(f,s,row,idx,previous,b);
 fill_ops(f,row,previous,b);
}

static void fill_country(A scene,A b){
 Kb2912 *s=st(b);A f=ptr(scene,0x60);if(!f||!s->ready)return;
 A page=child(f,"kb2912_cty_page",b);if(!page)return;
 const KbEra *e=era_by_id(s,s->selected_era);
 if(!e||era_fallback(e)){hide_kb_cty(f,b);return;}
 show_kb_cty(f,b);
 s->cty_form=f;cty_cache(s,scene,f,b);
 char path[96],title[96],key[48],buf[160];
 path_id(path,sizeof(path),"image/crownless/kb2912/bg/kb_bg_",s->selected_era,".webp",1);
 set_tex(child(f,"kb2912_cty_bg",b),path,b);
 visible(child(f,"kb2912_cty_bg",b),1,b);
 apply_cover(child(f,"kb2912_cty_bg",b),1920.f,1080.f,b);
 bind_cty_chrome(f,b);
 apply_contain(child(f,"kb2912_cty_block",b),1176.f,662.f,b);
 sync_chest_dot(f,b);
 U n=0;const KbCountry *cs=countries(s,e,&n);
 U pages=n?(n+PER_PAGE-1)/PER_PAGE:1;
 if(s->page>=pages)s->page=pages-1;
 keynum(key,sizeof(key),"conquest_",s->selected_era);
 const char *lab=dict(b,key);
 U at=append(title,0,sizeof(title),lab?lab:"");
 at=append(title,at,sizeof(title)," · 可玩国家 ");
 number(title,at,sizeof(title),n);
 text_raw(child(f,"kb2912_cty_title",b),title,b);
 at=number(buf,0,sizeof(buf),s->page+1);at=append(buf,at,sizeof(buf)," / ");number(buf,at,sizeof(buf),pages);
 text_raw(child(f,"kb2912_cty_pageno",b),buf,b);
 visible(child(f,"kb2912_cty_prev",b),pages>1,b);
 visible(child(f,"kb2912_cty_next",b),pages>1,b);
 U i;
 for(i=0;i<PER_PAGE;i++){
  char cid[48];U k;U idx=cty_grid_row(s,s->page*PER_PAGE+i);
  k=append(cid,0,sizeof(cid),"kb2912_cell_");number(cid,k,sizeof(cid),i);
  A cell=child(f,cid,b);
  s->cty_anim.flag_cells[i]=cell;s->cty_anim.flag_factors[i]=1.f;
  k=append(cid,0,sizeof(cid),"kb2912_cell_flag_");number(cid,k,sizeof(cid),i);
  A flag=child(f,cid,b);
  k=append(cid,0,sizeof(cid),"kb2912_cell_sel_");number(cid,k,sizeof(cid),i);
  A sel=child(f,cid,b);
  k=append(cid,0,sizeof(cid),"kb2912_cell_star_");number(cid,k,sizeof(cid),i);
  A star=child(f,cid,b);
  /* The flag tray is icon-only. Also clear/hide labels left by older XML
   * before handling empty cells, so page changes cannot revive stale names. */
  k=append(cid,0,sizeof(cid),"kb2912_cell_name_");number(cid,k,sizeof(cid),i);
  A label=child(f,cid,b);text_raw(label,"",b);visible(label,0,b);
  if(idx>=n){visible(cell,0,b);continue;}
  visible(cell,1,b);
  const KbCountry *row=cs+idx;
  flag_path(path,sizeof(path),row);
  cty_sprite(flag,path,b);
  visible(sel,i==s->selected_cell,b);
  visible(star,(row->flags&FLAG_PICK)!=0,b);
  int disabled=(row->flags&START_BLOCKED)!=0;
  s->cty_anim.flag_factors[i]=disabled?0.45f:1.f;
  set_alpha(cell,disabled?0.45f:1.f);
  set_alpha(flag,disabled?0.45f:1.f);
 }
 /* Keep any unused legacy callbacks hidden if the tray size changes again. */
 for(i=PER_PAGE;i<66u;i++){
  char cid[48];U k=append(cid,0,sizeof(cid),"kb2912_cell_");number(cid,k,sizeof(cid),i);
  visible(child(f,cid,b),0,b);s->cty_anim.flag_cells[i]=0;
 }
 U idx=0;const KbCountry *row=current_row(s,&idx);
 if(!row)return;
 KbCountryAnim2912 *a=&s->cty_anim;A now=cty_now_ms(b);
 int changed=a->initialized&&a->era==s->selected_era&&a->index!=idx;
 if(a->animating||a->entering)cty_step(s,now,b);
 if(changed&&a->index<n){
  fill_country_details(f,s,cs+a->index,a->index,1,b);
  a->from_x=a->x;a->from_y=a->y;a->from_zoom=a->zoom;
  a->start_ms=now;a->animating=1;
 }
 if(!a->initialized||a->era!=s->selected_era){
  a->map_w=(float)e->minimap_w;a->map_h=(float)e->minimap_h;
  a->view_w=(float)e->view_w;a->view_h=(float)e->view_h;
  path_id(path,sizeof(path),"image/crownless/kb2912/minimap/kb_mm_",s->selected_era,".webp",1);
  set_tex(a->map,path,b);
  a->animating=0;a->zoom=a->from_zoom=1.f;
  a->enter_ms=now;a->entering=1;a->page_alpha=0.f;cty_page_alpha(a,0.f,b);cty_layers(a,1.f,b);
 }
 flag_path(path,sizeof(path),row);
 cty_sprite(child(f,"kb2912_map_marker_flag",b),path,b);
 a->capital_x=(float)row->capital_x;a->capital_y=(float)row->capital_y;
 a->marker_hidden=(row->flags&MARKER_HIDDEN)!=0;
 a->to_x=a->marker_hidden?(float)row->crop_x+(float)row->crop_w*0.5f:a->capital_x;
 a->to_y=a->marker_hidden?(float)row->crop_y+(float)row->crop_h*0.5f:a->capital_y;
 if(a->animating){
  float zx=a->view_w/(cty_abs(a->to_x-a->from_x)+260.f);
  float zy=a->view_h/(cty_abs(a->to_y-a->from_y)+140.f);
  a->zoom_min=cty_clamp(zx<zy?zx:zy,0.26f,1.f);
 }else{a->x=a->from_x=a->to_x;a->y=a->from_y=a->to_y;}
 a->initialized=1;a->era=s->selected_era;a->index=idx;
 if(s->countryReturn08.era==row->conquest_id&&s->countryReturn08.kernel==ptr(scene,8)){
  s->countryReturn08.selectedRow=row->row_id;
  s->countryReturn08.actorPlus=s->picker.victory_row2928==row->row_id?s->picker.victory_actor_plus2928:0;
 }
 fill_country_details(f,s,row,idx,0,b);
 cty_traits_fit(s,b,1);
 {
  const char *capital_key=kb2912_capital_key(row->row_id);
  const char *capital_name=capital_key?dict_ok(b,capital_key):0;
  a->has_capname=capital_name&&*capital_name;
  text_raw(a->capname,capital_name?capital_name:"",b);
 }
 cty_dynamic_layout(s,b);cty_step(s,now,b);
 int can=!(row->flags&START_BLOCKED);
 s->start_enabled=can?1:0;
 A start=child(f,"kb2912_cty_start",b);
 a->start_factor=can?1.f:0.45f;
 visible(start,1,b);set_alpha(start,a->page_alpha*a->start_factor);
}

static void cty_prev(A k,A ev,A scene){(void)k;(void)ev;A b=ui_base50();Kb2912*s=st(b);if(s->picker.mode||national_rewards_ui_modal2918(scene,b))return;picker_default_actor2928(s);if(s->page)s->page--;s->selected_cell=0;fill_country(scene,b);}
static void cty_next(A k,A ev,A scene){(void)k;(void)ev;A b=ui_base50();Kb2912*s=st(b);if(s->picker.mode||national_rewards_ui_modal2918(scene,b))return;picker_default_actor2928(s);s->page++;s->selected_cell=0;fill_country(scene,b);}
static void cty_back(A k,A ev,A scene){
 (void)ev;A b=ui_base50(),kernel=k?k:ptr(scene,8);
 if(national_rewards_ui_back2918(scene,b))return;
 if(kb2915_save_back(scene,kernel,b))return;
 hide_kb_cty(ptr(scene,0x60),b);
 /* The independent country page returns to the era browser. Only the
  * explicit Map control exposes stock geographical selection. */
 ((int(*)(A,A))(b+0x2bdff0))(scene,kernel);
}
__attribute__((used)) int kb2912_country_back(A scene,A kernel,A b){
 Kb2912 *s=st(b);KbCountryAnim2912 *a=&s->cty_anim;
 if(national_rewards_ui_back2918(scene,b))return 1;
 if(kb2915_save_back(scene,kernel,b))return 1;
 if(!scene||a->scene!=scene||ptr(scene,8)!=kernel||!a->form||
    s->cty_form!=a->form||ptr(scene,0x60)!=a->form||!is_on(a->page))return 0;
 hide_kb_cty(a->form,b);
 ((int(*)(A,A))(b+0x2bdff0))(scene,kernel);return 1;
}
static void cty_start(A k,A ev,A scene){
 (void)k;(void)ev;A b=ui_base50();Kb2912*s=st(b);
 if(s->picker.mode||!s->start_enabled||national_rewards_ui_modal2918(scene,b))return;
 const KbCountry *row=current_row(s,0);if(!row||(row->flags&START_BLOCKED))return;
 int actor=picker_actor2928(s,row);
 new_country_flow08(s);picker_forget(s);
 cty_page_alpha(&s->cty_anim,1.f,b);cty_layers(&s->cty_anim,1.f,b);cty_cancel(s);
 Ui50 *u=(void*)(b+UI50_OFFSET);
 U seq=(u->country_request52+2u)&~1u;if(!seq)seq=2;
 u->country_request_epoch52=u->country_epoch52;
 u->country_request_mode52=word(scene,0x294);
 u->country_id52=row->country_id;
 music_kb_theme155(0,0);
 /* Skip form_conquestcountry / SceneConquestCountry; country_tick52
  * will call the stock btn_ok start entry 0x2be960 directly. */
 s->direct_start=1;
 country_arm_direct_start52();
 s->start_actor_plus2928=actor>=0&&actor<255?(U)actor+1u:0u;
 s->start_actor_seq2928=seq;s->start_actor_epoch2928=u->country_request_epoch52;
 __atomic_store_n(&u->country_request52,seq,__ATOMIC_RELEASE);
}
#define CELL_CB(I) static void cty_cell##I(A k,A e,A s){(void)k;(void)e;A b=ui_base50();if(st(b)->picker.mode||national_rewards_ui_modal2918(s,b))return;picker_default_actor2928(st(b));st(b)->selected_cell=I;fill_country(s,b);}
CELL_CB(0) CELL_CB(1) CELL_CB(2) CELL_CB(3) CELL_CB(4) CELL_CB(5) CELL_CB(6) CELL_CB(7)
CELL_CB(8) CELL_CB(9) CELL_CB(10) CELL_CB(11) CELL_CB(12) CELL_CB(13) CELL_CB(14) CELL_CB(15)
CELL_CB(16) CELL_CB(17) CELL_CB(18) CELL_CB(19) CELL_CB(20) CELL_CB(21) CELL_CB(22) CELL_CB(23)
CELL_CB(24) CELL_CB(25) CELL_CB(26) CELL_CB(27) CELL_CB(28) CELL_CB(29) CELL_CB(30) CELL_CB(31)
CELL_CB(32) CELL_CB(33) CELL_CB(34) CELL_CB(35) CELL_CB(36) CELL_CB(37) CELL_CB(38) CELL_CB(39)
CELL_CB(40) CELL_CB(41) CELL_CB(42) CELL_CB(43) CELL_CB(44) CELL_CB(45) CELL_CB(46) CELL_CB(47)
CELL_CB(48) CELL_CB(49) CELL_CB(50) CELL_CB(51) CELL_CB(52) CELL_CB(53) CELL_CB(54) CELL_CB(55)
CELL_CB(56) CELL_CB(57) CELL_CB(58) CELL_CB(59) CELL_CB(60) CELL_CB(61) CELL_CB(62) CELL_CB(63)
CELL_CB(64) CELL_CB(65)

#include "country_picker2913.inc"
#include "kb2916_diplomacy.inc"
#include "kb2917_challenge.inc"

__attribute__((used)) void kb2912_on_country_open(void *scene0,unsigned long b){
 A scene=(A)scene0,f=ptr(scene,0x60);
 national_rewards_ui_back2918(scene,b);
 if(!f||!child(f,"kb2912_cty_page",b))return;
 Kb2912 *s=st(b);
 U mode=word(scene,0x294);if(mode)s->selected_era=mode;
 if(!s->ready){hide_kb_cty(f,b);return;}
 const KbEra *e=era_by_id(s,s->selected_era);
 if(!e||era_fallback(e)){hide_kb_cty(f,b);return;}
 cty_cancel(s);s->cty_form=f;
 if(s->countryReturn08.kernel!=ptr(scene,8)||s->countryReturn08.era!=mode){
  new_country_flow08(s);s->countryReturn08.kernel=ptr(scene,8);s->countryReturn08.era=mode;
 }
 choose_default_cell(s,e,0);
 U n=0;const KbCountry *rows=countries(s,e,&n);
 for(U i=0;rows&&i<n&&s->countryReturn08.selectedRow;i++){
  if(rows[i].row_id!=s->countryReturn08.selectedRow)continue;
  U slot=cty_grid_slot(s,i);s->page=slot/PER_PAGE;s->selected_cell=slot%PER_PAGE;break;
 }
 s->picker.victory_row2928=s->countryReturn08.selectedRow;
 s->picker.victory_actor_plus2928=s->countryReturn08.actorPlus;
 bind(scene,"kb2912_cty_prev",cty_prev,b);
 bind(scene,"kb2912_cty_next",cty_next,b);
 bind(scene,"kb2912_cty_back",cty_back,b);
 bind(scene,"kb2912_cty_start",cty_start,b);
#define BIND_CELL(I) bind(scene,"kb2912_cell_" #I,cty_cell##I,b)
 BIND_CELL(0);BIND_CELL(1);BIND_CELL(2);BIND_CELL(3);BIND_CELL(4);BIND_CELL(5);BIND_CELL(6);BIND_CELL(7);
 BIND_CELL(8);BIND_CELL(9);BIND_CELL(10);BIND_CELL(11);BIND_CELL(12);BIND_CELL(13);BIND_CELL(14);BIND_CELL(15);
 BIND_CELL(16);BIND_CELL(17);BIND_CELL(18);BIND_CELL(19);BIND_CELL(20);BIND_CELL(21);BIND_CELL(22);BIND_CELL(23);
 BIND_CELL(24);BIND_CELL(25);BIND_CELL(26);BIND_CELL(27);BIND_CELL(28);BIND_CELL(29);BIND_CELL(30);BIND_CELL(31);
 BIND_CELL(32);BIND_CELL(33);BIND_CELL(34);BIND_CELL(35);BIND_CELL(36);BIND_CELL(37);BIND_CELL(38);BIND_CELL(39);
 BIND_CELL(40);BIND_CELL(41);BIND_CELL(42);BIND_CELL(43);BIND_CELL(44);BIND_CELL(45);BIND_CELL(46);BIND_CELL(47);
 BIND_CELL(48);BIND_CELL(49);BIND_CELL(50);BIND_CELL(51);BIND_CELL(52);BIND_CELL(53);BIND_CELL(54);BIND_CELL(55);
 BIND_CELL(56);BIND_CELL(57);BIND_CELL(58);BIND_CELL(59);BIND_CELL(60);BIND_CELL(61);BIND_CELL(62);BIND_CELL(63);
 BIND_CELL(64);BIND_CELL(65);
#undef BIND_CELL
 bind(scene,"kb2912_cty_achievement",cty_achievement,b);
 bind(scene,"kb2912_cty_load",cty_load,b);
 fill_country(scene,b);
 picker_bind(scene,b);
 diplomacy_bind2916(scene,b);
 challenge_bind2917(scene,b);
 kb2915_save_bind(scene,b,1);
 music_kb_theme155(ptr(scene,8),1);
}

__attribute__((used)) void kb2912_on_country_tick(void *scene0,unsigned long b){
 A scene=(A)scene0,f=scene?ptr(scene,0x60):0;
 national_rewards_ui_tick2918(scene,b);if(national_rewards_ui_modal2918(scene,b))return;
 if(f)sync_chest_dot(f,b);
 Kb2912 *s=st(b);KbCountryAnim2912 *a=&s->cty_anim;
 picker_tick(scene,b);
 if(f&&s->cty_form==f&&a->scene==scene&&a->form==f&&is_on(a->page)&&
    (a->animating||a->entering))cty_step(s,cty_now_ms(b),b);
}

/* Offline / pack queries. Production start logic uses START_BLOCKED (bit13|bit14). */
__attribute__((used)) unsigned kb2912_manifest_crc(void){
 A b=ui_base50();Kb2912*s=st(b);
 if(!s->ready||!s->manifest)return 0;
 return ((const KbHeader*)s->manifest)->crc32;
}
__attribute__((used)) int kb2912_era_is_fallback(unsigned conquest_id){
 A b=ui_base50();Kb2912*s=st(b);const KbEra*e=era_by_id(s,conquest_id);
 return era_fallback(e)?1:0;
}
static const KbCountry *find_country(Kb2912 *s,unsigned conquest_id,unsigned country_id){
 const KbEra *e=era_by_id(s,conquest_id);U n=0,i;const KbCountry *cs=countries(s,e,&n);
 if(!cs)return 0;
 for(i=0;i<n;i++)if(country_same2937(conquest_id,cs[i].country_id,country_id))return cs+i;
 return 0;
}
__attribute__((used)) unsigned kb2912_country_flags(unsigned conquest_id,unsigned country_id){
 A b=ui_base50();Kb2912*s=st(b);const KbCountry *row=find_country(s,conquest_id,country_id);
 return row?row->flags:0;
}
__attribute__((used)) int kb2912_start_allowed(unsigned conquest_id,unsigned country_id){
 A b=ui_base50();Kb2912*s=st(b);const KbCountry *row=find_country(s,conquest_id,country_id);
 if(!row||(row->flags&START_BLOCKED))return 0;
 return 1;
}
__attribute__((used)) unsigned kb2912_start_disabled_count(void){
 A b=ui_base50();Kb2912*s=st(b);U i,n=0;
 if(!s->ready)return 0;
 for(i=0;i<s->n_country;i++){
  const KbCountry *row=(const KbCountry*)(s->manifest+s->country_off+i*40);
  if(row->flags&START_BLOCKED)n++;
 }
 return n;
}
__attribute__((used)) int kb2912_select_era(unsigned conquest_id){
 A b=ui_base50();Kb2912*s=st(b);const KbEra *e=era_by_id(s,conquest_id);
 if(!e)return -1;
 if(era_fallback(e))return -2;
 s->selected_era=conquest_id;s->page=0;s->selected_cell=0;
 return (int)e->country_count;
}
__attribute__((used)) int kb2912_era_paths(unsigned conquest_id,char *bg,unsigned bg_cap,char *mm,unsigned mm_cap){
 A b=ui_base50();Kb2912*s=st(b);const KbEra *e=era_by_id(s,conquest_id);
 if(!e||era_fallback(e))return 0;
 if(bg&&bg_cap)path_id(bg,bg_cap,"image/crownless/kb2912/bg/kb_bg_",conquest_id,".webp",1);
 if(mm&&mm_cap)path_id(mm,mm_cap,"image/crownless/kb2912/minimap/kb_mm_",conquest_id,".webp",1);
 return 1;
}
__attribute__((used)) int kb2912_card_path(unsigned conquest_id,char *dst,unsigned cap){
 A b=ui_base50();Kb2912*s=st(b);const KbEra*e=era_by_id(s,conquest_id);
 if(!e||era_fallback(e)||!dst||!cap)return 0;
 path_id(dst,cap,"image/crownless/kb2912/card/kb_card_",conquest_id,".webp",1);
 return 1;
}
static const KbCountry *find_row_id(Kb2912 *s,unsigned row_id,U *index_out){
 U i;
 if(!s->ready||!s->manifest)return 0;
 for(i=0;i<s->n_country;i++){
  const KbCountry *row=(const KbCountry*)(s->manifest+s->country_off+i*40);
  if(row->row_id==row_id){if(index_out)*index_out=i;return row;}
 }
 return 0;
}
/* 1 = kb_cty_desc_<id> (tflags.bit0), 2 = country_desc_<id>, 0 = unknown row. Writes the primary key. */
__attribute__((used)) int kb2912_desc_primary_key(unsigned row_id,char *dst,unsigned cap){
 A b=ui_base50();Kb2912*s=st(b);U idx=0;
 const KbCountry *row=find_row_id(s,row_id,&idx);
 if(!row)return 0;
 const KbTrait *t=trait_at(s,idx);
 int use_kb=t&&(t->tflags&1u);
 if(dst&&cap){
  if(use_kb)keynum(dst,cap,"kb_cty_desc_",row_id);
  else keynum(dst,cap,"country_desc_",row_id);
 }
 return use_kb?1:2;
}
__attribute__((used)) int kb2912_country_meta(unsigned conquest_id,unsigned country_id,
 char *leader,unsigned lcap,char *photo,unsigned pcap,
 unsigned *star,unsigned *diff,unsigned *n_enemy){
 A b=ui_base50();Kb2912*s=st(b);
 const KbCountry *row=find_country(s,conquest_id,country_id);
 if(!row)return 0;
 U idx=(U)(((A)row-(s->manifest+s->country_off))/40);
 const KbMeta *m=meta_at(s,idx);
 if(leader&&lcap){
  const char *nm=m?meta_str(s,m->leader_off):0;
  append(leader,0,lcap,nm?nm:"");
 }
 if(photo&&pcap){
  const char *ph=m?meta_str(s,m->photo_off):0;
  append(photo,0,pcap,ph?ph:"");
 }
 if(star)*star=row->star;
 if(diff)*diff=row->difficulty;
 if(n_enemy)*n_enemy=m?m->n_enemy:0;
 return 1;
}

/* Contain the 1176x728 composition into the *safe* rectangle (logical
 * canvas minus display-cutout insets at k+0x70, same units as lw/lh).
 * Engine keeps lh from k+0x5c, typically 720, and lw=lh*pixel_w/pixel_h;
 * no letterbox. Corner-anchored form controls stay at the safe-area
 * corners. Generated boxes are left/top design coordinates inside the block. */
static float inset_ok(float n){return n>=0.f&&n<2048.f?n:0.f;}
static void read_insets(A b,float *il,float *it,float *ir,float *ib){
 A k=((A(*)(void))(b+0x1dcb3c))()&0x00fffffffffffffful;
 *il=*it=*ir=*ib=0.f;
 if(k){
  *il=inset_ok(*(float*)(k+0x70));
  *it=inset_ok(*(float*)(k+0x74));
  *ir=inset_ok(*(float*)(k+0x78));
  *ib=inset_ok(*(float*)(k+0x7c));
 }else{
  const float *p=(const float*)(b+0x94f888);
  *il=inset_ok(p[0]);*it=inset_ok(p[1]);*ir=inset_ok(p[2]);*ib=inset_ok(p[3]);
 }
}
static void contain_metrics(float lw,float lh,float il,float it,float ir,float ib,
                            float dw,float dh,float *x,float *y,float *bw,float *bh,float *sc_out){
 float uw=lw-il-ir,uh=lh-it-ib,sc;
 if(uw<1.f)uw=1.f;if(uh<1.f)uh=1.f;
 sc=uw/dw;if(uh/dh<sc)sc=uh/dh;
 if(sc>1.f)sc=1.f;if(sc<0.25f)sc=0.25f;
 *bw=dw*sc;*bh=dh*sc;
 *x=il+(uw-*bw)*0.5f;*y=it+(uh-*bh)*0.5f;
 if(sc_out)*sc_out=sc;
}
/* in[8]=lw,lh,il,it,ir,ib,dw,dh  out[5]=x,y,w,h,sc. Integer/pointer args only
 * so Unicorn tests can call it without a float ABI helper. */
__attribute__((used)) void kb2912_contain_rect(const float *in,float *out){
 float x,y,w,h,sc;
 if(!in||!out)return;
 contain_metrics(in[0],in[1],in[2],in[3],in[4],in[5],in[6],in[7],&x,&y,&w,&h,&sc);
 out[0]=x;out[1]=y;out[2]=w;out[3]=h;out[4]=sc;
}
static void contain_page(A block,float dw,float dh,A b,int era){
 float lw,lh,il,it,ir,ib,x,y,bw,bh,sc,d;
 if(!block||dw<=0.f||dh<=0.f)return;
 canvas_size(b,&lw,&lh);
 read_insets(b,&il,&it,&ir,&ib);
 d=canvas_density(b);
 if(era){il*=d;it*=d;ir*=d;ib*=d;}
 contain_metrics(lw,lh,il,it,ir,ib,dw,dh,&x,&y,&bw,&bh,&sc);
 to_design(d,&x,&y,&bw,&bh,&sc);
 set_size(block,bw,bh,b);
 set_margin4(block,x,y,0,0,b);
 /* Child scale table is filled in after the layout revise (preview6).
  * sc is design-unit scale (canvas scale / density) so 0x2e7e00 lands
  * in the same canvas units as contain_metrics. */
#include "kb2912_contain.inc"
 (void)sc;
}
static void apply_contain(A block,float dw,float dh,A b){contain_page(block,dw,dh,b,0);}
static void apply_era_contain(A block,A b){contain_page(block,1600.f,900.f,b,1);}
__attribute__((used)) void kb2912_apply_contain_block(unsigned long b,unsigned long block){
 apply_era_contain((A)block,(A)b);
}
__attribute__((used)) void kb2912_apply_cover_img(unsigned long b,unsigned long img,int aw,int ah){
 if(aw>0&&ah>0)apply_cover((A)img,(float)aw,(float)ah,(A)b);
}
__attribute__((used)) void kb2912_on_viewport(unsigned long b,float lw,float lh){
 Kb2912 *s=st(b);
 if(lw>=160.f&&lh>=240.f){s->view_w=lw;s->view_h=lh;}
 if(s->era_form){
  apply_cover(child(s->era_form,"kb2912_era_bg",b),2808.f,1456.f,b);
  apply_era_contain(child(s->era_form,"kb2912_era_block",b),b);
  place_era_chrome(s->era_form,b);
  if(s->era_scene&&ptr(s->era_scene,0x60)==s->era_form)era_finish(s->era_scene,b);
 }
 if(s->cty_form){
  apply_cover(child(s->cty_form,"kb2912_cty_bg",b),1920.f,1080.f,b);
  apply_contain(child(s->cty_form,"kb2912_cty_block",b),1176.f,662.f,b);
  if(s->cty_anim.form==s->cty_form)cty_dynamic_layout(s,b);
 }
 picker_layout(s,b,1);
 kb2915_save_fit(s,b);
 {
  A gui=((A(*)(void))(b+0x2e8ef4))()&0x00fffffffffffffful;
  A img=gui?child(gui,"img_background",b):0;
  apply_cover(img,1280.f,720.f,b);
 }
}

/* Kingdom/history drawer geometry after actual Measure/Arrange.
 * Preserve scene-owned widget IDs, parents, callback bindings and visibility.
 * Use screen-space trigger boxes, then convert to each measured parent.
 */
#pragma clang section text=".text147" rodata=".rodata147"
static const char *nav_text124(A p){
 p&=0x00fffffffffffffful;
 return *(unsigned char*)p&1?(const char*)(*(A*)(p+16)&0x00fffffffffffffful):(const char*)(p+1);
}
static int nav_eq124(const char*a,const char*b){if(!a)return 0;while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int nav_near124(float a,float b){return a-b<.04f&&b-a<.04f;}
static float nav_min124(float a,float b){return a<b?a:b;}
static float nav_max124(float a,float b){return a>b?a:b;}
static int nav_box124(A p,float x,float y,float w,float h,A b){
 if(!p)return 0;
 if(nav_near124(*(float*)(p+0x3c),w)&&nav_near124(*(float*)(p+0x40),h)&&
    nav_near124(*(float*)(p+0x5c),x)&&nav_near124(*(float*)(p+0x60),y)&&
    *(float*)(p+0x64)==0&&*(float*)(p+0x68)==0&&*(unsigned*)(p+0x54)==0&&*(unsigned*)(p+0x58)==2)return 0;
 era_chrome_box2932(p,x,y,w,h,b);return 1;
}
static int nav_world124(A p,float x,float y,float w,float h,A b){
 A parent=p?*(A*)(p+0x118):0;if(!parent)return 0;
 float pw=*(float*)(parent+0xb8),ph=*(float*)(parent+0xbc);
 float sx=pw>0?*(float*)(parent+0xc8)/pw:0,sy=ph>0?*(float*)(parent+0xcc)/ph:0;
 if(!(sx>.02f&&sy>.02f))return 0;
 return nav_box124(p,(x-*(float*)(parent+0xc0))/sx,(y-*(float*)(parent+0xc4))/sy,w/sx,h/sy,b);
}
int navigation_layout124(A form,A b){
 if(!form)return 0;
 int history=nav_eq124(nav_text124(form+0xd0),"form_history");
 int kingdom=nav_eq124(nav_text124(form+0xd0),"form_selectconquest");
 if(!history&&!kingdom)return 0;
 A panel=child(form,history?"history_side_panel":"conquest_side_panel",b);
 A trigger=child(form,history?"btn_history_side_toggle":"btn_conquest_quick",b);
 if(!panel||!trigger)return 0;
 A kernel=((A(*)(void))(b+0x1dcb3c))();if(!kernel)return 0;
 float density=canvas_density(b),vw=(float)*(int*)(kernel+0x58),vh=(float)*(int*)(kernel+0x5c);
 float il,it,ir,ib;read_insets(b,&il,&it,&ir,&ib);
 float left=il*density+8,top=it*density+8,right=vw-ir*density-8,bottom=vh-ib*density-8;
 float bodyW=*(float*)(form+0xb8),worldW=*(float*)(form+0xc8);
 float scale=bodyW>0?worldW/bodyW:density;
 if(!(scale>.05f&&scale<12))return 0;
 int changed=0;
 if(history){
  A header=child(form,"inner_title_frame",b);
  float y=top+66*scale;
  if(header&&*(float*)(header+0xcc)>0)y=nav_max124(y,*(float*)(header+0xc4)+*(float*)(header+0xcc)+10*scale);
  changed|=nav_world124(trigger,left+12*scale,y,156*scale,58*scale,b);
 }
 /* The trigger may have just moved; use its target coordinates rather than
  * stale world coordinates until the enclosing arrange pass catches up. */
 A parent=*(A*)(trigger+0x118);
 float sx=*(float*)(parent+0xb8)>0?*(float*)(parent+0xc8)/ *(float*)(parent+0xb8):scale;
 float sy=*(float*)(parent+0xbc)>0?*(float*)(parent+0xcc)/ *(float*)(parent+0xbc):scale;
 float tx=*(float*)(trigger+0xc0),ty=*(float*)(trigger+0xc4),tw=*(float*)(trigger+0xc8),th=*(float*)(trigger+0xcc);
 if(history){
  tx=*(float*)(parent+0xc0)+*(float*)(trigger+0x5c)*sx;
  ty=*(float*)(parent+0xc4)+*(float*)(trigger+0x60)*sy;
  tw=*(float*)(trigger+0x3c)*sx;th=*(float*)(trigger+0x40)*sy;
 }
 if(!(tw>0&&th>0))return changed;
 float factor=nav_min124(scale,nav_min124((right-left)/440.f,(bottom-top)/(history?380.f:288.f)));
 if(!(factor>.05f))return changed;
 float width=440*factor,height=(history?380:288)*factor;
 float x=history?tx:tx+tw-width;
 float y=history?ty+th+10*factor:ty-height-10*factor;
 x=nav_max124(left,nav_min124(x,right-width));y=nav_max124(top,nav_min124(y,bottom-height));
 changed|=nav_world124(panel,x,y,width,height,b);
 float localWidth=*(float*)(panel+0x3c),u=localWidth/440.f;
 changed|=nav_box124(child(panel,"navigation_heading124",b),20*u,12*u,400*u,48*u,b);
 A title=child(panel,"drawer_title2935",b);
 if(title&&!nav_eq124(nav_text124(title+0x180),"常用")){text_raw(title,"常用",b);changed=1;}
 changed|=nav_box124(title,28*u,15*u,300*u,42*u,b);
 changed|=nav_box124(child(panel,history?"btn_history_side_close":"btn_conquest_side_close",b),368*u,15*u,44*u,42*u,b);
 static const char hnames[][32]={"btn_generals","btn_equipments","btn_tech","btn_princesses","btn_history_quick","btn_history_manual_load"};
 static const char knames[][32]={"btn_generals","btn_equipments","btn_achievement","btn_pass"};
 for(unsigned i=0;i<(history?6u:4u);i++)
  changed|=nav_box124(child(panel,history?hnames[i]:knames[i],b),(28+(i%2)*200)*u,(80+(i/2)*92)*u,184*u,76*u,b);
 return changed;
}
