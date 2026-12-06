/* Reviewed chapter-one branches, using the original event queue and records.
 * All durable state is in authored dormant BTL records. The stock serializer
 * copies their complete 0x2c bytes. No process pointer is saved; no legacy or
 * original scenario is modified, and no dialogue is opened inside a store. */
#include "raven_story137.h"
#include "raven_orders138.h"
#include "raven_routes139.h"
#include "raven_extract140.h"
#include "entities92.h"
#include "raven_flow141.h"
#include "undo178.h"
typedef struct {
 int id,next,kind,action,country,target,param;
 short chance,threshold;
 int round,dialogue;
 unsigned char done,disabled;
 short reserved;
} StoryEvent137;
_Static_assert(sizeof(StoryEvent137)==0x2c,"stock event layout");
typedef struct {R92P world,map,manager,kernel,countries,base;int stage,round;} Story137;
static R92P clean137(R92P p){return p&0x00fffffffffffffful;}
static R92P ptr137(R92P p,R92U off){return p?clean137(*(R92P *)(p+off)):0;}
static int get137(R92P p,R92U off){return *(int *)(p+off);}
static R92P object137(R92P kernel,const char *name,R92P base){
 return kernel?clean137(((R92P (*)(R92P,const char *))(base+0x1dd674))(kernel,name)):0;
}
static StoryEvent137 *event137(const Story137 *s,int id){
 R92P begin=ptr137(s->manager,0x28),end=ptr137(s->manager,0x30);
 if(!begin||end<begin||(end-begin)%8||end-begin>4096*8)return 0;
 for(R92P p=begin;p<end;p+=8){StoryEvent137 *e=(void *)ptr137(p,0);if(e&&e->id==id)return e;}
 return 0;
}
/* Campaign entry uses World mode1. Also retain old mode2 Raven saves;
 * every caller below still requires its authored stage and complete schema. */
static int context137(Story137 *s,R92P base){
 if(((Receipts92 *)(base+JL_RECEIPTS92))->loading)return 0;
 R92P k=ptr137(base+0x94edc0,0),w=object137(k,"Battle",base);
 if(!w||(get137(w,0x1f4)!=1&&get137(w,0x1f4)!=2))return 0;
 int sid=get137(w,0x1f8);if(sid<27401||sid>27404)return 0;
 *s=(Story137){w,ptr137(w,0x288),ptr137(w,0x2a0),k,ptr137(w,0x290),base,sid,0};
 if(!s->map||!s->manager||ptr137(s->manager,8)!=k||!s->countries)return 0;
 StoryEvent137 *mark=event137(s,13700);
 if(!mark||mark->kind!=4||mark->action!=4||mark->param!=137001||mark->target!=sid)return 0;
 /* Require the complete schema before publishing any observation. */
 const int ids[]={13701,13702,13703,13704,13705,13706,13707,13708,13709,13710,13711,13721,13722,13740,9200,9250};
 for(unsigned i=0;i<sizeof(ids)/sizeof(*ids);i++)if(!event137(s,ids[i]))return 0;
 s->round=((int (*)(R92P,const char *))(base+0x1ddc9c))(k,"GameRound");
 return s->round>=0;
}
static int flag137(const Story137 *s,int id){if(id>=201&&id<=255){int dead=raven_flow_dead141(id,s->base);if(dead>=0)return dead;}StoryEvent137 *e=event137(s,id);return e&&e->done;}
static void flag_set137(const Story137 *s,int id){StoryEvent137 *e=event137(s,id);if(e){if(!e->done)undo_irreversible178(s->base,20);e->done=1;}}
static R92P tile137(const Story137 *s,int tile){
 return tile<0?0:clean137(((R92P (*)(R92P,int))(s->base+0x1b9948))(s->map,tile));
}
static int friendly137(const Story137 *s,R92P country){
 R92P player=clean137(((R92P (*)(R92P,int))(s->base+0x1b7468))(s->countries,1));
 if(!player||!country)return 0;
 int team=get137(player,0x20);return team!=4&&get137(country,0x20)==team;
}
static int alive_cohort137(const Story137 *s){
 int count=event137(s,13740)->param,alive=0;
 if(count<1||count>32)return -1;
 for(int i=0;i<count;i++){
  StoryEvent137 *e=event137(s,201+i);if(!e||e->kind!=6)return -1;
  if(!flag137(s,201+i))alive++;
 }
 return alive;
}
static int next137(const Story137 *s,int head){
 for(int i=0;head>0&&i<256;i++){
  StoryEvent137 *e=event137(s,head);if(!e)return 0;
  if(!e->done)return head;
  head=e->next;
 }
 return 0;
}
/* Later chapters use the same serializer and dialogue queue. Completion is
 * published only after the closing callback consumes the silent tail. */
static int later_context157(Story137 *s,R92P b){
 if(((Receipts92 *)(b+JL_RECEIPTS92))->loading)return 0;
 R92P k=ptr137(b+0x94edc0,0),w=object137(k,"Battle",b);
 if(!w||(get137(w,0x1f4)!=1&&get137(w,0x1f4)!=2))return 0;
 int id=get137(w,0x1f8);
 if(!((id>=27411&&id<=27414)||(id>=27421&&id<=27424)||
      (id>=27931&&id<=27934)||(id>=27951&&id<=27954)||(id>=27961&&id<=27964)))return 0;
 *s=(Story137){w,ptr137(w,0x288),ptr137(w,0x2a0),k,ptr137(w,0x290),b,id,0};
 if(!s->manager||ptr137(s->manager,8)!=k)return 0;
 StoryEvent137 *mark=event137(s,14800),*result=event137(s,14801);
 if(!mark||mark->param!=157001||mark->target!=id||!result||result->param<0||result->param>2)return 0;
 const int ids[]={14800,14801,14900,14901,14910,14911};
 for(unsigned i=0;i<sizeof(ids)/sizeof(*ids);i++){
  StoryEvent137 *e=event137(s,ids[i]);if(!e||e->kind!=4||e->action!=4||e->round)return 0;
 }
 return 1;
}
/* Three authored key-target battles may end voluntarily once their existing
 * primary condition is met. Keep the original automatic deadline/elimination
 * result and all failure/closing-dialogue logic. The marker country field was
 * unused in both durable schemas; no new progress/save identity is needed. */
static int complete_context2922(Story137*s,R92P world,R92P b){
 int first=context137(s,b);
 if(first){if(s->stage!=27402)return 0;}
 else if(!later_context157(s,b)||(s->stage!=27933&&s->stage!=27963))return 0;
 if(s->world!=clean137(world))return 0;
 StoryEvent137*resolution=event137(s,first?13710:14801);
 if(resolution->param)return 0;
 int round=((int(*)(R92P,const char*))(b+0x1ddc9c))(s->kernel,"GameRound");
 if(round<0||round>get137(world,0x60))return 0;
 if(first&&(flag137(s,13704)||flag137(s,201)))return 0;
 R92P player=clean137(((R92P(*)(R92P,int))(b+0x1b7468))(s->countries,1));
 if(!player||((int(*)(R92P))(b+0x1fe440))(player))return 0;
 unsigned condition=get137(world,0x8c);
 if((condition&0xffff)!=5||(condition>>16)!=2)return 0;
 return ((int(*)(R92P,unsigned))(b+0x1b4a90))(world,condition)!=0;
}
int raven_complete_ready2922(R92P world,R92P b){Story137 s;return complete_context2922(&s,world,b);}
int raven_complete_request2922(R92P world,R92P b){
 Story137 s;if(!complete_context2922(&s,world,b))return 0;
 event137(&s,s.stage==27402?13700:14800)->country=1;return 1;
}
static int complete_pending2922(const Story137*s){
 if(s->stage!=27402&&s->stage!=27933&&s->stage!=27963)return 0;
 StoryEvent137*mark=event137(s,s->stage==27402?13700:14800);
 return mark&&mark->country==1&&raven_complete_ready2922(s->world,s->base);
}
static void later_prepare157(R92P manager,R92P b){
 Story137 s;if(!later_context157(&s,b)||s.manager!=clean137(manager)||get137(s.manager,0x40))return;
 int result=event137(&s,14801)->param;if(!result)return;
 int head=next137(&s,result==1?14900:14910);
 if(head){*(int *)(s.manager+0x40)=head;*(int *)(s.manager+0x44)=1;}
}
static int later_outcome157(R92P world,R92U condition,unsigned char *result,R92P b){
 Story137 s;if(!later_context157(&s,b)||s.world!=clean137(world))return -1;
 StoryEvent137 *resolution=event137(&s,14801);
 if(!resolution->param){
  int ready=((int (*)(R92P,R92U,unsigned char *))(b+0x1c6200))(world,condition,result);
  if(!ready&&complete_pending2922(&s)){ready=1;*result=1;}
  if(!ready)return 0;
  resolution->param=*result?1:2;
 }
 if(event137(&s,resolution->param==1?14901:14911)->done){*result=resolution->param==1;return 1;}
 if(!get137(s.manager,0x40))((int (*)(R92P))(b+0x1c5d5c))(s.manager);
 return 0;
}
static int pending137(const Story137 *s){
 StoryEvent137 *resolution=event137(s,13710);
 /* Finish already accepted story beats before the final result. */
 if(s->stage==27401){
  if(!raven_flow_enabled141(s->base)){
   if(flag137(s,13705)&&next137(s,28))return next137(s,28);
   if(flag137(s,13706)&&next137(s,30))return next137(s,30);
  }
  if((flag137(s,13721)||flag137(s,13722))&&next137(s,37))return next137(s,37);
 }else if(s->stage==27404){
  int head=flag137(s,13707)?6:flag137(s,13708)?7:0;
  if(head&&next137(s,head))return next137(s,head);
 }
 return resolution->param?next137(s,resolution->target):0;
}
static void observe_owner137(const Story137 *s,R92P area,R92P next){
 if(!area||!next||ptr137(area,0x1d0)!=s->map)return;
 int tile=get137(area,8),ours=friendly137(s,next);
 if(tile==event137(s,13701)->param&&!ours)flag_set137(s,13704);
 if(s->stage==27401&&tile==event137(s,13702)->param){
  if(!ours)flag_set137(s,13705);
  else if(flag137(s,13705))flag_set137(s,13706);
 }
 if(s->stage==27404&&tile==event137(s,13703)->param&&ours){
  flag_set137(s,13709);
  if(!flag137(s,13708)&&s->round<=4)flag_set137(s,13707);
 }
}
void raven_story_owner137(R92P area,R92P next,R92P base){
 Story137 s;if(!context137(&s,base))return;
 area=clean137(area);next=clean137(next);
 /* An intermediate null store during ordinary capture is not a defeat. */
 if(!area||!next||!ptr137(area,0x120)||ptr137(area,0x120)==next)return;
 observe_owner137(&s,area,next);
}
static void arrival137(const Story137 *s,R92P army,R92P area){
 if(s->stage!=27401||!army||!area||ptr137(area,0x1d0)!=s->map||get137(army,0x44)<=0||
    !friendly137(s,ptr137(army,0x28)))return;
 int tag=get137(army,0xc8);if(tag<221||tag>222||flag137(s,tag))return;
 if(!raven_orders_local138(army,tag,s->base))return;
 StoryEvent137 *mark=event137(s,tag);if(!mark||mark->kind!=6)return;
 R92P camp=tile137(s,event137(s,13701)->param);if(!camp)return;
 int arrived=area==camp;
 for(int i=0;i<6;i++)if(ptr137(camp,0x20+8*i)==area)arrived=1;
 if(arrived)flag_set137(s,13721+tag-221);
}
void raven_story_move137(R92P army,R92P next,R92P base){
 Story137 s;if(context137(&s,base))arrival137(&s,clean137(army),clean137(next));
}
static void observe137(const Story137 *s){
 int keys[]={13701,13702,13703};
 for(int i=0;i<3;i++){
  R92P area=tile137(s,event137(s,keys[i])->param);
  if(area)observe_owner137(s,area,ptr137(area,0x120));
 }
 if(s->stage==27401){
  R92P camp=tile137(s,event137(s,13701)->param);
  if(camp){arrival137(s,ptr137(camp,0x128),camp);
   for(int i=0;i<6;i++){R92P a=ptr137(camp,0x20+8*i);if(a)arrival137(s,ptr137(a,0x128),a);}}
 }
}
void raven_story_prepare137(R92P manager,R92P base){
 later_prepare157(manager,base);
 raven_flow_prepare141(manager,base);
 raven_extract_prepare140(manager,base);
 raven_routes_prepare139(manager,base);
 raven_orders_prepare138(manager,base);
 Story137 s;if(!context137(&s,base)||s.manager!=clean137(manager))return;
 observe137(&s);
 if(get137(manager,0x40))return; /* Never overwrite an upstream dialogue chain. */
 int head=pending137(&s);
 if(head){*(int *)(manager+0x40)=head;*(int *)(manager+0x44)=1;}
}
extern int raven_story_drain_stock137(R92P manager);
int raven_story_drain137(R92P manager,R92P base){
 later_prepare157(manager,base);
 raven_flow_prepare141(manager,base);
 raven_extract_prepare140(manager,base);
 raven_routes_prepare139(manager,base);
 Story137 s;
 if(!context137(&s,base)||s.manager!=clean137(manager))return raven_story_drain_stock137(manager);
 /* The close callback calls the consumer only once. After a silent tail,
  * continue to the next accepted beat in that same callback, otherwise it
  * can remain stranded until another unrelated event opens a dialogue. */
 for(int i=0;i<256;i++){
  raven_story_prepare137(manager,base);
  int before=get137(manager,0x40);
  int shown=raven_story_drain_stock137(manager);
  if(shown)return shown;
  raven_flow_prepare141(manager,base);
  int head=get137(manager,0x40);if(!head)head=pending137(&s);
  if(!head||(head==before&&get137(manager,0x40)==before))return 0;
 }
 return 0;
}
/* Runs once per country turn immediately before the stock event scan.
 * All three records are serialized by the stock event manager; older saves
 * simply do not have this optional order. */
static void field_order2925(R92P manager,R92P b){
 if(!manager||((Receipts92*)(b+JL_RECEIPTS92))->loading)return;
 Story137 s={0};s.manager=clean137(manager);
 R92P k=ptr137(s.manager,8),world=object137(k,"Battle",b);
 if(!world||ptr137(world,0x2a0)!=s.manager||(get137(world,0x1f4)!=1&&get137(world,0x1f4)!=2))return;
 int sid=get137(world,0x1f8);
 if(!((sid>=27401&&sid<=27424)||(sid>=27931&&sid<=27964)))return;
 StoryEvent137 *state=event137(&s,30102);
 if(!state||state->kind!=4||state->action!=4||state->round||state->param)return;
 StoryEvent137 *marker=event137(&s,30000),*goal=event137(&s,30100),*change=event137(&s,30101);
 if(!marker||marker->param!=292201||marker->target!=sid||!goal||!change)return;
 if(goal->kind!=4||change->kind!=4||goal->action!=4||change->action!=4||goal->round||change->round)return;
 int round=((int(*)(R92P,const char*))(b+0x1ddc9c))(k,"GameRound");
 if(round<goal->country)return;
 R92P countries=ptr137(world,0x290);
 R92P current=countries?clean137(((R92P(*)(R92P))(b+0x1b74dc))(countries)):0;
 if(!current||get137(current,0)==1)return;
 s.base=b;s.map=ptr137(world,0x288);R92P area=s.map?tile137(&s,goal->param):0;
 if(!area)return;
 R92P player=clean137(((R92P(*)(R92P,int))(b+0x1b7468))(countries,1));
 if(!player)return;
 StoryEvent137 *wave=event137(&s,change->param);
 if(!wave||wave->action!=13||wave->kind!=2)return;
 int ours=0,hostile=0,team=get137(player,0x20);
 for(int i=-1;i<6;i++){
  R92P tile=i<0?area:ptr137(area,0x20+8*i),army=ptr137(tile,0x128);
  if(!army||ptr137(army,0xd0)!=tile||get137(army,0x44)<=0)continue;
  R92P info=ptr137(army,8),owner=ptr137(army,0x28);
  if(!info||!owner)continue;
  int type=get137(info,0x60);
  if(type!=1&&type!=2&&type!=3&&type!=4&&type!=7)continue;
  if(owner==player){if(entities_native92(army,214,0,b)==1)ours++;}
  else if(get137(owner,0x20)!=team)hostile++;
 }
 int owned=ptr137(area,0x120)==player,eligible=goal->target==1?ours>=2:
    goal->target==2?owned&&ours>0&&!hostile:goal->target==3?ours>0:goal->target==4&&owned;
 int eta=change->target+change->country;
 int qualified=eligible&&round==goal->country&&!wave->done&&!wave->disabled&&wave->round==change->target&&eta>round;
 undo_irreversible178(b,20);
 if(qualified)wave->round=eta;
 state->param=qualified?1:2;
}
void raven_story_turn137(R92P manager,R92P base){
 field_order2925(manager,base);
 Story137 s;if(!context137(&s,base)||s.manager!=clean137(manager))return;
 observe137(&s);
 if(s.stage!=27404||flag137(&s,13708))return;
 R92P country=clean137(((R92P (*)(R92P))(base+0x1b74dc))(s.countries));
 if(!country||s.round<4||(s.round==4&&get137(country,0)!=3))return;
 /* Deadline is the original enemy-country slot, before its event scan.
  * Only these two existing waves move; no unit is created or duplicated. */
 flag_set137(&s,13708);
 if(flag137(&s,13707))for(int id=4;id<=5;id++){
  StoryEvent137 *e=event137(&s,id);if(e&&!e->done&&e->action==13&&e->round==(id==4?5:8))e->round+=2;
 }
}
static void link137(const Story137 *s,int from,int to){StoryEvent137 *e=event137(s,from);if(e)e->next=to;}
static int all_arrived137(const Story137 *s){
 return flag137(s,13721)&&flag137(s,13722)&&!flag137(s,221)&&!flag137(s,222);
}
static void resolve137(const Story137 *s,int win,int reason){
 raven_orders_terminal138(s->base);
 StoryEvent137 *r=event137(s,13710);int head=win?9000:9050;
 if(win&&s->stage==27401){
  int last=all_arrived137(s)?9003:9200;
  link137(s,9000,flag137(s,13705)?last:9001);link137(s,9002,last);
 }else if(win&&s->stage==27404)link137(s,9000,flag137(s,13707)?9001:9200);
 if(!win){
  if(s->stage==27401)head=reason==1?9050:9051;
  else if(s->stage==27402)head=flag137(s,201)?9051:9050;
  else if(s->stage==27403)head=9050;
  else if(s->stage==27404)head=reason==1?9050:9051;
  /* The Lympne retreat and the Thorney siege failure are two-line
   * conversations. The other pairs describe alternative causes. */
  if(s->stage!=27403&&(s->stage!=27401||head==9051))link137(s,head,9250);
 }
 event137(s,13711)->param=reason;r->target=head;r->param=win?1:2;
}
#include "victories2928.h"
int raven_story_outcome137(R92P world,R92U condition,unsigned char *result,R92P base){
 int extract=raven_extract_outcome140(world,result,base);if(extract>=0)return extract;
 int route=raven_routes_outcome139(world,result,base);if(route>=0)return route;
 int later=later_outcome157(world,condition,result,base);if(later>=0)return later;
 Story137 s;
 if(!context137(&s,base)||s.world!=clean137(world))
  return victory_ordinary2928(world,condition,result,base);
 observe137(&s);
 StoryEvent137 *resolution=event137(&s,13710);
 if(!resolution->param){
  int reason=flag137(&s,13704)?1:0;
  if(!reason&&s.stage==27402&&flag137(&s,201))reason=3;
  if(!reason&&s.stage==27404){int count=alive_cohort137(&s);if(count>=0&&count<2)reason=2;}
  int ready=reason?1:((int (*)(R92P,R92U,unsigned char *))(base+0x1c6200))(world,condition,result);
  if(!reason&&!ready&&complete_pending2922(&s)){ready=1;*result=1;}
  if(!ready)return 0;
  resolve137(&s,reason?0:*result,reason);
 }
 int sentinel=resolution->param==1?9200:9250;
 if(flag137(&s,sentinel)){
  *result=resolution->param==1;return 1;
 }
 /* Open through the stock event consumer. Its closing callback consumes a
  * no-dialogue tail before the result may publish, even for a single line. */
 if(!get137(s.manager,0x40))((int (*)(R92P))(base+0x1c5d5c))(s.manager);
 return 0;
}
