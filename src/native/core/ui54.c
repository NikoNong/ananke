/* Chapter composition only. The stock callback binds all chapter actions;
 * this replaces its old alternating-row geometry, including pinch updates. */
#include "ui50.h"
static void *child54(void *p,const char *name,qs_uptr b){
 return p?((void *(*)(void *,const char *))(b+0x2e51c4))(p,name):0;
}
static void size54(void *p,float w,float h,qs_uptr b){
 if(!p)return;
 ((void (*)(void *,float))(b+0x2e5c90))(p,w);
 ((void (*)(void *,float))(b+0x2e5cbc))(p,h);
}
static void margins54(void *p,float l,float t,float r,float bottom){
 if(!p)return;float *m=(void *)((qs_uptr)p+0x5c);m[0]=l;m[1]=t;m[2]=r;m[3]=bottom;
}
void campaign_layout54(void *scene,qs_uptr b,float percent){
 if(!scene)return;
 void *form=*(void **)((qs_uptr)scene+0x60),*rpt=child54(form,"campaign_cards",b);
 if(!rpt)return;
 qs_uptr first=*(qs_uptr *)((qs_uptr)rpt+0x1d0),end=*(qs_uptr *)((qs_uptr)rpt+0x1d8),cap=*(qs_uptr *)((qs_uptr)rpt+0x1e0);
 if(end<first||cap<end||(end-first)%8||(end-first)/8>512||(!first&&end))return;
 qs_u32 count=(qs_u32)((end-first)/8);
 if(!(percent>=70.f&&percent<=150.f))percent=100.f;
 float s=percent/100.f;
 *(float *)((qs_uptr)rpt+0x1b8)=380.f*s;
 *(float *)((qs_uptr)rpt+0x1bc)=374.f*s;
 size54(rpt,374.f*s*(float)count,380.f*s,b);
 for(qs_u32 i=0;i<count;i++){
  void *cell=((void **)first)[i];if(!cell)continue;
  for(qs_u32 row=0;row<2;row++){
   void *card=child54(cell,row?"campaign_card_lower":"campaign_card_upper",b);if(!card)continue;
   margins54(card,14.f*s,16.f*s,0.f,0.f);size54(card,340.f*s,340.f*s,b);
   void *p=child54(card,"campaign_card_picture",b);margins54(p,6.f*s,6.f*s,6.f*s,110.f*s);
   /* Zero is a literal zero in CWidget, not automatic sizing. The engine
    * represents automatic dimensions with NaN. Give every bound item an
    * explicit drawable rectangle so both layout and pinch updates agree. */
   size54(p,328.f*s,224.f*s,b);
   p=child54(card,"campaign_card_caption",b);size54(p,340.f*s,104.f*s,b);
   p=child54(card,"campaign_card_name",b);margins54(p,14.f*s,0.f,14.f*s,34.f*s);size54(p,312.f*s,62.f*s,b);
   p=child54(card,"campaign_card_progress",b);margins54(p,14.f*s,0.f,14.f*s,6.f*s);size54(p,312.f*s,26.f*s,b);
   p=child54(card,"campaign_card_button",b);size54(p,340.f*s,340.f*s,b);
  }
 }
}
