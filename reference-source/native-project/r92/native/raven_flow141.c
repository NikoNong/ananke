/* Public-fact plans and live supply transitions. Durable state is carried by
 * stock dormant records; initial cohorts bind once after a fresh scene load. */
#include "raven_flow141.h"
#include "entities92.h"
#include "turns92.h"
typedef struct {int id,next,kind,action,country,target,param;short chance,threshold;
 int round,dialogue;unsigned char done,disabled;short reserved;} Event141;
_Static_assert(sizeof(Event141)==44,"stock event size");
typedef struct {R92P b,k,w,map,manager,countries,player;
 R92P moved,to,changedArea,nextOwner,changedArmy,nextArmyOwner,healthArmy;
 int health,stage,round,count;} Context141;
static R92P clean141(R92P p){return p&0x00fffffffffffffful;}
static R92P ptr141(R92P p,int off){return p?clean141(*(R92P *)(p+off)):0;}
static int val141(R92P p,int off){return *(int *)(p+off);}
static Event141 *event141(const Context141 *c,int id){
 R92P p=ptr141(c->manager,0x28),end=ptr141(c->manager,0x30);if(!p||end<p||(end-p)%8||end-p>4096*8)return 0;
 for(;p<end;p+=8){Event141 *e=(void *)ptr141(p,0);if(e&&e->id==id)return e;}return 0;
}
/* Campaign entry uses World mode1. Also retain old mode2 Raven saves;
 * every caller below still requires its authored stage and complete schema. */
static int context141(Context141 *c,R92P b){
 if(((Receipts92 *)(b+JL_RECEIPTS92))->loading)return 0;
 R92P k=ptr141(b+0x94edc0,0),w=k?clean141(((R92P (*)(R92P,const char *))(b+0x1dd674))(k,"Battle")):0;
 if(!w||(val141(w,0x1f4)!=1&&val141(w,0x1f4)!=2))return 0;int sid=val141(w,0x1f8);if(sid<27401||sid>27404)return 0;
 volatile unsigned char *zero=(void *)c;for(unsigned i=0;i<sizeof(*c);i++)zero[i]=0;
 c->b=b;c->k=k;c->w=w;c->stage=sid;c->map=ptr141(w,0x288);c->manager=ptr141(w,0x2a0);c->countries=ptr141(w,0x290);
 if(!c->map||!c->manager||!c->countries||ptr141(c->manager,8)!=k)return 0;
 Event141 *e=event141(c,14300);if(!e||e->param!=141001||e->target!=sid)return 0;
 const int ids[]={14300,14301,14302,14303,14304,14305,14310,14311,14312,14313,14320,13710};
 for(unsigned i=0;i<sizeof(ids)/sizeof(*ids);i++)if(!event141(c,ids[i]))return 0;
 c->count=event141(c,14320)->param;if(c->count<0||c->count>32)return 0;
 for(int i=0;i<c->count;i++)if(!event141(c,14400+i)||!event141(c,14500+i))return 0;
 for(int i=14330;i<=14335;i++)if(!event141(c,i))return 0;
 for(int i=14340;i<=14343;i++)if(!event141(c,i))return 0;
 c->player=clean141(((R92P (*)(R92P,int))(b+0x1b7468))(c->countries,1));
 c->round=((int (*)(R92P,const char *))(b+0x1ddc9c))(k,"GameRound");return c->player&&c->round>=0;
}
static R92P tile141(const Context141 *c,int id){return id<0?0:clean141(((R92P (*)(R92P,int))(c->b+0x1b9948))(c->map,id));}
static R92P site141(const Context141 *c,int id){return tile141(c,event141(c,id)->param);}
static int friendly141(const Context141 *c,R92P who){return who&&val141(who,0x20)!=4&&val141(who,0x20)==val141(c->player,0x20);}
static R92P owner141(const Context141 *c,R92P a){return a==c->changedArea?c->nextOwner:ptr141(a,0x120);}
static R92P country141(const Context141 *c,R92P a){return a==c->changedArmy?c->nextArmyOwner:ptr141(a,0x28);}
static int hp141(const Context141 *c,R92P a){return a?(a==c->healthArmy?c->health:val141(a,0x44)):0;}
static R92P occupant141(const Context141 *c,R92P area){if(!area)return 0;if(c->moved&&area==c->to)return c->moved;R92P a=ptr141(area,0x128);return a==c->moved?0:a;}
static int hostile141(const Context141 *c,R92P area){R92P a=occupant141(c,area);return hp141(c,a)>0&&!friendly141(c,country141(c,a));}
static int land141(const Context141 *c,R92P area){return area&&ptr141(area,0x1d0)==c->map&&*(unsigned char *)(area+0x14)&&*(unsigned char *)(area+0x6c)!=1&&friendly141(c,owner141(c,area))&&!hostile141(c,area);}
static int connected141(const Context141 *c,R92P first,R92P last){
 int size=val141(c->map,0x178)*val141(c->map,0x17c);if(size<1||size>4096||!land141(c,first)||!land141(c,last))return 0;
 R92P queue[4096];volatile unsigned char seen[4096];for(int i=0;i<4096;i++)seen[i]=0;
 int id=val141(first,8);if(id<0||id>=size)return 0;unsigned head=0,tail=1;queue[0]=first;seen[id]=1;
 while(head<tail){R92P a=queue[head++];if(a==last)return 1;
  for(int i=0;i<6;i++){R92P n=ptr141(a,0x20+8*i);if(!land141(c,n))continue;int j=val141(n,8);if(j<0||j>=size||seen[j])continue;
   if(tail>=4096)return 0;seen[j]=1;queue[tail++]=n;}}
 return 0;
}
static int supply141(const Context141 *c){
 R92P home=site141(c,14301),ford=site141(c,14302),grain=site141(c,14303);
 if(!home||!ford||!grain)return 3;
 if(!friendly141(c,owner141(c,home))||!friendly141(c,owner141(c,ford))||!friendly141(c,owner141(c,grain)))return 3;
 if(!connected141(c,home,grain)||!connected141(c,grain,ford)||hostile141(c,ford))return 2;
 for(int i=0;i<6;i++)if(hostile141(c,ptr141(ford,0x20+8*i)))return 2;
 return 1;
}
static void observe141(const Context141 *c){
 if(c->stage!=27401||event141(c,13710)->param||!event141(c,14320)->done)return;
 Event141 *s=event141(c,14310);int next=supply141(c);
 if(s->param!=next){s->param=next;if(s->target<0x7ffffffe)s->target++;}
}
int raven_flow_enabled141(R92P b){Context141 c;return context141(&c,b)&&event141(&c,14320)->done;}
int raven_flow_supply141(R92P b){Context141 c;if(!context141(&c,b)||c.stage!=27401||!event141(&c,14320)->done)return 0;return supply141(&c);}
int raven_flow_birth141(R92P world,R92P b){
 Context141 c;if(!context141(&c,b)||clean141(world)!=c.w)return 1;
 if(event141(&c,14320)->done)return 1;
 /* Verify the full initial cohort first; a partial birth cannot be frozen. */
 for(int i=0;i<c.count;i++){
  Event141 *source=event141(&c,14400+i);R92P area=tile141(&c,source->param),a=ptr141(area,0x128),owner=ptr141(a,0x28);
  if(!a||!owner||val141(owner,0)!=source->country||val141(a,0xc8)!=source->target||ptr141(a,0xd0)!=area||!entities_native92(a,210,0,b))return 0;
 }
 for(int i=0;i<c.count;i++){Event141 *source=event141(&c,14400+i),*frozen=event141(&c,14500+i);
  frozen->param=entities_native92(ptr141(tile141(&c,source->param),0x128),210,0,b);frozen->target=0;frozen->done=1;}
 event141(&c,14320)->done=1;return 1;
}
int raven_flow_dead141(int tag,R92P b){
 Context141 c;if(!context141(&c,b)||!event141(&c,14320)->done)return -1;
 for(int i=0;i<c.count;i++)if(event141(&c,14400+i)->target==tag)return event141(&c,14500+i)->target!=0;
 return -1;
}
void raven_flow_owner141(R92P area,R92P next,R92P b){Context141 c;if(!next||!context141(&c,b))return;c.changedArea=clean141(area);c.nextOwner=clean141(next);observe141(&c);}
void raven_flow_move141(R92P a,R92P next,R92P b){Context141 c;if(!a||!next||!context141(&c,b))return;c.moved=clean141(a);c.to=clean141(next);observe141(&c);}
void raven_flow_army_owner141(R92P a,R92P next,R92P b){Context141 c;if(!a||!next||!context141(&c,b))return;c.changedArmy=clean141(a);c.nextArmyOwner=clean141(next);observe141(&c);}
void raven_flow_health141(R92P a,int next,R92P b){
 Context141 c;if(!a||!context141(&c,b)||event141(&c,13710)->param)return;a=clean141(a);c.healthArmy=a;c.health=next;observe141(&c);
 if(next>0||val141(a,0x44)<=0||!event141(&c,14320)->done)return;
 int uid=entities_native92(a,210,0,b);if(!uid)return;
 for(int i=0;i<c.count;i++){Event141 *id=event141(&c,14500+i);if(id->param==uid)id->target=1;}
}
void raven_flow_end141(R92P country,R92P b){
 Context141 c;if(!context141(&c,b)||clean141(country)!=c.player||c.stage!=27402||c.round!=2||event141(&c,13710)->param||
  turns_native92(c.player,182,0,b)!=3||!event141(&c,14320)->done)return;
 Event141 *plan=event141(&c,14312);if(plan->param)return;
 R92P north=site141(&c,14303),south=site141(&c,14304),bank=site141(&c,14305);
 if(!north||!south||!bank)return;
 R92P enemy=clean141(((R92P (*)(R92P,int))(b+0x1b7468))(c.countries,3));if(!enemy)return;
 /* Only public camp ownership and the enemy's own frozen cohort are read.
  * Neither the player's orders, cursor, hidden intent nor future RNG enters. */
 int facts=(ptr141(north,0x120)==enemy?1:0)|(ptr141(south,0x120)==enemy?2:0);
 plan->param=facts==3?1:2;plan->target=turns_native92(c.player,181,0,b);plan->country=27402;
 event141(&c,14313)->param=facts;
 for(int i=0;i<c.count;i++){
  Event141 *source=event141(&c,14400+i),*id=event141(&c,14500+i);if(source->country!=3||id->target)continue;
  R92P a=entities_resolve_unit92(id->param,b),area=ptr141(a,0xd0);
  if(!a||ptr141(a,0x28)!=enemy||val141(a,0x44)<=0||!area||ptr141(area,0x128)!=a)continue;
  R92P goal=bank;
  if(plan->param==1){
   int width=val141(c.map,0x178),tile=source->param,n=val141(north,8),s=val141(south,8);
   int nx=tile%width-n%width,ny=tile/width-n/width,sx=tile%width-s%width,sy=tile/width-s/width;
   if(nx<0)nx=-nx;if(ny<0)ny=-ny;if(sx<0)sx=-sx;if(sy<0)sy=-sy;
   goal=nx+ny<=sx+sy?north:south;
  }
  *(int *)(a+0xb4)=1;*(int *)(a+0xbc)=val141(goal,8);
 }
}
void raven_flow_prepare141(R92P manager,R92P b){
 Context141 c;if(!context141(&c,b)||clean141(manager)!=c.manager||!event141(&c,14320)->done)return;observe141(&c);
 if(val141(c.manager,0x40))return;
 if(c.stage==27401){
  Event141 *s=event141(&c,14310),*q=event141(&c,14311);
  if(q->param&&event141(&c,q->param+1)->done){s->country=q->target;q->param=0;}
  if(!q->param&&s->param&&s->target!=s->country){
   q->param=14330+(s->param-1)*2;q->target=s->target;
   event141(&c,q->param)->done=event141(&c,q->param+1)->done=0;
  }
  if(q->param){int head=event141(&c,q->param)->done?q->param+1:q->param;*(int *)(c.manager+0x40)=head;*(int *)(c.manager+0x44)=1;}
 }else if(c.stage==27402&&event141(&c,14312)->param){
  int head=14340+(event141(&c,14312)->param-1)*2;
  if(event141(&c,head)->done)head++;
  if(!event141(&c,head)->done){*(int *)(c.manager+0x40)=head;*(int *)(c.manager+0x44)=1;}
 }
}
const char *raven_flow_status141(R92P b){
 Context141 c;if(!context141(&c,b)||!event141(&c,14320)->done)return "选择军令查看条件，确认后才执行。";
 if(c.stage==27401){int state=supply141(&c);return state==1?"渡口补给已接通。选择军令查看条件，确认后才执行。":state==2?
  "渡口补给受阻：清理通路或邻接敌军后可恢复前沿调兵；后方军令仍可使用。":
  "补给节点已失守：接通王营、粮仓与渡口后恢复前沿调兵；现有部队仍可行动。";}
 if(c.stage==27402){int plan=event141(&c,14312)->param;return !plan?
  "敌方预案：第2轮结束时，两掠营均在敌手则分守营地，否则退向河南岸。":plan==1?
  "敌方预案已锁定：现有掠营守军分守营地。读档不会重新选择目标。":
  "敌方预案已锁定：现有守军向泰晤士河南岸收拢，按实际通路行军。";}
 return "选择军令查看条件，确认后才执行。";
}
