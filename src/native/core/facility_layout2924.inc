#include "city_geometry2932.h"
#include "city_sprite2932.h"
/* The window frame, comparison rows and footer follow the logical viewport.
 * Atlas dimensions only determine how the selected illustration fits its slot. */
static float facility_clamp(float x,float low,float high){
 return x<low?low:(x>high?high:x);
}
static void facility_size(A b,A node,float w,float h){
 if(node && (*(float*)(node+0x3c)!=w || *(float*)(node+0x40)!=h))
  ((void(*)(A,float,float))(b+0x2e5ce8))(node,w,h);
}
static void facility_rect(A b,A root,const char *id,float x,float y,float w,float h){
 A node=find165(b,root,id);
 if(!node)return;
 facility_size(b,node,w,h);
 if(*(unsigned*)(clean(node)+0x54)!=0)
  ((void(*)(A,int))(b+0x2e5c1c))(node,0);
 if(*(unsigned*)(clean(node)+0x58)!=2)
  ((void(*)(A,int))(b+0x2e5c68))(node,2);
 if(*(float*)(node+0x5c)!=x || *(float*)(node+0x60)!=y ||
    *(float*)(node+0x64)!=0.f || *(float*)(node+0x68)!=0.f){
  float m[4]={x,y,0,0};
  ((void(*)(A,const float*))(b+0x2e4e64))(node,m);
 }
}
static void facility_art(A b,A body,float frame_w,float frame_h){
 A image=find165(b,body,"img_facility_current");
 if(!image)return;
 /* Match the stock CImage measurement at 0x2eae28. */
 A atlas=clean(*(A*)(image+0x1c0)),texture=clean(*(A*)(image+0x1b8));
 float sw,sh;
 if(atlas){
  sw=*(float*)(atlas+0x30);sh=*(float*)(atlas+0x34);
 }else if(texture){
  sw=(float)*(unsigned*)(texture+0x18);sh=(float)*(unsigned*)(texture+0x1c);
 }else return;
 if(!(sw>0.f && sw<32768.f && sh>0.f && sh<32768.f))return;
 float scale=frame_w/sw;if(scale>frame_h/sh)scale=frame_h/sh;
 facility_rect(b,body,"img_facility_current",4.f+(frame_w-sw*scale)*.5f,
               4.f+(frame_h-sh*scale)*.5f,sw*scale,sh*scale);
}
#include "facility_capacity2926.inc"
#pragma clang section text=".textpresentation2928" rodata=".ropresentation2928"
__attribute__((noinline)) static void ad_town_illustrations(A form,A b){
 static const char slots[][24]={"group_city","group_market","group_industrial_zone","group_farm",
                                  "group_university","group_palace","group_military_academy"};
 for(unsigned i=0;i<7;i++){
  A slot=find165(b,form,slots[i]),image=find165(b,slot,"img_facility");
  if(!image)continue;
  A atlas=clean(*(A*)(image+0x1c0)),texture=clean(*(A*)(image+0x1b8));
  float w,h;
  if(atlas){w=*(float*)(atlas+0x30);h=*(float*)(atlas+0x34);}
  else if(texture){w=(float)*(unsigned*)(texture+0x18);h=(float)*(unsigned*)(texture+0x1c);}
  else continue;
  if(!(w>0.f&&h>0.f&&w<32768.f&&h<32768.f))continue;
  float maxw=i?144.f:358.f,maxh=i?123.f:176.f,scale=maxw/w;
  if(maxh/h<scale)scale=maxh/h;
  facility_size(b,image,w*scale,h*scale);
 }
}
static int ad_same_facility_text(const char *a,const char *b){
 if(!a||!b)return 0;
 while(*a&&*a==*b){a++;b++;}
 return *a==*b;
}
static const char *ad_label_text(A b,A widget){
 if(!widget||capacity_ptr2926(widget,0)!=b+0x8d1f28)return 0;
 const unsigned char *s=(const unsigned char*)(clean(widget)+0x180);
 A n=(s[0]&1)?*(const A*)(s+8):s[0]>>1;
 if(!n||n>200)return 0;
 return s[0]&1?(const char*)clean(*(const A*)(s+16)):(const char*)s+1;
}
static void ad_facility_text(A b,A label,const char *value){
 if(label&&value&&!ad_same_facility_text(ad_label_text(b,label),value))
  ((void(*)(A,const char*))(b+0x2eb5b4))(label,value);
}
static unsigned ad_facility_type(const char *title,const char *const names[6]){
 if(!title||!*title)return 0;
 unsigned selected=0;
 for(unsigned i=0;i<6;i++)if(ad_same_facility_text(title,names[i])){
  if(selected)return 0;
  selected=i+1;
 }
 return selected;
}
static unsigned ad_selected_facility(A form,A b){
 A k=clean(((A(*)(void))(b+0x1dcb3c))());
 if(!k)return 0;
 A (*scene_for)(A,const char*)=(void*)(b+0x1df63c);
 A scene=scene_for(k,"SceneBuildFacility");
 if(scene&&capacity_ptr2926(scene,8)==k&&capacity_ptr2926(scene,0x60)==clean(form)){
  A area=capacity_ptr2926(scene,0x278),building=capacity_ptr2926(area,0xe8);
  A cfg=capacity_ptr2926(building,0x80);
  int type=capacity_int2926(cfg,4);
  if(type>=1&&type<=6)return (unsigned)type;
 }
 /* Inside the city, the area is the city (type 7). The native upgrade form
  * has already resolved the selected facility name using the current locale. */
 const char *title=ad_label_text(b,find165(b,find165(b,form,"group_top"),"lbl_title"));
 if(!title)return 0;
 const char *names[6];char key[]="facility_1";
 for(unsigned i=0;i<6;i++){
  key[9]=(char)('1'+i);
  const char *name=((const char*(*)(A,const char*))(b+0x1de71c))(k,key);
  names[i]=name&&!ad_same_facility_text(name,key)?name:0;
 }
 unsigned matched=ad_facility_type(title,names);
 if(matched)return matched;
 scene=scene_for(k,"SceneCity");
 A city=capacity_ptr2926(scene,0x60);
 if(!city||city==clean(form)||capacity_ptr2926(scene,8)!=k||!named165(city,"form_city"))return 0;
 static const char slots[][24]={"group_market","group_industrial_zone","group_farm",
                                "group_university","group_palace","group_military_academy"};
 for(unsigned i=0;i<6;i++)
  names[i]=ad_label_text(b,find165(b,find165(b,city,slots[i]),"lbl_facility_name"));
 return ad_facility_type(title,names);
}
static unsigned ad_caption_level(const char *s){
 if(!s||!*s)return 0;
 unsigned n=0,found=0,closed=0;
 const char *word=s,*end=s;
 for(;*end;end++){
  if(*end>='0'&&*end<='9'){
   if(closed||n>99)return 0;
   n=n*10+(unsigned)(*end-'0');found=1;
  }else if(found)closed=1;
  if(*end==' '||*end=='.'||*end==':'||*end=='-')word=end+1;
 }
 if(found)return n<=99?n:0;
 static const char roman[][5]={"I","II","III","IV","V","VI","VII","VIII","IX","X","XI","XII"};
 static const char wide[][4]={"Ⅰ","Ⅱ","Ⅲ","Ⅳ","Ⅴ","Ⅵ","Ⅶ","Ⅷ","Ⅸ","Ⅹ","Ⅺ","Ⅻ"};
 for(unsigned i=0;i<12;i++)
  if(ad_same_facility_text(word,roman[i])||(end-s>=3&&ad_same_facility_text(end-3,wide[i])))return i+1;
 return 0;
}
static void ad_facility_sprite(A image,A b,unsigned id,unsigned level){
 if(!image)return;
 int (*set)(A,const char*)=(void*)(b+0x2ea954);
 char sprite[32]="facility_1";sprite[9]=(char)('0'+id);
 set(image,0);
 if(level){
  sprite[10]='_';
  char *end=capacity_num2926(sprite+11,level);
  capacity_copy2926(end,".png");set(image,sprite);
  if(capacity_ptr2926(image,0x1c0)||capacity_ptr2926(image,0x1b8))return;
 }
 capacity_copy2926(sprite+10,".png");set(image,sprite);
}
/* Original map renderer 0x1fa7c0 takes this same area+0xe8 building.
 * +8 is its render config (ID 19..24), +0x10 its actual visual style.
 * +0x80 is the separate logical facility config used only by stock fallback.
 * A form-owned hidden label caches the requested path and held texture;
 * no widget/address survives destruction and stock SetImage invalidates it. */
static void ad_city_model2932(A form,A b,A city){
 A image=find165(b,city,"img_facility"),stamp=find165(b,city,"ad_city_model_key2932");
 if(!image||!stamp)return;
 A k=clean(((A(*)(void))(b+0x1dcb3c))());
 A scene=k?((A(*)(A,const char*))(b+0x1df63c))(k,"SceneCity"):0;
 A area=0,building=0,render=0,logical=0;
 if(scene&&capacity_ptr2926(scene,8)==k&&capacity_ptr2926(scene,0x60)==clean(form)){
  area=capacity_ptr2926(scene,0x278);building=capacity_ptr2926(area,0xe8);
  render=capacity_ptr2926(building,8);logical=capacity_ptr2926(building,0x80);
 }
 unsigned id=(unsigned)capacity_int2926(render,0);
 unsigned style=ad_city_style2932(id,(unsigned)capacity_int2926(building,0x10));
 unsigned level=capacity_int2926(logical,4)==7?(unsigned)capacity_int2926(logical,8):0;
 if(level>128)level=0;
 if(!style){
  if(ad_label_text(b,stamp)){
   ad_facility_sprite(image,b,7,level);ad_facility_text(b,stamp,"");
   *(A*)(clean(stamp)+0x1a0)=0;
  }
  return;
 }
 char path[80];char *end=capacity_copy2926(path,"ui/ad2932/city/building_");
 end=capacity_num2926(end,id);*end++='_';end=capacity_num2926(end,style);capacity_copy2926(end,".png");
 A cached=capacity_ptr2926(stamp,0x1a0),texture=capacity_ptr2926(image,0x1b8);
 if(ad_same_facility_text(ad_label_text(b,stamp),path)){
  /* A failed load is remembered for this path; do not retry I/O per frame.
   * A stock rebind (atlas or different texture) invalidates successful cache. */
  if(!cached||(cached==texture&&!capacity_ptr2926(image,0x1c0)))return;
 }
 ((void(*)(A,const char*))(b+0x2ea954))(image,0);
 ((void(*)(A,const char*))(b+0x2ea57c))(image,path);
 texture=capacity_ptr2926(image,0x1b8);
 int tw=capacity_int2926(texture,0x18),th=capacity_int2926(texture,0x1c);
 if(!texture||tw<=0||th<=0||tw>=32768||th>=32768){
  ad_facility_sprite(image,b,7,level);texture=0;
 }
 ad_facility_text(b,stamp,path);*(A*)(clean(stamp)+0x1a0)=texture;
}
static int ad_fit_facility(A b,A parent,const char *name,A image,float x,float y,float aw,float ah){
 A atlas=capacity_ptr2926(image,0x1c0),tex=capacity_ptr2926(image,0x1b8);
 float sw=atlas?*(float*)(atlas+0x30):(float)capacity_int2926(tex,0x18);
 float sh=atlas?*(float*)(atlas+0x34):(float)capacity_int2926(tex,0x1c);
 if(!(sw>0&&sw<32768&&sh>0&&sh<32768))return 0;
 CRCBox2932 fit=cr_contain_geometry2932((CRCBox2932){x,y,aw,ah},sw,sh);
 facility_rect(b,parent,name,fit.x,fit.y,fit.w,fit.h);
 return 1;
}
__attribute__((noinline)) static int ad_upgrade_art(A form,A b,A body,A frame,float w,float h){
 A next=find165(b,frame,"ad_facility_next");
 if(!next)return 0;
 unsigned id=ad_selected_facility(form,b);
 A stamp=find165(b,frame,"ad_facility_art_key");
 A current=find165(b,body,"img_facility_current");
 A before=find165(b,frame,"ad_art_level_before"),after=find165(b,frame,"ad_art_level_after");
 if(!id||!stamp||!current){
  /* City upgrades and unrecognised facility names use the stock preview. */
  capacity_vis2926(b,current,1);capacity_vis2926(b,next,0);
  capacity_vis2926(b,before,0);capacity_vis2926(b,after,0);
  if(ad_label_text(b,stamp))ad_facility_text(b,stamp,"");
  return 0;
 }
 A levels=find165(b,form,"facility_levels2924");
 const char *left=ad_label_text(b,find165(b,levels,"lbl_level_left"));
 const char *right=ad_label_text(b,find165(b,levels,"lbl_level_right"));
 unsigned lv=ad_caption_level(left),to=ad_caption_level(right);
 char key[32];char *end=capacity_num2926(key,id);*end++='/';end=capacity_num2926(end,lv);
 *end++='/';capacity_num2926(end,to);
 if(!ad_same_facility_text(ad_label_text(b,stamp),key)){
  ad_facility_sprite(current,b,id,lv);ad_facility_sprite(next,b,id,to);
 }
 float half=w*.5f,gap=6.f,band=h<110.f?18.f:24.f;
 float aw=half-2.f*gap,ah=h-band-4.f;
 int show=ad_fit_facility(b,body,"img_facility_current",current,4.f+gap,4.f,aw,ah);
 int showNext=ad_fit_facility(b,frame,"ad_facility_next",next,half+gap,0.f,aw,ah);
 capacity_vis2926(b,current,show);capacity_vis2926(b,next,showNext);
 if(show&&showNext)ad_facility_text(b,stamp,key);
 facility_rect(b,frame,"ad_art_level_before",gap,h-band,aw,band);
 facility_rect(b,frame,"ad_art_level_after",half+gap,h-band,aw,band);
 if(left)ad_facility_text(b,before,left);
 if(right)ad_facility_text(b,after,right);
 capacity_vis2926(b,before,show&&left);capacity_vis2926(b,after,showNext&&right);
 return 1;
}
#pragma clang section text=".text147" rodata=".rodata147"

/* City remains SceneCity-owned. Existing group/button IDs and their direct
 * parent are retained; only their boxes and presentation change. */
static void ad_box2932(A b,A parent,const char*key,CRCBox2932 r){
 facility_rect(b,parent,key,r.x,r.y,r.w,r.h);
}
static int ad_ancestor2932(A ancestor,A child){
 /* CWidget::parent (+0x118), also used by the existing card_fit146. */
 for(unsigned i=0;child&&i<64;i++){
  if(clean(child)==clean(ancestor))return 1;
  A next=capacity_ptr2926(child,0x118);if(next==clean(child))break;child=next;
 }
 return 0;
}
/* CTmpWindow owns its real close button inside inner_title_frame.  Hiding
 * that group hides the button as well, regardless of its own visibility.
 * Keep the event owner and every ancestor intact; only remove decorative
 * siblings.  The frame occupies just the sidebar heading, not a transparent
 * full-screen input layer. Its button keeps heading-local coordinates. */
static int ct_close_art2935(A close,A b);
static int ad_city_close_frame2938(A form,A b,CRCBox2932 sidebar,CRCBox2932 box){
 A close=find165(b,form,"inner_winbtn_close");
 A frame=find165(b,form,"inner_title_frame");
 if(!close||!frame||capacity_ptr2926(close,0x118)!=clean(frame))return 0;
 facility_rect(b,form,"inner_title_frame",sidebar.x,sidebar.y,sidebar.w,box.y+box.h+8.f);
 capacity_vis2926(b,frame,1);capacity_vis2926(b,close,1);
 ct_close_art2935(close,b);
 return 1;
}
#include "city_data2937.inc"
/* Called after native measure/arrange. Paper uses the same approved
 * proportional crop as other AD panels, not a stretched tiny nine-patch. */
extern int ad_paper_cover2937(A,A);
static int ad_city_material2937(A form,A b){
 if(!named165(form,"form_city"))return 0;
 int changed=0;const char ids[][32]={"ad_city_sidebar_paper2937","ad_city_tray_paper2937"};
 for(unsigned i=0;i<2;i++)changed|=ad_paper_cover2937(find165(b,form,ids[i]),b);
 return changed;
}
static int ad_city_layout2932(A form,A b,float w,float h){
 CRCityGeometry2932 g;if(!cr_city_geometry2932(w,h,&g))return 0;
 facility_size(b,form,w,h);
 A facilities=find165(b,form,"group_facilities");if(!facilities)return 0;
 /* The stock IDs are verified in the bound ELF. Do not hide a parent of the
  * actual body if another base-game build nests its chrome differently. */
 A close=find165(b,form,"inner_winbtn_close");
 const char chrome[][24]={"inner_background","inner_win_title","lbl_window_title"};
 for(unsigned i=0;i<3;i++){
  A node=find165(b,form,chrome[i]);if(!node)continue;
  if(!ad_ancestor2932(node,facilities)&&!ad_ancestor2932(node,close))capacity_vis2926(b,node,0);
  else if(i==0&&(capacity_ptr2926(node,0x1b8)||capacity_ptr2926(node,0x1c0)))
   ((void(*)(A,const char*))(b+0x2ea954))(node,0);
 }
 int closeInFrame=ad_city_close_frame2938(form,b,g.sidebar,g.city_close);
 facility_rect(b,form,"group_facilities",0,0,w,h);
 ad_box2932(b,facilities,"group_city",g.sidebar);
 ad_box2932(b,facilities,"ad_city_tray2932",g.tray);
 ad_box2932(b,facilities,"group_title",g.title);
 ad_box2932(b,facilities,"ad_city_tray_heading2937",g.tray_heading);
 ad_box2932(b,facilities,"ad_city_tray_summary2937",g.tray_summary);
 A city=find165(b,facilities,"group_city");
 ad_box2932(b,city,"ad_city_heading2937",g.city_heading);
 ad_box2932(b,city,"group_name",g.city_name);
 ad_box2932(b,city,"group_hp",g.city_hp);
 capacity_vis2926(b,find165(b,city,"group_hp"),0);
 float ui=h/1080.f;
 for(unsigned i=0;i<6;i++){
  char rowId[]="ad_city_row0",iconId[]="ad_city_icon0",nameId[]="ad_city_label0",valueId[]="ad_city_value0";
  rowId[11]=(char)('0'+i);iconId[12]=(char)('0'+i);nameId[13]=(char)('0'+i);valueId[13]=(char)('0'+i);
  ad_box2932(b,city,rowId,g.city_row[i]);A row=find165(b,city,rowId);
  facility_rect(b,row,iconId,0,2.f*ui,28.f*ui,28.f*ui);
  facility_rect(b,row,nameId,40.f*ui,0,166.f*ui,32.f*ui);
  facility_rect(b,row,valueId,194.f*ui,0,114.f*ui,32.f*ui);
 }
 ad_box2932(b,city,"ad_city_note2937",g.city_note);
 ad_box2932(b,city,"group_tech",g.city_tech);
 ad_box2932(b,city,"btn_facility_action",g.city_action);
 ad_city_model2932(form,b,city);
 ad_fit_facility(b,city,"img_facility",find165(b,city,"img_facility"),
                  g.city_art.x,g.city_art.y,g.city_art.w,g.city_art.h);
 ad_box2932(b,city,"ad_city_capacity2932",g.capacity[0]);
 ad_box2932(b,city,"ad_district_capacity2932",g.capacity[1]);
 A title=find165(b,facilities,"group_title");float lane=(g.title.w-150.f)*.5f;
 facility_rect(b,title,"grok_capacity_city",146,0,lane,30);
 facility_rect(b,title,"grok_capacity_district",146+lane,0,lane,30);
 facility_capacity2926(form,b,"SceneCity",0x278);
 /* The old wide red header only supplies the capacity strings. Actual
  * visible title/summary are above the six slots, as in reference v3. */
 capacity_vis2926(b,title,0);
 const char copyIds[2][24]={"grok_capacity_city","grok_capacity_district"};
 const char displayIds[2][32]={"ad_city_capacity2932","ad_district_capacity2932"};
 for(unsigned i=0;i<2;i++){
  A source=find165(b,title,copyIds[i]),dest=find165(b,city,displayIds[i]);
  const char*value=ad_label_text(b,source);if(value)ad_facility_text(b,dest,value);
  capacity_vis2926(b,dest,source&&*(unsigned char*)(clean(source)+0x154));
 }
 capacity_vis2926(b,find165(b,city,"ad_city_capacity2932"),0);
 const char slots[][32]={"group_market","group_industrial_zone","group_farm","group_university","group_palace","group_military_academy"};
 for(unsigned i=0;i<6;i++){
  A slot=find165(b,facilities,slots[i]);ad_box2932(b,facilities,slots[i],g.card[i]);
  ad_box2932(b,slot,"img_name",g.name[i]);
  A name=find165(b,slot,"img_name");
  facility_rect(b,name,"lbl_facility_name",0,0,g.name[i].w,g.name[i].h);
  ad_box2932(b,slot,"ad_facility_level2937",g.level[i]);
  facility_rect(b,find165(b,slot,"ad_facility_level2937"),"ad_facility_level_text2937",0,0,g.level[i].w,g.level[i].h);
  ad_box2932(b,slot,"btn_facility_action",g.action[i]);
  ad_box2932(b,slot,"btn_del",g.remove[i]);
  A extra=find165(b,slot,"ad_facility_extra2937");
  facility_rect(b,slot,"ad_facility_extra2937",g.art[i].w-26*ui,g.art[i].h-26*ui,26*ui,26*ui);
  facility_rect(b,extra,"icon_extra",2*ui,2*ui,22*ui,22*ui);
  CRCBox2932 a=g.art[i];
  ad_fit_facility(b,slot,"img_facility",find165(b,slot,"img_facility"),a.x,a.y,a.w,a.h);
  /* The native academy/palace switches still own visibility and actions.
   * Keep their interactive overlays inside the same card when active. */
  facility_rect(b,slot,"group_tactics",4*ui,4*ui,g.art[i].w-8*ui,g.art[i].h-8*ui);
  facility_rect(b,slot,"group_princess",4*ui,4*ui,g.art[i].w-8*ui,g.art[i].h-8*ui);
 }
 ad_city_data2937(form,b,city,facilities);
 /* The native close remains form-owned, but its actual hit box occupies the
  * reserved title lane inside the sidebar, below the battle resource strip. */
 facility_rect(b,form,"inner_winbtn_close",(closeInFrame?0.f:g.sidebar.x)+g.city_close.x,
               (closeInFrame?0.f:g.sidebar.y)+g.city_close.y,g.city_close.w,g.city_close.h);
 return 1;
}
static int facility_layout(A form,A b,float safe_w,float safe_h){
 if(named165(form,"form_city")){
  return ad_city_layout2932(form,b,safe_w,safe_h);
 }
 if(named165(form,"form_build_structure")){
  facility_capacity2926(form,b,"SceneBuildStructure",0x280);return 0;
 }
 if(!named165(form,"form_build_facility") && !named165(form,"form_upgrade_facility") &&
    !named165(form,"form_build_city"))return 0;
 A frame=find165(b,form,"facility_preview2924");
 if(!frame || safe_w<1.f || safe_h<1.f)return 0;
 float w=facility_clamp(safe_w*.58f,640.f,900.f);
 float h=facility_clamp(safe_h*.68f,464.f,650.f);
 facility_size(b,form,w,h);
 float inset=facility_clamp(w*.035f,24.f,42.f);
 float inner=w-2.f*inset,top=68.f,footer=106.f;
 float content=h-top-footer-24.f;
 float body_h=content-40.f;
 float art_w=inner-8.f;
 float art_h=facility_clamp(body_h*.52f,84.f,218.f);
 float text_x=4.f;
 float text_y=art_h+10.f;
 float text_w=inner-text_x-4.f,heading_h=32.f;
 float stats_h=body_h-text_y-heading_h-4.f;
 float lane=(text_w-16.f)*.5f;
 facility_rect(b,form,"group_top",inset,top,inner,content);
 facility_rect(b,form,"group_image",0,36,inner,body_h);
 facility_rect(b,form,"facility_preview2924",4,4,art_w,art_h);
 A body=find165(b,form,"group_image");
 if(!ad_upgrade_art(form,b,body,frame,art_w,art_h))facility_art(b,body,art_w,art_h);
 facility_rect(b,form,"facility_levels2924",text_x,text_y,text_w,heading_h);
 facility_rect(b,form,"facility_stats2924",text_x,text_y+heading_h,text_w,stats_h);
 facility_rect(b,form,"lbl_level_left",0,0,lane,heading_h);
 facility_rect(b,form,"lbl_level_right",text_w-lane,0,lane,heading_h);
 facility_rect(b,form,"group_left",0,0,lane,stats_h);
 facility_rect(b,form,"group_right",text_w-lane,0,lane,stats_h);
 /* City descriptions have a separate repeater, populated by the scenario.
  * Give it a real row only when it has content instead of masking controls. */
 A info=find165(b,form,"group_info"),extra=find165(b,info,"repeater_texts");
 if(info && extra){
  A begin=clean(*(A*)(extra+0x1d0)),end=clean(*(A*)(extra+0x1d8));
  unsigned count=(begin && end>=begin && end-begin<128*sizeof(A))?(unsigned)((end-begin)/sizeof(A)):0;
  float extra_h=count&&count<128?facility_clamp((float)count*28.f+8.f,36.f,stats_h*.45f):0.f;
  if(extra_h>0.f){
   facility_rect(b,form,"facility_stats2924",text_x,text_y+heading_h,text_w,stats_h-extra_h);
   facility_rect(b,form,"group_left",0,0,lane,stats_h-extra_h);
   facility_rect(b,form,"group_right",text_w-lane,0,lane,stats_h-extra_h);
  }
  facility_rect(b,form,"group_info",text_x,36.f+body_h-extra_h,text_w,extra_h);
 }
 facility_rect(b,form,"group_bottom",inset,top+content,inner,footer);
 facility_rect(b,form,"group_cost",8,0,inner-16.f,48);
 facility_rect(b,form,"group_action",8,48,inner-16.f,58);
 float lane_w=(inner-246.f)*.5f;
 facility_rect(b,form,"grok_capacity_city",0,1,lane_w,54);
 facility_rect(b,form,"grok_capacity_district",inner-16.f-lane_w,1,lane_w,54);
 facility_capacity2926(form,b,"SceneBuildFacility",0x278);
 /* Decorative rules stay inside the footer on smaller screens. */
 float rule=facility_clamp((inner-252.f)*.5f,0.f,250.f);
 for(int i=0;i<2;i++){
  A trim=find165(b,form,i?"facility_trim1":"facility_trim0");
  if(trim){
   float m[4]={i?112.f+rule*.5f:0.f,0.f,i?0.f:112.f+rule*.5f,22.f};
   facility_size(b,trim,rule,8.f);
   if(*(float*)(trim+0x5c)!=m[0]||*(float*)(trim+0x64)!=m[2]||*(float*)(trim+0x68)!=m[3])
    ((void(*)(A,const float*))(b+0x2e4e64))(trim,m);
  }
 }
 return 1;
}
