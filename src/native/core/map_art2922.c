/* Shared map cosmetics only. The original visible-area list, projection and
 * text objects remain authoritative; no owner, world, terrain or input writes.
 * The original authored effects and Realistic observation fog run first. */
#include "map_art2922.h"
#include "native_layout72.h"
typedef MapArtPtr2922 P;typedef MapArtU2922 U;
_Static_assert(sizeof(MapArtState2922)<=0x10000ul,"map art transient reservation");
static float minf(float a,float b){return a<b?a:b;}
static float maxf(float a,float b){return a>b?a:b;}
static float clamp(float v){return v<0.f?0.f:v>1.f?1.f:v;}
static float fade(float a,float b,float z){float t=clamp((z-a)/(b-a));return t*t*(3.f-2.f*t);}
static MapArtHistory2922 *history(MapArtState2922*s,U key){
 U at=(key*2654435761u)&(MAP_ART2922_HISTORY-1u);
 for(U i=0;i<MAP_ART2922_HISTORY;i++){
  MapArtHistory2922*h=s->history+((at+i)&(MAP_ART2922_HISTORY-1u));
  if(!h->used||h->key==key||s->frame-h->stamp>8u){
   if(!h->used||h->key!=key){h->key=key;h->alpha=0.f;h->used=1;}
   h->stamp=s->frame;return h;
  }
 }
 return 0;
}
static int prior(const MapArtCandidate2922*a,const MapArtCandidate2922*b){
 if(a->rank!=b->rank)return a->rank>b->rank;
 /* Stable identity breaks ties. Camera movement must not continuously
  * reshuffle the winner just because the nearest city changed by a pixel. */
 return a->id<b->id;
}
static void swap(MapArtCandidate2922*a,MapArtCandidate2922*b){MapArtCandidate2922 v=*a;*a=*b;*b=v;}
static void sift(MapArtState2922*s,U root,U n){
 for(;;){U j=root*2u+1u;if(j>=n)return;
  if(j+1u<n&&prior(s->candidates+j+1u,s->candidates+j))j++;
  if(!prior(s->candidates+j,s->candidates+root))return;
  swap(s->candidates+j,s->candidates+root);root=j;
 }
}
static int overlaps(const MapArtCandidate2922*a,const MapArtCandidate2922*b){
 return a->x-a->w*.5f-5.f<b->x+b->w*.5f&&b->x-b->w*.5f-5.f<a->x+a->w*.5f&&
        a->y-a->h*.5f-3.f<b->y+b->h*.5f&&b->y-b->h*.5f-3.f<a->y+a->h*.5f;
}
void map_art_layout2922(MapArtState2922*s,float elapsed_ms){
 if(!s||s->count>MAP_ART2922_CANDIDATES)return;
 s->accepted=s->drawn=s->rejected=0;
 /* Bounded heapsort, then reverse into highest-priority-first order. */
 for(U i=s->count/2u;i;i--)sift(s,i-1u,s->count);
 for(U n=s->count;n>1u;n--){swap(s->candidates,s->candidates+n-1u);sift(s,0,n-1u);}
 for(U i=0;i<s->count/2u;i++)swap(s->candidates+i,s->candidates+s->count-1u-i);
 U cap=s->zoom<.23f?48u:s->zoom<.48f?96u:MAP_ART2922_LABELS;
 float step=minf(maxf(elapsed_ms,1.f),80.f)/180.f;
 for(U i=0;i<s->count;i++){
  MapArtCandidate2922*c=s->candidates+i;c->admitted=0;
  float target=c->rank>=3u?1.f:c->rank==2u?fade(.10f,.20f,s->zoom):c->rank==1u?fade(.22f,.44f,s->zoom):fade(.44f,.72f,s->zoom);
  MapArtHistory2922*h=history(s,c->id);
  float old=h?h->alpha:0.f;
  int collision=0;
  /* A label with zero old alpha and no admissible target cannot draw or
   * occlude another label. Keep its history stamp and accounting but avoid
   * testing every admitted rectangle in the strategic overview. */
  if(target>.01f||old>0.f){
   for(U j=0;j<s->accepted;j++)if(overlaps(c,s->candidates+s->accepted_index[j])){collision=1;break;}
  }
  if(target>.01f&&!collision&&s->accepted<cap){c->admitted=1;s->accepted_index[s->accepted++]=i;}
  else{target=0.f;s->rejected++;}
  c->target=target;
  /* A newly admitted higher-priority name owns its rectangle immediately.
   * An occluded old name cannot remain as an overlapping fade-out layer. */
  if(collision)old=0.f;
  c->alpha=old<target?minf(target,old+step):maxf(target,old-step);
  if(c->alpha>.02f){if(s->drawn>=MAP_ART2922_LABELS)c->alpha=0.f;else s->drawn++;}
  if(h)h->alpha=c->alpha;
 }
}

#ifndef MAP_ART2922_HOST
#include "vision2918.h"
extern P ui_base50(void);
extern void realism_visibility_map2922(P);
extern int fog_observer2926(VisionFrame2925*,P,P);
static P clean(P p){return p&0x00fffffffffffffful;}
static P raw(P p,U off){return *(P*)(clean(p)+off);}
static U word(P p,U off){return *(U*)(clean(p)+off);}
static float scalar(P p,U off){return *(float*)(clean(p)+off);}
static int finite(float x){return x>-100000000.f&&x<100000000.f;}
static P now(P b){long ts[2]={0,0};if(((int(*)(int,long*))(b+0x159520))(1,ts))return 0;return (P)ts[0]*1000ul+(P)ts[1]/1000000ul;}
static void reset(MapArtState2922*s,P renderer,P map,P grid){
 unsigned char*p=(void*)s;for(U i=0;i<sizeof(*s);i++)p[i]=0;
 s->magic=0x29224d41u;s->renderer=clean(renderer);s->map=clean(map);s->grid=clean(grid);
}
static int labels_fallback2934(P renderer,P gfx,P transform,int observed){
 /* The stock fallback draws every name AFTER fog. An active battle map
  * must therefore keep the effects/fog/order pass but omit unready names.
  * Zero means ordinary play or a different map (including previews). */
 if(!observed)return 0;
 if(transform)((void(*)(P,float,float,float,float))transform)(gfx,0.f,0.f,1.f,1.f);
 realism_visibility_map2922(renderer);
 return 1;
}
__attribute__((used)) int map_art_labels2922(P renderer){
 P b=ui_base50();if(!renderer)return 0;
 P map=raw(renderer,0x18),manager=raw(renderer,0x20),camera=raw(renderer,0x28);
 VisionFrame2925 observer;int observed=fog_observer2926(&observer,map,b);
 P gfx=((P(*)(void))(b+0x16d8ec))();
 P vt=gfx?raw(gfx,0):0,transform=vt?raw(vt,0x40):0;
 if(!map||!manager||!camera||!gfx||!transform)goto fallback;
 P first=clean(raw(renderer,0x30)),last=clean(raw(renderer,0x38));
 U tiles=word(map,0x150);
 /* Same validated capacity as observation fog. Large legal conquest views
  * exceed 8192 tiles; the fixed candidate/label budgets remain unchanged. */
 if(!tiles||tiles>49152u||last<first||((last-first)&3ul)||
    (last-first)>(P)tiles*4ul||(!first&&last))goto fallback;
 float zoom=scalar(camera,0x30);if(!(zoom>.01f&&zoom<16.f))goto fallback;
 /* +18/+1c are logical canvas ints. +38..44 are the native scissor
  * rectangle: a negative width OR height explicitly means full canvas. */
 float left=0.f,top=0.f,width=(float)(int)word(gfx,0x18),height=(float)(int)word(gfx,0x1c);
 if(!(width>1.f&&height>1.f&&width<20000.f&&height<20000.f))goto fallback;
 float clipw=scalar(gfx,0x40),cliph=scalar(gfx,0x44);
 if(!(clipw<0.f||cliph<0.f)){
  float clipx=scalar(gfx,0x38),clipy=scalar(gfx,0x3c);
  if(!finite(clipx)||!finite(clipy)||!finite(clipw)||!finite(cliph))goto fallback;
  float right=minf(width,clipx+clipw),bottom=minf(height,clipy+cliph);
  left=maxf(0.f,clipx);top=maxf(0.f,clipy);
  width=maxf(0.f,right-left);height=maxf(0.f,bottom-top);
 }
 MapArtState2922*s=(void*)(b+JL_MAP_ART2922);P grid=raw(map,0x1d8);
 if(s->magic!=0x29224d41u||s->renderer!=clean(renderer)||s->map!=clean(map)||s->grid!=clean(grid))reset(s,renderer,map,grid);
 P clock=now(b);float dt=s->clock_ms&&clock>=s->clock_ms?(float)(clock-s->clock_ms):16.f;s->clock_ms=clock;
 s->frame++;if(!s->frame){reset(s,renderer,map,grid);s->frame=1;}
 s->count=s->overflow=0;s->zoom=zoom;s->left=left;s->top=top;s->width=width;s->height=height;
 ((void(*)(P,float,float,float,float))transform)(gfx,0.f,0.f,1.f,1.f);
 /* Exactly the current original-effects + Realistic fog chain, once. */
 realism_visibility_map2922(renderer);
 if(width==0.f||height==0.f){s->accepted=s->drawn=s->rejected=0;s->initialized=1;return 1;}
 P selected=clean(raw(map,0x60));
 for(P row=first;row<last;row+=4){
  U id=*(U*)row;P area=((P(*)(P,U))(b+0x24aa90))(manager,id);if(!area)continue;
  /* Dynamic map names and current capital priority belong to observed areas. */
  if(observed<0||(observed&&!vision_frame_visible2925(&observer,area)))continue;
  P text=raw(area,0x1a0);if(!text)continue;
  float x=(float)(int)word(area,0xc),y=(float)(int)word(area,0x10)+32.f;
  ((void(*)(P,float*,float*))(b+0x1b9974))(map,&x,&y);
  if(!finite(x)||!finite(y)||x<left-160.f||x>left+width+160.f||y<top-48.f||y>top+height+48.f)continue;
  /* Native width reads w1=start glyph and w2=include all lines. */
  float w=((float(*)(P,int,int))(b+0x3d84d0))(text,0,1),h=((float(*)(P))(b+0x3d8564))(text);
  if(!(w>0.f&&h>0.f&&w<2000.f&&h<400.f)||x+w*.5f<left||x-w*.5f>left+width||y+h*.5f<top||y-h*.5f>top+height)continue;
  U rank=0;
  if(clean(area)==selected)rank=3;
  else{
   P owner=raw(area,0x120);
   if(owner&&clean(((P(*)(P))(b+0x1fe350))(owner))==clean(area))rank=2;
   else{P city=raw(area,0xe8),def=city?raw(city,8):0;if(def&&word(def,4)==9u)rank=1;}
  }
  MapArtCandidate2922 c={.text=text,.x=x,.y=y,.w=w,.h=h,.id=id,.rank=rank};
  if(s->count<MAP_ART2922_CANDIDATES)s->candidates[s->count++]=c;
  else{
   /* Preserve selection/capitals even if an unusually dense viewport
    * reaches the fixed candidate budget. Never allocate by world size. */
   U worst=0;for(U j=1;j<s->count;j++)if(prior(s->candidates+worst,s->candidates+j))worst=j;
   if(prior(&c,s->candidates+worst))s->candidates[worst]=c;s->overflow++;
  }
 }
 map_art_layout2922(s,dt);
 for(U i=0;i<s->count;i++){
  MapArtCandidate2922*c=s->candidates+i;if(c->alpha<=.02f)continue;
  U saved=word(c->text,0x54),a=(U)(clamp(c->alpha)*255.f+.5f),halo=(U)(clamp(c->alpha)*185.f+.5f);
  ((void(*)(P,U))(b+0x3d7de8))(c->text,(halo<<24)|0x00ccdce6u);
  ((void(*)(P,U,float,float,float))(b+0x3d85ec))(c->text,0x22u,c->x+.65f,c->y+.65f,1.f);
  ((void(*)(P,U))(b+0x3d7de8))(c->text,(a<<24)|0x002b3544u);
  ((void(*)(P,U,float,float,float))(b+0x3d85ec))(c->text,0x22u,c->x,c->y,1.f);
  ((void(*)(P,U))(b+0x3d7de8))(c->text,saved);
 }
 s->initialized=1;return 1;
fallback:
 return labels_fallback2934(renderer,gfx,transform,observed);
}
#endif
