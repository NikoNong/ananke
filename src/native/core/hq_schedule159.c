/* The shipped HQ uses 774047c/7740788, not the older generic portrait queue.
 * Keep its owner/config/loaded markers and original skin renderer, but move
 * decoding out of list construction and budget it once per engine frame.
 * No game-state, roster-order, save, animation-clock or input changes. */
#include "ui50.h"
#include "speed_protocol17.h"
typedef qs_uptr P;
typedef qs_u32 U;
_Static_assert(sizeof(Ui50)<=0x20000,"UI state exceeds mapped region");
extern int hq_range157(P,int*,int*);
static P clean(P p){return p&0x00fffffffffffffful;}
static P ptr(P p,U n){return p?clean(*(P*)(p+n)):0;}
static P child(P p,const char *name,P b){return p?clean(((P(*)(P,const char*))(b+0x2e51c4))(p,name)):0;}
static void visible(P p,int yes,P b){if(p)((void(*)(P,int))(b+0x2e5740))(p,yes);}
static U shown(P p){for(U n=0;p&&n<32;n++,p=ptr(p,0x118))if(!*(unsigned char*)(p+0x154))return 0;return !p;}
static P clock159(P b){long t[2]={0,0};if(((int(*)(int,long*))(b+0x159520))(1,t))return 0;return (P)t[0]*1000000+(P)t[1]/1000;}
static HqSchedule159 *state(P b){Ui50*u=(void*)(b+UI50_OFFSET);return u->magic==UI50_MAGIC&&u->version==UI50_VERSION?&u->hq159:0;}
static int marks(P image,P *owner,P *config,P *loaded,P b){
 int ok=((int(*)(P,P*,P*,P*))(b+0x7740544))(image,owner,config,loaded);
 *owner=clean(*owner);*config=clean(*config);*loaded=clean(*loaded);return ok&&*owner&&*config&&*loaded;
}
__attribute__((used)) void hq_bind159(P image,P general,P scene,U index){
 (void)index;image=clean(image);general=clean(general);scene=clean(scene);if(!image)return;
 P b=ui_base50(),owner=0,config=0,loaded=0;HqSchedule159*s=state(b);
 if(!general){visible(image,0,b);return;}
 if(!s||!marks(image,&owner,&config,&loaded,b)){
  ((void(*)(P,P))(b+0x1d4388))(image,general);visible(image,1,b);return;
 }
 *(P*)(owner+0x1a0)=general;*(P*)(config+0x1a0)=ptr(general,0x78);*(P*)(loaded+0x1a0)=0;
 s->dirty++;s->complete=0;visible(image,0,b);
}
static int onscreen(P cell,P viewer){
 float*r=(void*)(cell+0xc0),*v=(void*)(viewer+0xc0);
 for(U i=0;i<4;i++)if(!(r[i]>-100000000.f&&r[i]<100000000.f&&v[i]>-100000000.f&&v[i]<100000000.f))return 1;
 if(r[2]<=0.f||r[3]<=0.f||v[2]<=0.f||v[3]<=0.f)return 1;
 return r[0]+r[2]>v[0]&&r[0]<v[0]+v[2]&&r[1]+r[3]>v[1]&&r[1]<v[1]+v[3];
}
/* Resolve only current, still-owned bindings. A reused cell must never show
 * a prior general while a new card is waiting for its texture. */
static P candidate(P cell,P begin,U count,U index,P *out_image,P *out_loaded,P *out_config,P b){
 P button=child(cell,"btn_general",b),g=ptr(button,0x1a0);if(!g)return 0;
 if(ptr(begin,index*8)!=g){U j=0;while(j<count&&ptr(begin,j*8)!=g)j++;if(j==count)return 0;}
 P image=child(cell,"img_general",b),owner=0,config=0,loaded=0;if(!image||!marks(image,&owner,&config,&loaded,b))return 0;
 if(ptr(loaded,0x1a0)||ptr(owner,0x1a0)!=g||!ptr(config,0x1a0))return 0;
 *out_image=image;*out_loaded=loaded;*out_config=ptr(config,0x1a0);return g;
}
__attribute__((used)) void hq_tick159(P scene){
 scene=clean(scene);if(!scene)return;P b=ui_base50();HqSchedule159*s=state(b);if(!s)return;
 P rep=ptr(scene,0x280),viewer=ptr(scene,0x290);if(!rep||!viewer||!shown(viewer))return;
 int lo,hi;if(!hq_range157(scene,&lo,&hi))return;
 P begin=ptr(scene,0x298),end=ptr(scene,0x2a0),cells=ptr(rep,0x1d0),cells_end=ptr(rep,0x1d8);
 if(!begin||end<begin||(end-begin)%8||end-begin>0x80000||!cells||cells_end<cells||(cells_end-cells)%8)return;
 U count=(end-begin)/8,ncells=(cells_end-cells)/8;if(!count||ncells>65536)return;
 if(lo<0)lo=0;if((U)hi>count)hi=count;if((U)hi>ncells)hi=ncells;if(hi<=lo)return;
 U frame=__atomic_load_n(&((JunlueSpeed*)(b+JUNLUE_SPEED_OFFSET))->frames,__ATOMIC_RELAXED);
 if(s->owner!=scene||s->viewer!=viewer||s->repeater!=rep||s->begin!=begin||s->end!=end){
  s->owner=scene;s->viewer=viewer;s->repeater=rep;s->begin=begin;s->end=end;s->complete=0;s->frame_valid=0;
 }
 if(s->frame_valid&&s->frame==frame)return;
 s->frame=frame;s->frame_valid=1;
 if(s->complete&&s->first==(U)lo&&s->last==(U)hi&&s->seen_dirty==s->dirty)return;
 s->first=lo;s->last=hi;s->seen_dirty=s->dirty;s->complete=0;
 P start=clock159(b);U decoded=0;
 /* Pass 0 services visible rows; pass 1 warms the adjacent range. */
 for(U pass=0;pass<2;pass++)for(U i=lo;i<(U)hi;i++){
  P cell=ptr(cells,i*8);if(!cell||onscreen(cell,viewer)!=(pass==0))continue;
  P image=0,loaded=0,config=0,g=candidate(cell,begin,count,i,&image,&loaded,&config,b);if(!g)continue;
  P previous=*(P*)(g+0x78);*(P*)(g+0x78)=config;
  ((void(*)(P,P))(b+0x1d4388))(image,g);*(P*)(g+0x78)=previous;
  *(P*)(loaded+0x1a0)=1;visible(image,1,b);decoded++;s->decode_calls++;
  P now=clock159(b);if(decoded>=2||(now>=start&&now-start>=4000))goto done;
 }
 s->complete=1;
done:
 if(decoded){s->batches++;if(decoded>s->max_batch)s->max_batch=decoded;}
}
