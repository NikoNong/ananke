/* Strategic badges only. The pinned upstream already indexes contiguous
 * territories, but emits several badge anchors for one owner and does no
 * screen-space collision layout. Keep that index and its lifetime validation;
 * collapse live owners and authored same-polity corps, then use those same
 * placed circles for tap lookup. The live template is read after any claim.
 * No country, diplomacy, map, camera, save or ordinary-city field is written.
 */
#pragma clang section text=".text147" rodata=".rodata147"
#include "native_layout72.h"
#include "vision2918.h"
#include "ui50.h"
#include "map_polity2936.h"
typedef unsigned long P; typedef unsigned U;
#define BADGES2936 256u
#define MAGIC2936 0x29364d42u
typedef struct {
 P owner,area,sprite;
 U area_id,territory,capital,placed,polity,template_id;
 float anchor_x,anchor_y,x,y,radius;
} Badge2936;
typedef struct {
 U magic,count,drawn,active,era,reserved;
 P map,manager,vector,kernel,camera,gfx;
 U camera_words[52];
 float left,top,right,bottom,scale,canvas_width,canvas_height;
 Badge2936 badges[BADGES2936];
} Overview2936;
_Static_assert(sizeof(Overview2936)<=0x8000ul,"overview state exceeds reservation");
_Static_assert(JL_MAP_OVERVIEW2936+0x8000ul==JL_EQUIPMENT_GROWTH2937,"overview mapped end mismatch");
extern P ui_base50(void);
extern void realism_visibility_map2922(P);
extern int fog_observer2926(VisionFrame2925*,P,P);
static P clean(P p){return p&0x00fffffffffffffful;}
static P ptr(P p,U off){return p?clean(*(P*)(clean(p)+off)):0;}
static U word(P p,U off){return *(U*)(clean(p)+off);}
static float scalar(P p,U off){return *(float*)(clean(p)+off);}
static float minf(float a,float b){return a<b?a:b;}
static float maxf(float a,float b){return a>b?a:b;}
static int finite(float a){return a>-10000000.f&&a<10000000.f;}
static float root(float a){float out;__asm__("fsqrt %s0,%s1":"=w"(out):"w"(a));return out;}
static Overview2936*state(P b){return (void*)(b+JL_MAP_OVERVIEW2936);}
static P owner(P area){return ptr(ptr(area,0x18),0x120);}
static U current_era(P map,P kernel,P b){
 Ui50*u=(void*)(b+UI50_OFFSET);
 if(u->magic==UI50_MAGIC&&u->version==UI50_VERSION&&u->country_owner52){
  P scene=clean(u->country_owner52);
  if(ptr(scene,8)==kernel&&ptr(scene,0x2d0)==map&&word(scene,0x294)==u->country_mode52)return word(scene,0x294);
 }
 P world=clean(((P(*)(P,const char*))(b+0x1dd674))(kernel,"Battle"));
 return world&&ptr(world,8)==kernel&&ptr(world,0x288)==map&&word(world,0x1f4)==2u?word(world,0x1f8):0u;
}
static U polity(U era,U id){
 U lo=0,hi=sizeof(map_polities2936)/sizeof(*map_polities2936);
 while(lo<hi){U mid=(lo+hi)/2;const MapPolity2936*r=map_polities2936+mid;
  if(r->era<era||(r->era==era&&r->country<id))lo=mid+1;else hi=mid;}
 if(lo<sizeof(map_polities2936)/sizeof(*map_polities2936)){
  const MapPolity2936*r=map_polities2936+lo;if(r->era==era&&r->country==id)return r->polity;
 }
 /* Multiple live corps can also share the exact current country template.
  * An unbound/non-conquest map has no era and keeps owner identity instead. */
 return era?id:0;
}
static int mode(P map,P b){
 P cache=b+0xdd8000ul;
 return map&&ptr(cache,0x1040)==map&&ptr(cache,0x1048)==ptr(map,8)&&
        word(cache,0x1054)&&word(cache,0x1060);
}
static int observed(VisionFrame2925*v,int status,P a){
 /* Dynamic ownership is current intelligence. An undiscovered country must
  * neither leave a badge above fog nor an invisible clickable badge. */
 return !status||(status>0&&vision_frame_visible2925(v,a));
}
static int project(Overview2936*s,P area,float*x,float*y,P b){
 *x=(float)(int)word(area,0xc);*y=(float)(int)word(area,0x10);
 ((void(*)(P,float*,float*))(b+0x1b9974))(s->map,x,y);
 return finite(*x)&&finite(*y)&&*x>=s->left&&*x<=s->right&&*y>=s->top&&*y<=s->bottom;
}
static P sprite(P resources,const char*name,P b){
 P image=((P(*)(P,const char*))(b+0x246f5c))(resources,name);
 if(!image)return 0;
 P p=((P(*)(P))(b+0x158ee0))(0xe0ul);if(!p)return 0;
 ((void(*)(P,P,U))(b+0x3cf98c))(p,image,0);
 *(float*)(p+0x3c)=scalar(p,0x30)*.5f;
 *(float*)(p+0x40)=scalar(p,0x34)*.5f;
 return p;
}
static P artwork(P resources,U id,P b){
 P cache=b+0xdd8000ul;U count=word(cache,8);
 if(count>BADGES2936)return 0;
 for(U i=0;i<count;i++){
  P row=cache+0x40ul+(P)i*16ul;if(word(row,0)==id)return ptr(row,8);
 }
 if(count==BADGES2936)return 0;
 char name[40];((int(*)(char*,const char*,U))(b+0x162940))(name,"flag_%d.png",id);
 P p=sprite(resources,name,b);if(!p)return 0;
 P row=cache+0x40ul+(P)count*16ul;*(U*)row=id;*(P*)(row+8)=p;*(U*)(cache+8)=count+1u;
 return p;
}
static int free_circle(Overview2936*s,U index,float x,float y,float radius){
 float gap=maxf(2.f,radius*.14f);
 if(x-radius-gap<s->left||x+radius+gap>s->right||y-radius-gap<s->top||y+radius+gap>s->bottom)return 0;
 for(U j=0;j<index;j++){
  Badge2936*p=s->badges+j;if(!p->placed)continue;
  float dx=x-p->x,dy=y-p->y,span=radius+p->radius*s->scale+gap;
  if(dx*dx+dy*dy<span*span)return 0;
 }
 return 1;
}
static int place(Overview2936*s,U index){
 Badge2936*p=s->badges+index;float r=p->radius*s->scale;
 /* Local displacement only: at most two original badge diameters and 12%
  * of the short viewport axis. A visible leader keeps displaced badges tied
  * to their capital/territory, rather than suggesting a change of borders. */
 float reach=minf(p->radius*4.f,minf(s->right-s->left,s->bottom-s->top)*.12f);
 static const float direction[32][2]={{1.000000000f,0.f},{0.980785280f,0.195090322f},{0.923879533f,0.382683432f},{0.831469612f,0.555570233f},{0.707106781f,0.707106781f},{0.555570233f,0.831469612f},{0.382683432f,0.923879533f},{0.195090322f,0.980785280f},{0.f,1.000000000f},{-0.195090322f,0.980785280f},{-0.382683432f,0.923879533f},{-0.555570233f,0.831469612f},{-0.707106781f,0.707106781f},{-0.831469612f,0.555570233f},{-0.923879533f,0.382683432f},{-0.980785280f,0.195090322f},{-1.000000000f,0.f},{-0.980785280f,-0.195090322f},{-0.923879533f,-0.382683432f},{-0.831469612f,-0.555570233f},{-0.707106781f,-0.707106781f},{-0.555570233f,-0.831469612f},{-0.382683432f,-0.923879533f},{-0.195090322f,-0.980785280f},{0.f,-1.000000000f},{0.195090322f,-0.980785280f},{0.382683432f,-0.923879533f},{0.555570233f,-0.831469612f},{0.707106781f,-0.707106781f},{0.831469612f,-0.555570233f},{0.923879533f,-0.382683432f},{0.980785280f,-0.195090322f}};
 for(U ring=0;ring<=8u;ring++){
  float distance=reach*(float)ring/8.f;
  for(U step=0;step<(ring?32u:1u);step++){
   /* Alternate directions keep a dense coastline from leaning one way. */
   U k=(step+((p->area_id&3u)*8u))&31u;
   float x=p->anchor_x+direction[k][0]*distance,y=p->anchor_y+direction[k][1]*distance;
   if(free_circle(s,index,x,y,r)){p->x=x;p->y=y;p->placed=1;return 1;}
  }
 }
 p->placed=0;return 0;
}
static int before(Overview2936*s,const Badge2936*a,const Badge2936*b){
 float ma=minf(minf(a->anchor_x-s->left,s->right-a->anchor_x),minf(a->anchor_y-s->top,s->bottom-a->anchor_y));
 float mb=minf(minf(b->anchor_x-s->left,s->right-b->anchor_x),minf(b->anchor_y-s->top,s->bottom-b->anchor_y));
 int ea=ma<a->radius*2.f,eb=mb<b->radius*2.f;
 if(ea!=eb)return ea>eb;
 if(ea&&ma!=mb)return ma<mb;
 if(a->territory!=b->territory)return a->territory<b->territory;
 return a->area_id<b->area_id;
}
static void layout(Overview2936*s){
 /* An edge badge has only half a neighborhood available. Reserve those
  * constrained positions first, then small states; otherwise the final large
  * state near the top bar can be crowded out by ten already-placed neighbors.
  * Stable area identity also distinguishes states that share flag artwork. */
 for(U i=1;i<s->count;i++){
  Badge2936 a=s->badges[i];U j=i;
  while(j&&before(s,&a,s->badges+j-1)){s->badges[j]=s->badges[j-1];j--;}
  s->badges[j]=a;
 }
 /* A crowded viewport is retried uniformly, down to 60% of the authored
  * icon size. There is no unbounded repulsion solver or global scattering. */
 for(U attempt=0;attempt<5u;attempt++){
  s->scale=1.f-(float)attempt*.1f;s->drawn=0;
  for(U i=0;i<s->count;i++){s->badges[i].placed=0;if(place(s,i))s->drawn++;}
  if(s->drawn==s->count)break;
 }
}
typedef struct {float x,y,z;U color;float u,v;} Vertex2936;
static void leaders(Overview2936*s,P b){
 P gfx=s->gfx,brush=ptr(gfx,0x485f8),previous=ptr(gfx,0x80);U blend=word(gfx,0x48);
 if(!brush)return;
 ((void(*)(P,P))(b+0x1742bc))(gfx,brush);
 ((void(*)(P,U))(b+0x173448))(gfx,2u);
 for(U i=0;i<s->count;i++){
  Badge2936*p=s->badges+i;if(!p->placed)continue;
  float dx=p->x-p->anchor_x,dy=p->y-p->anchor_y,d2=dx*dx+dy*dy,r=p->radius*s->scale;
  if(d2<=r*r*.25f)continue;
  float length=root(d2),nx=-dy/length*.7f,ny=dx/length*.7f;
  float endx=p->x-dx/length*r*.85f,endy=p->y-dy/length*r*.85f;
  Vertex2936 line[4]={{p->anchor_x-nx,p->anchor_y-ny,0,0xd0486a90u,0,0},
  {endx-nx,endy-ny,0,0xd0486a90u,0,0},{endx+nx,endy+ny,0,0xd0486a90u,0,0},
  {p->anchor_x+nx,p->anchor_y+ny,0,0xd0486a90u,0,0}};
  ((void(*)(P,const Vertex2936*))(b+0x174dd0))(gfx,line);
 }
 ((void(*)(P,U))(b+0x173448))(gfx,blend);
 if(previous)((void(*)(P,P))(b+0x1742bc))(gfx,previous);
}
static void draw_sprite(P p,float x,float y,float scale,P b){
 float w=scalar(p,0x30),h=scalar(p,0x34),sw=w*scale,sh=h*scale;
 ((void(*)(P,float,float,float,float))(b+0x3cffb4))(p,x+(w-sw)*.5f,y+(h-sh)*.5f,sw,sh);
}
__attribute__((used)) void map_overview_draw2936(P renderer){
 P b=ui_base50();Overview2936*s=state(b);s->magic=MAGIC2936;s->active=0;s->count=s->drawn=0;
 /* This performs the original topology refresh and sprite-cache destruction
  * on map/manager replacement. It remains the sole owner of those sprites. */
 ((void(*)(P))(b+0x5320afc))(renderer);
 P map=ptr(renderer,0x18),manager=ptr(map,0x1e0),camera=ptr(map,0x1d8),cache=b+0xdd8000ul;
 if(!map||!manager||!camera||!mode(map,b))goto finish;
 P gfx=clean(((P(*)(void))(b+0x16d8ec))()),vt=ptr(gfx,0),transform=ptr(vt,0x40);
 if(!gfx||!transform)goto finish;
 float width=(float)(int)word(gfx,0x18),height=(float)(int)word(gfx,0x1c);
 if(!(width>1.f&&height>1.f&&width<20000.f&&height<20000.f))goto finish;
 s->canvas_width=width;s->canvas_height=height;
 s->left=0;s->top=height*.11f;s->right=width;s->bottom=height*.96f;
 float cw=scalar(gfx,0x40),ch=scalar(gfx,0x44);
 if(!(cw<0.f||ch<0.f)){
  float cx=scalar(gfx,0x38),cy=scalar(gfx,0x3c);if(!finite(cx)||!finite(cy)||!finite(cw)||!finite(ch))goto finish;
  s->left=maxf(s->left,cx);s->top=maxf(s->top,cy);s->right=minf(s->right,cx+cw);s->bottom=minf(s->bottom,cy+ch);
 }
 if(s->right<=s->left||s->bottom<=s->top)goto finish;
 s->map=map;s->manager=manager;s->vector=ptr(manager,0x28);s->camera=camera;s->kernel=ptr(map,8);s->gfx=gfx;
 s->era=current_era(map,s->kernel,b);
 for(U i=0;i<3u;i++)s->camera_words[i]=word(camera,0x28+i*4u);
 for(U i=0;i<49u;i++)s->camera_words[i+3u]=word(camera,0x8c+i*4u);
 if(ptr(cache,0)!=map||ptr(cache,0x10)!=manager){
  *(P*)cache=map;*(U*)(cache+8)=0;*(P*)(cache+0x10)=manager;*(P*)(cache+0x18)=0;*(P*)(cache+0x20)=0;
 }
 ((void(*)(P,float,float,float,float))transform)(gfx,0.f,0.f,1.f,1.f);
 VisionFrame2925 view;int visibility=fog_observer2926(&view,map,b);
 if(visibility<0)goto finish;
 /* These are the checked original component selector's immutable output
  * rows: {component, anchorArea, tileCount, ownerSlot, weight, largest}. */
 U regions=word(b+0x5293000ul,0x64),tiles=word(map,0x150);
 if(!*(unsigned char*)(b+0x4c1002cul)||regions>0x2100u||!tiles||tiles>65536u)goto finish;
 for(U i=0;i<regions;i++){
  P region=b+0x5251060ul+(P)i*32ul;U id=word(region,4);if(id>=tiles)continue;
  P area=clean(((P(*)(P,U))(b+0x24aa90))(manager,id));
  if(!area||!((int(*)(P))(b+0x532098c))(area))continue;
  P nation=owner(area),def=ptr(nation,8);if(!nation||!def)continue;
  U identity=word(def,0),key=polity(s->era,identity);
  U n=0;while(n<s->count&&s->badges[n].owner!=nation&&(!key||s->badges[n].polity!=key))n++;
  if(n==s->count){if(n==BADGES2936)continue;s->badges[n]=(Badge2936){.owner=nation,.polity=key,.template_id=identity};s->count++;}
  Badge2936*p=s->badges+n;U weight=word(region,8);
  P capital=clean(((P(*)(P))(b+0x1fe350))(nation));float x,y;
  if(capital&&ptr(capital,0x1d0)==map&&owner(capital)==nation&&
     observed(&view,visibility,capital)&&project(s,capital,&x,&y,b)){
   /* The canonical polity's own capital wins over its provincial corps.
    * If absent/offscreen, use the largest visible corps' valid capital. */
   if(p->capital&&((p->template_id==key&&identity!=key)||
      ((p->template_id==key)==(identity==key)&&weight<=p->territory)))continue;
   p->owner=nation;p->template_id=identity;
   p->area=capital;p->area_id=word(capital,8);p->anchor_x=x;p->anchor_y=y;p->capital=1;p->territory=weight;
  }else if(!p->capital&&(!p->area||weight>p->territory)&&observed(&view,visibility,area)&&project(s,area,&x,&y,b)){
   p->owner=nation;p->template_id=identity;
   p->area=area;p->area_id=id;p->anchor_x=x;p->anchor_y=y;p->territory=weight;
  }
 }
 P resources=ptr(cache,0x20),ring=ptr(cache,0x18);U count=s->count;s->count=0;
 for(U i=0;i<count;i++){
  Badge2936 p=s->badges[i];if(!p.area)continue;
  if(!resources){resources=ptr(p.area,0x1d8);if(!resources)continue;*(P*)(cache+0x20)=resources;}
  if(!ring){ring=sprite(resources,"flag_frame.png",b);if(!ring)continue;*(P*)(cache+0x18)=ring;}
  P def=ptr(p.owner,8);p.sprite=def?artwork(resources,word(def,0),b):0;if(!p.sprite)continue;
  p.radius=.5f*maxf(maxf(scalar(ring,0x30),scalar(ring,0x34)),maxf(scalar(p.sprite,0x30),scalar(p.sprite,0x34)));
  if(!(p.radius>0.f&&p.radius<width*.25f&&p.radius<height*.25f))continue;
  s->badges[s->count++]=p;
 }
 layout(s);leaders(s,b);
 for(U i=0;i<s->count;i++){
  Badge2936*p=s->badges+i;if(!p->placed)continue;
  draw_sprite(ring,p->x,p->y,s->scale,b);draw_sprite(p->sprite,p->x,p->y,s->scale,b);
 }
 s->active=1;
finish:
 /* Same stock effects plus Realistic fog chain, exactly once, as a08400. */
 realism_visibility_map2922(renderer);
}
__attribute__((used)) P map_overview_pick2936(P raw_map,float x,float y){
 P b=ui_base50(),map=clean(raw_map);Overview2936*s=state(b);
 if(s->magic!=MAGIC2936||!s->active||s->map!=map||!mode(map,b)||
    s->manager!=ptr(map,0x1e0)||s->vector!=ptr(s->manager,0x28)||
    s->kernel!=ptr(map,8)||s->camera!=ptr(map,0x1d8)||
    s->canvas_width!=(float)(int)word(s->gfx,0x18)||s->canvas_height!=(float)(int)word(s->gfx,0x1c))goto ordinary;
 if(s->era!=current_era(map,s->kernel,b))goto ordinary;
 for(U i=0;i<3u;i++)if(s->camera_words[i]!=word(s->camera,0x28+i*4u))goto ordinary;
 for(U i=0;i<49u;i++)if(s->camera_words[i+3u]!=word(s->camera,0x8c+i*4u))goto ordinary;
 for(U i=0;i<s->count;i++){
  Badge2936*p=s->badges+i;float dx=x-p->x,dy=y-p->y,r=p->radius*s->scale;
  if(!p->placed||dx*dx+dy*dy>r*r)continue;
  P area=clean(((P(*)(P,U))(b+0x24aa90))(s->manager,p->area_id));
  if(area!=p->area||owner(area)!=p->owner||!ptr(p->owner,8)||word(ptr(p->owner,8),0)!=p->template_id)goto ordinary;
  VisionFrame2925 view;int visibility=fog_observer2926(&view,map,b);
  if(!observed(&view,visibility,area))goto ordinary;
  return area;
 }
ordinary:
 return ((P(*)(P,float,float))(b+0x1b9b54))(raw_map,x,y);
}
