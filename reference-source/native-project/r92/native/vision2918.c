#pragma clang section text=".text2913" rodata=".rodata2913"
#include "vision2918.h"
#include "receipts92.h"
#include "difficulty2918.h"
#include "entities92.h"
#include "turns92.h"
#include "history92.h"
typedef unsigned long P;typedef unsigned U;
static P clean(P p){return p&0x00ffffffffffffffUL;}
static P raw(P p,U off){return p?*(P*)(clean(p)+off):0;}
static P ptr(P p,U off){return clean(raw(p,off));}
static int val(P p,U off){return p?*(int*)(clean(p)+off):0;}
static int byte(P p,U off){return p?*(unsigned char*)(clean(p)+off):0;}
static P world(P b){P k=((P(*)(void))(b+0x1dcb3c))();return k?((P(*)(P,const char*))(b+0x1dd674))(k,"Battle"):0;}
static int active_world(P w,P b){return difficulty2918_ai_profile(b)==3&&w&&val(w,0x1f4)==2&&!byte(w,0x254);}
__attribute__((used)) int vision2918_active(P b){return active_world(world(b),b);}
static P player(P w,P b){P m=raw(w,0x290);return m?((P(*)(P))(b+0x1b7578))(m):0;}
static int own_unit(P area,P observer){P unit=ptr(area,0x128);return unit&&ptr(unit,0x28)==observer&&val(unit,0x44)>0;}
static int own_city(P area,P observer){P city=ptr(area,0xe8),cfg=ptr(city,8),body=ptr(city,0xd8);return ptr(area,0x120)==observer&&cfg&&val(cfg,4)==9&&body&&val(body,0x44)>0;}
#define VISION2922_MAGIC 0x56323924u
#define VISION2922_TILES 49152u
#define VISION2922_CACHE_TILES 20480u
/* Separate the current AI observer from the human rendering observer. Both
 * cover every shipped conquest (largest 15,642 tiles), inside the same RW
 * reservation. Larger IDs retain the exact uncached predicate. No saved
 * fields or gameplay RNG are used by this two-entry LRU. */
typedef struct {U generation,revision,event,used;P map,observer;U pages[VISION2922_CACHE_TILES/256];unsigned char bits[VISION2922_CACHE_TILES/4];} VisionBank2924;
typedef struct {U magic,clock,hits,misses,nodes,pad;VisionBank2924 banks[2];} VisionCache2922;
_Static_assert(sizeof(VisionCache2922)<=VISION2922_CACHE_END-VISION2922_CACHE_OFFSET,"vision intrudes into quote scratch");
_Static_assert(JL_FACTION_RUNTIME2913+VISION2922_CACHE_END<=JL_UNDO178,"vision/quote/undo RW range");
static VisionCache2922*vc(P b){return(void*)(b+JL_FACTION_RUNTIME2913+VISION2922_CACHE_OFFSET);}
static void invalidate_bank2924(VisionBank2924*s){
 if(s->generation==0xffffffffu){*s=(VisionBank2924){.generation=1};return;}
 s->generation++;s->map=0;
}
static void initialize_cache2924(VisionCache2922*s){
 if(s->magic!=VISION2922_MAGIC)*s=(VisionCache2922){.magic=VISION2922_MAGIC};
}
__attribute__((used)) void vision2918_invalidate(P b){VisionCache2922*s=vc(b);initialize_cache2924(s);for(U i=0;i<2;i++)invalidate_bank2924(s->banks+i);}
__attribute__((used)) void vision2918_invalidate_observer(P observer,P b){
 VisionCache2922*s=vc(b);initialize_cache2924(s);observer=clean(observer);
 for(U i=0;i<2;i++)if(!observer||s->banks[i].observer==observer)invalidate_bank2924(s->banks+i);
}
__attribute__((used)) void vision2922_counters(P b,U*out){if(out){VisionCache2922*s=vc(b);out[0]=s->hits;out[1]=s->misses;out[2]=s->nodes;}}
/* Radius <=3 contains at most37 real hexes. The bounded graph rejects loops
 * or malformed neighborhoods without following an unbounded object chain. */
static U disk(P area,P map,U radius,P nodes[37],unsigned char depth[37]){
 P seen[128]={0};U count=1;nodes[0]=area;depth[0]=0;seen[((area>>4)^(area>>10))&127]=area;
 for(U i=0;i<count;i++){
  if(depth[i]>=radius)continue;
  for(U d=0;d<6;d++){
   P next=ptr(nodes[i],0x20+d*8);if(!next||!byte(next,0x14)||ptr(next,0x1d0)!=map)continue;
   U slot=(U)((next>>4)^(next>>10))&127,probes=0;
   while(seen[slot]&&seen[slot]!=next&&probes<128){slot=(slot+1)&127;probes++;}
   if(probes==128)return 0;
   if(!seen[slot]){if(count==37)return 0;seen[slot]=next;nodes[count]=next;depth[count++]=(unsigned char)(depth[i]+1);}
  }
 }
 return count;
}
static int visible_uncached(P observer,P area,P map,P base){
 if(ptr(area,0x120)==observer)return 1;
 P nodes[37];unsigned char depth[37];U n=disk(area,map,3,nodes,depth);
 for(U i=0;i<n;i++){vc(base)->nodes++;if((depth[i]<=2&&own_unit(nodes[i],observer))||own_city(nodes[i],observer))return 1;}
 return 0;
}
static int visible_on_map(P observer,P area,P map,P base){
 area=clean(area);
 if(!area||!byte(area,0x14)||ptr(area,0x1d0)!=map)return 0;
 if(ptr(area,0x120)==observer)return 1;
 Receipts92*r=(void*)(base+JL_RECEIPTS92);if(r->loading||r->activeToken)return visible_uncached(observer,area,map,base);
 VisionCache2922*cache=vc(base);initialize_cache2924(cache);
 VisionBank2924*s=cache->banks;
 if(s[0].observer==observer)s+=0;
 else if(s[1].observer==observer)s+=1;
 else if(!s[0].observer)s+=0;
 else if(!s[1].observer)s+=1;
 else s+=s[1].used<s[0].used?1:0;
 if(s->map!=map||s->observer!=observer||s->revision!=r->live.revision||s->event!=r->live.nextEvent){invalidate_bank2924(s);s->map=map;s->observer=observer;s->revision=r->live.revision;s->event=r->live.nextEvent;}
 if(cache->clock==0xffffffffu){cache->clock=0;cache->banks[0].used=cache->banks[1].used=0;}
 s->used=++cache->clock;
 U tile=(U)val(area,8);if(tile>=VISION2922_CACHE_TILES){cache->misses++;return visible_uncached(observer,area,map,base);}
 U page=tile/256,index=tile/4,shift=(tile&3)*2;
 if(s->pages[page]!=s->generation){for(U i=page*64;i<(page+1)*64;i++)s->bits[i]=0;s->pages[page]=s->generation;}
 U value=(s->bits[index]>>shift)&3;if(value){cache->hits++;return value==2;}
 cache->misses++;int yes=visible_uncached(observer,area,map,base);s->bits[index]|=(unsigned char)((yes?2:1)<<shift);return yes;
}
__attribute__((used)) int vision2918_visible(P observer,P area,P base){
 P w=world(base);
 if(!active_world(w,base))return 1;
 P map=ptr(w,0x288);observer=clean(observer);
 return map&&observer&&ptr(observer,0x3e0)==map&&visible_on_map(observer,area,map,base);
}

static const Receipt92*vr(const ReceiptBank92*s,U block,U field){return receipts_lookup92(s,(ReceiptKey92){VISION2918_DOMAIN,block,0,field});}
static int vp(Receipts92*s,U block,U field,U lo,U hi){return receipts_command92(s,VISION2918_DOMAIN,162,field)==1&&receipts_command92(s,block,163,0)==1&&receipts_command92(s,lo,166,hi)==1;}
static int vf(Receipts92*s,U t,int ok){if(ok&&receipts_command92(s,t,168,0)==1)return 1;receipts_command92(s,t,169,0);return 0;}
static int meta(P country,P map,P w,int create,P b){
 Receipts92*s=(void*)(b+JL_RECEIPTS92);U count=(U)val(map,0x150),owner=(U)val(country,0)+1,era=(U)val(w,0x1f8);
 if(!count||count>VISION2922_TILES||!owner||owner>1048576u||!era||era>R92_MAX)return 0;
 const Receipt92*r=vr(&s->live,0,1),*who=vr(&s->live,0,2),*scope=vr(&s->live,0,3),*root=receipts_lookup92(&s->live,(ReceiptKey92){E92_DOMAIN,0,0,1});
 if(!root)return 0;
 if(r)return who&&scope&&r->lo==count&&r->hi==0x20001&&who->lo==owner&&who->hi==era&&scope->lo==root->lo&&scope->hi==root->hi;
 if(!create||who||scope||s->loading||s->activeToken||s->live.count>R92_CAPACITY-16384u-3u)return 0;
 U t=(U)receipts_command92(s,s->live.revision,161,0);return t&&vf(s,t,vp(s,0,1,count,0x20001)&&vp(s,0,2,owner,era)&&vp(s,0,3,root->lo,root->hi));
}
int vision_frame_begin2925(VisionFrame2925 *frame,P renderMap,P base){
 P w=world(base);
 if(!active_world(w,base))return 0;
 P map=ptr(w,0x288),observer=clean(player(w,base));
 if(!map||map!=clean(renderMap)||!observer||ptr(observer,0x3e0)!=map)return 0;
 *frame=(VisionFrame2925){.map=map,.observer=observer,.base=base};
 if(meta(observer,map,w,0,base)){
  frame->exploration=&((Receipts92*)(base+JL_RECEIPTS92))->live;
  frame->tiles=(U)val(map,0x150);
 }
 return 1;
}
int vision_frame_visible2925(const VisionFrame2925 *frame,P area){
 return visible_on_map(frame->observer,area,frame->map,frame->base);
}
int vision_frame_explored2925(VisionFrame2925 *frame,P area){
 if(!frame->exploration||!area||ptr(area,0x1d0)!=frame->map)return 0;
 U tile=(U)val(area,8);
 if(tile>=frame->tiles)return 0;
 U block=tile/60+1;
 if(block!=frame->block){
  const Receipt92 *row=vr(frame->exploration,block,1);
  frame->block=block;
  frame->lower=row?row->lo:0;
  frame->upper=row?row->hi:0;
 }
 U bits=tile%60<30?frame->lower:frame->upper;
 return (bits>>(tile%30))&1u;
}
static int observe_ready(P c,P*map,P*w,P b){
 if(!vision2918_active(b))return 0;Receipts92*s=(void*)(b+JL_RECEIPTS92);
 if(s->loading||s->activeToken||!history_ready92(b))return 0;
 *w=world(b);*map=ptr(*w,0x288);return c&&clean(player(*w,b))==c&&ptr(c,0x3e0)==*map&&turns_native92(c,181,0,b)>0&&meta(c,*map,*w,1,b);
}
static void observe_disk(P area,P map,U radius,P b){
 if(!area||!byte(area,0x14)||ptr(area,0x1d0)!=map)return;
 P nodes[37];unsigned char depth[37];U n=disk(area,map,radius,nodes,depth);if(!n)return;
 typedef struct{U id,lo,hi;} Block;Block blocks[37];U count=0,changed=0;Receipts92*s=(void*)(b+JL_RECEIPTS92);U tiles=(U)val(map,0x150);
 for(U i=0;i<n;i++){
  U tile=(U)val(nodes[i],8);if(tile>=tiles)return;U id=tile/60+1,offset=tile%60,j=0;
  for(;j<count&&blocks[j].id!=id;j++){}
  if(j==count){const Receipt92*r=vr(&s->live,id,1);blocks[count++]=(Block){id,r?r->lo:0,r?r->hi:0};}
  U bit=1u<<(offset%30);U*v=offset<30?&blocks[j].lo:&blocks[j].hi;if(!(*v&bit)){*v|=bit;changed=1;}
 }
 if(!changed||s->live.count>R92_CAPACITY-16384u-count)return;
 U t=(U)receipts_command92(s,s->live.revision,161,0);if(!t)return;int ok=1;
 for(U i=0;i<count&&ok;i++)ok=vp(s,blocks[i].id,1,blocks[i].lo,blocks[i].hi);
 vf(s,t,ok);
}
/* Called after the original Army.area store. Initialization, unsuccessful
 * moves and nonplayer units cannot reveal terrain through this bridge. */
__attribute__((used)) void vision2918_observe_move(P army,P next,P b){
 army=clean(army);next=clean(next);if(!army||ptr(army,0xd0)!=next||val(army,0x44)<=0)return;
 P c=ptr(army,0x28),map,w;if(!observe_ready(c,&map,&w,b)||entities_native92(army,214,0,b)!=1)return;
 observe_disk(next,map,2,b);vision2918_invalidate(b);
}
__attribute__((used)) void vision2918_observe_country(P country,P b){
 P c=clean(country),map,w;if(!observe_ready(c,&map,&w,b))return;
 /* Validate the complete owned-area list before recording any list entry. */
 P end=c+0x50,node=ptr(c,0x58),prior=end;U count=0,expected=(U)val(c,0x60);
 if(expected>49152u||raw(c,0x60)!=expected)return;
 while(node!=end){if(!node||++count>expected||ptr(node,0)!=prior||!ptr(node,0x10))return;prior=node;node=ptr(node,8);}
 if(count!=expected||ptr(c,0x50)!=prior)return;
 for(node=ptr(c,0x58);node!=end;node=ptr(node,8)){P a=ptr(node,0x10);if(ptr(a,0x120)==c)observe_disk(a,map,own_city(a,c)?3:0,b);}
 Receipts92*s=(void*)(b+JL_RECEIPTS92);U limit=s->live.count;
 for(U i=0;i<limit;i++){Receipt92 r=s->live.rows[i];if(r.key.domain!=E92_UNIT_DOMAIN||r.key.subject||r.key.field!=2||r.hi!=1)continue;
  P a=clean(entities_resolve_unit92(r.key.entity,b)),at=ptr(a,0xd0);if(a&&at&&ptr(a,0x28)==c&&val(a,0x44)>0&&ptr(at,0x128)==a)observe_disk(at,map,2,b);}
 vision2918_invalidate(b);
}
__attribute__((used)) int vision2918_explored(P area,P b){
 if(!vision2918_active(b))return 0;P w=world(b),map=ptr(w,0x288),c=clean(player(w,b));area=clean(area);
 if(!area||ptr(area,0x1d0)!=map||!meta(c,map,w,0,b))return 0;U tile=(U)val(area,8);if(tile>=(U)val(map,0x150))return 0;
 const Receipt92*r=vr(&((Receipts92*)(b+JL_RECEIPTS92))->live,tile/60+1,1);return r&&(((tile%60<30?r->lo:r->hi)>>(tile%30))&1u);
}
__attribute__((used)) int vision2918_valid_bank(const ReceiptBank92*s){
 if(!s||s->count>R92_CAPACITY)return 0;const Receipt92*m=vr(s,0,1),*who=vr(s,0,2),*scope=vr(s,0,3),*root=receipts_lookup92(s,(ReceiptKey92){E92_DOMAIN,0,0,1});
 U mode=0;for(U i=0;i<s->count;i++){
  const Receipt92*d=s->rows+i;
  if(d->key.domain==DIFFICULTY2918_DOMAIN&&d->key.entity==2&&d->key.field==1&&
     who&&d->key.subject==who->hi&&d->lo==3&&d->hi==DIFFICULTY2918_SCHEMA)mode++;
 }
 for(U i=0;i<s->count;i++){
  const Receipt92*r=s->rows+i;if(r->key.domain!=VISION2918_DOMAIN)continue;
  if(mode!=1||r->key.subject||!m||!who||!scope||!root||!m->lo||m->lo>VISION2922_TILES||m->hi!=0x20001||!who->lo||who->lo>1048576u||!who->hi||who->hi>R92_MAX||scope->lo!=root->lo||scope->hi!=root->hi||receipts_lookup92(s,r->key)!=r)return 0;
  U block=r->key.entity;if(!block){if(r->key.field<1||r->key.field>3)return 0;continue;}
  if(r->key.field!=1||block>(m->lo+59u)/60u||(!r->lo&&!r->hi))return 0;
  U left=m->lo-(block-1)*60,lo=left<30?left:30,hi=left>30?(left-30<30?left-30:30):0;
  if((r->lo&~((1u<<lo)-1u))||(r->hi&~((1u<<hi)-1u)))return 0;
 }
 return 1;
}
