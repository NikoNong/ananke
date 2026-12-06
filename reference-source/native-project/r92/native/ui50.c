#include "raven_orders138.h"
#include "campaign_mission2922.h"
#include "raven_routes139.h"
#include "raven_extract140.h"
/* Native scene controls. Event callbacks enqueue UI actions; no Android view is
 * placed over the battlefield. Search edits only scene-owned display vectors. */
#include "ui50.h"
#include "gear50.h"
#include "campaign63.h"
#include "person_art74.h"
_Static_assert(sizeof(Ui50)<=0x19000,"campaign state must not overlap existing UI state");
/* Called only from the existing, already-guarded equipment stage. Identity is
 * read exactly; no inference, migration or marker write happens here. */
qs_u32 equipment_for50(qs_uptr base,qs_u32 general,qs_u32 original){
 qs_u32 desired=0;
 for(qs_u32 i=0;i<sizeof(gear50_table)/sizeof(gear50_table[0]);i++)if(gear50_table[i].general==general){desired=gear50_table[i].equipment;break;}
 if(!desired)return original;
 void *(*open)(const char *,const char *)=(void *)(base+0x1757438);
 qs_uptr (*read)(void *,qs_uptr,qs_uptr,void *)=*(void **)(base+0x8efe50);
 int (*close)(void *)=*(void **)(base+0x8f2008);
 void *f=open("ttzl-junlue.id","rb");if(!f)return original;
 unsigned char data[9]={0};qs_uptr n=read(data,1,9,f);close(f);
 const unsigned char expected[8]={'J','L','2','6','J','L','I','D'};if(n!=8)return original;
 for(qs_u32 i=0;i<8;i++)if(data[i]!=expected[i])return original;
 return desired;
}
extern void search_open48(void *,qs_uptr);
extern void search_close48(void *,qs_uptr);
extern qs_u32 search_id48(void *);
static qs_uptr p50(void *p,qs_uptr at){return *(qs_uptr *)((qs_uptr)p+at);}
static qs_u32 w50(void *p,qs_uptr at){return *(qs_u32 *)((qs_uptr)p+at);}
static void setp50(void *p,qs_uptr at,qs_uptr v){*(qs_uptr *)((qs_uptr)p+at)=v;}
/* All stock equipment screens use Equipment_<id>.png. Intercept only our
 * reserved names; every original image retains the author's image loader. */
int equipment_image50(void *image,const char *name,qs_uptr base){
 const char prefix[]="Equipment_";qs_u32 id=0,i=0;
 if(name){while(prefix[i]&&name[i]==prefix[i])i++;
  if(!prefix[i]){qs_u32 n=0;while(name[i]>='0'&&name[i]<='9'&&n<6){id=id*10u+(qs_u32)(name[i++]-'0');n++;}
   if(name[i]!='.'||name[i+1]!='p'||name[i+2]!='n'||name[i+3]!='g'||name[i+4])id=0;
  }
 }
 if(id>=25001&&id<=25024){
  char path[]="image_junlue/weapon_25000.png";path[24]=(char)('0'+id%10);path[23]=(char)('0'+(id/10)%10);
  float rect[6]={0,0,0,0,0,0};return ((int (*)(void *,const char *,float *,int))(base+0x2ea7b8))(image,path,rect,0);
 }
 return ((int (*)(void *,const char *))(base+0x75c70a0))(image,name);
}
/* Dedicated art for military signature skills; Type and combat definitions are
 * deliberately left intact. Stock decorated icons carry a 12px anchor offset.
 * Each CImage owns its drawable instance, so normalize this instance only. */
int skill_image50(void *image,const char *name,void *definition,qs_uptr base){
 const char *path=0;char special[]="image_junlue/special_01.png";char signature[]="image_junlue/signature_800000.png";qs_u32 id=definition?w50(definition,0):0;
 qs_u32 type=definition?w50(definition,0x20):0;
 for(qs_u32 i=0;i<sizeof(person_art74)/sizeof(person_art74[0]);i++)if(id==person_art74[i][0]){id=person_art74[i][1];break;}
 if(id>=700001u&&id<=700524u&&type>=9001u&&type<=9024u){qs_u32 n=type-9000u;special[21]=(char)('0'+n/10);special[22]=(char)('0'+n%10);path=special;}
 if(id>=800000u&&id<899000u){
  /* The six-digit signature ID is an artwork key, never a replacement Type.
   * Stack text avoids absolute pointer tables in the relocated game module. */
  qs_u32 value=id;for(int i=28;i>=23;i--){signature[i]=(char)('0'+value%10u);value/=10u;}path=signature;
 }
 int result;
 if(path){float rect[6]={0,0,0,0,0,0};result=((int (*)(void *,const char *,float *,int))(base+0x2ea7b8))(image,path,rect,0);
  /* An unavailable resource must not leave the previous general's icon. */
  if(!result&&path==signature)result=((int (*)(void *,const char *))(base+0x2ea954))(image,name);
 }
 else result=((int (*)(void *,const char *))(base+0x2ea954))(image,name);
 qs_uptr drawable=p50(image,0x1c0);if(drawable){*(qs_u32 *)(drawable+0x3c)=0;*(qs_u32 *)(drawable+0x40)=0;}
 ((void (*)(void *,int))(base+0x2e5740))(image,1);
 return result;
}
static Search48 *qs50(qs_uptr b){Search48 *s=(void *)(b+QS_OFFSET);return s->magic==QS_MAGIC&&s->version==QS_VERSION?s:0;}
static Ui50 *ui50(qs_uptr b){Ui50 *s=(void *)(b+UI50_OFFSET);return s->magic==UI50_MAGIC&&s->version==UI50_VERSION?s:0;}
static void shop_snapshot50(void *,qs_uptr);
static void command50(qs_u32 command,qs_u32 id,qs_u32 context,qs_u32 epoch,qs_u32 unit,qs_u32 battle){
 Ui50 *s=ui50(ui_base50());if(!s)return;
 qs_u32 n=(__atomic_load_n(&s->command_seq,__ATOMIC_RELAXED)+2u)&0x7ffffffeu;if(!n)n=2;
 __atomic_store_n(&s->command_seq,n-1,__ATOMIC_RELEASE);
 s->command=command;s->command_id=id;s->command_context=context;s->command_epoch=epoch;
 s->command_unit=unit;s->command_battle=battle;
 __atomic_store_n(&s->command_seq,n,__ATOMIC_RELEASE);
}
static void guide50(void *kernel,void *scene,qs_u32 action){
 qs_uptr b=ui_base50();Search48 *s=qs50(b);if(!kernel)return;
 qs_u32 (*integer)(void *,const char *)=(void *)(b+0x1ddc9c);
 void *(*object)(void *,const char *)=(void *)(b+0x1dd674);
 qs_u32 battle=integer(kernel,"BattleMode"),mode=integer(kernel,"BattleIdent"),country=integer(kernel,"PlayerCountryID"),unit=0,epoch=0;
 if(battle!=2){mode=0;country=0;}
 if(action==3)country=0;
 if(action==6){mode=0;country=0;action=3;}
 if(action==7){if(battle!=2||!campaign_open63(kernel,b))return;}
 if(action==5){
  if(!s||s->owner!=(qs_uptr)scene||s->reserved!=1||!__atomic_load_n(&s->active,__ATOMIC_ACQUIRE))return;
  epoch=s->epoch;void *map=object(kernel,"Map");void *tile=map?(void *)p50(map,0x60):0;
  void *army=tile?(void *)p50(tile,0x128):0;void *definition=army?(void *)p50(army,8):0;
  if(definition){qs_u32 id=w50(definition,0);if(id>0&&id<1000000u)unit=id;}
 }
 command50(action,mode,country,epoch,unit,battle);
}
static void menu50(void *kernel,void *element,void *scene){(void)element;guide50(kernel,scene,1);}
static void team50(void *kernel,void *element,void *scene){(void)element;guide50(kernel,scene,4);}
static void council63(void *kernel,void *element,void *scene){kernel=(void *)((qs_uptr)kernel&0x00fffffffffffffful);scene=(void *)((qs_uptr)scene&0x00fffffffffffffful);(void)element;if(scene&&((int (*)(void *))(ui_base50()+0x1e8ae4))(scene)){if(!campaign_mission_open2922((R92P)scene,(R92P)kernel,ui_base50())&&!raven_extract_open140((R92P)scene,(R92P)kernel,ui_base50())&&!raven_routes_open139((R92P)scene,(R92P)kernel,ui_base50())&&!raven_orders_open138((R92P)scene,(R92P)kernel,ui_base50()))guide50(kernel,scene,7);}}
/* Read only on the engine thread. The Android help view receives IDs, never
 * pointers or authority to apply a country change. Stock confirmation remains. */
static void country_help69(void *kernel,void *element,void *scene){
 (void)element;qs_uptr b=ui_base50();if(!kernel||!scene)return;
 void *owner=(void *)p50(scene,0x2e0);if(!owner||p50((void *)(b+0x16d1020),0)!=(qs_uptr)owner)return;
 qs_uptr world=p50(owner,0x140);if(!world)return;
 void *country=((void *(*)(void *))(b+0x1b7578))((void *)world);qs_uptr def=country?p50(country,8):0;
 command50(8,*(qs_u32 *)(b+0x16d1050),def?w50((void *)def,0):0,0,0,2);
}
void battle_controls69(void *form,qs_u32 mode,qs_uptr base){
 if(!form)return;void *control=((void *(*)(void *,const char *))(base+0x2e51c4))(form,"btn_junlue_council63");
 qs_uptr k=p50((void *)(base+0x94edc0),0)&0x00fffffffffffffful,world=k?((qs_uptr (*)(qs_uptr,const char *))(base+0x1dd674))(k,"Battle"):0;
 world&=0x00fffffffffffffful;
 qs_u32 id=world?w50((void *)world,0x1f8):0;
 int supported=campaign_mission_supported2922(id);
 if(control)((void (*)(void *,int))(base+0x2e5740))(control,(mode==1||mode==2)&&supported);
}
static void appoint50(void *kernel,void *element,void *scene){(void)element;guide50(kernel,scene,5);}
static void country50(void *kernel,void *element,void *scene){
 (void)kernel;(void)element;Ui50 *u=ui50(ui_base50());
 if(u&&u->country_owner52==(qs_uptr)scene&&u->country_mode52)command50(3,u->country_mode52,0,u->country_epoch52,0,2);
}
static void browse50(void *kernel,void *element,void *scene){(void)element;guide50(kernel,scene,6);}
static void query50(void *kernel,void *element,void *scene){
 (void)kernel;(void)element;qs_uptr b=ui_base50();Search48 *s=qs50(b);
 if(s&&s->owner==(qs_uptr)scene&&s->reserved==3)shop_snapshot50(scene,b);
 if(s&&s->owner==(qs_uptr)scene&&__atomic_load_n(&s->active,__ATOMIC_ACQUIRE))command50(2,0,s->reserved?s->reserved:1,s->epoch,0,0);
}
static void person74(void *kernel,void *element,void *scene){
 (void)kernel;(void)element;Search48 *s=qs50(ui_base50());
 if(s&&s->owner==(qs_uptr)scene&&s->reserved==2&&__atomic_load_n(&s->active,__ATOMIC_ACQUIRE))command50(9,0,2,s->epoch,0,0);
}
/* Register after the stock scene initializer has installed its own handlers. */
void ui_bind50(void *scene,qs_uptr base,int search){
 if(!ui50(base)||!scene)return;
 void (*bind)(void *,int,const char *,void (*)(void *,void *,void *))=(void *)(base+0x1e5ba0);
 if(search==5){raven_orders_bind138((R92P)scene,base);bind(scene,0,"btn_junlue_council63",council63);bind(scene,0,"btn_country_help69",country_help69);return;}
 if(search==4){settings_bind52(scene,base);return;}
 if(search==3){browser_bind53(scene,base);return;}
 if(search==2){bind(scene,0,"btn_junlue_country50",country50);return;}
 bind(scene,0,search?"btn_junlue_search50":"btn_junlue_home50",search?query50:menu50);
 bind(scene,0,"btn_junlue_team50",search?appoint50:team50);
 if(search==1)bind(scene,0,"btn_person74",person74);

}
static int match50(Search48 *s,qs_u32 id){
 if(!s->accepted_mode)return 1;qs_u32 lo=0,hi=s->accepted_count;
 while(lo<hi){qs_u32 mid=lo+(hi-lo)/2;if(s->accepted[mid]<id)lo=mid+1;else hi=mid;}
 return lo<s->accepted_count&&s->accepted[lo]==id;
}
static qs_u32 begin_snapshot50(Search48 *s){qs_u32 n=__atomic_load_n(&s->snapshot_seq,__ATOMIC_RELAXED);if(n&1)n++;__atomic_store_n(&s->snapshot_seq,n+1,__ATOMIC_RELEASE);return n;}
static void end_snapshot50(Search48 *s,qs_u32 n,qs_u32 total,qs_u32 shown){s->total=total;s->shown=shown;__atomic_store_n(&s->snapshot_seq,n+2,__ATOMIC_RELEASE);__atomic_store_n(&s->active,1,__ATOMIC_RELEASE);}
void search_bank_filter50(void *scene,qs_uptr base){
 Search48 *s=qs50(base);if(!s)return;
 /* Headquarters Resume rebuilds the list without calling Open. The tavern
  * owns the shared search/portrait snapshot meanwhile. Reacquire it before
  * publishing rows and before the stock repeater binds every portrait. */
 if(s->owner!=(qs_uptr)scene||s->reserved!=2)search_open_context50(scene,base,2);
 if(s->owner!=(qs_uptr)scene||s->reserved!=2)return;
 qs_uptr begin=p50(scene,0x298),end=p50(scene,0x2a0),cap=p50(scene,0x2a8);
 if(end<begin||cap<end||(end-begin)%8||(end-begin)/8>QS_MAX||(!begin&&end)){s->result=4;__atomic_store_n(&s->active,0,__ATOMIC_RELEASE);return;}
 qs_u32 n=(end-begin)/8,shown=0,seq=begin_snapshot50(s);
 for(qs_u32 i=0;i<n;i++){
  void *g=((void **)begin)[i];qs_u32 id=search_id48(g),definition=0;
  if(g){void *d=(void *)p50(g,0x78);if(d)definition=w50(d,0);}
  s->rows[i]=(SearchRow48){id,definition,0};
  if(match50(s,id))((void **)begin)[shown++]=g;
 }
 setp50(scene,0x2a0,begin+8ul*shown);end_snapshot50(s,seq,n,shown);
 portraits_reset52(scene,base);
}
static int shop_valid50(Ui50 *u,void *scene){
 if(!u->shop_valid||u->shop_owner!=(qs_uptr)scene||u->shop_tabs>UI50_SHOP_TABS||u->shop_count>QS_MAX)return 0;
 for(qs_u32 i=0;i<u->shop_tabs;i++){
  ShopTab50 *t=u->tabs+i;qs_uptr end=p50((void *)t->vector,8);
  if(p50((void *)t->vector,0)!=t->begin||p50((void *)t->vector,16)!=t->capacity||end<t->begin||end>t->capacity||t->start+t->count>u->shop_count)return 0;
 }
 return 1;
}
static void shop_restore50(Ui50 *u,void *scene){
 if(!shop_valid50(u,scene))return;
 for(qs_u32 j=0;j<u->shop_tabs;j++){
  ShopTab50 *t=u->tabs+j;for(qs_u32 i=0;i<t->count;i++)((qs_uptr *)t->begin)[i]=u->shop_items[t->start+i];
  setp50((void *)t->vector,8,t->begin+8ul*t->count);t->shown=t->count;
 }
}
static int shop_capture50(void *scene,qs_uptr base){
 Ui50 *u=ui50(base);Search48 *s=qs50(base);if(!u||!s)return 0;
 u->shop_valid=0;u->shop_owner=(qs_uptr)scene;u->shop_tabs=0;u->shop_count=0;u->shop_initial_tab=w50(scene,0x2e0);
 qs_uptr stack[UI50_SHOP_TABS],seen[UI50_SHOP_TABS];qs_u32 depth=0,visited=0;qs_uptr node=p50(scene,0x2b8);
 while(node||depth){
  while(node){
   if(depth>=UI50_SHOP_TABS||visited>=UI50_SHOP_TABS)return 0;
   for(qs_u32 i=0;i<visited;i++)if(seen[i]==node)return 0;
   seen[visited++]=node;stack[depth++]=node;node=p50((void *)node,0);
  }
  node=stack[--depth];qs_u32 key=w50((void *)node,0x20);qs_uptr vec=node+0x28;
  qs_uptr begin=p50((void *)vec,0),end=p50((void *)vec,8),cap=p50((void *)vec,16);
  if(key<1||key>5||end<begin||cap<end||(end-begin)%8||(!begin&&end)||(end-begin)/8>QS_MAX-u->shop_count)return 0;
  qs_u32 n=(end-begin)/8;ShopTab50 *tab=u->tabs+u->shop_tabs++;
  *tab=(ShopTab50){vec,begin,cap,key,u->shop_count,n,n};
  for(qs_u32 i=0;i<n;i++){
   /* Stock recruitment pads each category to complete eight-card pages.
    * A null entry is an empty slot, not a corrupt GeneralSettings record. */
   qs_uptr d=((qs_uptr *)begin)[i];if(d&&(!w50((void *)d,0)||w50((void *)d,0)>=1000000u))return 0;
   u->shop_items[u->shop_count++]=d;
  }
  node=p50((void *)node,8);
 }
 if(!u->shop_tabs)return 0;u->shop_valid=1;return 1;
}
static void shop_snapshot50(void *scene,qs_uptr base){
 Ui50 *u=ui50(base);Search48 *s=qs50(base);if(!u||!s||!shop_valid50(u,scene))return;
 qs_u32 seq=begin_snapshot50(s),shown=0,total=0;void *manager=(void *)p50(scene,0x290);
 void *(*owned)(void *,qs_u32)=(void *)(base+0x1c8d58);
 for(qs_u32 i=0;i<u->shop_count;i++){
  if(!u->shop_items[i])continue;
  qs_u32 id=w50((void *)u->shop_items[i],0);s->rows[total++]=(SearchRow48){id,id,manager&&owned(manager,id)?0u:2u};
 }
 for(qs_u32 i=0;i<u->shop_tabs;i++){
  ShopTab50 *t=u->tabs+i;qs_uptr end=p50((void *)t->vector,8);
  for(qs_uptr at=t->begin;at<end;at+=8)if(*(qs_uptr *)at)shown++;
 }
 end_snapshot50(s,seq,total,shown);
}
void search_open_context50(void *scene,qs_uptr base,int kind){
 Search48 *s=qs50(base);Ui50 *u=ui50(base);if(!s||!u)return;
 /* A scene can reopen without being destroyed (e.g. returning from details).
  * Restore even the same owner before taking a new full catalogue snapshot. */
 if(u->shop_owner){shop_restore50(u,(void *)u->shop_owner);u->shop_valid=0;u->shop_owner=0;}
 search_open48(scene,base);s->reserved=(qs_u32)kind;
 if(kind==3){if(shop_capture50(scene,base))shop_snapshot50(scene,base);else s->result=4;
  if(u->portrait_owner52==(qs_uptr)scene)u->portrait_epoch52=s->epoch;
 }
}
void search_close_context50(void *scene,qs_uptr base){
 Ui50 *u=ui50(base);if(u&&u->shop_owner==(qs_uptr)scene){shop_restore50(u,scene);u->shop_valid=0;u->shop_owner=0;}
 search_close48(scene,base);
}
int search_shop_apply50(void *scene,qs_uptr base){
 Ui50 *u=ui50(base);Search48 *s=qs50(base);if(!u||!s||!shop_valid50(u,scene))return 0;
 qs_u32 current=w50(scene,0x2e0),first=0,chosen=0;
 for(qs_u32 j=0;j<u->shop_tabs;j++){
  ShopTab50 *t=u->tabs+j;qs_u32 shown=0;
  for(qs_u32 i=0;i<t->count;i++){qs_uptr d=u->shop_items[t->start+i];if(d&&match50(s,w50((void *)d,0)))((qs_uptr *)t->begin)[shown++]=d;}
  /* The native dot/page count divides the vector length by eight. Keep
   * padding in the display vector while excluding it from search results. */
  qs_u32 padded=(shown+7u)&~7u;
  if(padded>(t->capacity-t->begin)/8)padded=shown;
  for(qs_u32 i=shown;i<padded;i++)((qs_uptr *)t->begin)[i]=0;
  setp50((void *)t->vector,8,t->begin+8ul*padded);t->shown=shown;
  if(shown&&!first)first=t->key;if(shown&&current==t->key)chosen=current;
 }
 if(!s->accepted_mode)chosen=u->shop_initial_tab;
 if(chosen<1||chosen>5)chosen=first?first:1;
 *(qs_u32 *)((qs_uptr)scene+0x2e0)=0;
 ((void (*)(void *,int))(base+0x29843c))(scene,(int)chosen);
 shop_snapshot50(scene,base);return 1;
}
