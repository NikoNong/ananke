#pragma clang section text=".text147" rodata=".rodata147"
/* Shared map palette, restricted to original background/outline submissions.
 * This is not a whole-screen post-process. Terrain positions, alpha masks,
 * ownership data, units, input and the existing diplomacy paper renderer stay
 * authoritative. Resource-owned programs are cached by the real GL context.
 */
#include "map_art_render2922.h"
#include "native_layout72.h"
#include "vision2918.h"
typedef MapArtPtr2922 P;typedef MapArtU2922 U;
_Static_assert(sizeof(MapArtState2922)<=MAP_ART2922_RENDER_OFFSET,"label/render cache overlap");
_Static_assert(MAP_ART2922_RENDER_OFFSET+sizeof(MapArtRender2922)<=0x10000ul,"map cache reservation");
extern P ui_base50(void);
static P clean(P p){return p&0x00fffffffffffffful;}
static P raw(P p,U off){return *(P*)(clean(p)+off);}
static U word(P p,U off){return *(U*)(clean(p)+off);}
static MapArtRender2922*state(P b){return (void*)(b+JL_MAP_ART2922+MAP_ART2922_RENDER_OFFSET);}
static void clear(MapArtRender2922*s){unsigned char*p=(void*)s;for(U i=0;i<sizeof(*s);i++)p[i]=0;s->magic=0x29225241u;}
static int linked(P b,MapArtRender2922*s,P p,U attrs){
 if(!p||!word(p,0x20)||!s->get_program_iv)return 0;
 P vt=raw(p,0);if(!vt||!raw(vt,0x18)||!raw(vt,0x20)||!raw(vt,0x28))return 0;
 ((void(*)(P,P,U))raw(vt,0x18))(p,0,attrs);
 ((void(*)(P))raw(vt,0x20))(p);
 int ok=0;((void(*)(U,U,int*))s->get_program_iv)(word(p,0x20),0x8b82u,&ok);
 if(!ok)return 0;
 ((void(*)(P))raw(vt,0x28))(p);
 return ((int(*)(U,const char*))(b+0x158700))(word(p,0x20),"u_MVPMatrix")>=0;
}
static int prepare(P b,P gfx,MapArtRender2922*s){
 P p0=raw(gfx,0x485f8),p1=raw(gfx,0x48600);
 U id0=p0?word(p0,0x20):0,id1=p1?word(p1,0x20):0;
 if(s->magic!=0x29225241u)clear(s);
 if(s->gfx!=clean(gfx)||s->context_programs[0]!=p0||s->context_programs[1]!=p1||s->context_ids[0]!=id0||s->context_ids[1]!=id1){
  clear(s);s->gfx=clean(gfx);s->context_programs[0]=p0;s->context_programs[1]=p1;s->context_ids[0]=id0;s->context_ids[1]=id1;
 }
 if(s->attempted)return s->valid;
 s->attempted=1;
 s->get_program_iv=((P(*)(P,const char*))(b+0x164000))(0,"glGetProgramiv");
 if(!s->get_program_iv){s->failures++;return 0;}
 /* Same native resource loader and attribute/link contract as the shipped
  * diplomacy renderer. Restore the real current GL program after compiling. */
 int saved=0;((void(*)(U,int*))(b+0x15c580))(0x8b8du,&saved);
 static const char old[5][20]={"sprite_normal","sprite_surface","sprite_coast","sprite_boundary","sprite_highp"};
 static const char replacement[5][24]={"map_art2922_ground","map_art2922_surface","map_art2922_coast","map_art2922_boundary","map_art2922_highp"};
 int ok=1;
 for(U i=0;i<5;i++){
  s->original[i]=((P(*)(P,const char*))(b+0x174468))(gfx,old[i]);
  s->replacement[i]=((P(*)(P,const char*))(b+0x174468))(gfx,replacement[i]);
  if(!s->original[i]||!linked(b,s,s->replacement[i],i==0||i==4?3u:4u))ok=0;
 }
 s->political=((P(*)(P,const char*))(b+0x174468))(gfx,"map_art2923_political");
 s->outline=((P(*)(P,const char*))(b+0x174468))(gfx,"map_art2923_outline");
 if(!linked(b,s,s->political,3u)||!linked(b,s,s->outline,3u))ok=0;
 ((void(*)(U))(b+0x15edd0))((U)saved);
 s->valid=(U)ok;if(!ok)s->failures++;
 return ok;
}
__attribute__((used)) void map_art_shader_bind2922(P gfx,P program){
 P b=ui_base50();MapArtRender2922*s=state(b);
 /* Existing paper substitution has priority. Its live shader route is not
  * overwritten, and none of its context/cache fields are changed here. */
 P chosen=((P(*)(P,P))(b+0x4bd4000))(gfx,program);
 if(chosen==program&&s->magic==0x29225241u&&s->active&&s->valid&&s->gfx==clean(gfx)){
  for(U i=0;i<5;i++)if(program==s->original[i]){
   chosen=i==0&&s->active==2u?s->political:i==0&&s->active==3u?s->outline:s->replacement[i];
   s->binds++;break;
  }
 }
 /* Original SetShader prologue after its old checked paper hook. This queues
  * pending geometry with the old shader before changing gfx->program. */
 ((void(*)(P,P))(b+0x4bd4ad4))(gfx,chosen);
}
__attribute__((used)) void map_art_shader_index2922(P gfx,U index){
 map_art_shader_bind2922(gfx,raw(gfx,0x485f8u+index*8u));
}
static void end_scope(P b,MapArtRender2922*s,P gfx,P previous,U active){
 s->active=active;
 if(gfx&&raw(gfx,0x80)!=previous)((void(*)(P,P))(b+0x4bd4ad4))(gfx,previous);
}
/* City jurisdictions are the authored Area+0x18 links. Country boundaries
 * compare only those centers' owners. Finish visible jurisdiction edges in the stock border layer, after its
 * textured fringe and still below all units and fog. */
#define DISTRICT_SCRATCH2925 0xe100ul
#define DISTRICT_TILES2925 4096u
#define DISTRICT_LIST2925 1500u
typedef struct {
 P map,vector,layer,world;U magic,generation,count,sparse,uses,mode,era;
 int left,right,top,bottom,width,height;
 unsigned short offsets[DISTRICT_LIST2925];
 unsigned char masks[DISTRICT_TILES2925];
} DistrictEdges2925;
_Static_assert(MAP_ART2922_RENDER_OFFSET+sizeof(MapArtRender2922)<=DISTRICT_SCRATCH2925,"border state overlaps renderer");
_Static_assert(DISTRICT_SCRATCH2925+sizeof(DistrictEdges2925)<=0x10000ul,"border state exceeds map reservation");
typedef struct {float x,y,z;U color;float u,v;} DistrictVertex2925;
_Static_assert(sizeof(DistrictVertex2925)==24,"stock quad vertex size");
static P edge_ptr2925(P p,U offset){return p?clean(raw(p,offset)):0;}
static P city_center2925(P area){return area&&*(unsigned char*)(area+0x14)?edge_ptr2925(area,0x18):0;}
static P district_cell2925(const DistrictEdges2925*s,const P *vector,U off){
 int span=s->right-s->left+1,x=s->left+(int)(off%(U)span),y=s->top+(int)(off/(U)span);
 if(x>=s->width)x-=s->width;
 return clean(vector[y*s->width+x]);
}
static void district_index2925(DistrictEdges2925*s,const P*vector,U tiles){
 s->count=tiles;s->sparse=0;s->uses=0;s->generation++;
 for(U i=0;i<tiles;i++){
  P a=district_cell2925(s,vector,i),center=city_center2925(a);U mask=0;
  if(center)for(U d=1;d<=3;d++){
   P next=edge_ptr2925(a,0x20+d*8),other=city_center2925(next);
   if(other&&other!=center)mask|=1u<<(d-1);
  }
  s->masks[i]=(unsigned char)mask;
  if(mask){if(s->sparse<DISTRICT_LIST2925)s->offsets[s->sparse]=(unsigned short)i;s->sparse++;}
 }
}
/* Colors are ABGR in the stock vertex stream. Each hex side shares its
 * endpoints with its neighbors. Widths are in screen pixels at any zoom. */
static int district_dark2926(P area){
 unsigned land=*(const unsigned char*)(area+0x6c),cover=*(const unsigned char*)(area+0x74);
 /* Green/earth mountains, evergreen/leafy forest, volcano, swamp. */
 return (cover>=14&&cover<=19)||cover==31||cover==34||cover==37||cover==47||land==61||land==62;
}
static int district_similar2926(P first,P second){
 U x=word(first,0x130),y=word(second,0x130);
 int red=(int)(x&255)-(int)(y&255),green=(int)((x>>8)&255)-(int)((y>>8)&255);
 int blue=(int)((x>>16)&255)-(int)((y>>16)&255);
 return red*red+2*green*green+blue*blue<72*72;
}
/* A city boundary near two similarly colored countries uses the lighter
 * city style. Both tile rings are already bound by the stock map geometry. */
static int district_near_similar2926(P area,P owner){
 for(U d=0;d<6;d++){
  P adjacent=edge_ptr2925(area,0x20+d*8);
  P other=edge_ptr2925(city_center2925(adjacent),0x120);
  if(other&&owner!=other&&district_similar2926(owner,other))return 1;
 }
 return 0;
}
static void district_band2926(P gfx,const float line[6],float width,U nearColor,U farColor,P b){
 float x=line[0],y=line[1],hx=line[2],hy=line[3],nx=line[4]*width,ny=line[5]*width;
 DistrictVertex2925 quad[4]={{x-hx-nx,y-hy-ny,0,nearColor,0,0},{x+hx-nx,y+hy-ny,0,nearColor,0,0},
                              {x+hx+nx,y+hy+ny,0,farColor,0,0},{x-hx+nx,y-hy+ny,0,farColor,0,0}};
 ((void(*)(P,const DistrictVertex2925*))(b+0x174dd0))(gfx,quad);
}
static void district_stroke2925(P gfx,P a,P n,float zoom,P first,P second,P b){
 int ax=(int)word(a,0xc),ay=(int)word(a,0x10);
 int dx=(int)word(n,0xc)-ax,dy=(int)word(n,0x10)-ay;
 if(!((dx==0&&(dy==64||dy==-64))||((dx==54||dx==-54)&&(dy==32||dy==-32))))return;
 float inv=(dx==0?.015625f:.015934f)*.5f/zoom;
 float line[6]={(float)ax+dx*.5f,(float)ay+dy*.5f,dx==0?18.f:9.f,
                dx==0?0.f:dx*dy>0?-16.f:16.f,dx*inv,dy*inv};
 int dark=district_dark2926(a)||district_dark2926(n);
 if(first==second){
  int similar=district_near_similar2926(a,first)||district_near_similar2926(n,first);
  float width=similar?1.75f:1.5f;
  U gold=similar?0xf2b8f1ffu:dark?0xf0b0ebf8u:0xdba0e3f2u;
  U glow=similar?0x59ffffffu:dark?0x73d2f8ffu:0x59c8f6ffu;
  if(zoom>=1.f)district_band2926(gfx,line,width+(dark||similar?2.f:1.5f),glow,glow,b);
  district_band2926(gfx,line,width,gold,gold,b);
 }else{
  int similar=district_similar2926(first,second);
  U ink=similar?0xf20c1a2au:dark?0xe6a0c8d8u:0xeb0c1a2au;
  if(dark&&!similar&&zoom>=.55f)district_band2926(gfx,line,3.75f,0x66182a3au,0x66182a3au,b);
  district_band2926(gfx,line,similar?3.f:2.75f,ink,ink,b);
  if(similar&&zoom>=.55f)district_band2926(gfx,line,1.f,0xe6c0e6f3u,0xe6c0e6f3u,b);
 }
}
#include "city_recruitment_map2930.inc"
__attribute__((used)) void map_art_districts2925(P layer,P map,P gfx,P b){
 layer=clean(layer);map=clean(map);gfx=clean(gfx);
 P camera=edge_ptr2925(map,0x1d8),manager=edge_ptr2925(map,0x1e0);
 if(!layer||!gfx||!camera||!manager||edge_ptr2925(layer,0x18)!=map||edge_ptr2925(map,0x38)!=layer)return;
 float zoom=*(float*)(camera+0x30);if(!(zoom>=.12f&&zoom<16.f))return;
 /* The overview snapshot exists only after camera activation. On player
  * turns, read the live Battle object from the same manager as fog/orders. */
 P kernel=((P(*)(void))(b+0x1dcb3c))();
 P world=kernel?clean(((P(*)(P,const char*))(b+0x1dd674))(kernel,"Battle")):0;
 if(!world||edge_ptr2925(world,0x288)!=map)return;
 P vector=edge_ptr2925(manager,0x28),end=edge_ptr2925(manager,0x30);
 int width=(int)word(map,0x178),height=(int)word(map,0x17c);
 if(!vector||width<1||height<1||width>4096||height>4096||width>49152/height||
    end<vector||end-vector<(P)(width*height)*8)return;
 int x0=(int)word(map,0x200),x1=(int)word(map,0x204),y0=(int)word(map,0x208),y1=(int)word(map,0x20c);
 if(x0<0)x0=0;if(y0<0)y0=0;if(x1>=2*width)x1=2*width-1;if(y1>=height)y1=height-1;
 if(x1<x0||y1<y0)return;
 U tiles=(U)(x1-x0+1)*(U)(y1-y0+1);if(tiles>DISTRICT_TILES2925)return;
 P primitive=edge_ptr2925(gfx,0x485f8);if(!primitive)return;
 DistrictEdges2925*s=(void*)(b+JL_MAP_ART2922+DISTRICT_SCRATCH2925);
 U mode=word(world,0x1f4),era=word(world,0x1f8);
 if(s->magic!=0x444a3235u||s->map!=map||s->vector!=vector||s->layer!=layer||s->world!=world||
    s->mode!=mode||s->era!=era||s->left!=x0||s->right!=x1||s->top!=y0||s->bottom!=y1||
    s->width!=width||s->height!=height||s->uses>=64){
  s->magic=0x444a3235u;s->map=map;s->vector=vector;s->layer=layer;s->world=world;s->mode=mode;s->era=era;
  s->left=x0;s->right=x1;s->top=y0;s->bottom=y1;s->width=width;s->height=height;
  district_index2925(s,(P*)vector,tiles);
 }
 s->uses++;
 P markedCenter=city_recruit_marked_center2930(map,kernel,b);
 if(!s->sparse&&!markedCenter)return;
 VisionFrame2925 frame;int restrictVision=vision_frame_begin2925(&frame,map,b);
 /* While an observed conquest is still binding its player, owner-driven
  * district strokes wait for a usable observer just like the fog overlay. */
 if(mode==2&&!restrictVision&&vision2918_active(b))return;
 P oldProgram=raw(gfx,0x80);U oldBlend=word(gfx,0x48);int begun=0;
 U sparse=s->sparse<=DISTRICT_LIST2925,limit=sparse?s->sparse:s->count;
 for(U j=0;j<limit;j++){
  U at=sparse?s->offsets[j]:j,mask=s->masks[at];if(!mask)continue;
  P a=district_cell2925(s,(P*)vector,at),center=city_center2925(a),owner=edge_ptr2925(center,0x120);
  if(!owner||(restrictVision&&!vision_frame_visible2925(&frame,a)))continue;
  for(U d=1;d<=3;d++)if(mask&(1u<<(d-1))){
   P next=edge_ptr2925(a,0x20+d*8),other=city_center2925(next);
   P neighborOwner=edge_ptr2925(other,0x120);
   if(!neighborOwner||other==center||(neighborOwner==owner&&zoom<.85f)||
      (restrictVision&&!vision_frame_visible2925(&frame,next)))continue;
   if(!begun){
    ((void(*)(P,P))(b+0x4bd4ad4))(gfx,primitive);
    ((void(*)(P,U))(b+0x173448))(gfx,2u);begun=1;
   }
   district_stroke2925(gfx,a,next,zoom,owner,neighborOwner,b);
  }
 }
 CRTags2930 tags;
 if(markedCenter){
  tags.count=0;
  cr_draw_district2930(gfx,s,(P*)vector,tiles,markedCenter,primitive,zoom,&frame,restrictVision,&begun,&tags,edge_ptr2925(map,0x60),b);
 }
 if(begun){
  ((void(*)(P,U))(b+0x173448))(gfx,oldBlend);
  ((void(*)(P,P))(b+0x4bd4ad4))(gfx,oldProgram);
 }
 if(markedCenter){cr_draw_card2930(gfx,map,markedCenter,kernel,&frame,restrictVision,b);city_recruit_tags2930(map,kernel,&tags,b);}
}

#include "sea_chart2926.inc"

extern void turn_timing_busy2930(unsigned,int,unsigned long);
__attribute__((used)) void map_art_layer_draw2922(P layer,P kernel,int a,int c,int d,int e,P map,P draw){
 P b=ui_base50();turn_timing_busy2930(2,1,b);P gfx=((P(*)(void))(b+0x16d8ec))();MapArtRender2922*s=state(b);
 P previous=gfx?raw(gfx,0x80):0;U active=s->magic==0x29225241u?s->active:0;
 /* +30 is the original terrain / political-fill layer, not selection.
  * Keep its white-tinted landscape sprites unchanged in the dedicated
  * shader; soften only country-colored submissions. +38 is the border.
  * Selection, grid, armies, flags and top information use later layers. */
 U eligible=map&&clean(layer)==clean(raw(map,0x28))?1u:
            map&&clean(layer)==clean(raw(map,0x30))?2u:
            map&&clean(layer)==clean(raw(map,0x38))?3u:0u;
 s->active=0;
 if(eligible&&gfx&&prepare(b,gfx,s)){s->active=eligible;s->scopes++;}
 ((void(*)(P,P,int,int,int,int,P,P))(b+0x4bd4064))(layer,kernel,a,c,d,e,map,draw);
 if(eligible==1u&&clean(draw)==b+0x1e1538)sea_draw2926(layer,map,kernel,gfx,s,b);
 if(eligible==3u&&clean(draw)==b+0x1e2d8c)map_art_districts2925(layer,map,gfx,b);
 end_scope(b,s,gfx,previous,active);
 turn_timing_busy2930(2,0,b);
}
__attribute__((used)) void map_art_surface_draw2922(P map){
 P b=ui_base50(),gfx=((P(*)(void))(b+0x16d8ec))();MapArtRender2922*s=state(b);
 P previous=gfx?raw(gfx,0x80):0;U active=s->magic==0x29225241u?s->active:0;s->active=0;
 if(gfx&&prepare(b,gfx,s)){s->active=1;s->scopes++;}
 /* Keep the original EW7 visibility/water-mask/cache checks and diplomacy
  * skip predicate. This wrapper changes only recognized map shaders. */
 ((void(*)(P))(b+0x4bd4ba4))(map);
 end_scope(b,s,gfx,previous,active);
}
