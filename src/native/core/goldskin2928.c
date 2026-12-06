/* Presentation data and player-deployed mode officers. Only an already owned
 * outfit can bind to a real human-controlled General in its current World. */
#include "goldskin2928.h"
#include "raven_asset108.h"
#include "native_layout72.h"
#include "battle72.h"
#pragma clang section text=".textpresentation2928" rodata=".ropresentation2928"
typedef GoldPtr2928 P;
typedef unsigned U;
typedef struct {U id,owner,width,height;char zh[28],en[39],path[48];} Art;
typedef struct {U id;char zh[28],en[46],detail[208],english[210];} Trait;
typedef struct {U id,slot,gold,medals,count,items[8][2];char zh[34],en[39];} Price;
typedef struct {U id,owner,role,slot;Art original,skin;Trait effect;Price price;char name[2][64],source[2][320];} Row;
typedef struct {U signature,version,count,recordSize;Row rows[17];} Table;
typedef struct {P table,world,map,human;U loading,round,turn,ever;P nonce; } Cache;
#define GOLD_STATE2928 (JL_MUSIC_SHUFFLE2922+0x700ul)
_Static_assert(sizeof(Row)==1704 && sizeof(Art)==132 && sizeof(Trait)==496 && sizeof(Price)==160,"gallery ABI");
_Static_assert(GOLD_STATE2928+sizeof(Cache)<JL_MUSIC_SHUFFLE2922+0x800ul,"gold cache reservation");
extern P ui_base50(void);
static P clean(P p){return p & 0x00fffffffffffffful;}
static P raw(P p,U off){return p?*(P*)(clean(p)+off):0;}
static P ptr(P p,U off){return clean(raw(p,off));}
static int object(P p){return clean(p)>=65536 && !(p&7);}
static U word(P p,U off){return *(U*)(clean(p)+off);}
static const Table *catalog(P b){
 Cache *c=(void*)(b+GOLD_STATE2928);
 if(c->table)return (const Table*)c->table;
 if(c->loading)return 0;
 c->loading=1;size_t bytes=0;
 Table *t=(Table*)raven_asset108(b,"crownless/goldskins2928/catalogue.bin",sizeof(Table),&bytes);
 int ok=t&&bytes==sizeof(Table)&&t->signature==0x384b5347&&t->version==1&&t->count==17&&t->recordSize==sizeof(Row);
 for(U i=0;ok&&i<17;i++){
  const Row *r=t->rows+i;
  ok=r->id==65009+i && r->skin.id==r->id && r->original.id==r->owner && r->skin.owner==r->owner &&
     r->effect.id==r->id && r->price.id==r->id && r->role>=1 && r->role<=3 &&
     ((!r->slot&&r->role==3)||(r->slot==30+i && r->role!=3 && r->price.gold==50000)) &&
     r->price.slot==r->slot && !r->name[0][63] && !r->name[1][63] && !r->source[0][319] && !r->source[1][319] &&
     !r->skin.zh[27] && !r->skin.en[38] && !r->skin.path[47] &&!r->original.path[47];
  for(U j=0;ok&&j<i;j++)if(t->rows[j].owner==r->owner)ok=0;
 }
 if(ok)c->table=(P)t;
 else if(t)((void(*)(void*))(b+0x1580f0))(t);
 c->loading=0;return ok?t:0;
}
static const Row *query(U id,P base){
 if(!id)return 0;
 const Table *t=catalog(base);if(!t)return 0;
 if(id>=65009&&id<=65025)return t->rows+(id-65009);
 for(U i=0;i<t->count;i++)if(t->rows[i].owner==id)return t->rows+i;
 return 0;
}
const void *gold_field2928(U id,U sel,int en){
 const Row *r=query(id,ui_base50());if(!r)return 0;
 if(sel==GS_ART2928)return id==r->owner?&r->original:&r->skin;
 if(id!=r->id)return 0;
 if(sel==GS_TRAIT2928)return &r->effect;
 if(sel==GS_PRICE2928)return r->slot?&r->price:0;
 if(sel==GS_EPITHET2928)return r->name[!!en];
 if(sel==GS_SOURCE2928)return r->source[!!en];
 return 0;
}
unsigned gold_role2928(U id){const Row *r=query(id,ui_base50());return r?r->role:0;}
unsigned gold_owner2928(U id){const Row *r=id>=65009&&id<=65025?query(id,ui_base50()):0;return r?r->owner:0;}
static P world(P k,P b){
 if(!object(k))return 0;
 P w=clean(((P(*)(P,const char*))(b+0x1dd674))(k,"Battle"));
 if(!object(w)||ptr(w,8)!=clean(k)||*(unsigned char*)(w+0x219)||*(unsigned char*)(w+0x21a)||
    *(unsigned char*)(w+0x254)||*(unsigned char*)(w+0x255))return 0;
 if(((int(*)(P))(b+0x184b340))(k))return 0;
 return w;
}
static P player(P w){
 P m=ptr(w,0x290),begin=ptr(m,0x28),end=ptr(m,0x30);
 if(!object(begin)||end<=begin||end-begin>255*8ul||end%8)return 0;
 P human=0;
 for(P p=begin;p<end;p+=8){P c=ptr(p,0);if(!object(c)||!ptr(c,8)||*(unsigned char*)(c+0x138))continue;if(human)return 0;human=c;}
 if(!human||word(human,0)<1||word(human,0)>(end-begin)/8||ptr(begin,8u*(word(human,0)-1))!=human)return 0;
 return human;
}
static P matches(P g,P c,P map,U owner,P k,P b){
 if(!object(g)||raw(g,0xc8))return 0; /* HQ officers retain their stock roster path. */
 P a=ptr(g,0xd0),ar=ptr(a,0xd0),cf=ptr(g,0x78);
 if(!object(a)||!object(ar)||!object(cf)||ptr(a,0x30)!=g||ptr(a,0x28)!=c||ptr(ar,0x128)!=a||
    ptr(ar,0x1d0)!=map||(int)word(a,0x44)<=0)return 0;
 P db=ptr(k,0x168);
 if(!db)return 0;
 if(cf==clean(((P(*)(P,U))(b+0x19c590))(db,owner)))return g;
 U n=word(b,0x15b0000);
 P ids=ptr(b,0x1e40050),owners=ptr(b,0x1e40058),clones=ptr(b,0x1e400a8);
 if(!ids||!owners||!clones||n>256)return 0;
 for(U i=0;i<n;i++)if(word(owners,4*i)==owner && word(ids,4*i)>=65009 && word(ids,4*i)<=65024 &&
                        ptr(clones,8*i)==cf)return g;
 return 0;
}
int gold_actor_owned2928(P k,P g,U owner,P b){
 P w=world(k,b),map=ptr(w,0x288),c=w?player(w):0;
 return c&&map&&matches(clean(g),c,map,owner,k,b);
}
static U registry(P b,P *ids,P *owners,P *own,P *worn,P *clones){
 U n=word(b,0x15b0000);*ids=ptr(b,0x1e40050);*owners=ptr(b,0x1e40058);*own=ptr(b,0x1e40060);*worn=ptr(b,0x1e40068);*clones=ptr(b,0x1e400a8);
 return n<=256&&*ids&&*owners&&*own&&*worn&&*clones?n:0;
}
P gold_local_actor2928(P k,U owner,P b){
 const Row *r=query(owner,b);if(!r||r->role==3)return 0;
 P w=world(k,b),map=ptr(w,0x288),c=w?player(w):0;
 if(!c||!map||ptr(c,0x3e0)!=map||!ptr(map,0x1e0)||
    clean(((P(*)(P))(b+0x1b74dc))(ptr(w,0x290)))!=c)return 0;
 U cells=word(map,0x150);if(!cells||cells>49152)return 0;
 for(U i=0;i<cells;i++){
  P ar=clean(((P(*)(P,U))(b+0x1b9948))(map,i)),a=ptr(ar,0x128);
  if(!a||ptr(a,0x28)!=c)continue;
  P g=ptr(a,0x30);if(g&&matches(g,c,map,owner,k,b))return g;
 }
 return 0;
}
P gold_prepare_pose2928(P k,P g,U owner,U id,P b){
 const Row *r=query(owner,b);if(!r||r->role==3||(id&&id!=r->id)||!gold_actor_owned2928(k,g,owner,b))return 0;
 P db=ptr(k,0x168),original=((P(*)(P,U))(b+0x19c590))(db,owner);
 if(!original||word(original,0)!=owner)return 0;
 if(!id)return original;
 P ids,owners,owns,worn,clones;
 U n=registry(b,&ids,&owners,&owns,&worn,&clones);
 for(U i=0;i<n;i++)if(word(ids,4*i)==id&&word(owners,4*i)==owner&&*(unsigned char*)(owns+i)){
  P def=((P(*)(P,U))(b+0x19c590))(db,id);if(!def||word(def,0)!=id)return 0;
  P clone=((P(*)(P,P,U))(b+0xafd000))(original,def,i);
  return clone&&ptr(clones,8*i)==clean(clone)&&word(clone,0)==owner?clone:0;
 }
 return 0;
}
/* A load constructs fresh field generals. Reattach the saved wardrobe selection
 * to the exact controlled deployment. No animation or skill transfer is saved
 * into the soldier's General, and captured/AI actors get their source back. */
void gold_invalidate_deployed2928(P b){Cache *c=(void*)(b+GOLD_STATE2928);c->world=0;c->ever=1;}
void gold_sync_deployed2928(P k,P b){
 Cache *cache=(void*)(b+GOLD_STATE2928);P w=world(k,b),map=ptr(w,0x288),c=w?player(w):0;
 if(!c||!map||ptr(c,0x3e0)!=map||!ptr(map,0x1e0)){cache->world=0;return;}
 U round=((U(*)(P,const char*))(b+0x1ddc9c))(k,"GameRound"),turn=word(ptr(w,0x290),0x48);
 U cells=word(map,0x150);if(!cells||cells>49152)return;
 P areas=ptr(map,0x1e0);
 if(cache->world==w&&cache->map==map&&cache->human==c&&cache->round==round&&cache->turn==turn&&cache->nonce==areas)return;
 cache->world=w;cache->map=map;cache->human=c;cache->round=round;cache->turn=turn;cache->nonce=areas;
 P ids,owners,owns,worn,clones;U n=registry(b,&ids,&owners,&owns,&worn,&clones);
 if(!n)return;
 const Table *t=catalog(b);if(!t)return;
 U active[17]={0};int have=0;
 for(U i=0;i<n;i++){U id=word(ids,4*i);if(id<65009||id>65024||!*(unsigned char*)(owns+i))continue;
  if(*(unsigned char*)(worn+i)){active[id-65009]=id;have=1;}}
 if(!have&&!cache->ever)return;cache->ever=have;
 for(U i=0;i<cells;i++){
  P ar=clean(((P(*)(P,U))(b+0x1b9948))(map,i)),a=ptr(ar,0x128),g=ptr(a,0x30),cf=ptr(g,0x78);
  if(!g||raw(g,0xc8)||!cf||ptr(g,0xd0)!=a||ptr(a,0xd0)!=ar||ptr(ar,0x1d0)!=map)continue;
  U key=word(cf,0);const Row *r=0;
  for(U j=0;j<16;j++)if(t->rows[j].owner==key){r=t->rows+j;break;}
  if(!r)continue;
  if(ptr(a,0x28)==c){
   P pose=gold_prepare_pose2928(k,g,key,active[r->id-65009],b);if(pose)*(P*)(g+0x78)=pose;
  }else{
   for(U h=0;h<n;h++)if(word(ids,h*4)==r->id&&ptr(clones,h*8)==cf){
    P db=ptr(k,0x168),orig=db?((P(*)(P,U))(b+0x19c590))(db,key):0;
    if(orig)*(P*)(g+0x78)=orig;break;
   }
  }
 }
}
void gold_intrinsic_cast2928(P a,U family,P b){
 if(family!=7||!object(a))return;
 B72P args[2]={a,0};int ok=0;
 battle_lua92("EW6_GoldCast2928",args,2,&ok,b);
}

/* The original shop also has a direct buy button. New conditional offers
 * use the same staged purchase transaction from either entrance. */
extern int ward_buy2925(P,unsigned,P);
__attribute__((used)) P gold_stock_offer2928(P k){
 P b=ui_base50(),offer=((P(*)(P))(b+0xda0990))(k);
 if(!offer)return 0;
 U id=word(offer,4);
 if(id<65009||id>65025)return offer;
 int result=ward_buy2925(k,id,b);
 if(result>0)((void(*)(void))(b+0xda0414))();
 else {
  P screen=((P(*)(void))(b+0xda0d48))();
  if(screen)((void(*)(P,const char*))(b+0xda0a2c))(screen,(const char*)(b+(result==-1?0xda1194:0xda11a1)));
 }
 return 0;
}
