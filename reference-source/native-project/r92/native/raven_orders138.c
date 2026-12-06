/* Finite military orders on the authored chapter-one maps. Durable state is
 * in original 44-byte event records, including stable UID and normal-turn
 * sequence. No live pointer or global-round approximation is persisted. */
#include "raven_orders138.h"
#include "raven_extract140.h"
#include "raven_flow141.h"
#include "entities92.h"
#include "actions92.h"
#include "history92.h"
#include "battle72.h"
typedef struct {int id,next,kind,action,country,target,param;short chance,threshold;
 int round,dialogue;unsigned char done,disabled;short reserved;} Event138;
_Static_assert(sizeof(Event138)==44,"stock event schema");
typedef struct {R92P b,k,w,map,manager,countries,player;int stage,round,limit;} Context138;
typedef struct {R92U busy,opened;R92P scene,kernel,world,form,army,area;
 R92U uid,seq;int kind;char text[2048];} Runtime138;
_Static_assert(sizeof(Runtime138)<0x2000,"orders runtime");
static Runtime138 *runtime138(R92P b){return (void *)(b+JL_ORDERS138);}
static void clear_runtime138(Runtime138 *r){volatile unsigned char *p=(void *)r;for(unsigned i=0;i<sizeof(*r);i++)p[i]=0;}
static R92P clean138(R92P p){return p&0x00fffffffffffffful;}
static R92P ptr138(R92P p,int off){return p?clean138(*(R92P *)(p+off)):0;}
static int val138(R92P p,int off){return *(int *)(p+off);}
static R92P object138(R92P k,const char *name,R92P b){
 return k?clean138(((R92P (*)(R92P,const char *))(b+0x1dd674))(k,name)):0;
}
static Event138 *event138(const Context138 *c,int id){
 R92P p=ptr138(c->manager,0x28),end=ptr138(c->manager,0x30);
 if(!p||end<p||(end-p)%8||end-p>4096*8)return 0;
 for(;p<end;p+=8){Event138 *e=(void *)ptr138(p,0);if(e&&e->id==id)return e;}
 return 0;
}
/* Campaign entry uses World mode1. Also retain old mode2 Raven saves;
 * every caller below still requires its authored stage and complete schema. */
static int context138(Context138 *c,R92P b){
 if(((Receipts92 *)(b+JL_RECEIPTS92))->loading)return 0;
 R92P k=ptr138(b+0x94edc0,0),w=object138(k,"Battle",b);
 if(!w||(val138(w,0x1f4)!=1&&val138(w,0x1f4)!=2))return 0;
 int stage=val138(w,0x1f8);if(stage<27401||stage>27404)return 0;
 *c=(Context138){b,k,w,ptr138(w,0x288),ptr138(w,0x2a0),ptr138(w,0x290),0,stage,0,0};
 if(!c->map||!c->manager||!c->countries||ptr138(c->manager,8)!=k)return 0;
 Event138 *m=event138(c,13800);
 if(!m||m->param!=138001||m->target!=stage)return 0;
 const int ids[]={13800,13801,13802,13803,13804,13805,13806,13807,13810,13811,13812,13813,
  13814,13815,13816,13820,13821,13822,13823,13824,13825,13826,13827,13830,13831};
 for(unsigned i=0;i<sizeof(ids)/sizeof(*ids);i++){
  Event138 *e=event138(c,ids[i]);
  if(!e||e->kind!=4||e->action!=4||e->round||e->next||e->dialogue)return 0;
 }
 for(int i=0;i<2;i++){Event138 *e=event138(c,13840+i);if(!e||e->kind!=4||e->action!=13||e->round)return 0;}
 c->player=clean138(((R92P (*)(R92P,int))(b+0x1b7468))(c->countries,1));
 if(!c->player)return 0;
 c->round=((int (*)(R92P,const char *))(b+0x1ddc9c))(k,"GameRound");
 c->limit=val138(w,0x60); /* original Battle header +0x38 */
 Event138 *budget=event138(c,13810);
 return budget->param>=0&&budget->param<=6&&budget->target>=0&&budget->target<=2&&
  budget->country>=0&&budget->country<=2&&c->round>=0&&c->limit>0;
}
static R92P tile138(const Context138 *c,int tile){
 return tile<0?0:clean138(((R92P (*)(R92P,int))(c->b+0x1b9948))(c->map,tile));
}
static int friendly138(const Context138 *c,R92P side){
 return side&&val138(side,0x20)!=4&&val138(side,0x20)==val138(c->player,0x20);
}
static int near138(R92P a,R92P b){
 if(!a||!b)return 0;if(a==b)return 1;
 for(int i=0;i<6;i++)if(ptr138(b,0x20+i*8)==a)return 1;
 return 0;
}
static int hostile138(const Context138 *c,R92P area){
 R92P a=ptr138(area,0x128);
 return a&&val138(a,0x44)>0&&!friendly138(c,ptr138(a,0x28));
}
static int contact138(const Context138 *c,R92P area){
 if(!area)return 1;if(hostile138(c,area))return 1;
 for(int i=0;i<6;i++)if(hostile138(c,ptr138(area,0x20+i*8)))return 1;
 return 0;
}
static int land138(const Context138 *c,R92P a){
 return a&&ptr138(a,0x1d0)==c->map&&*(unsigned char *)(a+0x14)&&
  *(unsigned char *)(a+0x6c)!=1&&friendly138(c,ptr138(a,0x120))&&!hostile138(c,a);
}
/* Bounded walk through the actual map adjacency; no screen-coordinate or
 * artificial straight-line connection. These four authored maps are <4096. */
static int connected138(const Context138 *c,R92P start,R92P end){
 R92P queue[4096];volatile unsigned char seen[4096];
 for(unsigned i=0;i<4096;i++)seen[i]=0;
 int count=val138(c->map,0x178)*val138(c->map,0x17c);
 if(count<1||count>4096||!land138(c,start)||!land138(c,end))return 0;
 int id=val138(start,8);if(id<0||id>=count)return 0;
 unsigned head=0,tail=1;queue[0]=start;seen[id]=1;
 while(head<tail){R92P a=queue[head++];if(a==end)return 1;
  for(int i=0;i<6;i++){R92P n=ptr138(a,0x20+8*i);if(!land138(c,n))continue;
   int t=val138(n,8);if(t<0||t>=count||seen[t])continue;
   if(tail>=4096)return 0;seen[t]=1;queue[tail++]=n;
  }
 }
 return 0;
}
static int pending138(const Context138 *c){
 for(int i=0;i<2;i++){int state=event138(c,13820+i)->param;if(state==1||state==2)return i+1;}
 return 0;
}
int raven_orders_local138(R92P army,int tag,R92P b){
 Context138 c;if(!context138(&c,b))return 1; /* Older R137 packets keep their contract. */
 if(c.stage!=27401||tag<221||tag>222)return 0;
 Event138 *id=event138(&c,13830+tag-221);
 return id->done&&id->param>0&&entities_native92(army,210,0,b)==id->param;
}
static int next_slot138(const Context138 *c){
 for(int i=0;i<2;i++)if(!event138(c,13840+i)->done)return i;
 return -1;
}
static int terminal138(const Context138 *c){
 Event138 *r=event138(c,13710);
 return event138(c,13812)->param||(r&&r->param)||c->round>c->limit;
}
static int actor138(const Context138 *c,R92P a,int fresh){
 if(a<65536||(a&7)||!ptr138(a,8)||ptr138(a,0x28)!=c->player||val138(a,0x44)<=0)return 0;
 R92P area=ptr138(a,0xd0);int type=val138(ptr138(a,8),0x60);
 if(!area||ptr138(area,0x1d0)!=c->map||ptr138(area,0x128)!=a||!(type==1||type==2||type==3||type==7))return 0;
 if(entities_native92(a,214,0,c->b)!=1)return 0;
 if(fresh&&(*(unsigned char *)(a+0xa4)||val138(a,0x4c)<=0||actions_native92(a,236,0,c->b)||
             history_native92(a,257,0,c->b)!=1))return 0;
 return 1;
}
static int issuer_node138(const Context138 *c,R92P a,int kind){
 R92P here=ptr138(a,0xd0),home=tile138(c,event138(c,13801)->param);
 if(kind==1){
  if(near138(here,home))return friendly138(c,ptr138(home,0x120));
  R92P forward=tile138(c,event138(c,13802)->param);
  int supply=raven_flow_supply141(c->b);if(supply&&supply!=1)return 0;
  return near138(here,forward)&&connected138(c,home,forward);
 }
 if(c->stage!=27401)return 0;
 for(int i=0;i<3;i++){int id=i?13803+i:13802;
  R92P at=tile138(c,event138(c,id)->param);
  if(near138(here,at)&&connected138(c,here,home))return 1;
 }
 return 0;
}
static int source_ready138(const Context138 *c,int slot){
 if(slot<0||slot>1)return 0;
 Event138 *e=event138(c,13806+slot);R92P area=tile138(c,e->param);
 if(!land138(c,area)||ptr138(area,0x120)!=c->player||ptr138(area,0x128)||contact138(c,area))return 0;
 R92P global=ptr138(c->b+0x94edc0,0),db=ptr138(global,0x168),info=ptr138(c->player,8);
 if(!db||!info||!object138(c->k,"Reinforcement",c->b))return 0;
 return ((R92P (*)(R92P,int,int,int))(c->b+0x19d264))(db,e->target,val138(info,0),0)!=0;
}
static int locals138(const Context138 *c,int unfinished){
 if(c->stage!=27401)return 0;int count=0;
 for(int i=0;i<2;i++){
  Event138 *dead=event138(c,221+i),*arrival=event138(c,13721+i);
  R92P a=entities_resolve_unit92(event138(c,13830+i)->param,c->b);
  if(a&&val138(a,0x44)>0&&friendly138(c,ptr138(a,0x28))&&ptr138(a,0xd0)&&
     dead&&!(raven_flow_dead141(221+i,c->b)>=0?raven_flow_dead141(221+i,c->b):dead->done)&&(!unfinished||!arrival->done))count++;
 }
 return count;
}
int raven_orders_idle138(R92P b){return !runtime138(b)->busy&&raven_extract_idle140(b);}
int raven_orders_status138(R92P a,int kind,R92P b){
 Context138 c;if(!context138(&c,b)||kind<1||kind>2)return 2;
 if(terminal138(&c)||c.round>=c.limit)return 3;
 Receipts92 *s=(void *)(b+JL_RECEIPTS92);
 if(s->activeToken||runtime138(b)->busy||!history_ready92(b)||!actions_idle92(b)||!battle_idle72(b))return 4;
 if(turns_native92(c.player,182,0,b)!=2)return 5;
 if(!actor138(&c,a,0))return 6;
 if(!actor138(&c,a,1))return 7;
 if(pending138(&c))return 8;
 Event138 *budget=event138(&c,13810);
 if(!budget->target||budget->country>=2||budget->param<(kind==1?2:1))return 9;
 if(!issuer_node138(&c,a,kind))return 10;
 if(kind==1){int slot=next_slot138(&c);if(slot<0)return 11;if(!source_ready138(&c,slot))return 12;}
 else if(!locals138(&c,1)||event138(&c,13814)->param)return 13;
 return 1;
}
int raven_orders_accept138(R92P a,int kind,R92P b){
 int status=raven_orders_status138(a,kind,b);if(status!=1)return status;
 Context138 c;if(!context138(&c,b))return 2;
 R92U uid=entities_native92(a,210,0,b),seq=turns_native92(c.player,181,0,b);
 if(!uid||!seq)return 6;
 Event138 *budget=event138(&c,13810);int index=budget->country,slot=kind==1?next_slot138(&c):-1;
 /* Every pointer and value is checked before this non-callback commit. */
 Event138 *state=event138(&c,13820+index),*who=event138(&c,13822+index),*when=event138(&c,13824+index);
 runtime138(b)->busy=1;
 state->param=1;state->target=kind;state->country=slot;
 who->param=(int)uid;who->target=turns_native92(c.player,184,0,b);who->country=(int)seq;
 when->param=val138(ptr138(a,0xd0),8);when->target=(int)seq+1;when->country=0;
 budget->param-=kind==1?2:1;budget->target--;budget->country++;
 *(R92U *)(a+0x4c)=0;*(unsigned char *)(a+0xa4)=1;
 event138(&c,13816)->param=1;runtime138(b)->busy=0;
 return 1;
}
int raven_orders_locked138(R92P a,R92U uid,R92P b){
 Context138 c;if(!uid||!context138(&c,b)||ptr138(a,0x28)!=c.player)return 0;
 int seq=turns_native92(c.player,181,0,b),owner=turns_native92(c.player,184,0,b);
 for(int i=0;i<2;i++){
  Event138 *e=event138(&c,13822+i);
  if(e->param==(int)uid&&e->target==owner&&e->country==seq)return 1;
 }
 return 0;
}
static void finish138(const Context138 *c,int i,int result,int refund){
 Event138 *state=event138(c,13820+i),*receipt=event138(c,13826+i),*budget=event138(c,13810);
 if(state->param!=1&&state->param!=2)return;
 if(refund&&state->param==1&&state->target==1&&budget->param<6)budget->param++;
 state->param=result==2?3:4;receipt->param=result;
 receipt->country=turns_native92(c->player,181,0,c->b);
 event138(c,13816)->param=result;
}
int raven_orders_cancel138(R92P b){
 Context138 c;if(!context138(&c,b)||runtime138(b)->busy||terminal138(&c)||turns_native92(c.player,182,0,b)!=2)return 0;
 int active=pending138(&c);if(!active||event138(&c,13820+active-1)->param!=1)return 0;
 finish138(&c,active-1,3,1);return 1;
}
void raven_orders_terminal138(R92P b){
 Context138 c;if(!context138(&c,b)||event138(&c,13812)->param)return;
 for(int i=0;i<2;i++)finish138(&c,i,6,1);
 event138(&c,13812)->param=1;
}
void raven_orders_begin138(R92P country,R92P b){
 Context138 c;if(!context138(&c,b)||clean138(country)!=c.player||runtime138(b)->busy)return;
 if(terminal138(&c)){raven_orders_terminal138(b);return;}
 int seq=turns_native92(c.player,181,0,b);
 if(seq<1||turns_native92(c.player,182,0,b)!=2||event138(&c,13813)->param>=seq)return;
 if(seq==1&&c.stage==27401)for(int i=0;i<2;i++){
  Event138 *r=event138(&c,13830+i);if(r->done)continue;
  R92P area=tile138(&c,event138(&c,13804+i)->param),a=ptr138(area,0x128);
  if(a&&val138(a,0xc8)==221+i&&entities_native92(a,214,0,b)==1)
   r->param=entities_native92(a,210,0,b);
  r->done=1;
 }
 event138(&c,13813)->param=seq;
 int active=pending138(&c);if(!active)return;int i=active-1;
 Event138 *state=event138(&c,13820+i),*who=event138(&c,13822+i),*when=event138(&c,13824+i);
 if(state->param!=1||seq<when->target)return;
 R92P army=entities_resolve_unit92(who->param,b);
 if(!actor138(&c,army,0)||val138(ptr138(army,0xd0),8)!=when->param||!issuer_node138(&c,army,state->target)){
  finish138(&c,i,4,1);return;
 }
 if(state->target==2){
  if(!locals138(&c,1)){finish138(&c,i,4,0);return;}
  /* Apply the same Army AI-mode/goal fields as stock event actions 6/8,
   * restricted to the two original living outposts. Dialogue consumption
   * may be delayed by another conversation; movement orders must not be. */
  for(int j=0;j<2;j++){
   R92P unit=entities_resolve_unit92(event138(&c,13830+j)->param,b);
   if(!unit||!friendly138(&c,ptr138(unit,0x28))||val138(unit,0x44)<=0||!ptr138(unit,0xd0))continue;
   *(int *)(unit+0xbc)=event138(&c,13801)->param;*(int *)(unit+0xb4)=1;
  }
  event138(&c,16)->done=1;event138(&c,17)->done=1;
  state->param=2;event138(&c,13814)->param=1;event138(&c,13815)->param=1;
  return;
 }
 int slot=state->country;
 if(slot<0||slot>1||event138(&c,13840+slot)->done){finish138(&c,i,4,1);return;}
 if(!source_ready138(&c,slot)){
  if(!when->country&&c.round<c.limit){when->country=1;when->target=seq+1;event138(&c,13816)->param=5;}
  else finish138(&c,i,4,1);
  return;
 }
 R92P area=tile138(&c,event138(&c,13806+slot)->param),manager=object138(c.k,"Reinforcement",b);
 runtime138(b)->busy=1;
 /* Claim the finite dispatch before entering the original factory. It can
  * notify Lua, so nested admission and save/load remain disabled. */
 event138(&c,13840+slot)->done=1;
 ((int (*)(R92P,int))(b+0x232d58))(manager,13840+slot);
 R92P born=ptr138(area,0x128);
 if(born&&ptr138(born,0x28)==c.player&&ptr138(born,0xd0)==area&&val138(born,0x44)>0){
  state->param=2;
  /* A new reinforcement inherits the factory's spent action. Do not refresh
   * it to grant an extra turn or relocate it to the selected front node. */
  event138(&c,13826+i)->target=entities_native92(born,210,0,b);
  finish138(&c,i,2,0);
 }else finish138(&c,i,4,1);
 runtime138(b)->busy=0;
}
void raven_orders_prepare138(R92P manager,R92P b){
 Context138 c;if(!context138(&c,b)||c.manager!=clean138(manager)||runtime138(b)->busy)return;
 if(terminal138(&c)){raven_orders_terminal138(b);return;}
 if(event138(&c,13815)->param&&!val138(manager,0x40)){
  Event138 *head=event138(&c,18);
  if(head&&!head->done){*(int *)(manager+0x40)=18;*(int *)(manager+0x44)=3;}
  event138(&c,13815)->param=0;
 }
 int active=pending138(&c);
 if(active){int i=active-1;Event138 *s=event138(&c,13820+i);
  if(s->param==2&&s->target==2&&!locals138(&c,1))finish138(&c,i,2,0);
 }
}

extern R92P ui_base50(void);
static R92P child138(R92P f,const char *id,R92P b){
 return f?((R92P (*)(R92P,const char *))(b+0x2e51c4))(f,id):0;
}
static void show138(R92P f,const char *id,int show,R92P b){
 R92P e=child138(f,id,b);if(e)((void (*)(R92P,int))(b+0x2e5740))(e,show);
}
static void text138(R92P f,const char *id,const char *text,R92P b){
 R92P e=child138(f,id,b);if(e)((void (*)(R92P,const char *))(b+0x2eb5b4))(e,text);
}
static const char *reason138(int n){
 static const char text[][192]={
  "", "条件满足，确认后扣除筹备与军令，并结束发令部队本轮行动。",
  "本关没有这项军令。", "本关已结束，或已没有完整执行回合。",
  "当前行动尚未结清，请稍后再试。", "请在己方正常回合下令。",
  "先在地图选择一支己方正规陆军，无须指定将领。",
  "发令部队本轮已移动、攻击或发令。",
  "已有军令正在执行，须先完成或终止。",
  "本关筹备或军令次数不足。",
  "调兵须在后营或接通的渡口附近；撤收须在渡口或前哨附近，且通路可达王营。",
  "两支预备队均已入场，本关不再补发。",
  "后方入口受阻：须归己方、空闲且周围一格内没有敌军。",
  "没有尚待撤收的前哨守备，或联络已经完成。"
 };
 return text[n>=1&&n<=13?n:4];
}
static void append138(char *out,unsigned cap,const char *v){
 unsigned i=0;while(i<cap&&out[i])i++;
 for(;i+1<cap&&*v;i++,v++)out[i]=*v;
 if(i<cap)out[i]=0;
}
static void number138(char *out,unsigned cap,int n){
 char buf[16];unsigned i=0,j=0;char reverse[16];
 if(n<0){buf[i++]='-';n=-n;}
 do{reverse[j++]='0'+n%10;n/=10;}while(n&&j<12);
 while(j)buf[i++]=reverse[--j];buf[i]=0;append138(out,cap,buf);
}
static void summary138(const Context138 *c,Runtime138 *r){
 r->text[0]=0;Event138 *budget=event138(c,13810);unsigned cap=sizeof(r->text);
 append138(r->text,cap,"本关筹备 ");number138(r->text,cap,budget->param);
 append138(r->text,cap," / 6　剩余军令 ");number138(r->text,cap,budget->target);
 append138(r->text,cap," / 2\n预备队：两支普通陆军，仅从以下后方入口入场：");
 int width=val138(c->map,0x178);
 for(int i=0;i<2;i++){
  int t=event138(c,13806+i)->param;
  append138(r->text,cap,i?"；":"");number138(r->text,cap,width?t%width:0);
  append138(r->text,cap,",");number138(r->text,cap,width?t/width:0);
  append138(r->text,cap,event138(c,13840+i)->done?"（已使用）":"（候命）");
 }
 int pending=pending138(c);
 if(pending){Event138 *s=event138(c,13820+pending-1);
  append138(r->text,cap,s->target==1?"\n调兵已受理：下一己方回合复核后方入口。":"\n撤收已受理：以实际抵达或阵亡结清，不传送部队。");
 }else{
  int code=event138(c,13816)->param;
  if(code==2)append138(r->text,cap,"\n上道军令已完成。");
  else if(code==3)append138(r->text,cap,"\n上道军令已取消；已耗次数和行动不返还。");
  else if(code==4){
   int i=budget->country-1;
   append138(r->text,cap,i>=0&&event138(c,13820+i)->target==2?
    "\n撤收未能联络；筹备与已耗次数不退。":"\n调兵未能入场；已退筹备 1，次数不退。");
  }
 }
 text138(r->form,"lbl_orders_summary138",r->text,c->b);
}
static R92P selected138(const Context138 *c){
 R92P area=ptr138(c->map,0x60);return area?ptr138(area,0x128):0;
}
int raven_orders_open138(R92P scene,R92P kernel,R92P b){
 scene=clean138(scene);kernel=clean138(kernel);
 Context138 c;if(!context138(&c,b)||kernel!=c.k)return 0;
 if(!scene||ptr138(scene,8)!=kernel)return 1;
 R92P form=ptr138(scene,0x60);if(!child138(form,"gbox_orders138",b))return 1;
 Runtime138 *r=runtime138(b);if(r->busy)return 1;
 clear_runtime138(r);r->opened=1;r->scene=scene;r->kernel=kernel;r->world=c.w;r->form=form;
 text138(form,"lbl_orders_title138","战场目标与调度",b);
 text138(form,"lbl_orders_reserve138","调入预备队",b);text138(form,"lbl_orders_withdraw138","撤收前军",b);
 text138(form,"lbl_orders_confirm138","确认下令",b);
 summary138(&c,r);
 text138(form,"lbl_orders_description138","调兵消耗筹备 2，撤收消耗 1，各用军令 1。发令部队放弃本轮行动。调兵未启用时取消或失败退 1，次数不退。",b);
 text138(form,"lbl_orders_status138",raven_flow_status141(b),b);
 show138(form,"btn_orders_confirm138",0,b);
 show138(form,"btn_orders_withdraw138",c.stage==27401,b);
 show138(form,"btn_orders_abort138",pending138(&c)&&event138(&c,13820+pending138(&c)-1)->param==1,b);
 show138(form,"gbox_orders138",1,b);return 1;
}
static int ui_context138(R92P scene,R92P kernel,Context138 *c,R92P b){
 scene=clean138(scene);kernel=clean138(kernel);
 Runtime138 *r=runtime138(b);
 return r->opened&&r->scene==scene&&r->kernel==kernel&&ptr138(scene,8)==kernel&&
  ptr138(scene,0x60)==r->form&&context138(c,b)&&c->w==r->world&&c->k==kernel;
}
static void choose138(R92P kernel,R92P scene,int kind){
 R92P b=ui_base50();Context138 c;if(!ui_context138(scene,kernel,&c,b))return;
 Runtime138 *r=runtime138(b);R92P a=selected138(&c);int status=raven_orders_status138(a,kind,b);
 r->kind=status==1?kind:0;r->army=a;r->area=a?ptr138(a,0xd0):0;
 r->uid=status==1?entities_native92(a,210,0,b):0;r->seq=turns_native92(c.player,181,0,b);
 text138(r->form,"lbl_orders_description138",kind==1?
  "调入预备队｜筹备 2 / 军令 1\n下轮在固定后方入口入场，之后正常行军。入口受阻最多再等一轮，未启用失败退筹备 1。":
  "撤收前军｜筹备 1 / 军令 1\n下轮联络仍在场的前哨守备，随后由原部队向王营行军。订单持续占用并发，途中可被截击；无退款。",b);
 text138(r->form,"lbl_orders_status138",reason138(status),b);
 show138(r->form,"btn_orders_confirm138",status==1,b);
}
static void reserve_ui138(R92P k,R92P element,R92P s){(void)element;choose138(k,s,1);}
static void withdraw_ui138(R92P k,R92P element,R92P s){(void)element;choose138(k,s,2);}
static void confirm_ui138(R92P k,R92P element,R92P scene){
 (void)element;R92P b=ui_base50();Context138 c;if(!ui_context138(scene,k,&c,b))return;
 Runtime138 *r=runtime138(b);int kind=r->kind;r->kind=0;show138(r->form,"btn_orders_confirm138",0,b);
 if(!kind)return;
 R92P a=selected138(&c);
 if(a!=r->army||!a||ptr138(a,0xd0)!=r->area||entities_native92(a,210,0,b)!=(int)r->uid||
    turns_native92(c.player,181,0,b)!=(int)r->seq){
  text138(r->form,"lbl_orders_status138","部队或回合已变化，未扣费。请重新选择军令。",b);return;
 }
 int status=raven_orders_accept138(a,kind,b);
 text138(r->form,"lbl_orders_status138",status==1?"军令已受理，发令部队本轮行动结束。":reason138(status),b);
 summary138(&c,r);show138(r->form,"btn_orders_abort138",status==1,b);
}
static void abort_ui138(R92P k,R92P element,R92P scene){
 (void)element;R92P b=ui_base50();Context138 c;if(!ui_context138(scene,k,&c,b))return;
 Runtime138 *r=runtime138(b);r->kind=0;
 int ok=raven_orders_cancel138(b);
 show138(r->form,"btn_orders_confirm138",0,b);show138(r->form,"btn_orders_abort138",0,b);
 summary138(&c,r);text138(r->form,"lbl_orders_status138",ok?"已取消未启用军令；次数和本轮行动不返还。":"军令已经启用或结清，不能取消。",b);
}
int raven_orders_back138(R92P scene,R92P kernel,R92P b){
 scene=clean138(scene);kernel=clean138(kernel);
 Runtime138 *r=runtime138(b);
 if(!r->opened||r->scene!=scene||r->kernel!=kernel||ptr138(scene,0x60)!=r->form)return 0;
 r->opened=0;r->kind=0;show138(r->form,"gbox_orders138",0,b);return 1;
}
static void close_ui138(R92P k,R92P element,R92P s){(void)element;raven_orders_back138(s,k,ui_base50());}
void raven_orders_bind138(R92P scene,R92P b){
 Runtime138 *r=runtime138(b);if(!r->busy)clear_runtime138(r);
 void (*bind)(R92P,int,const char *,void *)=(void *)(b+0x1e5ba0);
 bind(scene,0,"btn_orders_reserve138",reserve_ui138);bind(scene,0,"btn_orders_withdraw138",withdraw_ui138);
 bind(scene,0,"btn_orders_confirm138",confirm_ui138);bind(scene,0,"btn_orders_abort138",abort_ui138);
 bind(scene,0,"btn_orders_close138",close_ui138);bind(scene,0,"btn_orders_mask138",close_ui138);
 show138(ptr138(scene,0x60),"gbox_orders138",0,b);
}
