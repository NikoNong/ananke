/* Use the same wrapped glyph metrics as CLabel, never a character-count
 * estimate. Called after arrange, while this form's GUI density is active. */
#pragma clang section text=".text147" rodata=".rodata147"
typedef unsigned long A;
extern const char *string92(A);
static A clean(A p){return p&0x00fffffffffffffful;}
static int equal(const char*a,const char*b){if(!a)return 0;while(*a&&*a==*b){a++;b++;}return *a==*b;}
static A find(A b,A p,const char*id){return p?((A(*)(A,const char*))(b+0x2e51c4))(p,id):0;}
static int size(A b,A p,float w,float h){
 if(!p||(*(float*)(p+0x3c)==w&&*(float*)(p+0x40)==h))return 0;
 ((void(*)(A,float,float))(b+0x2e5ce8))(p,w,h);return 1;
}
static float text_height(A b,A label){
 float*d=(void*)clean(*(A*)(b+0x8f3ce8));if(!(*d>0.f))return 0.f;
 A rich=clean(*(A*)(label+0x1c8));
 if(rich){A shaped=clean(*(A*)(rich+0x50));return shaped?*(float*)(shaped+0x34)/ *d:0.f;}
 A plain=clean(*(A*)(label+0x1c0));
 return plain?((float(*)(A))(b+0x3d8564))(plain)/ *d:0.f;
}
static int fit(A b,A tip){
 if(!tip||!*(unsigned char*)(tip+0x154))return 0;
 A scroll=find(b,tip,"sclv_intro_tips"),content=find(b,tip,"gb_intro_tips_content"),label=find(b,tip,"lbl_intro");
 if(!scroll||!content||!label||!find(b,tip,"biography166_block"))return 0;
 float h=text_height(b,label);if(!(h>0.f&&h<32768.f))return 0;
 /* Descenders and the last line retain breathing room. The scrolling child
  * keeps the full measured height, even after long -> short text changes. */
 h+=6.f;float shown=h;if(shown<58.f)shown=58.f;if(shown>300.f)shown=300.f;
 int changed=size(b,label,624.f,h);changed|=size(b,content,624.f,h);
 changed|=size(b,scroll,640.f,shown);changed|=size(b,tip,684.f,shown+40.f);
 return changed;
}
#include "general_tip2930.inc"

__attribute__((used)) int detail_ui166(A form,A b){
 const char*id=string92(form+0xd0);
 int front=equal(id,"form_generalinfo_tmpform");
 if(!front&&!equal(id,"form_generalinfo_tmpwindow")&&!equal(id,"form_generalinfo_tmpwindow_buy"))return 0;
 int changed=fit(b,find(b,form,front?"img_intro_tips_front":"img_intro_tips"));
 A skill=find(b,form,"img_skill_tips"),equip=find(b,form,"img_equip_tips");
 if(gt_shown(skill)&&find(b,skill,"cw_skill_level"))changed|=gt_geometry(form,skill,0,b);
 if(gt_shown(equip)&&find(b,equip,"cw_equip_intro"))changed|=gt_geometry(form,equip,1,b);
 return changed;
}
