/* The stock game owns research, resources, AI, the five choices and their
 * save fields. Only the set of real row pointers for a new conquest changes. */
#pragma clang section text=".text2928" rodata=".rodata2928"
#include "country_compat2937.h"
#include "technology2928.h"
#include "hud_diplomacy_geometry2932.h"
#include "technology_icons2932.h"
#include "raven_asset108.h"
__attribute__((used)) const char *technology_category_icon2932(unsigned id){return technology_icon2932(id);}
typedef R92P P;
typedef R92U U;
typedef unsigned short H;
typedef struct {U magic,revision,trees,actors,text;} Header;
typedef struct {U label[6],id[10];} Definition;
typedef struct {H era,corps,country,profile;} Actor;
typedef struct {P db,vector[6],cell[10];} Graph;
typedef struct {
 const Header *header;
 const Definition *definitions;
 const Actor *actors;
 const char *text;
 Graph *graphs;
 U loading;
} Catalog;
#define TECH_CATALOG (JL_MUSIC_SHUFFLE2922+0x860ul)
#define TECH_DOMAIN 92056u
#define TECH_RULES 1u
_Static_assert(sizeof(Header)==20&&sizeof(Definition)==64&&sizeof(Actor)==8,"technology asset layout");
_Static_assert(TECH_CATALOG+sizeof(Catalog)<JL_MUSIC_SHUFFLE2922+0x900ul,"technology state bounds");

static P clean(P p){return p&0x00fffffffffffffful;}
static int object(P p){return p>65535ul&&!(p&7ul);}
static P ptr(P p,U offset){return object(clean(p))?clean(*(P*)(clean(p)+offset)):0;}
static U num(P p,U offset){return *(const U*)(clean(p)+offset);}
static int string_ok(const char *text,U limit,U pos){
 if(pos>=limit||!text[pos]||(pos&&text[pos-1]))return 0;
 for(U i=0;i<=240&&i<limit-pos;i++)if(!text[pos+i])return 1;
 return 0;
}
static int accept(Catalog *c,const Header *h,P bytes,P b){
 if(!h||bytes<sizeof(*h)||h->magic!=0x38325443u||h->revision!=TECH_RULES||
    !h->trees||h->trees>4095||!h->actors||h->actors>16384||!h->text)return 0;
 P actors=(P)(h+1)+(P)h->trees*sizeof(Definition);
 P strings=actors+(P)h->actors*sizeof(Actor);
 if(strings-(P)h+h->text!=bytes)return 0;
 const Definition *def=(const Definition*)(h+1);
 for(U i=0;i<h->trees;i++){
  for(U k=0;k<6;k++)if(!string_ok((const char*)strings,h->text,def[i].label[k]))return 0;
  for(U k=0;k<10;k++){
   if(!def[i].id[k]||def[i].id[k]>R92_MAX)return 0;
   for(U n=0;n<k;n++)if(def[i].id[n]==def[i].id[k])return 0;
  }
 }
 const Actor *a=(const Actor*)actors;
 U last=0;
 for(U i=0;i<h->actors;i++){
  U key=((U)a[i].era<<16)|a[i].corps;
  if(!a[i].era||a[i].corps>=256||a[i].profile>=h->trees||key<=last)return 0;
  if((!i||a[i].era!=a[i-1].era)&&a[i].corps)return 0;
  last=key;
 }
 P n=(P)h->trees*sizeof(Graph);
 Graph *graphs=(Graph*)((P(*)(P))(b+0x1770c00))(n);
 if(!graphs)return 0;
 __builtin_memset(graphs,0,n);
 c->definitions=def;c->actors=a;c->text=(const char*)strings;c->graphs=graphs;c->header=h;return 1;
}
static Catalog *catalog(P b){
 Catalog *c=(Catalog*)(b+TECH_CATALOG);
 if(c->header)return c;
 if(c->loading)return 0;
 c->loading=1;size_t bytes=0;
 Header *h=(Header*)raven_asset108(b,"crownless/technology2928/branches.bin",2u*1024u*1024u,&bytes);
 int ok=accept(c,h,bytes,b);
 if(h&&!ok)((void(*)(P))(b+0x1580f0))((P)h);
 c->loading=0;return ok?c:0;
}
static const Actor *actor(const Catalog *c,U era,U corps){
 U target=(era<<16)|corps,lo=0,hi=c->header->actors;
 while(lo<hi){
  U i=lo+(hi-lo)/2;
  const Actor *a=c->actors+i;
  if((((U)a->era<<16)|a->corps)<target)lo=i+1;else hi=i;
 }
 return lo<c->header->actors&&c->actors[lo].era==era&&c->actors[lo].corps==corps?c->actors+lo:0;
}
int technology_preview2928(U era,int index,U country,TechnologyPreview2928 *out,P b){
 if(!out||!era||era>65535||index < -1||index>254)return 0;
 Catalog *c=catalog(b);if(!c)return 0;
 const Actor *a=0;
 if(index>=0){
  a=actor(c,era,(U)index+1);
  if(!a||(country&&!country_same2937(era,country,a->country)))return 0;
 }else{
  if(!country)return 0;
  const Actor *p=actor(c,era,0),*end=c->actors+c->header->actors;
  if(!p)return 0;
  for(p++;p<end&&p->era==era;p++)if(country_same2937(era,p->country,country)){
   if(a&&p->profile!=a->profile)return 0;
   a=p;
  }
  if(!a)return 0;
 }
 const Definition *d=c->definitions+a->profile;
 out->titleZh=c->text+d->label[0];out->titleEn=c->text+d->label[1];
 out->leftZh=c->text+d->label[2];out->leftEn=c->text+d->label[3];
 out->rightZh=c->text+d->label[4];out->rightEn=c->text+d->label[5];
 for(U t=0;t<5;t++)for(U s=0;s<2;s++)out->techIds[t*2+s]=d->id[s*5+t];
 return 1;
}
static P define_graph(Catalog *c,U index,P db,P b){
 Graph *g=c->graphs+index;
 if(g->db==db)return (P)g->vector;
 const Definition *d=c->definitions+index;
 P cells[10];
 for(U i=0;i<10;i++){
  P p=clean(((P(*)(P,U))(b+0x199b54))(db,d->id[i]));
  if(!object(p)||num(p,0)!=d->id[i]||num(p,4)!=i%5+1)return 0;
  cells[i]=p;
 }
 for(U i=0;i<10;i++)g->cell[i]=cells[i];
 for(U side=0;side<2;side++){
  P start=(P)(g->cell+side*5);
  g->vector[side*3]=start;g->vector[side*3+1]=g->vector[side*3+2]=start+5*sizeof(P);
 }
 g->db=db;return (P)g->vector;
}
static P graph_for(P tech,U era,Catalog *c,P db,P b){
 P country=ptr(tech,0);
 if(!country||!era||era>65535||!db)return 0;
 U corps=num(country,0);
 if(!corps||corps>255)return 0;
 const Actor *a=actor(c,era,corps);
 if(!a)a=actor(c,era,0);
 return a?define_graph(c,a->profile,db,b):0;
}
static P cell(P tree,U side,U tier){
 if(!tree||side>1||tier>=5)return 0;
 P first=ptr(tree,24*side),last=ptr(tree,24*side+8),cap=ptr(tree,24*side+16);
 if(!object(first)||last<first||cap<last||last-first>0x8000||(last-first)%8||tier>=(last-first)/8)return 0;
 return ptr(first,tier*8);
}
static int side_of(P tree,U tier,U id){
 for(U s=0;s<2;s++){P p=cell(tree,s,tier);if(p&&num(p,0)==id)return (int)s;}
 return -1;
}
/* A scenario with pre-researched levels keeps every chosen side and remaining
 * turns. Old saves are only projected when their own receipt identifies this
 * ruleset. Native research rows and their duration/stat fields stay untouched. */
static int project(P tech,P target,int write){
 P old=ptr(tech,8);if(!target)return 0;
 if(old==target)return 1;
 U done=num(tech,0x4c);if(done>5)return 0;
 P chosen[5]={0,0,0,0,0};
 for(U i=0;i<done;i++){
  P p=ptr(tech,0x10+8*i);if(!p)continue;
  int side=side_of(old,i,num(p,0));if(side<0)return 0;
  chosen[i]=cell(target,(U)side,i);if(!chosen[i])return 0;
 }
 U pending=0;
 if(num(tech,0x54)){
  if(done>=5)return 0;
  int side=side_of(old,done,num(tech,0x50));
  if(side<0)return 0;
  P target_row=cell(target,(U)side,done);if(!target_row)return 0;
  pending=num(target_row,0);
 }
 if(write){
  *(P*)(tech+8)=target;
  for(U i=0;i<done;i++)*(P*)(tech+0x10+8*i)=chosen[i];
  if(pending)*(U*)(tech+0x50)=pending;
  *(unsigned char*)(tech+0x58)=1;
 }
 return 1;
}
static int projected_world(P world,U era,Catalog *c,P b,int write){
 P kernel=ptr(world,8),db=ptr(kernel,0x168),manager=ptr(world,0x290);
 P first=ptr(manager,0x28),end=ptr(manager,0x30);
 if(!db||!object(first)||end<=first||end-first>255*sizeof(P)||(end-first)%sizeof(P))return 0;
 for(P it=first;it<end;it+=sizeof(P)){
  P country=ptr(it,0),tech=ptr(country,0x18);
  if(!country||!tech)continue;
  if(ptr(tech,0)!=country)return 0;
  P g=graph_for(tech,era,c,db,b);
  if(!g||!project(tech,g,write))return 0;
 }
 return 1;
}
static ReceiptKey92 key(void){return (ReceiptKey92){TECH_DOMAIN,0,0,1};}
static U saved_era(const ReceiptBank92 *bank){
 const Receipt92 *r=receipts_lookup92(bank,key());
 return r&&r->hi==TECH_RULES&&r->lo>0&&r->lo<=65535?r->lo:0;
}
int technology_stage2928(P world,Receipts92 *rs,U token,P b){
 world=clean(world);
 if(!object(world)||num(world,0x1f4)!=2||*(unsigned char*)(world+0x254)||*(unsigned char*)(world+0x255))return 1;
 U era=num(world,0x1f8);Catalog *c=catalog(b);
 if(!era||era>65535||!c||!actor(c,era,0))return 1;
 if(!token||rs->activeToken!=token||rs->loading||rs->reserved!=R92_ORIGIN_SCENARIO||
    !projected_world(world,era,c,b,0))return 0;
 return receipts_command92(rs,TECH_DOMAIN,162,1)==1&&receipts_command92(rs,0,163,0)==1&&
        receipts_command92(rs,era,166,TECH_RULES)==1;
}
int technology_activate2928(P world,P b){
 world=clean(world);if(!object(world)||num(world,0x1f4)!=2)return 1;
 const Receipts92 *rs=(const Receipts92*)(b+JL_RECEIPTS92);
 U era=saved_era(&rs->live);
 if(!era)return 1;
 if(era!=num(world,0x1f8)||*(unsigned char*)(world+0x254)||*(unsigned char*)(world+0x255))return 0;
 Catalog *c=catalog(b);
 if(!c||!actor(c,era,0)||!projected_world(world,era,c,b,0))return 0;
 return projected_world(world,era,c,b,1);
}
void technology_restore2928(P tech,P b){
 tech=clean(tech);if(!object(tech))return;
 const Receipts92 *rs=(const Receipts92*)(b+JL_RECEIPTS92);
 if(!rs->loading)return;
 U era=saved_era(&rs->pending);if(!era)return;
 P kernel=clean(((P(*)(void))(b+0x1dcb3c))()),db=ptr(kernel,0x168);
 Catalog *c=catalog(b);if(!c)return;
 P g=graph_for(tech,era,c,db,b);
 if(g)*(P*)(tech+8)=g;
}
static P find(P b,P group,const char *name){return group?clean(((P(*)(P,const char*))(b+0x2e51c4))(group,name)):0;}
__attribute__((noinline)) static void set_text(P b,P group,const char *name,const char *value){
 P label=find(b,group,name);
 if(!label)return;
 /* CLabel already owns the displayed libc++ string. Comparing it keeps idle
  * layout cheap without taking a widget field reserved by the game. */
 const unsigned char *store=(const unsigned char*)(label+0x180);
 P count=store[0]&1?*(const P*)(store+8):store[0]>>1;
 const char *current=store[0]&1?(const char*)clean(*(const P*)(store+16)):(const char*)store+1;
 if(current&&count<=240){
  P i=0;while(i<count&&current[i]&&value[i]&&current[i]==value[i])i++;
  if(i==count&&!value[i])return;
 }
 ((void(*)(P,const char*))(b+0x2eb5b4))(label,value);
}
static void hide(P b,P group,const char *name){
 P w=find(b,group,name);
 if(w&&*(unsigned char*)(w+0x154))((void(*)(P,int))(b+0x2e5740))(w,0);
}
static void name_contrast(P b,P group){
 P name=find(b,group,"lbl_tech_name");
 if(name&&num(name,0x164)!=0xff142536u)((void(*)(P,U))(b+0x2eba34))(name,0xff142536u);
}
static char *write_num(char *dst,U value){
 char digits[10];U n=0;
 do{digits[n++]=(char)('0'+value%10);value/=10;}while(value&&n<10);
 while(n)*dst++=digits[--n];return dst;
}
static char *write_word(char *dst,const char *value){
 while(*value)*dst++=*value++;return dst;
}
#pragma clang section text=".textpresentation2928" rodata=".ropresentation2928"
static int ad_research_fraction(U active,U row,U total,U left,U *done){
 if(!row||active!=row||!total||!left)return 0;
 *done=left>=total?0:total-left;
 return 1;
}
__attribute__((noinline)) static void ad_show_tech(P b,P widget,int active){
 if(widget&&!!*(unsigned char*)(widget+0x154)!=!!active)
  ((void(*)(P,int))(b+0x2e5740))(widget,active);
}
__attribute__((noinline)) static void ad_research_detail(P b,P panel,P tech,P row,U en){
 P track=find(b,panel,"ad_research_progress");
 if(!track)return;
 U left=tech?num(tech,0x54):0,total=num(row,0x60),done=0;
 int active=tech&&ad_research_fraction(num(tech,0x50),num(row,0),total,left,&done);
 ad_show_tech(b,track,active);
 if(!active)return;
 P fill=find(b,track,"ad_research_fill");
 ad_show_tech(b,fill,done!=0);
 if(fill&&done){
  P rail=find(b,track,"ad_research_track");
  float full=rail?*(float*)(rail+0x3c)-4.f:172.f;if(!(full>0.f&&full<16384.f))full=172.f;
  float w=full*(float)done/(float)total;
  if(*(float*)(fill+0x3c)!=w)((void(*)(P,float,float))(b+0x2e5ce8))(fill,w,7.f);
 }
 char out[77],*p=out;
 if(!en)p=write_word(p,"剩余 ");
 p=write_num(p,left);
 if(left<=total){p=write_word(p," / ");p=write_num(p,total);}
 p=write_word(p,en?" turns remaining":" 回合");*p=0;
 set_text(b,track,"ad_research_remaining",out);
}
/* Presentation is routed by the existing linker into the already reserved
 * combined UI region. Catalogue/save/graph functions above retain their
 * previous region; no upstream address or allocation limit is changed. */
#pragma clang section text=".textpresentation2928" rodata=".ropresentation2928"
extern int tech_can_J(P,int);
/* Reference-v3 presentation only. The game still owns purchase, validation,
 * current row pointers, resource transactions, completion and serialization. */
static void tech_balance2937(P b,P form,P tech){
 P country=ptr(tech,0);if(!form||!country)return;
 int value=((int(*)(P))(b+0x1fd17c))(country);
 if(value<0)return;
 char text[24];char *out=write_num(text,(U)value);*out=0;
 set_text(b,form,"tech_balance2937",text);
}
static void tech_detail_state2937(P b,P scene,P row,U en){
 P tech=ptr(scene,0x278),form=ptr(scene,0x60),info=ptr(scene,0x288),tree=ptr(tech,8);
 tech_balance2937(b,form,tech);
 if(!tech||!tree||!info)return;
 P icon=find(b,info,"tech_detail_icon2937"),frame=find(b,info,"tech_detail_icon_frame2937");
 if(icon)((void(*)(P,const char*))(b+0x2ea954))(icon,technology_icon2932(num(row,0)));
 ad_show_tech(b,frame,1);
 U tier=0;int found=0;
 for(U t=0;t<5&&!found;t++)for(U side=0;side<2;side++)if(cell(tree,side,t)==clean(row)){tier=t;found=1;break;}
 if(!found){set_text(b,info,"tech_detail_state2937","");return;}
 U done=num(tech,0x4c),id=num(row,0);const char *state;
 if(tier<done)state=ptr(tech,0x10+8*tier)==clean(row)?(en?"Researched":"已研究"):(en?"Other choice":"同阶已另选");
 else if(tier>done)state=en?"Prior tier required":"先完成前阶";
 else if(num(tech,0x54))state=num(tech,0x50)==id?(en?"Researching":"研究中"):(en?"Other in progress":"同阶研究中");
 else state=tech_can_J(tech,(int)id)?(en?"Available":"可研究"):(en?"Requirements":"查看条件");
 static const char ranks[5][4]={"I","II","III","IV","V"};
 char text[112];char *out=write_word(text,ranks[tier]);out=write_word(out," · ");out=write_word(out,state);*out=0;
 set_text(b,info,"tech_detail_state2937",text);
}
void technology_detail2928(P scene,P row,P b){
 P panel=ptr(scene,0x290),info=ptr(scene,0x288),kernel=ptr(scene,8);
 if(!panel)return;
 if(!row||!kernel){hide(b,panel,"ad_research_progress");return;}
 P label=find(b,panel,"tree_terms2928");
 if(!label)return;
 P world=clean(((P(*)(P,const char*))(b+0x1dd674))(kernel,"Battle"));
 if(!world||num(world,0x1f4)!=2){
  hide(b,panel,"tree_terms2928");hide(b,panel,"ad_research_progress");return;
 }
 U en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 char text[128];char *dst=write_num(text,num(row,0x60));
 dst=write_word(dst,en?" turns":" 回合");
 if(num(row,0x50)>1){dst=write_word(dst,en?" · Capital Lv. ":" · 主城 ");dst=write_num(dst,num(row,0x50));if(!en)dst=write_word(dst," 级");}*dst=0;
 set_text(b,panel,"tree_terms2928",text);
 if(!*(unsigned char*)(label+0x154))((void(*)(P,int))(b+0x2e5740))(label,1);
 /* Reuse the real three resource cells. Zero is a valid quoted amount;
  * values come from this authenticated tech row, never from the demo. */
 P quote=find(b,panel,"group_tech_cost"),cells=find(b,quote,"hg_costs");
 ad_show_tech(b,quote,1);ad_show_tech(b,cells,1);
 static const char *keys[3]={"group_mat","group_ind","group_knw"};
 for(U i=0;i<3;i++){
  P cell=find(b,cells,keys[i]);char value[24];char *end=write_num(value,num(row,0x6c+4*i));*end=0;
  set_text(b,cell,"lbl_value",value);ad_show_tech(b,cell,1);
 }
 tech_detail_state2937(b,scene,row,en);
 P title=find(b,info,"lbl_tech_name");
 if(title&&num(title,0x164)!=0xffcae8f5u)((void(*)(P,U))(b+0x2eba34))(title,0xffcae8f5u);
 ad_research_detail(b,panel,ptr(scene,0x278),row,en);
}
static void remaining(char *out,U n,U en){
 const char *prefix=en?"":"研究中 · ";
 while(*prefix)*out++=*prefix++;
 char reverse[10];U k=0;
 do{reverse[k++]=(char)('0'+n%10);n/=10;}while(n&&k<10);
 while(k)*out++=reverse[--k];
 const char *unit=en?" turns left":" 回合";
 while(*unit)*out++=*unit++;*out=0;
}
static const Definition *profile(P tree,Catalog *c){
 if(!c||!c->header||!c->graphs||!tree)return 0;
 P first=(P)&c->graphs[0].vector;
 if(tree<first||(tree-first)%sizeof(Graph))return 0;
 P i=(tree-first)/sizeof(Graph);
 return i<c->header->trees?c->definitions+i:0;
}
/* The old recruiter compares stock-tree pointers to identify a country claim.
 * A custom but unclaimed tree must never grant off-tree troops by tier alone. */
int technology_claimed2928(P tech,P b){
 Catalog *c=(Catalog*)(b+TECH_CATALOG);
 if(!profile(ptr(tech,8),c))return -1;
 P country=ptr(tech,0),cfg=ptr(country,8);if(!country||!cfg)return 0;
 Receipts92 *rs=(Receipts92*)(b+JL_RECEIPTS92);
 U era=saved_era(rs->loading?&rs->pending:&rs->live);
 const Actor *a=era?actor(c,era,num(country,0)):0;
 return a&&a->country&&!country_same2937(era,a->country,num(cfg,0));
}
void technology_node2928(P scene,P widget,P row,P b){
 P tech=ptr(scene,0x278),form=ptr(scene,0x60),tree=ptr(tech,8);
 if(!tech||!form||!tree||!widget||!row)return;
 U tier=0,side=0;int found=0;
 for(U t=0;t<5&&!found;t++)for(U s=0;s<2;s++)if(cell(tree,s,t)==clean(row)){tier=t;side=s;found=1;break;}
 if(!found)return;
 U en=*(unsigned char*)(b+JL_PLATE_LANG110)==2,done=num(tech,0x4c),id=num(row,0);
 /* The stock binder just selected a rectangular state background. Restore
  * the verified circular portrait plate and use an effect-category symbol
  * mapped from actual tech/buff data, never a fabricated tech_<id> asset. */
 P art=find(b,widget,"tech_icon2932"),plate=find(b,widget,"img_bg_tech");
 if(plate)((void(*)(P,const char*))(b+0x2ea954))(plate,"bg_roundhead.png");
 if(art)((void(*)(P,const char*))(b+0x2ea954))(art,technology_icon2932(id));
 const char *state;char turns[56];
 if(tier<done)state=ptr(tech,0x10+8*tier)==clean(row)?(en?"Researched":"已研究"):(en?"Other choice":"同阶已另选");
 else if(tier>done)state=en?"Prior tier":"先完成前阶";
 else if(num(tech,0x54)){
  if(num(tech,0x50)==id){remaining(turns,num(tech,0x54),en);state=turns;}
  else state=en?"Other in progress":"同阶研究中";
 }
 else state=tech_can_J(tech,(int)id)?(en?"Available":"可研究"):(en?"Requirements":"查看条件");
 set_text(b,widget,"research_state2928",state);
 name_contrast(b,widget);
 ad_show_tech(b,find(b,widget,"group_dev_cd"),num(tech,0x54)&&num(tech,0x50)==id);
 hide(b,widget,"lbl_dev_cd");hide(b,widget,"hgroup_name");
 /* Legacy trees can have an empty left column or an incomplete first tier. */
 for(U i=0;i<tier*2+side;i++)if(cell(tree,i%2,i/2))return;
 Catalog *c=(Catalog*)(b+TECH_CATALOG);
 const Definition *d=profile(tree,c);
 tech_balance2937(b,form,tech);
 set_text(b,form,"tree_name2928",d?c->text+d->label[en]:(en?"Country research":"国家研究"));
 set_text(b,form,"tree_left2928",d?c->text+d->label[2+en]:(en?"First choice":"第一条路线"));
 set_text(b,form,"tree_right2928",d?c->text+d->label[4+en]:(en?"Second choice":"第二条路线"));
 set_text(b,form,"tree_help2928",en?"Choose one project per tier. Complete it to open the next tier.":"每阶选一项。研究完成后，就能继续下一阶。");
}

static float minimum(float a,float b){return a<b?a:b;}
static float maximum(float a,float b){return a>b?a:b;}
static int nearly(float a,float b){float d=a-b;return d>-.02f&&d<.02f;}
__attribute__((noinline)) static void box(P b,P w,float x,float y,float width,float height){
 if(!w)return;
 if(nearly(*(float*)(w+0x5c),x)&&nearly(*(float*)(w+0x60),y)&&
    nearly(*(float*)(w+0x64),0.f)&&nearly(*(float*)(w+0x68),0.f)&&
    nearly(*(float*)(w+0x3c),width)&&nearly(*(float*)(w+0x40),height)&&!num(w,0x54)&&num(w,0x58)==2)return;
 float margin[4]={x,y,0,0};
 ((void(*)(P,float,float))(b+0x2e5ce8))(w,width,height);
 ((void(*)(P,int))(b+0x2e5c1c))(w,0);
 ((void(*)(P,int))(b+0x2e5c68))(w,2);
 ((void(*)(P,const float*))(b+0x2e4e64))(w,margin);
}
static void named_box(P b,P parent,const char *key,float x,float y,float w,float h){
 box(b,find(b,parent,key),x,y,w,h);
}
static void card_layout(P b,P card,float width,float height){
 if(!card)return;
 P image=find(b,card,"img_bg_tech");name_contrast(b,card);
 box(b,find(b,card,"btn_tech_item"),0.f,0.f,width,height);
 float diameter=minimum(66.f,maximum(52.f,height*.43f));
 float cx=(width-diameter)*.5f,cy=height*.43f-diameter*.5f;
 box(b,image,cx,cy,diameter,diameter);
 named_box(b,card,"img_selected",cx-4.f,cy-4.f,diameter+8.f,diameter+8.f);
 P icon=find(b,image,"tech_icon2932"),atlas=ptr(icon,0x1c0);
 float iw=diameter*.64f,ih=iw;
 if(atlas){float sw=*(float*)(atlas+0x30),sh=*(float*)(atlas+0x34);
  if(sw>0.f&&sh>0.f&&sw<16384.f&&sh<16384.f){if(sw>sh)ih*=sh/sw;else iw*=sw/sh;}}
 box(b,icon,(diameter-iw)*.5f,(diameter-ih)*.5f,iw,ih);
 named_box(b,image,"lbl_tech_name",-cx,diameter+5.f,width,24.f);
 named_box(b,image,"research_state2928",-cx,diameter+27.f,width,18.f);
 float ring=24.f;
 named_box(b,card,"group_dev_cd",cx+diameter-ring*.5f,cy-6.f,ring,ring);
 named_box(b,card,"sector_tech_cd",0,0,ring,ring);
 hide(b,card,"hgroup_name");
}
static void tech_cost_layout2937(P b,P form,P costs,float width,float height){
 P quote=find(b,costs,"group_tech_cost"),cells=find(b,quote,"hg_costs");
 box(b,quote,8.f,54.f,width-16.f,28.f);
 box(b,cells,0.f,0.f,width-16.f,28.f);
 /* The native HGroup retains all original bindings; constrain its actual
  * children, including each icon and label, so they cannot escape the card. */

 static const char *keys[3]={"group_mat","group_ind","group_knw"};
 float cw=(width-28.f)/3.f;
 for(U i=0;i<3;i++){
  P cell=find(b,cells,keys[i]);box(b,cell,0.f,0.f,cw,26.f);
  for(P child=ptr(cell,0x120);child;child=ptr(child,0x138)){
   P label=find(b,cell,"lbl_value");
   if(child==label){box(b,child,22.f,0.f,cw-25.f,26.f);((void(*)(P,U))(b+0x2eba34))(child,0xffcae8f5u);}
   else box(b,child,3.f,4.f,18.f,18.f);
  }
 }
 named_box(b,costs,"tree_terms2928",10.f,0.f,width-20.f,24.f);
 named_box(b,costs,"ad_research_progress",10.f,26.f,width-20.f,23.f);
 P progress=find(b,costs,"ad_research_progress");
 P rail=find(b,progress,"ad_research_track"),fill=find(b,progress,"ad_research_fill");
 float oldFull=rail?*(float*)(rail+0x3c)-4.f:0.f;
 float fraction=fill&&oldFull>0.f?*(float*)(fill+0x3c)/oldFull:0.f;
 named_box(b,progress,"ad_research_remaining",0.f,0.f,width-20.f,14.f);
 named_box(b,progress,"ad_research_track",0.f,15.f,width-20.f,9.f);
 if(fill&&fraction>=0.f&&fraction<=1.f)box(b,fill,2.f,2.f,(width-24.f)*fraction,5.f);
 named_box(b,costs,"btn_research",8.f,height-48.f,width-16.f,40.f);
 named_box(b,costs,"tech_action_label2928",0.f,0.f,width-16.f,40.f);
 named_box(b,costs,"lbl_ing",8.f,94.f,width-16.f,28.f);
 named_box(b,costs,"lbl_not",8.f,94.f,width-16.f,28.f);
 named_box(b,costs,"group_lock",8.f,94.f,width-16.f,36.f);
 P lock=find(b,costs,"group_lock");
 for(P child=ptr(lock,0x120);child;child=ptr(child,0x138))box(b,child,0.f,0.f,width-16.f,36.f);
 named_box(b,lock,"lbl_lock",28.f,0.f,width-50.f,36.f);
 named_box(b,lock,"img_lock_icon",4.f,7.f,20.f,22.f);
}
void technology_layout2928(P form,float available_w,float available_h,P b){
 P area=find(b,form,"group_tech_tree"),grid=find(b,area,"vgroup_techs"),scroll=find(b,area,"tech_scroller2937");
 if(!area||!grid||!scroll||available_w<100||available_h<100)return;
 float fw=maximum(700.f,available_w),fh=maximum(540.f,available_h);
 if(!nearly(*(float*)(form+0x3c),fw)||!nearly(*(float*)(form+0x40),fh))((void(*)(P,float,float))(b+0x2e5ce8))(form,fw,fh);
 float detail=minimum(360.f,maximum(218.f,(fw-48.f)*.235f));
 float gx=24.f,gy=56.f,treew=fw-48.f-detail-24.f,treeh=fh-88.f,side=gx+treew+24.f;
 box(b,area,gx,gy,treew,treeh);
 float vieww=treew-16.f,viewh=treeh-40.f,pitch=maximum(128.f,viewh/4.25f);
 box(b,scroll,8.f,20.f,vieww,viewh);
 box(b,grid,0.f,0.f,vieww,pitch*5.f);
 named_box(b,form,"group_info",side,gy+8.f,detail,treeh-66.f);
 P info=find(b,form,"group_info");
 named_box(b,info,"lbl_tech_name",14.f,0.f,detail-28.f,34.f);
 named_box(b,info,"tech_detail_icon_frame2937",(detail-76.f)/2.f,42.f,76.f,76.f);
 P detailIcon=find(b,info,"tech_detail_icon2937"),detailAtlas=ptr(detailIcon,0x1c0);
 float diw=46.f,dih=46.f;
 if(detailAtlas){float sw=*(float*)(detailAtlas+0x30),sh=*(float*)(detailAtlas+0x34);
  if(sw>0.f&&sh>0.f&&sw<16384.f&&sh<16384.f){if(sw>sh)dih*=sh/sw;else diw*=sw/sh;}}
 box(b,detailIcon,(76.f-diw)*.5f,(76.f-dih)*.5f,diw,dih);
 named_box(b,info,"tech_detail_state2937",12.f,130.f,detail-24.f,26.f);
 named_box(b,info,"lbl_tech_desc",12.f,168.f,detail-24.f,36.f);
 float costY=gy+216.f,costH=fh-costY-24.f;
 P costs=find(b,form,"group_cost");box(b,costs,side,costY,detail,costH);
 tech_cost_layout2937(b,form,costs,detail,costH);
 hide(b,form,"lbl_title");hide(b,form,"tree_name2928");hide(b,form,"tree_help2928");
 hide(b,form,"tree_left2928");hide(b,form,"tree_right2928");
 float cellW=vieww*.46f;
 char level[]="group_level_1",edge[]="tree_edge2928_1",arrow[]="tree_arrow2928_1";
 for(U i=0;i<5;i++){
  level[12]=(char)('1'+i);P group=find(b,grid,level);if(!group)continue;
  box(b,group,0.f,i*pitch,vieww,pitch);
  P left=find(b,group,"group_tech_l"),right=find(b,group,"group_tech_r");
  box(b,left,0.f,0.f,cellW,pitch);box(b,right,vieww-cellW,0.f,cellW,pitch);
  card_layout(b,left,cellW,pitch);card_layout(b,right,cellW,pitch);
  float lineY=pitch*.43f+6.f,badgeW=40.f,badgeH=28.f,diameter=minimum(66.f,maximum(52.f,pitch*.43f));
  P badge=find(b,group,"img_level"),rank=find(b,badge,"lbl_level");
  box(b,badge,(vieww-badgeW)*.5f,lineY-badgeH*.5f,badgeW,badgeH);
  if(rank&&*(float*)(rank+0x158)>0.f){P alpha=ptr(ptr(rank,0),0x18);if(alpha)((void(*)(P,float))alpha)(rank,0.f);}
  static const char ranks[5][4]={"I","II","III","IV","V"};
  named_box(b,group,"tree_tier2928",(vieww-badgeW)*.5f,lineY-badgeH*.5f,badgeW,badgeH);set_text(b,group,"tree_tier2928",ranks[i]);
  float leftEnd=cellW*.5f+diameter*.5f,rightStart=vieww-cellW*.5f-diameter*.5f;
  named_box(b,group,"tree_fork_a2928",leftEnd,lineY,(vieww-badgeW)*.5f-leftEnd,1.5f);
  named_box(b,group,"tree_fork_b2928",(vieww+badgeW)*.5f,lineY,rightStart-(vieww+badgeW)*.5f,1.5f);
  if(i==4)continue;
  edge[14]=(char)('1'+i);arrow[15]=(char)('1'+i);
  named_box(b,grid,edge,vieww*.5f,i*pitch+lineY+badgeH*.5f,1.5f,pitch-badgeH);
  hide(b,grid,arrow);
 }
}
