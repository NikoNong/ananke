/* The background renderer exposes the actual SD/HD map it loaded, including
 * campaign atlas aliases. All texture handles are confined to the GL context. */
#include "sea_art2926.h"
#include "render_texture_lease124.h"
#define SEA_STATE2926 0xfe00ul
_Static_assert(DISTRICT_SCRATCH2925+sizeof(DistrictEdges2925)<=SEA_STATE2926,"sea state overlaps boundaries");
typedef struct {P layer;U mid,hd;float crop[4];} SeaLayer2926;
typedef struct {
 SeaLayer2926 layers[4];U head;P gfx,context,otherProgram,texture;U contextId,otherId,cachedRow,attempted,retry;
 P activeMap;U waveStrength;
} SeaState2926;
_Static_assert(SEA_STATE2926+sizeof(SeaState2926)<=0x10000ul,"sea state exceeds map reservation");
static SeaState2926*sea_state2926(P b){return (void*)(b+JL_MAP_ART2922+SEA_STATE2926);}
__attribute__((used)) void sea_atlas_record2926(P layer,U mid,U step,float x,float y,float w,float h){
 SeaState2926*s=sea_state2926(ui_base50());P key=clean(layer);if(!key)return;
 U slot=0;while(slot<4&&s->layers[slot].layer!=key)slot++;
 if(slot==4){slot=s->head++&3u;}
 SeaLayer2926*r=&s->layers[slot];r->layer=key;r->mid=mid;r->hd=step==124u;
 r->crop[0]=x;r->crop[1]=y;r->crop[2]=w;r->crop[3]=h;
}
static float sea_weight2926(float zoom){
 float t=(zoom-.26f)/.82f;if(t<=0.f)return 1.f;if(t>=1.f)return 0.f;
 return 1.f-t*t*(3.f-2.f*t);
}
__attribute__((used)) unsigned sea_wave_strength2926(P map,U percent){
 SeaState2926*s=sea_state2926(ui_base50());
 return s->activeMap==clean(map)?(percent*s->waveStrength+128u)>>8:percent;
}
static float sea_edge2926(float value,float extent,int high){
 /* Follow the original layer's 66-unit prefetch and 62-unit quads, bounded
  * to this actual stage crop. Do not draw water beyond its available tiles. */
 if(value<=0.f)return 0.f;
 if(value>=extent)return extent;
 U tile=(U)(value/62.f)+(high?1u:0u);float edge=62.f*(float)tile;
 return edge<extent?edge:extent;
}
static int sea_draw2926(P layer,P map,P kernel,P gfx,MapArtRender2922*renderer,P b){
 SeaState2926*s=sea_state2926(b);s->activeMap=clean(map);s->waveStrength=256u;
 if(!map||!layer||!kernel||!gfx||!renderer->valid||renderer->active!=1u)return 0;
 SeaLayer2926*binding=0;
 for(U i=0;i<4;i++)if(s->layers[i].layer==clean(layer)){binding=&s->layers[i];break;}
 if(!binding)return 0;
 P camera=clean(((P(*)(P))(b+0x1de804))(kernel));if(!camera)return 0;
 float zoom=*(float*)(camera+0x30);if(!(zoom>.01f&&zoom<1.08f))return 0;
 float weight=sea_weight2926(zoom);U tint=(U)(228.f*weight+.5f);if(!tint)return 0;
 U row=0;while(row<sizeof(sea_art2926)/sizeof(*sea_art2926)&&
       (sea_art2926[row].mid!=binding->mid||sea_art2926[row].hd!=binding->hd))row++;
 if(row>=sizeof(sea_art2926)/sizeof(*sea_art2926))return 0;
 const SeaArt2926*art=&sea_art2926[row];
 if(!raw(layer,0x30)||art->width!=word(layer,0x40)*62u||art->height!=word(layer,0x44)*62u)return 0;
 float x=binding->crop[0],y=binding->crop[1],w=binding->crop[2],h=binding->crop[3];
 if(!(w>0.f&&h>0.f&&x<art->width&&y<art->height&&x+w>=0.f&&y+h>=0.f))return 0;
 float x0=sea_edge2926(x-66.f,art->width,0),y0=sea_edge2926(y-66.f,art->height,0);
 float x1=sea_edge2926(x+w+66.f,art->width,1),y1=sea_edge2926(y+h+66.f,art->height,1);
 if(x1<=x0||y1<=y0)return 0;
 P stock=renderer->original[0];if(!stock||((P(*)(P,P))(b+0x4bd4000))(gfx,stock)!=stock)return 0;
 P ctx=raw(gfx,0x485f8),other=raw(gfx,0x48600);if(!ctx||!other)return 0;
 U ctxId=word(ctx,0x20),otherId=word(other,0x20);
 if(clean(gfx)!=s->gfx||ctx!=s->context||ctxId!=s->contextId||other!=s->otherProgram||otherId!=s->otherId){
  s->gfx=clean(gfx);s->context=ctx;s->contextId=ctxId;s->otherProgram=other;s->otherId=otherId;
  s->texture=0;s->attempted=0;s->retry=0;
 }
 if(s->attempted&&s->cachedRow==row&&!s->texture&&s->retry){s->retry--;return 0;}
 if(!s->attempted||s->cachedRow!=row||!s->texture){
  if(s->texture)render_texture_release124(gfx,s->texture);
  s->texture=((P(*)(P,const char*))(b+0x1739f4))(gfx,art->name);
  s->cachedRow=row;s->attempted=1;s->retry=s->texture?0u:60u;
 }
 if(!s->texture)return 0;
 U color=0xffffffu|(tint<<24);float iw=1.f/(float)art->width,ih=1.f/(float)art->height;
 DistrictVertex2925 quad[4]={{x0,y0,0,color,x0*iw,y0*ih},{x1,y0,0,color,x1*iw,y0*ih},
                             {x1,y1,0,color,x1*iw,y1*ih},{x0,y1,0,color,x0*iw,y1*ih}};
 P previous=raw(gfx,0x80),texture=raw(gfx,0x50);U blend=word(gfx,0x48);
 ((void(*)(P,P))(b+0x4bd4ad4))(gfx,stock);
 ((void(*)(P,U))(b+0x173448))(gfx,2u);
 ((void(*)(P,P))(b+0x1735bc))(gfx,s->texture);
 ((void(*)(P,const DistrictVertex2925*))(b+0x174dd0))(gfx,quad);
 ((void(*)(P,P))(b+0x1735bc))(gfx,texture);
 ((void(*)(P,U))(b+0x173448))(gfx,blend);
 ((void(*)(P,P))(b+0x4bd4ad4))(gfx,previous);
 s->waveStrength=256u-(U)(242.f*weight+.5f);
 return 1;
}
