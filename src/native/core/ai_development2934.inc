/* Read-only admission at the existing paid recruit candidate and factory.
 * Snapshot lifetime is this synchronous decision. No cross-turn cache, RNG,
 * artificial action quota, treasury write, free project or save field. */
#include "ai_development2934.h"
#include "entities92.h"
#include "vision2918.h"
#include "realism2918.h"
extern int tech_can_J(R92P,int);
static R92U dev_word2934(R92P p,R92U off){p=clean2913(p);return p>=65536ul&&!(p&3ul)?*(R92U*)(p+off):0;}
static int dev_troop2934(R92U kind){return kind==1||kind==2||kind==3||kind==4||kind==7;}
static R92P dev_tech_cell2934(R92P tree,R92U col,R92U level){
 R92P first=ptr2913(tree,col*24),last=ptr2913(tree,col*24+8),end=ptr2913(tree,col*24+16);
 if(!valid2913(first)||last<first||end<last||(last-first)%8||last-first>0x8000||level>=(last-first)/8)return 0;
 return ptr2913(first,level*8);
}
static void dev_project2934(R92P c,DevelopmentFacts2934*f){
 R92P t=ptr2913(c,0x18),tree=ptr2913(t,8);R92U level=dev_word2934(t,0x4c);
 if(!valid2913(t)||ptr2913(t,0)!=c||!valid2913(tree)||level>=5||dev_word2934(t,0x54))return;
 unsigned long best=~0ul;
 for(R92U col=0;col<2;col++){
  R92P row=dev_tech_cell2934(tree,col,level);R92U id=dev_word2934(row,0),time=dev_word2934(row,0x60),fee[3];
  if(!valid2913(row)||!id||id>R92_MAX||!time||time>1000)continue;
  int valid=1;for(R92U i=0;i<3;i++){fee[i]=dev_word2934(row,0x6c+i*4);if(fee[i]>R92_MAX)valid=0;}
  if(!valid||!tech_can_J(t,(int)id))continue;
  unsigned long score=fee[0]+5ul*fee[1]+10ul*fee[2];
  if(score<best){best=score;for(R92U i=0;i<3;i++)f->project[i]=fee[i];}
 }
}
static int dev_wars2934(R92P c,unsigned char hostile[1024],DevelopmentFacts2934*f,R92P b){
 R92P state=b+0x39ffa50;R92U n=*(R92U*)(state+24),id=dev_word2934(ptr2913(c,8),0);int found=0;
 if(*(R92U*)state!=0x31445045u||*(R92U*)(state+8)!=1||!n||n>256||!id||id>=1024)return 0;
 for(R92U i=0;i<n;i++){
  R92P r=state+0x24+28*i;R92U other=*(R92U*)r;
  if(!other||other>=1024)return 0;
  if(other==id){found=1;continue;}
  if(*(R92U*)(r+20)!=1)continue;
  R92P pair=clean2913(((R92P(*)(R92P,R92U,R92U))(b+0x2030a5c))(state,id,other));
  if(pair<65536ul||(pair&3ul)||dev_word2934(pair,28)!=1||dev_word2934(pair,20)>3)return 0;
  if(!dev_word2934(pair,20)){hostile[other]=1;f->wars++;}
 }
 return found;
}
typedef struct {R92P enemies[128];R92U count;} DevObserved2934;
static int dev_near2934(R92P c,R92P area,R92P map,const unsigned char hostile[1024],DevObserved2934*seen,DevelopmentFacts2934*f,R92P b){
 int danger=0,border=0;
 for(R92U i=0;i<7;i++){
  R92P tile=i?ptr2913(area,0x20+(i-1)*8):area;
  if(!valid2913(tile)||ptr2913(tile,0x1d0)!=map||!*(unsigned char*)(tile+0x14))continue;
  if(realism2918_enabled(b)&&!vision2918_visible(c,tile,b))continue;
  R92U owner=dev_word2934(ptr2913(ptr2913(tile,0x120),8),0);
  if(owner<1024&&hostile[owner])border=1;
  R92P army=ptr2913(tile,0x128),other=ptr2913(army,0x28),cfg=ptr2913(army,8);
  R92U enemy=dev_word2934(ptr2913(other,8),0),hp=dev_word2934(army,0x44),cap=dev_word2934(army,0x48);
  if(!enemy||enemy>=1024||!hostile[enemy]||!valid2913(cfg)||!hp||hp>cap||cap>65535||!dev_troop2934(dev_word2934(cfg,0x60)))continue;
  danger=1;R92U j=0;while(j<seen->count&&seen->enemies[j]!=army)j++;
  if(j==seen->count&&seen->count<128){seen->enemies[seen->count++]=army;f->visibleEnemies++;}
 }
 if(border)f->frontier++;
 return danger;
}
static int dev_snapshot2934(R92P c,R92P spawn,DevelopmentFacts2934*f,R92P b){
 unsigned char hostile[1024]={0};DevObserved2934 seen={0};int spawn_seen=0;
 if(!dev_wars2934(c,hostile,f,b))return 0;
 R92P map=ptr2913(c,0x3e0),sentinel=c+0x50,node=ptr2913(c,0x58),previous=sentinel;
 R92U count=dev_word2934(c,0x60);if(!valid2913(map)||count>32768)return 0;
 for(R92U i=0;i<count;i++){
  if(!valid2913(node)||node==sentinel||ptr2913(node,0)!=previous)return 0;
  R92P area=ptr2913(node,0x10);
  if(!valid2913(area)||ptr2913(area,0x120)!=c||ptr2913(area,0x1d0)!=map)return 0;
  R92P building=ptr2913(area,0xe8),cfg=ptr2913(building,8),body=ptr2913(building,0xd8);
  R92U type=dev_word2934(cfg,4);
  if(valid2913(building)&&ptr2913(building,0)==area&&valid2913(body)&&dev_word2934(body,0x44)){
   if(type==9){f->cities++;if(area==spawn)spawn_seen=1;if(dev_near2934(c,area,map,hostile,&seen,f,b))f->threatenedCities++;}
   if(type==3)f->ports++;
  }
  previous=node;node=ptr2913(node,8);
 }
 if(node!=sentinel||ptr2913(c,0x50)!=previous)return 0;
 if(!spawn_seen&&dev_near2934(c,spawn,map,hostile,&seen,f,b))f->threatenedCities++;
 Receipts92*s=(void*)(b+JL_RECEIPTS92);if(s->live.count>R92_CAPACITY)return 0;
 const Receipt92*run=entities_unit_scan_run92(b);
 if(!run)return 0;
 for(R92U i=0;i<s->live.count;i++){
  const Receipt92*r=s->live.rows+i;
  if(r->key.domain!=E92_UNIT_DOMAIN||r->key.subject||r->key.field!=2||r->hi!=1)continue;
  R92P army=clean2913(entities_resolve_live_unit_row92(run,r,b));
  if(!valid2913(army)||ptr2913(army,0x28)!=c)continue;
  R92P cfg=ptr2913(army,8),area=ptr2913(army,0xd0);R92U hp=dev_word2934(army,0x44),cap=dev_word2934(army,0x48),kind=dev_word2934(cfg,0x60);
  if(!valid2913(cfg)||!valid2913(area)||ptr2913(area,0x128)!=army||ptr2913(area,0x1d0)!=map||!hp||hp>cap||cap>65535||!dev_troop2934(kind))continue;
  if(f->units>=65536)return 0;
  f->units++;f->kind[kind]++;
 }
 dev_project2934(c,f);return 1;
}
static int ai_development_allowed2934(R92P country,R92P area,R92U army,const int price[3],R92P b){
 R92P c=clean2913(country);
 if(!valid2913(c)||!*(unsigned char*)(c+0x138)||!opponent2922_active(b))return 1;
 Receipts92*s=(void*)(b+JL_RECEIPTS92);
 if(s->loading||s->activeToken||!history_ready92(b)||undo_in_progress178(b))return 0;
 R92P kernel=((R92P(*)(void))(b+0x1dcb3c))(),db=ptr2913(kernel,0x168);
 if(!valid2913(db))return 0;
 R92P cfg=clean2913(((R92P(*)(R92P,R92U))(b+0x19762c))(db,army));
 R92U kind=dev_word2934(cfg,0x60);if(!valid2913(cfg)||dev_word2934(cfg,0)!=army)return 0;
 if(!dev_troop2934(kind))return 1; /* Unknown classes keep original eligibility. */
 DevelopmentFacts2934 facts={.candidateKind=kind};
 for(R92U i=0;i<3;i++){
  if(price[i]<0)return 0;
  facts.cost[i]=(R92U)price[i];facts.balance[i]=dev_word2934(c,0x70+i*4)^0x7ead3u;
  if(facts.balance[i]>R92_MAX||facts.cost[i]>facts.balance[i])return 0;
 }
 /* Unavailable historical/identity observation is not invented knowledge.
  * Preserve the engine's existing legal decision if this snapshot is unknown. */
 if(!dev_snapshot2934(c,clean2913(area),&facts,b))return 1;
 return development_quote2934(&facts).reason==DEV_ALLOW2934;
}
/* Hook ABI at240f34: x0 Country, w1 armyID, w2 tile. The original refusal
 * cannot be turned into success; the next original population/site gate stays. */
__attribute__((used)) int ai_development_candidate2934(R92P c,R92U army,R92U tile,R92P b){
 int original=((int(*)(R92P,R92U,R92U))(b+0x2012fc))(c,army,tile);
 if(!(original&1)||!valid2913(c)||!*(unsigned char*)(clean2913(c)+0x138)||!opponent2922_active(b))return original;
 R92P map=ptr2913(c,0x3e0),area=map?clean2913(((R92P(*)(R92P,R92U))(b+0x1b9948))(map,tile)):0;
 R92P building=ptr2913(area,0xe8);if(!building)return 0;
 int price[3];unpack2913(faction_quote_cost2913(building,army,b),price);
 return ai_development_allowed2934(c,area,army,price,b)?original:0;
}
