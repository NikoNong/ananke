#include "general_tip_geometry2930.h"
#include "skill_level_badge2930.h"
#include "native_layout72.h"
extern A create_menu_widget(A,A,const char*,unsigned,const char*);
extern int skills_icon98(A,const char*,A,A,int);
typedef int(*TipFormat)(char*,A,const char*,...);
static A gt_ref(A obj,unsigned off){return obj?*(A*)(clean(obj)+off):0;}
static float gt_num(A obj,unsigned off){return *(float*)(clean(obj)+off);}
static int gt_shown(A obj){return obj&&*(unsigned char*)(clean(obj)+0x154);}
static int gt_diff(float a,float b){return a>b+.05f||b>a+.05f;}
static TipBox gt_world(A n){return n?(TipBox){gt_num(n,0xc0),gt_num(n,0xc4),gt_num(n,0xc8),gt_num(n,0xcc)}:(TipBox){0};}
static A gt_node(A p,A b,const char*id,const char*xml,unsigned len,const char*kind){
 A w=find(b,p,id);return w?w:create_menu_widget(p,b,xml,len,kind);
}
static int gt_rect(A b,A p,float x,float y,float w,float h){
 if(!p)return 0;int changed=size(b,p,w,h);
 if(changed||gt_diff(gt_num(p,0x5c),x)||gt_diff(gt_num(p,0x60),y)){
  float m[4]={x,y,0,0};
  ((void(*)(A,int))(b+0x2e5c1c))(p,0);((void(*)(A,int))(b+0x2e5c68))(p,2);
  ((void(*)(A,const float*))(b+0x2e4e64))(p,m);return 1;
 }
 return changed;
}
static void gt_text(A label,const char*s,A b){if(label&&s)((void(*)(A,const char*))(b+0x2eb5b4))(label,s);}
static const char*gt_word(const char*key,A b){
 A kernel=((A(*)(void))(b+0x1dcb3c))();
 const char*s=kernel?((const char*(*)(A,const char*))(b+0x1de71c))(kernel,key):0;
 return s&&*s&&!equal(s,key)?s:0;
}
static int gt_unresolved(const char*s,const char*prefix){
 if(!s||!*s)return 1;
 while(*prefix&&*s==*prefix){prefix++;s++;}
 if(*prefix||*s<'0'||*s>'9')return 0;
 while(*s>='0'&&*s<='9')s++;
 return !*s;
}
static float gt_lines(A p,A b){float h=p?text_height(b,p):0;return h>0&&h<32768?h+4.f:25.f;}
static int gt_geometry(A form,A tip,int eq,A b){
 if(!gt_shown(tip))return 0;
 A parent=gt_ref(tip,0x118),paper=find(b,form,"page52_sheet");TipBox orig=gt_world(parent);
 TipBox bounds=tip_intersect(gt_world(form),orig);
 A kernel=((A(*)(void))(b+0x1dcb3c))();
 if(kernel){float cw=(float)*(int*)(clean(kernel)+0x58),ch=(float)*(int*)(clean(kernel)+0x5c);
  if(cw>0&&ch>0)bounds=tip_intersect(bounds,(TipBox){0,0,cw,ch});}
 if(paper){TipBox q=gt_world(paper);if(q.w>100&&q.h>80)bounds=tip_intersect(bounds,q);}
 if(!parent||orig.w<1||orig.h<1||bounds.w<80||bounds.h<72)return 0;
 float sx=orig.w/gt_num(parent,0xb8),sy=orig.h/gt_num(parent,0xbc);
 if(!(sx>.05f&&sx<12&&sy>.05f&&sy<12))return 0;
 TipBox area={(bounds.x-orig.x)/sx+4,(bounds.y-orig.y)/sy+4,bounds.w/sx-8,bounds.h/sy-8};
 static const char ids[][32]={"rpt_equip","sclv_crownless_rpt_skill","btn_reset_skill","btn_fire","btn_buy","btn_detail_back","btn_restore_general_skills","btn_equipment_presets"};
 TipBox blocked[sizeof(ids)/sizeof(ids[0])];unsigned n=0;
 for(unsigned i=0;i<sizeof(ids)/sizeof(ids[0]);i++){
  A w=find(b,form,ids[i]);if(!gt_shown(w))continue;TipBox q=gt_world(w);if(q.w<1||q.h<1)continue;
  q=(TipBox){(q.x-orig.x)/sx-3,(q.y-orig.y)/sy-3,q.w/sx+6,q.h/sy+6};
  if(tip_hits(area,q))blocked[n++]=q;
 }
 TipBox old=gt_world(tip),r=tip_place(area,blocked,n,eq?350:480,eq?205:328,(old.x-orig.x)/sx,(old.y-orig.y)/sy);
 if(r.w<=0)return 0;
 A name=find(b,tip,eq?"lbl_equip_name":"lbl_skill_name");
 A scroll=find(b,tip,eq?"sclv_equip_tip_desc":"sclv_skill_tip_desc");
 A content=find(b,tip,eq?"gb_equip_tip_desc_content":"gb_skill_tip_desc_content");
 A desc=find(b,tip,eq?"lbl_equip_desc":"lbl_skill_desc");if(!scroll||!content||!desc)return 0;
 int ch=0;float w=r.w,iw=w-32,head=eq?42:56,pos=0;
 if(eq)ch|=gt_rect(b,name,10,3,w-20,34);
 else{float lw=w<275?54:82;ch|=gt_rect(b,find(b,tip,"cw_skill_icon"),8,5,39,39);
  ch|=gt_rect(b,name,52,3,w-60-lw,44);ch|=gt_rect(b,find(b,tip,"cw_skill_level"),w-lw-6,4,lw,42);}
 float dh=gt_lines(desc,b);ch|=gt_rect(b,desc,0,pos,iw,dh);pos+=dh;
 if(eq){A p=find(b,content,"cw_equip_intro");float h=gt_lines(p,b);pos+=8;ch|=gt_rect(b,p,0,pos,iw,h);pos+=h;}
 float visible=tip_min(pos+4,tip_max(24,r.h-head-8));
 ch|=gt_rect(b,content,0,0,iw,tip_max(visible,pos+4));ch|=gt_rect(b,scroll,12,head,w-24,visible);
 return gt_rect(b,tip,r.x,r.y,w,head+visible+8)|ch;
}
__attribute__((used)) void general_tip_selected2930(A scene,unsigned slot,int eq,A b){
 if(!scene||(eq&&slot>=4))return;
 A tip=gt_ref(scene,eq?0x328:0x318),form=gt_ref(scene,0x60),person=gt_ref(scene,0x288);
 if(!gt_shown(tip)||!person||!form)return;
 A row=eq?((A(*)(A,unsigned))(b+0x206ef0))(person,slot):((A(*)(A,unsigned,int))(b+0x2073c8))(person,slot,1);
 if(!row)return;
 unsigned id=*(unsigned*)clean(row);int en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 char buf[512],key[96];A content=find(b,tip,eq?"gb_equip_tip_desc_content":"gb_skill_tip_desc_content");
 A desc=find(b,tip,eq?"lbl_equip_desc":"lbl_skill_desc");if(!content||!desc)return;
 TipFormat fmt=(TipFormat)(b+0x158f10);
 A name=find(b,tip,eq?"lbl_equip_name":"lbl_skill_name");
 if(name){const char*t=string92(clean(name)+0x180);
  if(gt_unresolved(t,eq?"equip_":"skill_")||gt_unresolved(t,eq?"equip_name_":"skill_name_")){
   fmt(key,sizeof(key),eq?"equip_%u":"skill_%u",id);t=gt_word(key,b);
   if(!t){fmt(key,sizeof(key),eq?"equip_name_%u":"skill_name_%u",id);t=gt_word(key,b);}
   gt_text(name,t?t:(eq?(en?"Equipment":"装备"):(en?"Skill":"技能")),b);
  }}
 const char*rendered=string92(clean(desc)+0x180);
 fmt(key,sizeof(key),eq?"equip_desc_%u":"skill_desc_%u",id);
 if(gt_unresolved(rendered,eq?"equip_desc_":"skill_desc_")){
  const char*s=gt_word(key,b);gt_text(desc,s?s:(en?"No description available.":"暂无效果说明。"),b);}
 if(eq){
  static const char it[]="<Label id='cw_equip_intro' font='font_text_1' color='#392C23' htextalign='left' vtextalign='top' breakwords='true' touch='false'/>";
  A intro=gt_node(content,b,"cw_equip_intro",it,sizeof(it),"Label");
  fmt(key,sizeof(key),"equip_info_%u",id);const char*s=gt_word(key,b);
  gt_text(intro,s?s:(en?"No equipment history recorded.":"暂无装备简介。"),b);
 }else{
  static const char it[]="<Image id='cw_skill_icon' drawmode='stretch' touch='false'/>";
  static const char lt[]="<Label id='cw_skill_level' font='font_text_1' color='#392C23' htextalign='center' vtextalign='center' touch='false'/>";
  A icon=gt_node(tip,b,"cw_skill_icon",it,sizeof(it),"Image"),lv=gt_node(tip,b,"cw_skill_level",lt,sizeof(lt),"Label");
  int type=*(int*)(clean(row)+0x20),level=*(int*)(clean(row)+0x28);
  fmt(key,sizeof(key),"Skill_%d.png",type);if(icon)skills_icon98(icon,key,row,b,1);
  if(fixed_signature_badge2930(id,(unsigned)level,*(unsigned*)(clean(row)+0x80)))
   gt_text(lv,fixed_signature_word2930(en),b);
  else{fmt(buf,sizeof(buf),en?"Lv. %d":"等级 %d",level);gt_text(lv,buf,b);}
 }
 gt_geometry(form,tip,eq,b);
 ((void(*)(A))(b+0x2e7e00))(form);
 if(gt_geometry(form,tip,eq,b))((void(*)(A))(b+0x2e7e00))(form);
 if(eq){A scroll=find(b,tip,"sclv_equip_tip_desc");if(scroll){
  float delta[2]={gt_num(scroll,0x238),gt_num(scroll,0x23c)};
  ((void(*)(A,float*,int))(b+0x2ee1e0))(scroll,delta,0);}}
}
