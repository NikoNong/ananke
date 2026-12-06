/* B8 ships all sixteen approved insignia in the current UI atlas. */
typedef unsigned long RP92;
#include "equipment_art153.h"
#include "skill_art157.h"
/* A CImage bound to a texture measures the whole texture, even when its
 * drawable crops a 90px rectangle. Equipment templates use intrinsic image
 * size, so keep the engine's sprite mode and its atlas reference ownership. */
static int equipment_sheet_name155(RP92 text,const char *name){
 const unsigned char *s=(const unsigned char *)text;
 const char *p=(s[0]&1)?*(const char **)(text+16):(const char *)(text+1);
 unsigned i=0;while(name[i]&&p[i]==name[i])i++;
 return !name[i]&&!p[i];
}
static void sprite_register157(const char *name,const char *sheet_name,const float *rect,RP92 base){
 RP92 registry=*(RP92 *)(base+0x8f3208);
 if(!registry||!*(RP92 *)(registry+0x18)||!*(unsigned *)(registry+0x28))return;
 if(((const char *(*)(RP92,const char *))(base+0x3dca2c))(registry,name))return;
 RP92 begin=*(RP92 *)registry,end=*(RP92 *)(registry+8);
 if(!begin||end<begin||end-begin>0x50000||(end-begin)%0x50)return;
 RP92 sheet=begin;
 while(sheet<end&&!equipment_sheet_name155(sheet+24,sheet_name))sheet+=0x50;
 /* Do not grow the loaded sheet vector: existing sprite records point into
  * it. If the resource itself is absent, retain the stock missing-image path. */
 if(sheet==end)return;
 float scale=*(float *)(registry+0x34);if(!(scale>0.f&&scale<=16.f))return;
 RP92 record=((RP92 (*)(RP92))(base+0x158ee0))(0x48);if(!record)return;
 for(unsigned i=0;i<9;i++)((RP92 *)record)[i]=0;
 unsigned length=0;while(name[length])length++;
 ((void (*)(RP92,const char *,RP92))(base+0x16c87c))(record,name,length);
 *(RP92 *)(record+0x18)=sheet;*(RP92 *)(record+0x20)=*(RP92 *)(sheet+0x38);
 for(unsigned i=0;i<6;i++)((float *)(record+0x28))[i]=rect[i]*scale;
 ((void (*)(RP92,const char *,RP92))(base+0x3dc8ec))(registry+0x18,name,record);
}
/* Warehouse and mount screens share tpl_itembank. Only the selected slot
 * has a group_desc ancestor inside group_selected_item. List cells and
 * the quantity badge must not alter the equipment detail panel. */
static RP92 gear_ptr2926(RP92 widget, unsigned off){
 return widget?*(RP92 *)((widget&0x00fffffffffffffful)+off):0;
}
static int gear_named2926(RP92 widget,const char *name){
 if(!widget)return 0;
 const unsigned char *key=(const unsigned char *)((widget&0x00fffffffffffffful)+0xd0);
 const char *str=(key[0]&1)?(const char *)(gear_ptr2926((RP92)key,16)&0x00fffffffffffffful):(const char *)(key+1);
 if(!str)return 0;
 while(*name&&*name==*str){name++;str++;}
 return *name==0&&*str==0;
}
static void gear_passive2926(RP92 widget,unsigned equip,RP92 base){
 if(!gear_named2926(widget,"img_item"))return;
 for(unsigned depth=0;widget&&depth<5;depth++){
  widget=gear_ptr2926(widget,0x118);
  if(!gear_named2926(widget,"group_desc"))continue;
  if(!gear_named2926(gear_ptr2926(widget,0x118),"group_selected_item"))return;
  const char *keys[2]={"gear_passive_26018","gear_passive_26019"};
  for(unsigned i=0;i<2;i++){
   RP92 badge=((RP92(*)(RP92,const char*))(base+0x2e51c4))(widget,keys[i]);
   int visible=equip==26018+i;
   if(badge&&!!*(unsigned char *)((badge&0x00fffffffffffffful)+0x154)!=visible)
    ((void(*)(RP92,int))(base+0x2e5740))(badge,visible);
  }
  return;
 }
}
static int gear_prophet_art2937(RP92 base){
 RP92 k=((RP92(*)(void))(base+0x1dcb3c))();
 RP92 db=gear_ptr2926(k,0x168);if(!db)return 0;
 RP92 row=((RP92(*)(RP92,unsigned))(base+0x19ac50))(db,1157);
 if(!row)return 0;row&=0x00fffffffffffffful;
 return *(const unsigned*)row==1157&&*(const unsigned*)(row+0x20)==0;
}
static int gear_name_equal2937(const char *a,const char *b){
 if(!a)return 0;while(*a&&*a==*b){a++;b++;}return *a==*b;
}
static const char *gear_prophet_image2937(RP92 base){
 const char *large="Crownless_EW6BagNew_1157.png";
 RP92 registry=*(RP92 *)(base+0x8f3208);
 if(registry&&((const char *(*)(RP92,const char *))(base+0x3dca2c))(registry,large))return large;
 return "Crownless_Equipment_1157.png";
}
int crownless_rank_image92(void *image,const char *name,RP92 base){
 /* Parse before invoking any stock formatter or sprite lookup: their name
  * buffers and atlas registrations can be replaced during screen rebuilds. */
 const char prefix[]="Equipment_";unsigned id=0,i=0;
 if(name){while(prefix[i]&&name[i]==prefix[i])i++;
  if(!prefix[i]){unsigned n=0;while(name[i]>='0'&&name[i]<='9'&&n<6){id=id*10u+(unsigned)(name[i++]-'0');n++;}
   if(name[i]!='.'||name[i+1]!='p'||name[i+2]!='n'||name[i+3]!='g'||name[i+4])id=0;
  }
 }
 if(gear_name_equal2937(name,"EW6BagNew_1157.png"))id=1157;
 if(id==1157&&gear_prophet_art2937(base))name=gear_prophet_image2937(base);
 gear_passive2926((RP92)image,id,base);
 if(name&&name[0]=='S'&&name[1]=='e'){
  static const char names[][18]={"Sengoku_26018.png","Sengoku_26019.png"};
  static const float rect[2][6]={{772,516,120,120,0,0},{900,516,120,120,0,0}};
  for(unsigned j=0;j<2;j++){
   unsigned i=0;while(names[j][i]&&names[j][i]==name[i])i++;
   if(!names[j][i]&&!name[i]){sprite_register157(name,"image/image_raven_rewards.png",rect[j],base);break;}
  }
 }
 for(unsigned j=0;j<sizeof(equipment_art153)/sizeof(equipment_art153[0]);j++)if(equipment_art153[j].id==id){
  sprite_register157(name,"image/image_raven_rewards.png",equipment_art153[j].rect,base);break;
 }
 if(name&&name[0]=='S'&&name[1]=='i'&&name[2]=='g'&&name[3]=='_'){
  unsigned sid=0,n=0,j=4;
  while(name[j]>='0'&&name[j]<='9'&&n<6){sid=sid*10u+(unsigned)(name[j++]-'0');n++;}
  if(n==6&&name[j]=='.'&&name[j+1]=='p'&&name[j+2]=='n'&&name[j+3]=='g'&&!name[j+4]){
   unsigned lo=0,hi=sizeof(skill_art157)/sizeof(skill_art157[0]);
   while(lo<hi){unsigned mid=(lo+hi)/2;if(skill_art157[mid].id<sid)lo=mid+1;else hi=mid;}
   if(lo<sizeof(skill_art157)/sizeof(skill_art157[0])&&skill_art157[lo].id==sid)
    sprite_register157(name,skill_sheets157[skill_art157[lo].sheet],skill_art157[lo].rect,base);
  }
 }
 return ((int (*)(void *,const char *))(base+0x1dc6600))(image,name);
}
