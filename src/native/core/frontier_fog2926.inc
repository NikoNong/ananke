#pragma clang section text=".text2928" rodata=".rodata2928"
#include "render_texture_lease124.h"
/* The exploration ledger stores proof of observation, not a screenshot. Render
 * remembered ground from immutable physical layers. Never composite it with
 * the current political/army framebuffer, even at a soft or coastal edge. */
enum { FOG_OUT, FOG_UNKNOWN, FOG_KNOWN, FOG_CLEAR, FOG_CHUNK = 64 };
enum { FOG_AIR, FOG_PLAIN, FOG_WATER, FOG_SAND, FOG_SNOW, FOG_MARSH,
       FOG_RIVER, FOG_FOREST, FOG_ROCK };
typedef struct { P area; unsigned char state, material; } FogCell2926;
typedef struct { float x,y,z; unsigned color; float u,v; } FogVertex2926;
typedef struct {
 P map,base,gfx;
 VisionFrame2925 view;
 float hw,hh,nearMix,chartWidth,chartHeight;
 int wx0,wy0,affine;float sx0,sy0,xx,xy,yx,yy;
 P oldProgram,oldTexture,chart;unsigned oldBlend;
 int ready,waitingForObserver;
} FogDraw2926;
_Static_assert(sizeof(FogVertex2926)==24,"original graphics vertex");
static const char fogChartName2926[] __attribute__((section(".rodata2928")))="image/conquest_fog.png";
static const char fogChartName95[] __attribute__((section(".rodata2928")))="image/conquest_fog95.png";
static const signed char fogX2926[6]={-1,1,2,1,-1,-2};
static const signed char fogY2926[6]={-1,-1,0,1,1,0};
static unsigned fog_land2926(P area){
 unsigned base=*(const unsigned char*)(area+0x6c);
 if(base==1)return FOG_WATER;
 if(base==60)return FOG_RIVER;
 if(base==2)return FOG_SAND;
 if(base==3)return FOG_SNOW;
 if(base==6||base==7||base==62)return FOG_MARSH;
 for(unsigned offset=0x74;offset>=0x70;offset-=4){
  unsigned item=*(const unsigned char*)(area+offset);
  if((item>=31&&item<=38)||item==25||item==26)return FOG_FOREST;
  if(item>=11&&item<=23)return FOG_ROCK;
  if(item==47||item==48)return FOG_MARSH;
 }
 if(base==61)return FOG_ROCK;
 return FOG_PLAIN;
}
static void fog_row2926(FogDraw2926*d,FogCell2926 *row,int first,int n,int y,int w,int h){
 for(int i=0;i<n;i++){
  int x=first+i; FogCell2926 c={0,FOG_OUT,FOG_AIR};
  if(y>=0&&y<h&&x>=0&&x<2*w){
   c.area=clean(((P(*)(P,int,int))(d->base+0x1b9ca8))(d->map,x,y));
   if(c.area&&*(const unsigned char*)(c.area+0x14)){
    c.state=d->waitingForObserver?FOG_UNKNOWN:vision_frame_visible2925(&d->view,c.area)?FOG_CLEAR:
            vision_frame_explored2925(&d->view,c.area)?FOG_KNOWN:FOG_UNKNOWN;
    if(c.state>=FOG_KNOWN)c.material=(unsigned char)fog_land2926(c.area);
   }
  }
  row[i]=c;
 }
}
/* Continuous, stationary world-space light. Each hex sharing a corner gets
 * the same sample. Scale is several hexes so the veil does not read as tiles. */
static int fog_noise_knot2926(unsigned x,unsigned y){
 unsigned v=x*741103597u+y*1597334677u;
 v^=v>>15;v*=2246822519u;return (int)(v>>27)-16;
}
static int fog_light2926(int x,int y){
 unsigned xx=(unsigned)(x+1024),yy=(unsigned)(y+1024);
 unsigned gx=xx>>8,gy=yy>>8;int fx=(int)(xx&255u),fy=(int)(yy&255u);
 int a=fog_noise_knot2926(gx,gy),b=fog_noise_knot2926(gx+1,gy);
 int c=fog_noise_knot2926(gx,gy+1),d=fog_noise_knot2926(gx+1,gy+1);
 int north=(a*256)+(b-a)*fx,south=(c*256)+(d-c)*fx;
 return (north*256+(south-north)*fy)>>16;
}
static unsigned fog_color2926(unsigned kind,int light,int lift){
 /* Linear interpolation is performed in the original primitive shader.
  * The remembered chart is desaturated and has no faction palette. */
 static const unsigned char color[][3]={
  {172,167,157},{140,137,120},{89,116,128},{155,148,126},{161,168,160},
  {110,130,123},{103,131,139},{111,128,115},{127,121,111}};
 int v=kind==FOG_AIR?light:light/2;
 return 0xff000000u|(unsigned)(color[kind][0]+v+lift)|
        ((unsigned)(color[kind][1]+v+lift)<<8)|((unsigned)(color[kind][2]+v+lift)<<16);
}
static unsigned fog_average2926(unsigned a,unsigned b,unsigned c){
 unsigned r=((a&255)+(b&255)+(c&255))/3u;
 unsigned g=(((a>>8)&255)+((b>>8)&255)+((c>>8)&255))/3u;
 unsigned blue=(((a>>16)&255)+((b>>16)&255)+((c>>16)&255))/3u;
 return r|(g<<8)|(blue<<16)|0xff000000u;
}
static int fog_aquatic2926(unsigned type){return type==FOG_WATER||type==FOG_RIVER;}
static unsigned fog_corner_kind2926(const FogCell2926*c,const FogCell2926*n){
 return n->state>=FOG_KNOWN&&fog_aquatic2926(c->material)==fog_aquatic2926(n->material)?n->material:c->material;
}
static int fog_prepare2926(FogDraw2926*d,int wx,int wy,float *sx,float *sy){
 /* Original cameras are orthographic, including the AI overview. Measure
  * both axes and validate a distant corner every frame. A non-affine camera
  * falls back to native per-vertex projections rather than drifting on pan. */
 void(*project)(P,float*,float*)=(void*)(d->base+0x1b9974);
 float ex=(float)wx+512.f,ey=(float)wy;
 float fx=(float)wx,fy=(float)wy+512.f;
 project(d->map,&ex,&ey);project(d->map,&fx,&fy);
 d->wx0=wx;d->wy0=wy;d->sx0=*sx;d->sy0=*sy;
 d->xx=(ex-*sx)/512.f;d->xy=(ey-*sy)/512.f;
 d->yx=(fx-*sx)/512.f;d->yy=(fy-*sy)/512.f;
 d->hw=d->xx*36.f;d->hh=d->yy*32.f;
 if(!(d->hw>0.f&&d->hh>0.f&&d->hw<4096.f&&d->hh<4096.f))return 0;
 float farX=(float)((int)word(d->map,0x178)*54),farY=(float)((int)word(d->map,0x17c)*64);
 float px=wx+farX,py=wy+farY;project(d->map,&px,&py);
 float errX=px-(*sx+farX*d->xx+farY*d->yx),errY=py-(*sy+farX*d->xy+farY*d->yy);
 d->affine=errX>-.06f&&errX<.06f&&errY>-.06f&&errY<.06f;
 d->gfx=((P(*)(void))(d->base+0x16d8ec))();
 P brush=ptr(d->gfx,0x485f8);
 if(!brush)return 0;
 d->oldProgram=raw(d->gfx,0x80);d->oldTexture=raw(d->gfx,0x50);
 d->oldBlend=word(d->gfx,0x48);
 /* The neutral plate covers stock world5 including cropped local battle grids. The separate atmospheric band has no geographical inputs.
  * Its bottom swatch is white for unknown and feather vertices. This draw
  * owns its ordinary LoadTexture reference, even when the bounded UI cache
  * declines a large chart. Consume borrowing GPU batches before releasing
  * the final reference after restoring state. */
 P normal=ptr(d->gfx,0x48600);
 unsigned id=word(d->map,0x16c);
 int expanded=id==95u&&word(d->map,0x178)==171u&&word(d->map,0x17c)==100u;
 if((id==5u||expanded)&&normal){
  d->chartWidth=expanded?(float)word(d->map,0x178)*54.f+18.f:8604.f;
  d->chartHeight=expanded?(float)word(d->map,0x17c)*64.f+32.f:6432.f;
  d->chart=((P(*)(P,const char*))(d->base+0x1739f4))(d->gfx,expanded?fogChartName95:fogChartName2926);
  if(d->chart){
   ((void(*)(P,P))(d->base+0x1735bc))(d->gfx,d->chart);brush=normal;
  }
 }
 ((void(*)(P,P))(d->base+0x4bd4ad4))(d->gfx,brush);
 ((void(*)(P,unsigned))(d->base+0x173448))(d->gfx,2u);
 float t=(d->hw/36.f-.18f)/.82f;
 t=t<0.f?0.f:t>1.f?1.f:t;
 d->nearMix=t*t*(3.f-2.f*t);

 d->ready=1;return 1;
}
static void fog_quad2926(FogDraw2926*d,FogVertex2926 a,FogVertex2926 b,FogVertex2926 c,FogVertex2926 e){
 FogVertex2926 vertices[4]={a,b,c,e};
 ((void(*)(P,const FogVertex2926*))(d->base+0x174dd0))(d->gfx,vertices);
}
static unsigned fog_alpha2926(unsigned rgb,unsigned a){return (rgb&0xffffffu)|(a<<24);}
/* The two opaque pages never intersect, including bilinear sampling at world
 * edges. A remembered chart may reveal static geography; the weather page is
 * generated solely from a fixed noise seed and reveals no geography at all. */
static void fog_ink2928(FogDraw2926*d,FogVertex2926*v,float wx,float wy,
                        unsigned state,unsigned material,unsigned alpha){
 if(d->chart){
  float u=wx/d->chartWidth,lat=(wy+64.f)/d->chartHeight;
  if(u<0.f)u=0.f;else if(u>1.f)u=1.f;
  if(lat<0.f)lat=0.f;else if(lat>1.f)lat=1.f;
  v->u=(.5f+u*1023.f)/1024.f;
  float page=state==FOG_UNKNOWN?782.f:0.f;
  v->v=(page+.5f+lat*765.f)/2048.f;
  int tint=state==FOG_UNKNOWN?251:244+(int)((1.f-d->nearMix)*5.f);
  v->color=fog_alpha2926((unsigned)tint*0x010101u,alpha);
 }else{
  int light=fog_light2926((int)wx,(int)wy),lift=(int)((1.f-d->nearMix)*4.f);
  v->u=.5f;v->v=.98f;
  v->color=fog_alpha2926(fog_color2926(state==FOG_UNKNOWN?FOG_AIR:material,light,lift),alpha);
 }
}
/* All cells project a shared point using the same expression, including
 * coalesced overview blocks. Adding each tile's projected half-width after
 * projection can round differently on its neighbor and open a one-pixel seam. */
static FogVertex2926 fog_point2928(FogDraw2926*d,float wx,float wy){
 FogVertex2926 p={0};
 if(d->affine){
  float dx=wx-(float)d->wx0,dy=wy-(float)d->wy0;
  p.x=d->sx0+dx*d->xx+dy*d->yx;p.y=d->sy0+dx*d->xy+dy*d->yy;
 }else{
  p.x=wx;p.y=wy;((void(*)(P,float*,float*))(d->base+0x1b9974))(d->map,&p.x,&p.y);
 }
 return p;
}
static const signed char fogCentX2928[6]={0,54,54,0,-54,-54};
static const signed char fogCentY2928[6]={-64,-32,32,64,32,-32};
static unsigned fog_strength2928(FogDraw2926*d,int wx,int wy,int dx,int dy,unsigned mask){
 int closest=100000;
 for(;mask;mask&=mask-1u){
  int k=__builtin_ctz(mask),x=dx-fogCentX2928[k],y=dy-fogCentY2928[k],sq=x*x+y*y;
  if(sq<closest)closest=sq;
 }
 /* Circumradius 36 makes the entire hidden footprint opaque, including its
  * six tips. A band narrower than the distance to second-ring centers can
  * be evaluated with the same six real neighbors on both sides of a seam. */
 if(closest<=36*36)return 255;if(closest>=63*63)return 0;
 int wind=fog_light2926((wx+dx)*3+271,(wy+dy)*3+179)+16;
 float opaque=36.5f+(float)wind*.078f,clear=54.f+7.f*d->nearMix+(float)wind*.061f;
 if((float)closest<=opaque*opaque)return 255;
 if((float)closest>=clear*clear)return 0;
 float t=(clear*clear-(float)closest)/(clear*clear-opaque*opaque);
 return (unsigned)(255.f*t*t*(3.f-2.f*t)+.5f);
}
__attribute__((noinline,section(".text147"))) static FogVertex2926 fog_node2928(FogDraw2926*d,int wx,int wy,int dx,int dy,unsigned mask,unsigned state,unsigned material){
 FogVertex2926 p=fog_point2928(d,(float)(wx+dx),(float)(wy+dy));
 fog_ink2928(d,&p,(float)(wx+dx),(float)(wy+dy),state,material,fog_strength2928(d,wx,wy,dx,dy,mask));return p;
}
static void fog_nonempty2928(FogDraw2926*d,FogVertex2926 a,FogVertex2926 b,FogVertex2926 c,FogVertex2926 e){
 if((a.color|b.color|c.color|e.color)>>24)fog_quad2926(d,a,b,c,e);
}
__attribute__((noinline,section(".text147"))) static void fog_band2928(FogDraw2926*d,int wx,int wy,unsigned mask,unsigned state,unsigned material){
 /* A shared twelve-point boundary and an interior ring approximate a smooth
  * distance field. Every mixed edge on either side samples identical points.
  * A known/unknown/clear meeting is composed in the same order on all cells. */
 int overview=d->nearMix<.14f;FogVertex2926 outer[12],inner[12];
 for(int i=0;i<6;i++){
  int j=i==5?0:i+1,x=18*fogX2926[i],y=32*fogY2926[i];
  for(int m=0;m<2;m++){
   if(m){x=(x+18*fogX2926[j])/2;y=(y+32*fogY2926[j])/2;}
   int k=i*2+m;
   outer[k]=fog_node2928(d,wx,wy,x,y,mask,state,material);
   /* dx may be an odd integer at edge midpoints, so use the nearest world
    * sample only for this interior ring, never on a shared boundary. */
   if(!overview)inner[k]=fog_node2928(d,wx,wy,x/2,y/2,mask,state,material);
  }
 }
 FogVertex2926 center=fog_node2928(d,wx,wy,0,0,mask,state,material);
 if(overview){
  for(int i=0;i<12;i+=2)fog_nonempty2928(d,center,outer[i],outer[i+1],outer[i==10?0:i+2]);
  return;
 }
 for(int i=0;i<12;i++){
  int j=i==11?0:i+1;
  fog_nonempty2928(d,inner[i],outer[i],outer[j],inner[j]);
  if(!(i&1)){int k=i==10?0:i+2;fog_nonempty2928(d,center,inner[i],inner[j],inner[k]);}
 }
}
__attribute__((noinline,section(".text147"))) static void fog_draw_tile2926(FogDraw2926*d,const FogCell2926*c,const FogCell2926*n[6]){
 if(!c->state)return;
 unsigned haze=0,cloud=0,material=FOG_PLAIN;
 for(int i=0;i<6;i++){
  if(n[i]->state==FOG_UNKNOWN)cloud|=1u<<i;
  if(n[i]->state==FOG_KNOWN){haze|=1u<<i;material=n[i]->material;}
 }
 if(c->state==FOG_CLEAR&&!haze&&!cloud)return;
 int wx=(int)word(c->area,0xc),wy=(int)word(c->area,0x10);
 if(!d->ready){
  float sx=(float)wx,sy=(float)wy;((void(*)(P,float*,float*))(d->base+0x1b9974))(d->map,&sx,&sy);
  if(!fog_prepare2926(d,wx,wy,&sx,&sy))return;
 }
 if(c->state!=FOG_CLEAR){
  FogVertex2926 v[6];
  for(int i=0;i<6;i++){
   int x=wx+18*fogX2926[i],y=wy+32*fogY2926[i];v[i]=fog_point2928(d,(float)x,(float)y);
   fog_ink2928(d,&v[i],(float)x,(float)y,c->state,c->material,255);
   if(!d->chart&&c->state==FOG_KNOWN){
    unsigned a=fog_corner_kind2926(c,n[i?i-1:5]),b=fog_corner_kind2926(c,n[i]);
    if(a!=c->material||b!=c->material){int light=fog_light2926(x,y),lift=(int)((1.f-d->nearMix)*4.f);
     v[i].color=fog_average2926(v[i].color,fog_color2926(a,light,lift),fog_color2926(b,light,lift));}
   }
  }
  fog_quad2926(d,v[0],v[1],v[2],v[5]);fog_quad2926(d,v[5],v[2],v[3],v[4]);
 }
 if(c->state==FOG_CLEAR&&haze)fog_band2928(d,wx,wy,haze,FOG_KNOWN,material);
 if(c->state>=FOG_KNOWN&&cloud)fog_band2928(d,wx,wy,cloud,FOG_UNKNOWN,FOG_AIR);
}
/* A proved block of physically contiguous, wholly unknown areas can be drawn
 * as one polygon. Keep the six real edges of the perimeter. Internal hexes
 * contain the same opaque world-space atmosphere and need no separate quads.
 * Block summaries never cross inactive map cells, visible cells, or a wrap. */
#define FOG_BLOCK2926 12
__attribute__((noinline)) static FogVertex2926 fog_blank2926(FogDraw2926*d,int x,int y){
 FogVertex2926 p=fog_point2928(d,(float)x,(float)y);
 fog_ink2928(d,&p,(float)x,(float)y,FOG_UNKNOWN,FOG_AIR,255);return p;
}
__attribute__((noinline)) static void fog_blank_quad2926(FogDraw2926*d,int x0,int y0,int x1,int y1,int x2,int y2,int x3,int y3){
 fog_quad2926(d,fog_blank2926(d,x0,y0),fog_blank2926(d,x1,y1),fog_blank2926(d,x2,y2),fog_blank2926(d,x3,y3));
}
__attribute__((noinline)) static int fog_whole_block2926(FogDraw2926*d,FogCell2926 cell[][FOG_BLOCK2926+2],int w,int h){
 if(w<3||h<3)return 0;
 FogCell2926 *first=cell[1]+1;
 if(!first->state||!first->area)return 0;
 int x0=(int)word(first->area,0xc),y0=(int)word(first->area,0x10);
 int firstOdd=((x0-36)/54)&1;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  FogCell2926*c=cell[y+1]+x+1;int parity=(firstOdd+x)&1;
  if(c->state!=FOG_UNKNOWN||(int)word(c->area,0xc)!=x0+x*54||
     (int)word(c->area,0x10)!=y0+y*64+(parity-firstOdd)*32)return 0;
 }
 if(!d->ready){
  float sx=(float)x0,sy=(float)y0;
  ((void(*)(P,float*,float*))(d->base+0x1b9974))(d->map,&sx,&sy);
  if(!fog_prepare2926(d,x0,y0,&sx,&sy))return 0;
 }
 if(!d->affine||d->hw>19.f)return 0;
 int xLast=x0+54*(w-1),left=x0-18,right=xLast+18,midY=y0-(firstOdd?32:0);
 int top=midY,bottom=midY+(h-1)*64+32;
 /* With the atmospheric atlas every point is sampled in the original shader,
  * so one world-space rectangle covers the interior. In the color-only
  * fallback vertex lighting needs subdivisions at its coarse noise knots. */
 if(d->chart)fog_blank_quad2926(d,left,top,right,top,right,bottom,left,bottom);
 else for(int yy=top;yy<bottom;){
  int nextY=((yy+1024)/128+1)*128-1024;if(nextY>bottom)nextY=bottom;
  for(int xx=left;xx<right;){
   int nextX=((xx+1024)/128+1)*128-1024;if(nextX>right)nextX=right;
   fog_blank_quad2926(d,xx,yy,nextX,yy,nextX,nextY,xx,nextY);xx=nextX;
  }yy=nextY;
 }
 /* The alternating top/bottom teeth are trapezoids between neighboring
  * column flanks. At the two endpoints their cap is a single half trapezoid. */
 for(int x=0;x<w;x++){
  int cx=x0+54*x,odd=(firstOdd+x)&1;
  int edge=odd?bottom:top,tip=edge+(odd?32:-32);
  int lo=cx-36<left?left:cx-36,hi=cx+36>right?right:cx+36;
  fog_blank_quad2926(d,lo,edge,cx-18,tip,cx+18,tip,hi,edge);
 }
 for(int side=0;side<2;side++){
  int gx=side?w-1:0,cx=x0+gx*54,k=side?1:-1;
  int start=midY+(((firstOdd+gx)&1)*32);
  for(int y=0;y<h;y++){
   int cy=start+y*64,inner=cx+18*k,outer=cx+36*k;
   fog_blank_quad2926(d,inner,cy-32,outer,cy,inner,cy+32,inner,cy-32);
  }
 }
 return 1;
}
static void fog_large_view2926(FogDraw2926*d,int xmin,int xmax,int ymin,int ymax,int width,int height){
 FogCell2926 cells[FOG_BLOCK2926+2][FOG_BLOCK2926+2];
 for(int by=ymin;by<=ymax;by+=FOG_BLOCK2926)for(int bx=xmin;bx<=xmax;bx+=FOG_BLOCK2926){
  int w=xmax-bx+1,h=ymax-by+1;if(w>FOG_BLOCK2926)w=FOG_BLOCK2926;if(h>FOG_BLOCK2926)h=FOG_BLOCK2926;
  for(int j=0;j<h+2;j++)fog_row2926(d,cells[j],bx-1,w+2,by+j-1,width,height);
  if(fog_whole_block2926(d,cells,w,h))continue;
  for(int j=1;j<=h;j++)for(int i=1;i<=w;i++){
   FogCell2926*c=cells[j]+i;if(!c->state)continue;
   int odd=(((int)word(c->area,0xc)-36)/54)&1;
   FogCell2926*north=cells[j-1+odd],*south=cells[j+odd];
   const FogCell2926*n[]={cells[j-1]+i,north+i+1,south+i+1,cells[j+1]+i,south+i-1,north+i-1};
   fog_draw_tile2926(d,c,n);
  }
 }
}

__attribute__((noinline)) static void fog_pass2922(P renderer,P b){
 P map=raw(renderer,0x18);FogDraw2926 d={.map=map,.base=b};
 int observation=fog_observer2926(&d.view,map,b);
 if(!observation)return;
 d.waitingForObserver=observation<0;
 int w=(int)word(map,0x178),h=(int)word(map,0x17c);
 if(w<1||h<1||w>4096||h>4096||w>49152/h)return;
 int x0=(int)word(map,0x200),x1=(int)word(map,0x204),y0=(int)word(map,0x208),y1=(int)word(map,0x20c);
 if(x0<0)x0=0;if(y0<0)y0=0;if(x1>=2*w)x1=2*w-1;if(y1>=h)y1=h-1;
 if(x1<x0||y1<y0)return;
 FogCell2926 cells[3][FOG_CHUNK+2];
 /* The normal camera keeps its three rolling rows. The real far overview
  * alone benefits from the contiguous-region path and its bounded halos. */
 if((x1-x0+1)*(y1-y0+1)>2400)
  fog_large_view2926(&d,x0,x1,y0,y1,w,h);
 else for(int block=x0;block<=x1;block+=FOG_CHUNK){
  int span=x1-block+1;if(span>FOG_CHUNK)span=FOG_CHUNK;
  FogCell2926 *above=cells[0],*row=cells[1],*below=cells[2];
  fog_row2926(&d,above,block-1,span+2,y0-1,w,h);
  fog_row2926(&d,row,block-1,span+2,y0,w,h);
  for(int y=y0;y<=y1;y++){
   fog_row2926(&d,below,block-1,span+2,y+1,w,h);
   for(int i=1;i<=span;i++){
    if(!row[i].state||!row[i].area)continue;
    /* Cropped stages and a wrapped copy can start on an odd global column. */
    int odd=(((int)word(row[i].area,0xc)-36)/54)&1;
    FogCell2926 *northSide=odd?row:above,*southSide=odd?below:row;
    const FogCell2926*n[]={above+i,northSide+i+1,southSide+i+1,below+i,southSide+i-1,northSide+i-1};
    fog_draw_tile2926(&d,row+i,n);
   }
   FogCell2926*tmp=above;above=row;row=below;below=tmp;
  }
 }
 if(d.ready){
  ((void(*)(P,unsigned))(b+0x173448))(d.gfx,d.oldBlend);
  ((void(*)(P,P))(b+0x4bd4ad4))(d.gfx,d.oldProgram);
  if(d.chart){
   ((void(*)(P,P))(b+0x1735bc))(d.gfx,d.oldTexture);
   render_texture_release124(d.gfx,d.chart);
  }
 }
}

#pragma clang section text=".text2913" rodata=".rodata2913"
