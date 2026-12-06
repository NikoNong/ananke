/* Open the stock country-confirmation scene, from a live conquest map only. */
#include "country_compat2937.h"
#include "ui50.h"
static qs_uptr p(void *v,qs_uptr n){return *(qs_uptr *)((qs_uptr)v+n);}
static qs_u32 w(void *v,qs_uptr n){return *(qs_u32 *)((qs_uptr)v+n);}
static Ui50 *state(qs_uptr b){Ui50 *u=(void *)(b+UI50_OFFSET);return u->magic==UI50_MAGIC&&u->version==UI50_VERSION?u:0;}
/* Flag lives in reserved Kb2912 state (no new mutable compiler storage). */
int kb2912_consume_direct_start(void);
unsigned kb2912_take_start_actor2928(qs_uptr b,qs_u32 seq,qs_u32 epoch);
int kb2916_diplomacy_prepare(qs_uptr scene,qs_u32 mode,qs_u32 runtime_id,qs_uptr b);
void country_layout52(void *scene,qs_uptr b){
 void *form=(void *)p(scene,0x60);if(!form)return;
 void *(*child)(void *,const char *)=(void *)(b+0x2e51c4);
 void (*margin)(void *,const float *)=(void *)(b+0x2e4e64);
 void *v=child(form,"btn_achievement");float r[4]={10,0,0,5};if(v)margin(v,r);
 v=child(form,"btn_junlue_country50");r[0]=134;if(v)margin(v,r);
 v=child(form,"btn_load");r[0]=394;if(v)margin(v,r);
}
void country_open52(void *scene,qs_uptr b){
 Ui50 *u=state(b);if(!u||!scene)return;
 qs_u32 e=__atomic_load_n(&u->country_epoch52,__ATOMIC_RELAXED)+1;if(!e)e=1;
 u->country_mode52=w(scene,0x294);
 if(u->country_request52!=u->country_ack52){u->country_result52=3;__atomic_store_n(&u->country_ack52,u->country_request52,__ATOMIC_RELEASE);}
 __atomic_store_n(&u->country_epoch52,e,__ATOMIC_RELEASE);
 __atomic_store_n(&u->country_owner52,(qs_uptr)scene,__ATOMIC_RELEASE);country_layout52(scene,b);
}
void country_close52(void *scene,qs_uptr b){
 Ui50 *u=state(b);if(u&&u->country_owner52==(qs_uptr)scene){__atomic_store_n(&u->country_owner52,0,__ATOMIC_RELEASE);__atomic_add_fetch(&u->country_epoch52,1,__ATOMIC_RELEASE);if(u->country_request52!=u->country_ack52){u->country_result52=3;__atomic_store_n(&u->country_ack52,u->country_request52,__ATOMIC_RELEASE);}}
}
void country_tick52(void *scene,qs_uptr b){
 Ui50 *u=state(b);if(!u||u->country_owner52!=(qs_uptr)scene)return;
 qs_u32 seq=__atomic_load_n(&u->country_request52,__ATOMIC_ACQUIRE);
 if(!seq||(seq&1)||seq==u->country_ack52)return;
 qs_u32 epoch=u->country_request_epoch52,mode=u->country_request_mode52,id=u->country_id52;
 __atomic_thread_fence(__ATOMIC_ACQUIRE);if(seq!=__atomic_load_n(&u->country_request52,__ATOMIC_ACQUIRE))return;
 int direct=kb2912_consume_direct_start();
 qs_u32 wanted=kb2912_take_start_actor2928(b,seq,epoch);if(!direct)wanted=0;
 u->country_result52=3;
 if(epoch!=u->country_epoch52||mode!=u->country_mode52||mode!=w(scene,0x294)||!id||id>=1000000u)goto done;
 void *kernel=(void *)p(scene,8);if(!kernel||!p(kernel,0x168))goto done;
 void *setting=((void *(*)(void *,qs_u32,qs_u32))(b+0x19eb5c))((void *)p(kernel,0x168),mode,id);
 /* Exactly the same selection flag check as stock map mouse-up. */
 if(!setting||(w(setting,0x14)+1u)<2u)goto done;
 void *manager=((void *(*)(void *,const char *))(b+0x1dd674))(kernel,"Country");if(!manager)goto done;
 qs_uptr begin=p(manager,0x28),end=p(manager,0x30);void *country=0;
 if(!begin||end<begin||(end-begin)%8||(end-begin)/8>8192)goto done;
 /* The preview map stores the actual CCountry it selected. Several BTLs
  * use one CountrySettings.Id for an empty placeholder and a live corps.
  * Prefer the selected map object when present in this manager. For list
  * starts prefer a corps that actually owns a plot to an empty placeholder. */
 void *picked=(void*)p(scene,0x2a0),*first=0,*first_land=0;
 qs_u32 matches=0;void *exact=0;
 for(qs_uptr it=begin;it<end;it+=8){
  void *candidate=*(void **)it,*definition=candidate?(void*)p(candidate,8):0;
  if(!definition||!country_same2937(mode,w(definition,0),id))continue;
  matches++;
  if(wanted&&w(candidate,0)==wanted&&it==begin+(qs_uptr)(wanted-1)*8)exact=candidate;
  if(!first)first=candidate;
  qs_uptr land=p(candidate,0x58);
  if(land&&land!=(qs_uptr)candidate+0x50){
   if(!first_land)first_land=candidate;
   if(candidate==picked){country=candidate;if(!wanted)break;}
  }
 }
 if(exact)country=exact;
 else if(wanted&&matches>1)goto done;
 if(!country)country=first_land?first_land:first;
 if(!country)goto done;
 /* UI requests use CountrySettings.Id; PlayerCountryID instead uses the
  * one-based country entity id from this live world's BTL records. The
  * original confirmation's OK callback passes *country, not its template.
  * Reject an invalid entity id before leaving the current country page. */
 qs_u32 runtime_id=w(country,0);
 if(!runtime_id||runtime_id>(end-begin)/8)goto done;
 *(void **)((qs_uptr)scene+0x2a0)=country;
 if(direct){
  if(!kb2916_diplomacy_prepare((qs_uptr)scene,mode,runtime_id,b))goto done;
  /* Stock form_conquestcountry btn_ok tails into 0x2be960(SceneConquest, mode, runtime_id).
   * The new 选国页 already shows the dossier, so skip SceneConquestCountry. */
  u->country_result52=1;__atomic_store_n(&u->country_ack52,seq,__ATOMIC_RELEASE);
  ((void (*)(void *,qs_u32,qs_u32))(b+0x2be960))(scene,mode,runtime_id);
  return;
 }
 {
  unsigned char params[0x130] __attribute__((aligned(16)));
  ((void (*)(void *))(b+0x36c8d8))(params);
  void *(*append)(void *,int,int)=(void *)p((void *)p(params,0),0x88);
  void *cell=append(params,8,8);if(!cell){((void (*)(void *))(b+0x36c944))(params);goto done;}
  *(void **)((qs_uptr)cell+8)=country;cell=append(params,0,4);
  if(!cell){((void (*)(void *))(b+0x36c944))(params);goto done;}
  *(qs_u32 *)((qs_uptr)cell+8)=mode;
  u->country_result52=1;__atomic_store_n(&u->country_ack52,seq,__ATOMIC_RELEASE);
  ((void (*)(void *,const char *,void *))(b+0x1df654))(kernel,"SceneConquestCountry",params);
  ((void (*)(void *))(b+0x36c944))(params);return;
 }
done:__atomic_store_n(&u->country_ack52,seq,__ATOMIC_RELEASE);
}
