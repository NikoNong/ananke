/* Keep the stock conquest selection/state transition; replace only its
 * local card motion. Moving the selected card to x=-50 clipped the first
 * portrait and made the compact catalogue jump after opening/selecting. */
#include "ui50.h"
static void *child55(void *p,const char *id,qs_uptr b){
 return p?((void *(*)(void *,const char *))(b+0x2e51c4))(p,id):0;
}
void conquest_cards55(void *scene,int selected,qs_uptr b){
 if(!scene)return;
 void *form=*(void **)((qs_uptr)scene+0x60);
 void *rpt=*(void **)((qs_uptr)scene+0x298);
 if(!form||!rpt)return;
 qs_uptr first=*(qs_uptr *)((qs_uptr)rpt+0x1d0),end=*(qs_uptr *)((qs_uptr)rpt+0x1d8),cap=*(qs_uptr *)((qs_uptr)rpt+0x1e0);
 if(end<first||cap<end||(end-first)%8||(end-first)/8>512||(!first&&end))return;
 int count=(int)((end-first)/8);
 if(selected<0||selected>=count)return;
 ((void (*)(void *))(b+0x2e7e00))(form);
 *(int *)((qs_uptr)scene+0x294)=selected;
 void *sel_cell=((void **)first)[selected];
 void *sel_enter=child55(sel_cell,"btn_enter",b);
 if(sel_enter){
  void *sel_def=*(void **)((qs_uptr)sel_enter+0x1a0);
  if(sel_def){
   int sel_id=*(int *)sel_def;
   if(sel_id>0)*(int *)((qs_uptr)scene+0x280)=sel_id;
  }
 }
 void *animations=*(void **)((qs_uptr)scene+0x2a0);
 for(int i=0;i<count;i++){
  void *cell=((void **)first)[i];
  void *card=child55(cell,"btn_conquest",b),*enter=child55(cell,"btn_enter",b);
  if(card){
   if(animations)((void (*)(void *,void *))(b+0x1ecddc))(animations,card);
   /* 2e5534 sets an absolute position, not a relative animation offset. */
   *(float *)((qs_uptr)card+0xa0)=0.f;*(float *)((qs_uptr)card+0xa4)=0.f;
   *(unsigned char *)((qs_uptr)card+0x37)=1;
  }
  if(enter){
   *(float *)((qs_uptr)enter+0xa0)=0.f;*(float *)((qs_uptr)enter+0xa4)=0.f;
   *(float *)((qs_uptr)enter+0x158)=1.f;*(unsigned char *)((qs_uptr)enter+0x37)=1;
   if(animations)((void (*)(void *,void *))(b+0x1ecddc))(animations,enter);
   void *definition=*(void **)((qs_uptr)enter+0x1a0);
   int available=definition&&*(unsigned char *)((qs_uptr)definition+0x54);
   ((void (*)(void *,int))(b+0x2e5740))(enter,i==selected&&available);
  }
 }
}
