/* Route control uses actual map adjacency and continuous observations.
 * Only dormant original event records persist; the UI stores no world state.
 * The two independent scenarios never share positions, HP or runtime pointers. */
#include "raven_routes139.h"
#include "raven_extract140.h"
#include "entities92.h"
#include "turns92.h"
#include "battle72.h"
extern R92P ui_base50(void);
typedef struct {int id,next,kind,action,country,target,param;short chance,threshold;
 int round,dialogue;unsigned char done,disabled;short reserved;} RouteEvent139;
_Static_assert(sizeof(RouteEvent139)==44,"stock event size");
typedef struct {R92P b,k,w,map,manager,countries,player;
 R92P moved,to,changedArea,nextOwner,changedArmy,nextArmyOwner,healthArmy;
 int health,round,limit;} Context139;
typedef struct {R92P scene,k,w,form;int open,choice;char text[2048];} Runtime139;
_Static_assert(sizeof(Runtime139)<0x2000,"route runtime size");
static Runtime139 *runtime139(R92P b){return (void *)(b+JL_ROUTES139);}
static R92P clean139(R92P p){return p&0x00fffffffffffffful;}
static R92P ptr139(R92P p,int off){return p?clean139(*(R92P *)(p+off)):0;}
static int val139(R92P p,int off){return *(int *)(p+off);}
static R92P object139(R92P k,const char *n,R92P b){return k?clean139(((R92P (*)(R92P,const char *))(b+0x1dd674))(k,n)):0;}
static RouteEvent139 *event139(const Context139 *c,int id){
 R92P p=ptr139(c->manager,0x28),end=ptr139(c->manager,0x30);
 if(!p||end<p||(end-p)%8||end-p>4096*8)return 0;
 for(;p<end;p+=8){RouteEvent139 *e=(void *)ptr139(p,0);if(e&&e->id==id)return e;}return 0;
}
/* Campaign entry uses World mode1. Also retain old mode2 Raven saves;
 * every caller below still requires its authored stage and complete schema. */
static int context139(Context139 *c,R92P b){
 if(((Receipts92 *)(b+JL_RECEIPTS92))->loading)return 0;
 R92P k=ptr139(b+0x94edc0,0),w=object139(k,"Battle",b);
 if(!w||(val139(w,0x1f4)!=1&&val139(w,0x1f4)!=2)||val139(w,0x1f8)!=27412)return 0;
 /* Avoid implicit freestanding memset/compiler TLS helpers. */
 volatile unsigned char *zero=(void *)c;for(unsigned i=0;i<sizeof(*c);i++)zero[i]=0;
 c->b=b;c->k=k;c->w=w;c->map=ptr139(w,0x288);c->manager=ptr139(w,0x2a0);c->countries=ptr139(w,0x290);
 if(!c->map||!c->manager||!c->countries||ptr139(c->manager,8)!=k)return 0;
 RouteEvent139 *mark=event139(c,13900);if(!mark||mark->param!=139001||mark->target!=27412)return 0;
 const int ids[]={13900,13901,13902,13903,13904,13905,13910,13911,13912,13913,13914,13915};
 for(unsigned i=0;i<sizeof(ids)/sizeof(*ids);i++){
  RouteEvent139 *e=event139(c,ids[i]);if(!e||e->kind!=4||e->action!=4||e->round||e->next||e->dialogue)return 0;
 }
 for(int i=13920;i<=13925;i++)if(!event139(c,i))return 0;
 c->player=clean139(((R92P (*)(R92P,int))(b+0x1b7468))(c->countries,1));if(!c->player)return 0;
 c->round=((int (*)(R92P,const char *))(b+0x1ddc9c))(k,"GameRound");c->limit=val139(w,0x60);
 return c->round>=0&&c->limit==17;
}
static R92P tile139(const Context139 *c,int id){return id<0?0:clean139(((R92P (*)(R92P,int))(c->b+0x1b9948))(c->map,id));}
static R92P site139(const Context139 *c,int id){return tile139(c,event139(c,id)->param);}
static int friendly139(const Context139 *c,R92P who){return who&&val139(who,0x20)!=4&&val139(who,0x20)==val139(c->player,0x20);}
static R92P owner139(const Context139 *c,R92P a){return a==c->changedArea?c->nextOwner:ptr139(a,0x120);}
static R92P country139(const Context139 *c,R92P a){return a==c->changedArmy?c->nextArmyOwner:ptr139(a,0x28);}
static int hp139(const Context139 *c,R92P a){return a?(a==c->healthArmy?c->health:val139(a,0x44)):0;}
static R92P occupant139(const Context139 *c,R92P a){
 if(!a)return 0;if(c->moved&&a==c->to)return c->moved;
 R92P u=ptr139(a,0x128);return u==c->moved?0:u;
}
static int legal139(const Context139 *c,R92P a){
 if(!a||ptr139(a,0x1d0)!=c->map||!*(unsigned char *)(a+0x14)||*(unsigned char *)(a+0x6c)==1||!friendly139(c,owner139(c,a)))return 0;
 R92P u=occupant139(c,a);return hp139(c,u)<=0||friendly139(c,country139(c,u));
}
static int link139(const Context139 *c,R92P first,R92P last){
 int count=val139(c->map,0x178)*val139(c->map,0x17c);
 if(count<1||count>4096||!legal139(c,first)||!legal139(c,last))return 0;
 R92P queue[4096];volatile unsigned char seen[4096];for(int i=0;i<4096;i++)seen[i]=0;
 int id=val139(first,8);if(id<0||id>=count)return 0;
 unsigned head=0,tail=1;queue[0]=first;seen[id]=1;
 while(head<tail){R92P a=queue[head++];if(a==last)return 1;
  for(int i=0;i<6;i++){R92P n=ptr139(a,0x20+8*i);if(!legal139(c,n))continue;
   int t=val139(n,8);if(t<0||t>=count||seen[t])continue;
   if(tail>=4096)return 0;seen[t]=1;queue[tail++]=n;}}
 return 0;
}
static int axis139(const Context139 *c){
 R92P rear=site139(c,13905),grain=site139(c,13902),ford=site139(c,13903);
 return link139(c,rear,grain)&&link139(c,grain,ford);
}
static int west139(const Context139 *c){return legal139(c,site139(c,13904));}
static int near139(R92P a,R92P home){
 if(!a||!home)return 0;if(a==home)return 1;for(int i=0;i<6;i++)if(ptr139(home,0x20+i*8)==a)return 1;return 0;
}
static int count139(const Context139 *c,int atRear){
 int size=val139(c->map,0x178)*val139(c->map,0x17c),count=0;
 if(size<1||size>4096)return 0;
 R92P rear=site139(c,13905);R92U ids[4096];unsigned n=0;
 for(int i=0;i<size;i++){
  R92P area=tile139(c,i),a=occupant139(c,area);
  if(!a||hp139(c,a)<=0||country139(c,a)!=c->player||ptr139(a,0xd0)!=area||
     (atRear&&!near139(area,rear)))continue;
  R92P info=ptr139(a,8);if(!info)continue;int type=val139(info,0x60);
  if(type!=1&&type!=2&&type!=3&&type!=7)continue;
  if(entities_native92(a,214,0,c->b)!=1)continue;
  R92U id=entities_native92(a,210,0,c->b);if(!id)continue;
  unsigned j=0;for(;j<n;j++)if(ids[j]==id)break;if(j<n)continue;
  ids[n++]=id;count++;
 }
 return count;
}
/* Ready routes are recomputed from live ownership, connectivity and units.
 * A manual completion request never waives either route's prerequisites. */
static int ready139(const Context139 *c){
 if(event139(c,13913)->param)return 0;
 int axis=event139(c,13910)->param>=2&&axis139(c)&&
  friendly139(c,owner139(c,site139(c,13901)))&&count139(c,0)>=2;
 int west=event139(c,13911)->param>=2&&west139(c)&&
  friendly139(c,owner139(c,site139(c,13905)))&&count139(c,1)>=3;
 return axis|(west<<1);
}
static void invalidate139(const Context139 *c){
 if(event139(c,13915)->param)return;
 if(event139(c,13910)->param&&!axis139(c))event139(c,13910)->param=0;
 if(event139(c,13911)->param&&!west139(c))event139(c,13911)->param=0;
}
void raven_routes_owner139(R92P area,R92P next,R92P b){
 Context139 c;if(!next||!context139(&c,b))return;
 area=clean139(area);next=clean139(next);if(!area||ptr139(area,0x1d0)!=c.map||ptr139(area,0x120)==next)return;
 c.changedArea=area;c.nextOwner=next;invalidate139(&c);
}
void raven_routes_move139(R92P a,R92P next,R92P b){
 Context139 c;if(!context139(&c,b))return;a=clean139(a);next=clean139(next);
 if(!a||!next||ptr139(next,0x1d0)!=c.map||ptr139(a,0xd0)==next)return;
 c.moved=a;c.to=next;invalidate139(&c);
}
void raven_routes_army_owner139(R92P a,R92P next,R92P b){
 Context139 c;if(!a||!next||!context139(&c,b))return;c.changedArmy=clean139(a);c.nextArmyOwner=clean139(next);invalidate139(&c);
}
void raven_routes_health139(R92P a,int next,R92P b){
 Context139 c;if(!a||!context139(&c,b))return;c.healthArmy=clean139(a);c.health=next;invalidate139(&c);
}
void raven_routes_begin139(R92P country,R92P b){
 Context139 c;if(!context139(&c,b)||clean139(country)!=c.player||event139(&c,13915)->param)return;
 if(turns_native92(c.player,182,0,b)!=2)return;
 int seq=turns_native92(c.player,181,0,b);RouteEvent139 *last=event139(&c,13912);
 if(seq<=0||last->param==seq)return;last->param=seq;
 invalidate139(&c);
 if(c.round>c.limit)return; /* The final round only settles; no fresh hold. */
 if(axis139(&c)&&event139(&c,13910)->param<2)event139(&c,13910)->param++;
 if(west139(&c)&&event139(&c,13911)->param<2)event139(&c,13911)->param++;
}
void raven_routes_end139(R92P country,R92P b){
 Context139 c;if(!context139(&c,b)||event139(&c,13915)->param)return;
 invalidate139(&c);if(friendly139(&c,clean139(country)))return;
 /* This map has exactly one enemy country. Check after its complete end,
  * not in the intermediate owner store or halfway through an attack. */
 if(!friendly139(&c,owner139(&c,site139(&c,13901)))&&!friendly139(&c,owner139(&c,site139(&c,13905))))event139(&c,13913)->param=1;
 if(!count139(&c,0))event139(&c,13913)->param=2;
}
void raven_routes_prepare139(R92P manager,R92P b){
 Context139 c;if(!context139(&c,b)||clean139(manager)!=c.manager||val139(c.manager,0x40))return;
 int result=event139(&c,13915)->param;if(result<1||result>3)return;
 int head=13920+(result-1)*2;
 if(event139(&c,head)->done)head++;
 if(!event139(&c,head)->done){*(int *)(c.manager+0x40)=head;*(int *)(c.manager+0x44)=1;}
}
int raven_routes_outcome139(R92P world,unsigned char *out,R92P b){
 Context139 c;if(!context139(&c,b)||clean139(world)!=c.w)return -1;
 invalidate139(&c);RouteEvent139 *result=event139(&c,13915);
 if(!result->param){
  int failure=event139(&c,13913)->param;
  RouteEvent139 *preference=event139(&c,13914);
  if(!failure&&c.round<=c.limit&&!preference->target)return 0;
  int routes=ready139(&c),axis=routes&1,west=routes&2;
  /* If a pending request lost its prerequisites, discard it. It must not
   * finish a later turn merely because the route becomes valid again. */
  if(!failure&&c.round<=c.limit&&!routes){preference->target=0;return 0;}
  result->param=axis&&west?event139(&c,13914)->param:axis?1:west?2:3;
  if(result->param<1||result->param>3)result->param=3;
  result->target=failure;
 }
 int tail=13921+(result->param-1)*2;
 if(event139(&c,tail)->done){*out=result->param!=3;return 1;}
 raven_routes_prepare139(c.manager,b);
 if(val139(c.manager,0x40))((int (*)(R92P))(b+0x1c5d5c))(c.manager);
 return 0;
}
int raven_routes_condition139(R92P world,R92U condition,R92P b){
 int extract=raven_extract_condition140(world,condition,b);if(extract>=0)return extract;
 if((condition&0xffff)!=139)return -1;
 Context139 c;if(!context139(&c,b)||clean139(world)!=c.w)return -1;
 int outcome=event139(&c,13915)->param;
 return (outcome==1||outcome==2)&&event139(&c,13921+(outcome-1)*2)->done;
}
static R92P child139(R92P f,const char *id,R92P b){return ((R92P (*)(R92P,const char *))(b+0x2e51c4))(f,id);}
static void text139(R92P f,const char *id,const char *text,R92P b){R92P n=child139(f,id,b);if(n)((void (*)(R92P,const char *))(b+0x2eb5b4))(n,text);}
static void show139(R92P f,const char *id,int on,R92P b){R92P n=child139(f,id,b);if(n)((void (*)(R92P,int))(b+0x2e5740))(n,on);}
static void append139(char *to,const char *from){unsigned n=0;while(to[n]&&n<2047)n++;while(*from&&n<2047)to[n++]=*from++;to[n]=0;}
static void number139(char *to,int v){char n[16],s[16];unsigned count=0,i=0;if(v<0)v=0;do{n[count++]='0'+v%10;v/=10;}while(v&&count<15);while(count)s[i++]=n[--count];s[i]=0;append139(to,s);}
static void render139(const Context139 *c,Runtime139 *r){
 r->text[0]=0;append139(r->text,"第 ");number139(r->text,c->round);append139(r->text," / 17 轮\n主轴连续控制 ");number139(r->text,event139(c,13910)->param);
 append139(r->text," / 2　西隘连续控制 ");number139(r->text,event139(c,13911)->param);
 append139(r->text," / 2\n后营及邻格正规部队 ");number139(r->text,count139(c,1));append139(r->text," / 3\n双线同时达成时优先：");
 append139(r->text,event139(c,13914)->param==2?"西隘":"主轴");text139(r->form,"lbl_orders_summary138",r->text,c->b);
 int available=!event139(c,13915)->param&&ready139(c);
 show139(r->form,"btn_orders_abort138",available,c->b);
 text139(r->form,"lbl_orders_confirm138",r->choice==3?"确认完成进军":"设为优先路线",c->b);
 text139(r->form,"lbl_orders_description138",r->choice==3?
  "完成进军：立即按当前达标路线结束本关，随后显示该路线的结局。双线均达标时沿用已选优先路线。可以先补足友军存活目标，再来确认；不要求全三星才能过关。":r->choice==2?
  "西隘转进：西隘连续守过两次己方开局。主动结算或第17轮结束时仍保有西隘、后营，并在后营及相邻六格集结至少三支己方正规陆军；无需保有王营。":
  "主轴推进：粮仓、渡口及后营陆路连续接通两次己方开局。主动结算或第17轮结束时仍保有王营和至少两支己方正规陆军。途中失守或断路会使累计清零。",c->b);
 text139(r->form,"lbl_orders_status138","任一路线达标后可点“完成进军”并确认；不点则第17轮末结算。13轮内完成才能取得限时星。设优先路线不结束战斗。",c->b);
}
static int ui139(Context139 *c,R92P scene,R92P k,R92P b){scene=clean139(scene);k=clean139(k);Runtime139 *r=runtime139(b);return r->open&&r->scene==scene&&r->k==k&&ptr139(scene,0x60)==r->form&&context139(c,b)&&c->w==r->w;}
static void choose139(R92P k,R92P s,int choice){R92P b=ui_base50();Context139 c;if(!ui139(&c,s,k,b))return;Runtime139 *r=runtime139(b);r->choice=choice;render139(&c,r);}
static void axis_ui139(R92P k,R92P e,R92P s){(void)e;choose139(k,s,1);}
static void west_ui139(R92P k,R92P e,R92P s){(void)e;choose139(k,s,2);}
static void finish_ui139(R92P k,R92P e,R92P s){(void)e;choose139(k,s,3);}
static void confirm_ui139(R92P k,R92P e,R92P s){
 (void)e;R92P b=ui_base50();Context139 c;if(!ui139(&c,s,k,b))return;Runtime139 *r=runtime139(b);
 if(!event139(&c,13915)->param&&r->choice==3){
  invalidate139(&c);
  if(ready139(&c)){event139(&c,13914)->target=1;raven_routes_back139(s,k,b);return;}
  render139(&c,r);text139(r->form,"lbl_orders_status138","路线尚未达标或刚刚中断，未结束战斗。请恢复通路并完成连续控制与集结。",b);return;
 }
 if(!event139(&c,13915)->param&&(r->choice==1||r->choice==2))event139(&c,13914)->param=r->choice;
 render139(&c,r);
}
int raven_routes_back139(R92P scene,R92P k,R92P b){scene=clean139(scene);k=clean139(k);Runtime139 *r=runtime139(b);if(!r->open||r->scene!=scene||r->k!=k||ptr139(scene,0x60)!=r->form)return 0;r->open=0;show139(r->form,"gbox_orders138",0,b);return 1;}
static void close_ui139(R92P k,R92P e,R92P s){(void)e;raven_routes_back139(s,k,ui_base50());}
int raven_routes_open139(R92P scene,R92P k,R92P b){scene=clean139(scene);k=clean139(k);
 Context139 c;if(!context139(&c,b)||c.k!=k)return 0;
 R92P form=ptr139(scene,0x60);if(!scene||ptr139(scene,8)!=k||!child139(form,"gbox_orders138",b))return 1;
 Runtime139 *r=runtime139(b);r->scene=scene;r->k=k;r->w=c.w;r->form=form;r->open=1;r->choice=event139(&c,13914)->param;
 void (*bind)(R92P,int,const char *,void *)=(void *)(b+0x1e5ba0);
 bind(scene,0,"btn_orders_reserve138",axis_ui139);bind(scene,0,"btn_orders_withdraw138",west_ui139);bind(scene,0,"btn_orders_confirm138",confirm_ui139);
 bind(scene,0,"btn_orders_abort138",finish_ui139);bind(scene,0,"btn_orders_close138",close_ui139);bind(scene,0,"btn_orders_mask138",close_ui139);
 text139(form,"lbl_orders_title138","沿泰晤士西进 · 进路",b);
 text139(form,"lbl_orders_abort138","完成进军",b);text139(form,"lbl_orders_reserve138","主轴",b);text139(form,"lbl_orders_withdraw138","西隘",b);text139(form,"lbl_orders_confirm138","设为优先路线",b);
 show139(form,"btn_orders_withdraw138",1,b);show139(form,"btn_orders_abort138",0,b);show139(form,"btn_orders_confirm138",!event139(&c,13915)->param,b);
 render139(&c,r);show139(form,"gbox_orders138",1,b);return 1;
}
