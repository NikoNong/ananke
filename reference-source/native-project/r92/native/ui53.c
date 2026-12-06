/* UI-only navigation memory. No disk/save mutation and no global vtable edit. */
#include "ui50.h"
_Static_assert(sizeof(Ui50)<=0x20000,"UI state exceeds mapped region");
static void *ptr53(void *p,qs_uptr off){return *(void **)((qs_uptr)p+off);}
static Ui50 *state53(qs_uptr b){Ui50 *u=(void *)(b+UI50_OFFSET);return u->magic==UI50_MAGIC&&u->version==UI50_VERSION?u:0;}
static void *viewer53(void *scene,qs_uptr b){
 void *form=ptr53(scene,0x60);
 return form?((void *(*)(void *,const char *))(b+0x2e51c4))(form,"gbox_conquest"):0;
}
static qs_u32 mode53(void *scene){return *(unsigned char *)((qs_uptr)scene+0x288)?1u:0u;}
void browser_capture59(void *scene,qs_uptr b){
 Ui50 *u=state53(b);
 if(u&&u->browser_owner53==(qs_uptr)scene){
  void *v=viewer53(scene,b);
  if(v){
   float offset=*(float *)((qs_uptr)v+0x238);
   if(offset<=0.f&&offset>-1000000.f){qs_u32 k=mode53(scene);u->browser_scroll53[k]=offset;u->browser_valid53[k]=1;}
  }
 }
}
void browser_close53(void *scene){
 qs_uptr b=ui_base50();browser_capture59(scene,b);
 /* Same virtual Close as this exact stock scene; preserve form destruction. */
 ((void (*)(void *))(b+0x1e6ad0))(scene);
}
void browser_bind53(void *scene,qs_uptr b){
 Ui50 *u=state53(b);if(!u||!scene)return;
 qs_uptr *old=ptr53(scene,0);
 /* 295778 is shared by scene subclasses. Only this known browser is owned. */
 if((qs_uptr)old!=b+0x8ccba8)return;
 if(old[8]!=b+0x1e6ad0||old[7]!=b+0x2b2be0)return;
 for(qs_u32 i=0;i<66;i++)u->browser_table53[i]=old[(int)i-2];
 u->browser_table53[2+8]=(qs_uptr)browser_close53;
 u->browser_owner53=(qs_uptr)scene;
 *(qs_uptr **)scene=u->browser_table53+2;
}
void browser_open53(void *scene,qs_uptr b){
 Ui50 *u=state53(b);if(!u||u->browser_owner53!=(qs_uptr)scene)return;
 qs_u32 k=mode53(scene);if(!u->browser_valid53[k])return;
 void *v=viewer53(scene,b),*form=ptr53(scene,0x60);if(!v||!form)return;
 ((void (*)(void *))(b+0x2e7e00))(form);
 /* ScrollTo expects a delta from the current offset. Use the stock clamp,
  * inertia cancellation and content layout after the new form is built. */
 float current=*(float *)((qs_uptr)v+0x238),desired=u->browser_scroll53[k];
 if(!(current<=0.f&&current>-1000000.f&&desired<=0.f&&desired>-1000000.f))return;
 float delta[2]={current-desired,0.f};
 ((void (*)(void *,float *,int))(b+0x2ee1e0))(v,delta,1);
}
