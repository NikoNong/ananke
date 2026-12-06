#pragma clang section text=".text147" rodata=".rodata147"
/* Inspect the real selected player's search once per displayed frame. Use
 * three display-only sprites; no orders or visibility records are modified. */
typedef struct {
 P map, selected, records, owner, sources;
 unsigned tiles, source, budget;
 int fog;
 VisionFrame2925 frame;
} MoveView2926;
typedef struct {
 unsigned char sprite[0xe0] __attribute__((aligned(16)));
 unsigned ready;
} MoveSprite2926;

static int move_view2926(MoveView2926 *v,P map,P b){
 P selected=ptr(map,0x60),army=ptr(selected,0x128);
 if(!army||ptr(army,0xd0)!=selected||(int)word(army,0x44)<=0||
    ptr(selected,0x138)||ptr(selected,0x140)||(int)word(map,0x10c)>0||
    *(unsigned char*)(clean(map)+0x108)||*(int*)(b+0x16cf014)!=0)return 0;
 P kernel=kernel2918(b);
 P manager=kernel?((P(*)(P,const char*))(b+0x1dd674))(kernel,"Country"):0;
 P owner=ptr(army,0x28);
 if(!manager||!owner||ptr(owner,0x3e0)!=clean(map)||
    clean(((P(*)(P))(b+0x1b7578))(manager))!=owner||
    clean(((P(*)(P))(b+0x1b74dc))(manager))!=owner)return 0;
 unsigned count=word(map,0x150),w=word(map,0x178),h=word(map,0x17c),source=word(selected,8);
 unsigned budget=word(army,0x4c);
 P search=ptr(map,0xa0),records=ptr(search,0x30);
 if(!count||count>49152||!w||!h||w>49152/h||w*h!=count||source>=count||
    !budget||budget>256||!records||ptr(search,0)!=clean(map)||word(search,8)!=source||
    !*(unsigned char*)(records+(P)source*20+16))return 0;
 P scene=((P(*)(P,const char*))(b+0x1df63c))(kernel,"SceneBattle");
 if(!scene||ptr(scene,0)!=b+0x8c1178||ptr(scene,8)!=clean(kernel)||ptr(scene,0x2b8)!=clean(map))return 0;
 P form=ptr(scene,0x60);if(!form)return 0;
 v->sources=((P(*)(P,const char*))(b+0x2e51c4))(form,"grok_move_sources");
 if(!v->sources)return 0;
 v->map=map;v->selected=selected;v->records=records;v->owner=owner;v->tiles=count;
 v->source=source;v->budget=budget;v->fog=vision_frame_begin2925(&v->frame,map,b);
 return 1;
}
static unsigned move_mark2926(const MoveView2926 *v,P tile,P b){
 unsigned id=word(tile,8);
 if(id>=v->tiles||id==v->source||!*(unsigned char*)(clean(tile)+0x14)||ptr(tile,0x1d0)!=clean(v->map))return 0;
 /* Fog shows possible exploration *orders*, never enemies or a guaranteed
  * landing. Its signal is independent of the stock search tree, which may
  * stop at an unseen hostile. Actual movement still resolves on click. */
 if(v->fog&&!vision_frame_visible2925(&v->frame,tile)){
  int distance=((int(*)(P,int,int))(b+0x1bc1bc))(v->map,(int)v->source,(int)id);
  return distance>0&&(unsigned)distance<=v->budget?2u:0u;
 }
 if(*(unsigned char*)(v->records+(P)id*20+16)&&
    ((int(*)(P,int))(b+0x1bba40))(v->map,(int)id)&&!ptr(tile,0x128))return 1;
 /* Keep the normal attack/ranged target indicator for an occupied tile.
  * Mark only adjacent, revealed terrain as blocked rather than painting
  * every distant hex on the world map. */
 if(!ptr(tile,0x128)){
  for(unsigned i=0;i<6;i++)if(ptr(v->selected,0x20+8*i)==clean(tile))return 3;
 }
 return 0;
}
__attribute__((noinline)) static void move_pass2926(P renderer,P b){
 P map=raw(renderer,0x18);if(!map||!ptr(map,0x60))return;
 MoveView2926 view;if(!move_view2926(&view,map,b))return;
 int x0=(int)word(map,0x200),x1=(int)word(map,0x204),y0=(int)word(map,0x208),y1=(int)word(map,0x20c);
 if(x0<0||y0<0||x1<x0||y1<y0||x1-x0>255||y1-y0>255||(unsigned)(x1-x0+1)*(unsigned)(y1-y0+1)>8192)return;
 MoveSprite2926 brushes[3];for(unsigned i=0;i<3;i++)brushes[i].ready=0;
 static const char keys[][25]={"grok_hex_revealed","grok_hex_fogreachable","grok_hex_unreachable"};
 P gfx=0;unsigned active=0;float hw=0.f,hh=0.f;
 for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
  P tile=((P(*)(P,int,int))(b+0x1b9ca8))(map,x,y);if(!tile)continue;
  unsigned mark=move_mark2926(&view,tile,b);if(!mark)continue;
  MoveSprite2926 *brush=brushes+mark-1;
  if(!brush->ready){
   /* MapResource only knows registered world frames. Borrow the CImage
    * texture/sprite from this scene's normal UI asset loader; never create
    * or release a GL texture in the map pass. Hidden widgets own lifetime. */
   P widget=((P(*)(P,const char*))(b+0x2e51c4))(view.sources,keys[mark-1]);
   P sprite=ptr(widget,0x1c0);
   if(!sprite||!ptr(widget,0x1b8)){brush->ready=2;continue;}
   for(unsigned n=0;n<sizeof(brush->sprite)/sizeof(P);n++)
    ((P*)brush->sprite)[n]=((P*)sprite)[n];
   brush->ready=1;
  }
  if(brush->ready!=1)continue;
  float sx=(float)(int)word(tile,0xc),sy=(float)(int)word(tile,0x10);
  if(!gfx){
   float ex=sx+36.f,ey=sy+32.f;
   ((void(*)(P,float*,float*))(b+0x1b9974))(map,&ex,&ey);
   ((void(*)(P,float*,float*))(b+0x1b9974))(map,&sx,&sy);
   hw=ex-sx;hh=ey-sy;if(!(hw>0.f&&hh>0.f&&hw<4096.f&&hh<4096.f))return;
   gfx=((P(*)(void))(b+0x16d8ec))();if(!gfx)return;
  }else ((void(*)(P,float*,float*))(b+0x1b9974))(map,&sx,&sy);
  unsigned char *s=brush->sprite;
  if(active!=mark){
   ((void(*)(P,P))(b+0x1742bc))(gfx,*(P*)(s+0x20));
   ((void(*)(P,P))(b+0x1735bc))(gfx,*(P*)(s+0x18));
   ((void(*)(P,unsigned))(b+0x173448))(gfx,*(unsigned*)(s+0xd8));active=mark;
  }
  for(unsigned i=0;i<4;i++){
   *(float*)(s+0x50+24*i)=sx+(i==1||i==2?hw:-hw);
   *(float*)(s+0x54+24*i)=sy+(i>=2?hh:-hh);
  }
  ((void(*)(P,void*))(b+0x174dd0))(gfx,s+0x50);
 }
}
#pragma clang section text=".text2913" rodata=".rodata2913"
