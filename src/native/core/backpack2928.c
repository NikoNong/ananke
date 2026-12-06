/* Preserve the upstream per-instance list and its exact same-ID occurrence
 * order. Only presentation and stale-selection guards live in this module. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "ui50.h"
#include "equipment_instances2937.h"
typedef unsigned long P; typedef unsigned U;
#define LIMIT 16384u
static P clean(P p){return p&0x00fffffffffffffful;}
static P ref(P p,U off){return p?*(const P*)(clean(p)+off):0;}
static U word(P p,U off){return *(const U*)(clean(p)+off);}
static float flt(P p,U off){return *(const float*)(clean(p)+off);}
static P find(P b,P p,const char*k){return p?((P(*)(P,const char*))(b+0x2e51c4))(p,k):0;}
static P *meta(P p){return (P*)(clean(p)+0x1a0);}
static int show(P b,P p,int v){if(!p||!!*(const unsigned char*)(clean(p)+0x154)==!!v)return 0;((void(*)(P,int))(b+0x2e5740))(p,v);return 1;}
static int changed_height(P b,P p,float h){if(!p||!(h>=0&&h<1000000))return 0;float c=flt(p,0x40);if(c>=h-.05f&&c<=h+.05f)return 0;((void(*)(P,float))(b+0x2e5cbc))(p,h);return 1;}
static int count(P first,P end,U size){first=clean(first);end=clean(end);if(end<first||end-first>LIMIT*size||(end-first)%size)return -1;return (end-first)/size;}
static P cell(P b,P rep,U index){return rep?((P(*)(P,U))(b+0x2ecff0))(rep,index):0;}
static int english(P b){return *(const unsigned char*)(b+JL_PLATE_LANG110)==2;}
static const char *person_name(P b,P k,P g){
 const char *name=((const char*(*)(P))(b+0x206df4))(g);
 if(!name||!*name)return "";
 const char *localized=((const char*(*)(P,const char*))(b+0x1de71c))(k,name);
 return localized&&*localized?localized:name;
}
static void remember(P scene,P b){P state=find(b,ref(scene,0x60),"bp2928_state");if(state)*meta(state)=scene;}
static const GearInstance2937 *selected(P scene,int mount,P b,U *id){
 *id=0;U index=word(scene,mount?0x270:0x280);
 if(mount){
  P first=ref(scene,0x288);int n=count(first,ref(scene,0x290),4);
  if(n<1||index>=(U)n)return 0;*id=((const U*)clean(first))[index];
  const GearInstance2937 *r=((const GearInstance2937*(*)(P,U))(b+0x80360c4))(scene,index);
  return r&&r->id==*id&&r->valid&&r->serial?r:0;
 }
 U n=word(scene,0x284);P rep=ref(scene,0x288),bag=ref(scene,0x270);
 if(!rep||index>=n||n>LIMIT)return 0;P c=cell(b,rep,index);if(!c)return 0;*id=word(c,0x1a0);
 U gear_count=bag?((U(*)(P))(b+0x2282fc))(bag):0;if(index>=gear_count)return 0;
 U actual=((U(*)(P,U))(b+0x2280a0))(bag,index);if(actual!=*id)return 0;
 U occurrence=0;for(U i=0;i<index;i++)if(((U(*)(P,U))(b+0x2280a0))(bag,i)==actual)occurrence++;
 U total=word(b+0x5430000,0);if(total>0x40000)return 0;
 for(U i=1;i<=total;i++){const GearInstance2937*r=gear_instance2937(i,b);if(!r||r->id!=actual||r->owner)continue;if(!occurrence--)return r;}
 return 0;
}
static P key(const GearInstance2937*r,U id){return r?((P)r->uid<<32)|r->serial:((P)0xffffffffu<<32)|id;}
__attribute__((used,noinline)) void backpack_bank2928(P scene,P b){remember(scene,b);}
__attribute__((used,noinline)) void backpack_mount_filter2928(P scene,P b){remember(scene,b);}
__attribute__((used,noinline)) void backpack_mount_done2928(P scene,P b){remember(scene,b);}
__attribute__((used,noinline)) void backpack_select2928(P scene,int mount,P b){
 P f=ref(scene,0x60);remember(scene,b);U id;const GearInstance2937*r=selected(scene,mount,b,&id);
 P v=find(b,f,"bp2928_version"),clock=find(b,f,"bp2928_clock");
 if(v)*meta(v)=id?key(r,id):0;if(clock)*meta(clock)=r?gear_instance_level2937(r,b):0;
 /* The original formatter owns all upgrade descriptions and counts. Never
  * overwrite them with a total for all copies sharing an item ID. */
 show(b,find(b,f,"bp2928_all_owners"),0);
 P brief=find(b,f,"bp2928_owner");show(b,brief,r!=0);
 if(brief&&r){
  extern U append92(char*,U,U,const char*);extern U number92(char*,U,U,U);
  int en=english(b);char text[192];U pos=append92(text,0,sizeof(text),en?"Level ":"等级 ");
  pos=number92(text,pos,sizeof(text),gear_instance_level2937(r,b));
  if(r->owner){
   pos=append92(text,pos,sizeof(text),en?" · Worn by":" · 装备中");
   P k=ref(scene,8),hq=ref(ref(k,0x2f8),0x70),mgr=ref(hq,0x80);
   P g=mgr?((P(*)(P,U))(b+0x1c8d58))(mgr,r->owner):0;
   if(g){const char*n=person_name(b,k,g);if(n&&*n){pos=append92(text,pos,sizeof(text),en?" ":"　");append92(text,pos,sizeof(text),n);}}
  }else append92(text,pos,sizeof(text),en?" · Inventory":" · 仓库");
  ((void(*)(P,const char*))(b+0x2eb5b4))(brief,text);
 }
}
__attribute__((used,noinline)) int backpack_mount_action2928(P scene,P b){
 P f=ref(scene,0x60),marker=find(b,f,"bp2928_version"),clock=find(b,f,"bp2928_clock");
 P g=ref(scene,0x278);U slot=word(scene,0x26c),id;
 if(!g||slot>3)return 0;
 P current=((P(*)(P,U))(b+0x206ef0))(g,slot);
 if((current?word(current,0):0)!=word(scene,0x280))return 0;
 const GearInstance2937*r=selected(scene,1,b,&id);
 if(!id||!r||!marker||*meta(marker)!=key(r,id)||!clock||*meta(clock)!=gear_instance_level2937(r,b))return 0;
 /* The upstream transaction owns transfers and their confirmation. This
  * guard checks the selected instance, never suppresses a valid transfer. */
 return 1;
}
__attribute__((used,noinline)) int backpack_sale2928(P scene,P b){
 U id;const GearInstance2937*r=selected(scene,0,b,&id);if(!id)return 0;
 if(r)return !r->owner;
 /* Non-equipment collectibles remain under the original sale transaction. */
 P k=ref(scene,8),db=ref(k,0x168);
 return !db||!((P(*)(P,U))(b+0x19ac50))(db,id);
}
__attribute__((used,noinline)) int backpack_sale_guard2928(P scene,int confirm,P b){
 P f=ref(scene,0x60),marker=find(b,f,"bp2928_sale");if(!marker)return 0;
 P expected=*meta(marker);*meta(marker)=0;
 U id;const GearInstance2937*r=selected(scene,0,b,&id);
 if(!backpack_sale2928(scene,b))return 0;
 if(confirm)return expected==key(r,id);
 *meta(marker)=key(r,id);return 1;
}
static int is(P f,const char*s){P p=clean(f)+0xd0;const char*k=*(const unsigned char*)p&1?(const char*)clean(ref(p,16)):(const char*)p+1;while(*s&&*k==*s){k++;s++;}return !*s&&!*k;}
static float measured(P b,P l){
 if(!l||!*(const unsigned char*)(clean(l)+0x154))return 0;
 float h=((float(*)(P))(b+0x2ebbb8))(l);return h>.1f&&h<999999.f?h+2.f:1.f;
}
static int height_scroll(P b,P viewer,P content,float h){
 if(!viewer||!content)return 0;int changed=changed_height(b,content,h);
 float available=flt(viewer,0x40),y=flt(viewer,0x23c),min=available-h;
 if(min>0)min=0;
 if(y<min-.1f||y>.1f){
  float target[2]={flt(viewer,0x238),y<min?min:0};((void(*)(P,const float*))(b+0x2ee918))(viewer,target);
  /* CScrollViewer computes against its previous measure until Arrange. */
  if(flt(viewer,0x23c)<min||flt(viewer,0x23c)>.1f)*(float*)(clean(viewer)+0x23c)=target[1];
  *(float*)(clean(viewer)+0x21c)=0;changed=1;
 }
 return changed;
}
__attribute__((used,noinline)) int backpack_layout2928(P form,P b){
 if(!form)return 0;int mount=is(form,"form_mountequip");if(!mount&&!is(form,"form_itembank"))return 0;
 P state=find(b,form,"bp2928_state"),scene=state?*meta(state):0;
 if(!scene||clean(ref(scene,0x60))!=clean(form))return 0;
 P wardrobe=find(b,form,"wardrobe_panel"),guide=find(b,form,"acquisition_panel");
 if((wardrobe&&*(const unsigned char*)(clean(wardrobe)+0x154))||(guide&&*(const unsigned char*)(clean(guide)+0x154)))return 0;
 int changed=0;
 P rep=ref(scene,mount?0x2b8:0x288),sv=find(b,form,"sclv_items");
 if(rep&&sv){int n=count(ref(rep,0x1d0),ref(rep,0x1d8),8);float width=flt(sv,0x3c),cw=flt(rep,0x1bc),rh=flt(rep,0x1b8);
  if(n>=0&&width>=1&&cw>=1&&rh>=1){unsigned col=(U)width/(U)cw;if(!col)col=1;changed|=height_scroll(b,sv,rep,(float)(((U)n+col-1)/col*(U)rh));}}
 P desc=find(b,form,"lbl_desc"),story=find(b,form,"lbl_info"),holders=find(b,form,"bp2928_all_owners");
 float dh=measured(b,desc),sh=measured(b,story),oh=measured(b,holders);
 changed|=changed_height(b,desc,dh);
 P effects=find(b,form,"r9_rows");
 if(effects&&*(const unsigned char*)(clean(effects)+0x154)){
  int rows=count(ref(effects,0x1d0),ref(effects,0x1d8),8);float rh=flt(effects,0x1b8);
  if(rows>=0&&rh>0&&rh<1024){float eh=(float)rows*rh,top=flt(effects,0x60);
   changed|=changed_height(b,effects,eh);if(top<0)top=0;if(top+eh>dh)dh=top+eh;}
 }
 changed|=height_scroll(b,find(b,form,"sclv_equip_desc"),find(b,form,"gb_equip_desc_content"),dh);
 changed|=changed_height(b,story,sh);changed|=changed_height(b,holders,oh);
 if(holders&&oh>0){float y=sh+8.f;if(flt(holders,0x60)!=y){float margin[4]={0,y,0,0};((void(*)(P,const float*))(b+0x2e4e64))(holders,margin);changed=1;}}
 changed|=height_scroll(b,find(b,form,"sclv_equip_info"),find(b,form,"gb_equip_info_content"),sh+(oh>0?oh+8.f:0));
 return changed;
}
