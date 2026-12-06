/* Card-pool presentation only; all selection, costs and draws stay stock. */
#include "ui50.h"
#include "release_profile73.h"
static qs_uptr ptr59(void *p,qs_uptr o){return *(qs_uptr *)((qs_uptr)p+o);}
static qs_u32 word59(void *p,qs_uptr o){return *(qs_u32 *)((qs_uptr)p+o);}
static void *child59(void *p,const char *id,qs_uptr b){return p?((void *(*)(void *,const char *))(b+0x2e51c4))(p,id):0;}
static void text59(void *form,const char *id,const char *text,qs_uptr b){
 void *v=child59(form,id,b);if(v)((void (*)(void *,const char *))(b+0x2eb5b8))(v,text);
}
static const char *string145(const void *p){const unsigned char *s=p;return *s&1?(const char *)ptr59((void *)p,16):(const char *)s+1;}
static int append145(char *to,unsigned *used,const char *s){
 if(!s)return 0;while(*s){if(*used>=222)return 0;to[(*used)++]=*s++;}to[*used]=0;return 1;
}
void luck_banner59(void *data,void *save,qs_uptr b){
 if(!data||!save)return;
 void *scene=(void *)ptr59((void *)b,0x16d2000),*form=scene?(void *)ptr59(scene,0x60):0;
 if(!form)return;
 void *pool=((void *(*)(void *))(b+0x17599d0))(data);
 void *image=child59(form,"luck_hero145",b);if(!pool||!image)return;
 void *target=((void *(*)(void *,qs_u32,int))(b+0x175523c))(save,word59(pool,0),0),*reward=0;
 if(target){
  qs_u32 id=word59(target,4);
  if(((int (*)(void *,void *,qs_u32))(b+0x17552ac))(data,pool,id))
   reward=((void *(*)(void *,qs_u32))(b+0x175520c))(data,id);
 }
 void *kernel=(void *)ptr59(scene,8);
 const char *path=reward?(const char *)reward+0x80:((const char *(*)(void *,void *))(b+0x175a220))(data,pool);
 const char *configured_name=0;char configured_art[224];unsigned length=0;
 /* Some upstream pools name a headliner which is not duplicated in their
  * reward JSON. Read its real general definition instead of showing the first
  * unrelated reward. No reward, probability, target or balance is changed. */
 if(!reward&&word59(pool,0x530)&&word59(pool,0x528)&&kernel){
  void *cfg=(void *)ptr59(kernel,0x168);
  void *general=cfg?((void *(*)(void *,qs_u32))(b+0x19c590))(cfg,word59(pool,0x528)):0;
  if(general&&append145(configured_art,&length,"image/generalphoto/")&&
     append145(configured_art,&length,string145((char *)general+56))&&append145(configured_art,&length,".png")){
   path=configured_art;configured_name=string145((char *)general+8);
  }
 }
 /* The preview helper returns a reward's image string. Its name is safe to
  * use only after checking the record lies inside the actual reward array. */
 if(!reward&&path){
  qs_uptr first=ptr59(data,8),candidate=(qs_uptr)path-0x80;qs_u32 n=word59(data,0);
  if(first&&n<=8192&&candidate>=first&&(candidate-first)%0x12c==0&&(candidate-first)/0x12c<n)reward=(void *)candidate;
 }
 int shown=((int (*)(void *,const char *))(b+0x1759a88))(image,path);
 /* A missing selected illustration falls back to this pool's actual preview,
  * never to the last pool or an unrelated fixed cover. */
 if(!shown){path=((const char *(*)(void *,void *))(b+0x175a220))(data,pool);
   shown=((int (*)(void *,const char *))(b+0x1759a88))(image,path);}
 const int *view=kernel?((const int *(*)(void *))(b+0x1dd9ec))(kernel):0;
 float width=view?view[0]:1280.f,height=view?view[1]:720.f;
 float maxw=width-640.f;if(maxw<360.f)maxw=360.f;if(maxw>820.f)maxw=820.f;
 float maxh=height-330.f;if(maxh<260.f)maxh=260.f;
 ((void (*)(void *,float,float))(b+0x1759b20))(image,maxw,maxh);
 void *old=child59(form,"luck_fallback_art",b);if(old)((void (*)(void *,int))(b+0x2e5740))(old,0);
 old=child59(form,"luck_selected_art87",b);if(old)((void (*)(void *,int))(b+0x2e5740))(old,0);
 const char *kind=word59(pool,0x52c)?"皮肤卡池":word59(pool,0x1538)?"指定将领卡池":"常驻将领卡池";
 text59(form,"luck_kind145",kind,b);
 text59(form,"luck_featured_name145",configured_name?configured_name:reward?(const char *)reward+0x1c:(const char *)pool+0x244,b);
 ((void (*)(void *))(b+0x2e7e00))(form);
}
void obtain_layout59(void *holder,qs_uptr b){
 void *image=child59(holder,"img_general",b);
 if(image)((void (*)(void *,float,float))(b+0x1759b20))(image,424.f,442.f);
 if(holder)((void (*)(void *))(b+0x2e7e00))(holder);
}
extern int identity59(qs_uptr);
int rank_limit59(void *cfg,qs_uptr b){
 /* Original maximum counts generic ranks; national aliases do not add tiers. */
 int n=((int (*)(void *))(b+0x366530))(cfg);
 /* 11–16 use the original handoff rows. Aliases never create extra tiers. */
 return n>16?16:n;
}
int rank_allowed59(void *g,qs_uptr b){
 void *rank=g?(void *)ptr59(g,0x80):0;if(!rank)return 0;
 qs_u32 level=word59(rank,0x20);
 return level>=1&&level<16;
}
