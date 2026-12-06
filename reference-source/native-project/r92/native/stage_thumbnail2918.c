/* Keep the stock frame, click targets and progress. Tutorial art is keyed by
 * its actual stage ID; the unrelated stock stage_10001 picture is not used. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "stage_cover_data2922.h"
#include "campaign_density2926.h"
typedef unsigned long A;
extern A create_menu_widget(A,A,const char*,unsigned,const char*);
extern unsigned append92(char*,unsigned,unsigned,const char*);
extern unsigned number92(char*,unsigned,unsigned,unsigned);
static A clean(A p){return p&0x00fffffffffffffful;}
static A ptr(A p,unsigned o){return p?*(A*)(clean(p)+o):0;}
static const char*cover2922(unsigned stage,char *path,unsigned high){
 unsigned lo=0,hi=sizeof(stage_cover_rows2922)/sizeof(stage_cover_rows2922[0]);
 while(lo<hi){unsigned mid=(lo+hi)/2,s=stage_cover_rows2922[mid][0];
  if(s==stage){
   unsigned offset=stage_cover_rows2922[mid][1];
   if(offset!=65535u)return stage_cover_paths2922+offset;
   unsigned n=append92(path,0,80,"image/campaign2925/stage_");
   n=number92(path,n,80,stage);append92(path,n,80,high?"@2x.webp":".webp");return path;
  }
  if(s<stage)lo=mid+1;else hi=mid;
 }return 0;
}
void stage_thumbnail2918(A image,const char*original,A record,A b){
 ((void(*)(A,const char*))(b+0x2ea57c))(image,original);
 if(!image)return;
 A parent=ptr(image,0x118),cfg=ptr(record,0x10);
 A (*find)(A,const char*)=(void*)(b+0x2e51c4);
 A crop=parent?find(parent,"stage2918_crop"):0;
 void(*show)(A,int)=(void*)(b+0x2e5740);
 if(crop)show(crop,0);
 cfg=clean(cfg);if(!parent||!cfg||!record)return;
 unsigned stage=*(unsigned*)clean(record),photo=*(unsigned*)(cfg+0x1cc);
 char file[80];unsigned high=campaign_high_density2926(b);
 const char*mapped=cover2922(stage,file,high);
 if(!mapped&&(*(unsigned*)(cfg+0x12c)!=1u||(photo>>24)!=1u||!(photo&0xffffffu)))return;
 /* Some original chapters use Background=0. The selected art now supplies
  * their missing picture while stage_1 retains the familiar progress frame. */
 if(mapped)((void(*)(A,const char*))(b+0x2ea57c))(image,"image/stage/stage_1.png");
 if(!crop){
  static const char layout[]=
   "<GroupBox id=\"stage2918_crop\" width=\"396\" height=\"188\" margin=\"0,94,0,0\" halign=\"center\" valign=\"top\" clipped=\"true\" touch=\"false\">"
   "<Image id=\"stage2918_photo\" margin=\"0\" halign=\"center\" valign=\"center\" drawmode=\"stretch\" touch=\"false\"/>"
   "</GroupBox>";
  crop=create_menu_widget(parent,b,layout,sizeof(layout),"GroupBox");
 }
 if(!crop)return;
 A preview=find(crop,"stage2918_photo");if(!preview)return;
 char path[80];if(!mapped){unsigned n=append92(path,0,sizeof(path),"image/cg/");
 n=number92(path,n,sizeof(path),photo&0xffffffu);append92(path,n,sizeof(path),".png");}
 ((void(*)(A,const char*))(b+0x2ea57c))(preview,mapped?mapped:path);
 A texture=clean(ptr(preview,0x1b8));
 if(!texture&&mapped==file&&high){
  ((void(*)(A,const char*))(b+0x2ea57c))(preview,cover2922(stage,file,0));
  texture=clean(ptr(preview,0x1b8));
 }
 if(!texture)return;
 unsigned tw=*(unsigned*)(texture+0x18),th=*(unsigned*)(texture+0x1c);
 if(!tw||!th||tw>16384u||th>16384u)return;
 float ratio=396.f/(float)tw,vertical=188.f/(float)th;
 if(vertical>ratio)ratio=vertical;
 ((void(*)(A,float,float))(b+0x2e5ce8))(preview,(float)tw*ratio,(float)th*ratio);
 show(crop,1);
}
