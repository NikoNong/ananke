/* Scene-local, lazy portrait binding. No ownership/save/list order changes. */
#include "ui50.h"
#include "speed_protocol17.h"
_Static_assert(sizeof(Ui50)<=0x20000,"UI state exceeds mapped region");
extern void portrait_stock52(void *,void *);
static qs_uptr p52(void *p,qs_uptr n){return *(qs_uptr *)((qs_uptr)p+n);}
static Search48 *search52(qs_uptr b){Search48 *s=(void *)(b+QS_OFFSET);return s->magic==QS_MAGIC&&s->version==QS_VERSION?s:0;}
static Ui50 *valid52(qs_uptr b){
 Ui50 *u=(void *)(b+UI50_OFFSET);Search48 *s=search52(b);
 if(u->magic!=UI50_MAGIC||u->version!=UI50_VERSION||!s||!__atomic_load_n(&s->active,__ATOMIC_ACQUIRE)||!s->owner||s->reserved<1||s->reserved>3)return 0;
 if(u->portrait_owner52!=s->owner||u->portrait_epoch52!=s->epoch||!u->portrait_viewer52)return 0;
 return u;
}
void portraits_reset52(void *scene,qs_uptr b){
 Ui50 *u=(void *)(b+UI50_OFFSET);Search48 *s=search52(b);
 if(!s||u->magic!=UI50_MAGIC||u->version!=UI50_VERSION||s->owner!=(qs_uptr)scene||s->reserved<1||s->reserved>3)return;
 u->portrait_owner52=(qs_uptr)scene;u->portrait_epoch52=s->epoch;u->portrait_viewer52=p52(scene,s->reserved==2?0x290:s->reserved==3?0x278:0x2a8);u->portrait_count52=0;
 u->portrait_frame_valid149=0;
 for(qs_u32 i=0;i<1024;i++)u->portraits52[i].image=0;
}
static Portrait52 *entry52(Ui50 *u,void *image,int create){
 qs_uptr key=(qs_uptr)image;qs_u32 h=(qs_u32)((key>>4)^(key>>14))&1023u;
 for(qs_u32 i=0;i<1024;i++){
  Portrait52 *e=u->portraits52+((h+i)&1023u);
  if(e->image==key)return e;
  if(!e->image)return create?e:0;
 }
 return 0;
}
extern void portrait_definition_stock59(void *,void *);
static void bind59(void *image,void *general,qs_uptr b,int definition){
 Ui50 *u=valid52(b);qs_uptr ancestor=(qs_uptr)image;int belongs=0;
 if(u&&general&&(definition||p52(general,0x78)))for(qs_u32 i=0;ancestor&&i<16;i++){
  if(ancestor==u->portrait_viewer52){belongs=1;break;}
  ancestor=p52((void *)ancestor,0x118);
 }
 void (*stock)(void *,void *)=definition?portrait_definition_stock59:portrait_stock52;
 if(!belongs){stock(image,general);return;}
 Portrait52 *e=entry52(u,image,1);if(!e){stock(image,general);return;}
 *e=(Portrait52){(qs_uptr)image,definition?0:(qs_uptr)general,definition?(qs_uptr)general:p52(general,0x78),u->portrait_count52<4,(qs_u32)definition};
 u->portrait_count52++;
 if(e->loaded){stock(image,general);e->loaded=p52(image,0x1b8)||p52(image,0x1c0);}
 else{
  /* Repeater reuses widgets when switching army tabs. An old portrait must
   * not be shown under the next general's name while its texture is deferred. */
  ((void (*)(void *,const char *))(b+0x2ea57c))(image,"");
 }
}
void portrait_bind52(void *image,void *general,qs_uptr b){bind59(image,general,b,0);}
void portrait_definition59(void *image,void *definition,qs_uptr b){bind59(image,definition,b,1);}
void portrait_shop_begin59(void *scene,int category,qs_uptr b){
 if(*(int *)((qs_uptr)scene+0x2e0)==category)return;
 Search48 *s=search52(b);if(!s)return;
 if(s->owner!=(qs_uptr)scene||s->reserved!=3||!s->active)search_open_context50(scene,b,3);
 portraits_reset52(scene,b);
}
static int finite52(float f){return f>-10000000.f&&f<10000000.f;}
static qs_uptr portrait_clock149(qs_uptr b){long t[2]={0,0};if(((int(*)(int,long*))(b+0x159520))(1,t))return 0;return (qs_uptr)t[0]*1000000+(qs_uptr)t[1]/1000;}
static void load59(Portrait52 *e,qs_uptr b){
 void *image=(void *)e->image;
 if(e->reserved)portrait_definition_stock59(image,(void *)e->definition);
 else{
  void *g=(void *)e->general;qs_uptr previous=p52(g,0x78);
  *(qs_uptr *)((qs_uptr)g+0x78)=e->definition;portrait_stock52(image,g);
  *(qs_uptr *)((qs_uptr)g+0x78)=previous;
 }
 e->loaded=p52(image,0x1b8)||p52(image,0x1c0);
 ((void (*)(void *,int))(b+0x16ec844))(image,231);
}
void portraits_tick59(void *scene,qs_uptr b){
 Ui50 *u=valid52(b);if(!u||u->portrait_owner52!=(qs_uptr)scene)return;
 float *v=(float *)(u->portrait_viewer52+0xc0);unsigned loaded=0;
 if(!(v[2]>0.f&&v[3]>0.f))return;
 /* speed_tick may run several simulation updates before one render.
  * Its frame counter advances once per real engine frame, not per substep. */
 JunlueSpeed *speed=(void*)(b+JUNLUE_SPEED_OFFSET);
 qs_u32 frame=__atomic_load_n(&speed->frames,__ATOMIC_RELAXED);
 if(u->portrait_frame_valid149&&u->portrait_frame149==frame)return;
 u->portrait_frame149=frame;u->portrait_frame_valid149=1;
 qs_uptr started=portrait_clock149(b);
 for(qs_u32 i=0;i<1024&&loaded<2;i++){
  Portrait52 *e=u->portraits52+i;if(!e->image||e->loaded)continue;
  /* A texture-less CImage measures to zero. The stock clipping pass skips
   * its Draw entirely, so visibility must use the populated parent frame. */
  qs_uptr frame=p52((void *)e->image,0x118);if(!frame)continue;
  float *r=(float *)(frame+0xc0);int ok=1;
  for(unsigned j=0;j<4;j++)if(!finite52(r[j])||!finite52(v[j]))ok=0;
  if(!ok||r[2]<=0.f||r[3]<=0.f||r[0]+r[2]<=v[0]||r[0]>=v[0]+v[2]||r[1]+r[3]<=v[1]||r[1]>=v[1]+v[3])continue;
  load59(e,b);loaded++;
  qs_uptr stamp=portrait_clock149(b);if(stamp>=started&&stamp-started>=4000)break;
 }
 if(loaded)((void (*)(void *))(b+0x2e7e00))((void *)u->portrait_viewer52);
}
int portrait_draw52(void *image,qs_uptr b){
 Ui50 *u=valid52(b);if(!u||!image)return 1;
 Portrait52 *e=entry52(u,image,0);if(!e)return 1;
 float *r=(float *)((qs_uptr)image+0xc0),*v=(float *)(u->portrait_viewer52+0xc0);
 int reliable=1;for(qs_u32 i=0;i<4;i++)if(!finite52(r[i])||!finite52(v[i]))reliable=0;
 if(r[2]<=0.f||r[3]<=0.f||v[2]<=0.f||v[3]<=0.f)reliable=0;
 if(reliable&&(r[0]+r[2]<=v[0]||r[0]>=v[0]+v[2]||r[1]+r[3]<=v[1]||r[1]>=v[1]+v[3]))return 0;
 /* Decoding during Draw defeated the frame budget and made dragging hitch.
  * Tick loads the captured definition; Draw never performs asset I/O. */
 return e->loaded!=0;
}
