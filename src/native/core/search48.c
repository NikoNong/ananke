/* Read-only game data; only the selection scene's temporary display vector is
 * filtered. No headquarters, recruitment, equipment, save, or startup writes. */
#include "search48.h"
#include "ui50.h"
static qs_uptr getp(void *p,qs_uptr n){return *(qs_uptr *)((qs_uptr)p+n);}
static qs_u32 getw(void *p,qs_uptr n){return *(qs_u32 *)((qs_uptr)p+n);}
static Search48 *state48(qs_uptr base){return (Search48 *)(base+QS_OFFSET);}
static qs_u32 load48(qs_u32 *v){return __atomic_load_n(v,__ATOMIC_ACQUIRE);}
static void store48(qs_u32 *v,qs_u32 n){__atomic_store_n(v,n,__ATOMIC_RELEASE);}
static int valid48(Search48 *s){return s->magic==QS_MAGIC&&s->version==QS_VERSION;}
/* Same checksum as the original General ID read at 0x25a33c; never hang on a
 * bad object (the stock accessor loops on checksum failure). */
qs_u32 search_id48(void *p){
 if(!p)return 0;
 qs_u32 seed=getw(p,16),id=(seed+0x24d4e5u)^getw(p,(seed&3u)*4u),h=0;
 for(unsigned i=0;i<4;i++)h=h*131u+((id>>(i*8))&255u);
 return (h^(qs_u32)(qs_uptr)p)==getw(p,20)&&id>0&&id<1000000u?id:0;
}
void search_open48(void *scene,qs_uptr base){
 Search48 *s=state48(base);if(!valid48(s))return;
 store48(&s->active,0);s->owner=(qs_uptr)scene;
 qs_u32 epoch=s->epoch+1u;if(!epoch)epoch=1;s->epoch=epoch;
 s->accepted_seq=0;s->accepted_count=0;s->accepted_mode=0;s->applied_seq=0;s->result=0;
 s->total=0;s->shown=0;s->reserved=1;store48(&s->heartbeat,1);
}
void search_close48(void *scene,qs_uptr base){
 Search48 *s=state48(base);if(!valid48(s)||s->owner!=(qs_uptr)scene)return;
 store48(&s->active,0);s->owner=0;s->epoch++;s->total=0;s->shown=0;s->result=3;
}
static int match48(Search48 *s,qs_u32 id){
 if(!s->accepted_mode)return 1;
 qs_u32 lo=0,hi=s->accepted_count;
 while(lo<hi){qs_u32 m=lo+(hi-lo)/2;if(s->accepted[m]<id)lo=m+1;else hi=m;}
 return lo<s->accepted_count&&s->accepted[lo]==id;
}
int search_filter48(void *scene,qs_uptr base,int owned){
 Search48 *s=state48(base);if(!valid48(s)||s->owner!=(qs_uptr)scene)return owned;
 qs_uptr begin=getp(scene,0x270),end=getp(scene,0x278),capacity=getp(scene,0x280);
 if(end<begin||capacity<end||(end-begin)%8||(end-begin)/8>QS_MAX||(!begin&&end)){
  store48(&s->active,0);s->result=4;return owned;
 }
 qs_u32 n=(end-begin)/8,own=owned<0?0:(qs_u32)owned;if(own>n)own=n;
 qs_uptr locked=getp(scene,0x288),locked_end=getp(scene,0x290);
 qs_u32 locked_count=0;
 if(locked&&locked_end>=locked&&(locked_end-locked)%4==0&&(locked_end-locked)/4<=QS_MAX)locked_count=(locked_end-locked)/4;
 qs_u32 seq=load48(&s->snapshot_seq);if(seq&1)seq++;store48(&s->snapshot_seq,seq+1);
 qs_u32 shown=0,shown_owned=0;
 for(qs_u32 i=0;i<n;i++){
  void *g=((void **)begin)[i];qs_u32 id=search_id48(g),definition=0,flags=i>=own?2u:0u;
  if(g){void *d=(void *)getp(g,0x78);if(d)definition=getw(d,0);}
  for(qs_u32 j=0;j<locked_count;j++)if(((qs_u32 *)locked)[j]==id){flags|=1u;break;}
  s->rows[i]=(SearchRow48){id,definition,flags};
  if(match48(s,id)){((void **)begin)[shown++]=g;if(i<own)shown_owned++;}
 }
 s->total=n;s->shown=shown;
 *(qs_uptr *)((qs_uptr)scene+0x278)=begin+8ul*shown;
 store48(&s->snapshot_seq,seq+2);store48(&s->active,1);
 portraits_reset52(scene,base);
 return (int)shown_owned;
}
extern void pool_motion149(void *,qs_uptr);
/* Runs on this scene's normal game-thread update, never during startup. */
void search_tick48(void *scene,qs_uptr base){
 Search48 *s=state48(base);if(!valid48(s)||s->owner!=(qs_uptr)scene||!load48(&s->active))return;
 store48(&s->heartbeat,load48(&s->heartbeat)+1);
 pool_motion149(scene,base);
 portraits_tick59(scene,base);
 qs_u32 q=load48(&s->request_seq);if(!q||(q&1)||q==s->applied_seq)return;
 if(s->request_epoch!=s->epoch){s->result=3;store48(&s->applied_seq,q);return;}
 qs_u32 n=s->request_count,mode=s->request_mode;if(n>QS_MAX||mode>1){s->result=4;store48(&s->applied_seq,q);return;}
 for(qs_u32 i=0;i<n;i++){
  qs_u32 id=s->requested[i];
  if(!id||id>=1000000u||(i&&id<=s->scratch[i-1])){s->result=4;store48(&s->applied_seq,q);return;}
  s->scratch[i]=id;
 }
 __atomic_thread_fence(__ATOMIC_ACQUIRE);
 if(q!=load48(&s->request_seq)||s->request_epoch!=s->epoch)return;
 for(qs_u32 i=0;i<n;i++)s->accepted[i]=s->scratch[i];
 s->accepted_seq=q;s->accepted_count=n;s->accepted_mode=mode;
 /* The original builder reconstructs from its manager, so clearing search
  * restores the complete list instead of reusing a previously filtered vector. */
 qs_u32 kind=s->reserved?s->reserved:1;
 if(kind==3){
  if(!search_shop_apply50(scene,base)){s->result=4;store48(&s->applied_seq,q);return;}
 }else{
  void (*build)(void *)=(void *)(base+(kind==2?0x296064:0x259790));
  build(scene);
 }
 if(!load48(&s->active)){s->result=4;store48(&s->applied_seq,q);return;}
 if(kind==2)((void (*)(void *,int))(base+0x29632c))(scene,0);
 else if(kind==1)((void (*)(void *))(base+0x2599cc))(scene);
 /* Cancel horizontal swipe animation and reset this viewer's visual offset. */
 *(qs_u32 *)((qs_uptr)scene+(kind==2?0x2bc:kind==3?0x2e8:0x2a0))=0;
 void *viewer=(void *)getp(scene,kind==2?0x290:kind==3?0x278:0x2a8);
 if(viewer){float delta[2]={*(float *)((qs_uptr)viewer+0x238),*(float *)((qs_uptr)viewer+0x23c)};
  void (*scroll)(void *,const float *,int)=(void *)(base+0x2ee1e0);scroll(viewer,delta,1);}
 s->result=1;store48(&s->applied_seq,q);
}
