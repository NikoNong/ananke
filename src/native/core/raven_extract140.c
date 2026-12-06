/* Exit waits and surviving extractions are original, serialized event records.
 * Removal uses the stock detach/destructor pair, never damage, a kill event,
 * owner deletion, or a fictitious off-map position. */
#include "raven_extract140.h"
#include "entities92.h"
#include "turns92.h"
extern R92P ui_base50(void);
typedef struct {int id,next,kind,action,country,target,param;short chance,threshold;
 int round,dialogue;unsigned char done,disabled;short reserved;} Event140;
_Static_assert(sizeof(Event140)==44,"stock event size");
typedef struct {R92P b,k,w,map,manager,countries,player;
 R92P moved,to,changedArea,nextOwner,changedArmy,nextArmyOwner,healthArmy;
 int health,stage,round,limit,indexed;Event140 *record[292];} Context140;
typedef struct {R92P scene,k,w,form;int open,choice,busy;char text[2048];} Runtime140;
_Static_assert(sizeof(Runtime140)<0x2000,"extraction runtime size");
static Runtime140 *runtime140(R92P b){return (void *)(b+JL_EXTRACT140);}
static R92P clean140(R92P p){return p&0x00fffffffffffffful;}
static R92P raw140(R92P p,int off){return p?*(R92P *)(clean140(p)+off):0;}
static R92P ptr140(R92P p,int off){return clean140(raw140(p,off));}
static int val140(R92P p,int off){return *(int *)(p+off);}
static R92P object140(R92P k,const char *n,R92P b){return k?clean140(((R92P (*)(R92P,const char *))(b+0x1dd674))(k,n)):0;}
/* Per-call index only. Event vectors may be rebuilt by a save/load; no
 * object address is stored between ticks or persisted. Checking all 192
 * extraction slots previously rescanned the entire native event vector for
 * every slot, including on move, health, turn and outcome callbacks. */
static int index_events140(Context140 *c){
 R92P begin=ptr140(c->manager,0x28),end=ptr140(c->manager,0x30);
 if(!begin||end<begin||(end-begin)%8||end-begin>4096*8)return 0;
 for(unsigned i=0;i<292;i++)c->record[i]=0;
 for(R92P p=begin;p<end;p+=8){
  Event140 *e=(void*)ptr140(p,0);if(!e||e->id<14000||e->id>14291)continue;
  unsigned key=(unsigned)(e->id-14000);if(c->record[key])return 0;
  c->record[key]=e;
 }
 c->indexed=1;return 1;
}
static Event140 *event140(const Context140 *c,int id){
 if(c->indexed&&id>=14000&&id<=14291)return c->record[id-14000];
 R92P p=ptr140(c->manager,0x28),end=ptr140(c->manager,0x30);
 if(!p||end<p||(end-p)%8||end-p>4096*8)return 0;
 for(;p<end;p+=8){Event140 *e=(void *)ptr140(p,0);if(e&&e->id==id)return e;}return 0;
}
/* Campaign entry uses World mode1. Also retain old mode2 Raven saves;
 * every caller below still requires its authored stage and complete schema. */
static int context140(Context140 *c,R92P b){
 if(((Receipts92 *)(b+JL_RECEIPTS92))->loading||runtime140(b)->busy)return 0;
 R92P k=ptr140(b+0x94edc0,0),w=object140(k,"Battle",b);
 if(!w||(val140(w,0x1f4)!=1&&val140(w,0x1f4)!=2))return 0;int sid=val140(w,0x1f8);if(sid!=27424&&sid!=27931)return 0;
 volatile unsigned char *zero=(void *)c;for(unsigned i=0;i<__builtin_offsetof(Context140,record);i++)zero[i]=0;
 c->b=b;c->k=k;c->w=w;c->stage=sid;c->map=ptr140(w,0x288);c->manager=ptr140(w,0x2a0);c->countries=ptr140(w,0x290);
 if(!c->map||!c->manager||!c->countries||ptr140(c->manager,8)!=k||!index_events140(c))return 0;
 Event140 *mark=event140(c,14000);if(!mark||mark->param!=140001||mark->target!=sid)return 0;
 const int ids[]={14000,14001,14002,14003,14010,14011,14012,14013,14014,14015};
 for(unsigned i=0;i<sizeof(ids)/sizeof(*ids);i++){
  Event140 *e=event140(c,ids[i]);if(!e||e->kind!=4||e->action!=4||e->round||e->next||e->dialogue)return 0;
 }
 for(int i=14020;i<=14031;i++)if(!event140(c,i))return 0;
 for(int i=14100;i<14292;i++){Event140 *e=event140(c,i);if(!e||e->kind!=4||e->action!=4||e->round||e->next||e->dialogue)return 0;}
 c->player=clean140(((R92P (*)(R92P,int))(b+0x1b7468))(c->countries,1));if(!c->player)return 0;
 c->round=((int (*)(R92P,const char *))(b+0x1ddc9c))(k,"GameRound");c->limit=val140(w,0x60);
 return c->round>=0&&c->limit==(sid==27424?15:13);
}
static R92P tile140(const Context140 *c,int id){return id<0?0:clean140(((R92P (*)(R92P,int))(c->b+0x1b9948))(c->map,id));}
static R92P site140(const Context140 *c,int id){return tile140(c,event140(c,id)->param);}
static int friendly140(const Context140 *c,R92P who){return who&&val140(who,0x20)!=4&&val140(who,0x20)==val140(c->player,0x20);}
static R92P owner140(const Context140 *c,R92P a){return a==c->changedArea?c->nextOwner:ptr140(a,0x120);}
static R92P country140(const Context140 *c,R92P a){return a==c->changedArmy?c->nextArmyOwner:ptr140(a,0x28);}
static int hp140(const Context140 *c,R92P a){return a?(a==c->healthArmy?c->health:val140(a,0x44)):0;}
static R92P occupant140(const Context140 *c,R92P a){
 if(!a)return 0;if(c->moved&&a==c->to)return c->moved;R92P u=ptr140(a,0x128);return u==c->moved?0:u;
}
static int near140(R92P a,R92P home){
 if(!a||!home)return 0;if(a==home)return 1;for(int i=0;i<6;i++)if(ptr140(home,0x20+i*8)==a)return 1;return 0;
}
static int contact140(const Context140 *c,R92P area){
 for(int i=-1;i<6;i++){R92P a=i<0?area:ptr140(area,0x20+8*i),u=occupant140(c,a);
  if(hp140(c,u)>0&&!friendly140(c,country140(c,u)))return 1;}return 0;
}
static int combatant140(const Context140 *c,R92P a){
 if(!a||hp140(c,a)<=0||country140(c,a)!=c->player||entities_native92(a,214,0,c->b)!=1)return 0;
 R92P info=ptr140(a,8);if(!info)return 0;int t=val140(info,0x60);
 return c->stage==27424?t==4:(t==1||t==2||t==3||t==7);
}
static R92P find140(const Context140 *c,int uid){
 int size=val140(c->map,0x178)*val140(c->map,0x17c);R92P found=0;if(uid<=0||size<1||size>4096)return 0;
 for(int i=0;i<size;i++){R92P area=tile140(c,i),a=ptr140(area,0x128);
  if(a&&ptr140(a,0xd0)==area&&(int)entities_native92(a,210,0,c->b)==uid){if(found)return 0;found=a;}}
 return found;
}
static int safe140(const Context140 *c,R92P a,R92P area){
 R92P exit=site140(c,14001);
 if(!combatant140(c,a)||!area||ptr140(a,0xd0)!=area||ptr140(area,0x128)!=a||
  ptr140(area,0x1d0)!=c->map||!*(unsigned char *)(area+0x14)||!near140(area,exit)||
  !friendly140(c,owner140(c,exit))||!friendly140(c,owner140(c,area))||contact140(c,area))return 0;
 return (*(unsigned char *)(area+0x6c)==1)==(c->stage==27424);
}
static int count140(const Context140 *c,int state){int n=0;for(int i=0;i<64;i++)if(event140(c,14100+3*i)->param==state)n++;return n;}
static void invalidate140(const Context140 *c){
 if(event140(c,14012)->param)return;
 for(int i=0;i<64;i++){
  Event140 *s=event140(c,14100+3*i),*wait=event140(c,14101+3*i);if(s->param!=1)continue;
  R92P a=find140(c,s->target),area=tile140(c,wait->param);
  if(!safe140(c,a,area)||(a==c->moved&&c->to!=area)){s->param=0;wait->country=0;}
 }
}
void raven_extract_owner140(R92P area,R92P next,R92P b){
 Context140 c;if(!next||!context140(&c,b))return;area=clean140(area);next=clean140(next);
 if(!area||ptr140(area,0x1d0)!=c.map||ptr140(area,0x120)==next)return;c.changedArea=area;c.nextOwner=next;invalidate140(&c);
}
void raven_extract_move140(R92P a,R92P next,R92P b){
 Context140 c;if(!context140(&c,b))return;a=clean140(a);next=clean140(next);
 if(!a||!next||ptr140(next,0x1d0)!=c.map||ptr140(a,0xd0)==next)return;c.moved=a;c.to=next;invalidate140(&c);
}
void raven_extract_army_owner140(R92P a,R92P next,R92P b){
 Context140 c;if(!a||!next||!context140(&c,b))return;c.changedArmy=clean140(a);c.nextArmyOwner=clean140(next);invalidate140(&c);
}
void raven_extract_health140(R92P a,int next,R92P b){
 Context140 c;if(!a||!context140(&c,b))return;c.healthArmy=clean140(a);c.health=next;invalidate140(&c);
}
int raven_extract_idle140(R92P b){return !runtime140(b)->busy;}
static void extract140(const Context140 *c,int slot,R92P a){
 Event140 *state=event140(c,14100+3*slot),*wait=event140(c,14101+3*slot),*data=event140(c,14102+3*slot);
 R92P area=tile140(c,wait->param);if(!safe140(c,a,area))return;
 /* The owner links retain Android's allocation tag. Stock detach,
  * destructor and operator delete must receive that exact pointer. */
 R92P armyObject=raw140(area,0x128),areaObject=raw140(a,0xd0);
 if(clean140(armyObject)!=a||clean140(areaObject)!=area)return;
 Runtime140 *r=runtime140(c->b);r->busy=1;
 /* Publish exactly once before native callbacks. Saving, loading and new
  * actions are blocked until removal and cleanup finish. HP stays positive. */
 state->param=2;data->param=val140(a,0x44);data->target=val140(ptr140(a,8),0x60);data->country=c->round;
 ((void (*)(R92P))(c->b+0x1f1108))(areaObject);
 if(ptr140(area,0x128)==a){state->param=0;event140(c,14015)->param=2;r->busy=0;return;}
 ((void (*)(R92P))(c->b+0x1f4a94))(armyObject);
 *(R92P *)(a+0xd0)=0;
 ((void (*)(R92P))(c->b+0x159f50))(armyObject);
 r->busy=0;
 /* Redraw the selected area after removal; there is no damage/kill call. */
 R92P scene=((R92P (*)(R92P,const char *))(c->b+0x1df63c))(c->k,"SceneBattle");
 if(scene)((void (*)(R92P))(c->b+0x1e9af0))(scene);
}
void raven_extract_begin140(R92P country,R92P b){
 Context140 c;if(!context140(&c,b)||clean140(country)!=c.player||event140(&c,14012)->param||turns_native92(c.player,182,0,b)!=2)return;
 int seq=turns_native92(c.player,181,0,b);Event140 *last=event140(&c,14014);if(seq<=0||last->param==seq)return;last->param=seq;
 invalidate140(&c);
 /* Also runs at limit+1, before the final outcome, but never arms a wait. */
 for(int i=0;i<64;i++){
  Event140 *state=event140(&c,14100+3*i),*wait=event140(&c,14101+3*i);
  if(state->param!=1)continue;
  if(wait->target+1==seq&&wait->country==wait->target)extract140(&c,i,find140(&c,state->target));
  else if(seq>wait->target)state->param=0;
 }
}
static int rearguard140(const Context140 *c){
 R92P rear=site140(c,14002);if(!rear||!friendly140(c,owner140(c,rear)))return 0;
 for(int i=-1;i<6;i++){
  R92P area=i<0?rear:ptr140(rear,0x20+8*i),a=ptr140(area,0x128);
  if(combatant140(c,a)&&ptr140(a,0xd0)==area&&friendly140(c,owner140(c,area))&&!contact140(c,area))return 1;
 }return 0;
}
void raven_extract_end140(R92P country,R92P b){
 Context140 c;if(!context140(&c,b)||event140(&c,14012)->param)return;
 invalidate140(&c);country=clean140(country);int seq=turns_native92(c.player,181,0,b);if(seq<=0)return;
 if(country!=c.player){
  if(friendly140(&c,country)||!country||val140(country,0)!=3)return;
  for(int i=0;i<64;i++){Event140 *s=event140(&c,14100+3*i),*w=event140(&c,14101+3*i);if(s->param==1&&w->target==seq)w->country=seq;}
  if(c.stage==27424&&c.round==event140(&c,14003)->param&&rearguard140(&c))event140(&c,14011)->param=1;
  return;
 }
 if(turns_native92(c.player,182,0,b)!=3||!event140(&c,14010)->param||c.round>c.limit)return;
 Event140 *end=event140(&c,14014);if(end->target==seq)return;end->target=seq;
 R92P exit=site140(&c,14001);
 for(int j=-1;j<6;j++){
  R92P area=j<0?exit:ptr140(exit,0x20+8*j),a=ptr140(area,0x128);if(!safe140(&c,a,area))continue;
  int uid=entities_native92(a,210,0,b),slot=-1,free=-1;if(uid<=0)continue;
  for(int i=0;i<64;i++){Event140 *s=event140(&c,14100+3*i);if(s->target==uid){slot=i;break;}if(!s->param&&free<0)free=i;}
  if(slot<0)slot=free;if(slot<0){event140(&c,14015)->param=1;continue;}
  Event140 *state=event140(&c,14100+3*slot),*wait=event140(&c,14101+3*slot);
  if(state->param)continue;state->target=uid;state->country=1;state->param=1;
  wait->param=val140(area,8);wait->target=seq;wait->country=0;
 }
}
void raven_extract_prepare140(R92P manager,R92P b){
 Context140 c;if(!context140(&c,b)||clean140(manager)!=c.manager||val140(c.manager,0x40))return;
 int result=event140(&c,14012)->param;if(result<1||result>6)return;
 int head=14020+(result-1)*2;if(event140(&c,head)->done)head++;
 if(!event140(&c,head)->done){*(int *)(c.manager+0x40)=head;*(int *)(c.manager+0x44)=1;}
}
static int live140(const Context140 *c){
 int n=val140(c->map,0x178)*val140(c->map,0x17c);if(n<1||n>4096)return 0;
 for(int i=0;i<n;i++){R92P area=tile140(c,i),a=ptr140(area,0x128);if(combatant140(c,a)&&ptr140(a,0xd0)==area)return 1;}return 0;
}
int raven_extract_outcome140(R92P world,unsigned char *out,R92P b){
 Context140 c;if(!context140(&c,b)||clean140(world)!=c.w)return -1;
 invalidate140(&c);Event140 *result=event140(&c,14012);
 /* The stock world may ask for its deadline result before scheduling the
  * next player begin. Settle waits that actually survived the final enemy
  * end here too, without creating a turn or admitting new orders. */
 if(!result->param&&c.round>c.limit){
  int seq=turns_native92(c.player,181,0,b);
  for(int i=0;i<64;i++){
   Event140 *state=event140(&c,14100+3*i),*wait=event140(&c,14101+3*i);
   if(state->param==1&&wait->target==seq&&wait->country==seq)extract140(&c,i,find140(&c,state->target));
  }
 }
 int n=count140(&c,2);
 /* The third extraction must remain attainable after the second one.
  * Publish the first qualifying arrival separately: waiting for another
  * company must not erase a speed star already earned by two survivors. */
 if(c.stage==27931&&n>=2&&!event140(&c,14013)->target)
  event140(&c,14013)->target=c.round;
 if(!result->param){
  if(c.stage==27424){
   if(((int (*)(R92P,R92U))(b+0x1b4a90))(world,5|(2u<<16)))result->param=1;
   else if(c.round>c.limit)result->param=n>=2&&event140(&c,14011)->param?(n>=3?2:3):4;
   else if(!live140(&c)&&n<2)result->param=4;
  }else{
   if(n>=3||(n>=2&&(event140(&c,14015)->target||c.round>c.limit||!live140(&c))))result->param=5;
   else if(c.round>c.limit||!live140(&c))result->param=6;
  }
  if(!result->param)return 0;
  result->target=c.round;event140(&c,14013)->param=n;
 }
 int tail=14021+(result->param-1)*2;
 if(event140(&c,tail)->done){*out=result->param!=4&&result->param!=6;return 1;}
 raven_extract_prepare140(c.manager,b);
 if(val140(c.manager,0x40))((int (*)(R92P))(b+0x1c5d5c))(c.manager);
 return 0;
}
/* North Devon originally used the cumulative engine kill counter (38).
 * The named enemy camp is saved in the existing map/site event metadata.
 * Use its real owner at settlement, including a restored mid-battle save. */
static int landing_camp2925(R92P world,R92U condition,R92P b){
 if(!world||(condition!=144 && condition!=(38u|(1u<<16))))return -1;
 if(val140(world,0x1f8)!=27932||(val140(world,0x1f4)!=1&&val140(world,0x1f4)!=2))return -1;
 Context140 c;c.indexed=0;c.b=b;c.w=world;c.manager=ptr140(world,0x2a0);c.map=ptr140(world,0x288);
 if(!c.manager||!c.map)return condition==144?0:-1;
 Event140 *mark=event140(&c,30000);
 if(!mark||mark->param!=292201||mark->target!=27932)return condition==144?0:-1;
 for(int n=30001;n<30030;n++){
  Event140 *e=event140(&c,n);if(!e)break;
  if(e->target!=14132)continue;
  R92P tile=tile140(&c,e->param),owner=ptr140(tile,0x120);
  if(owner&&val140(owner,0)==1)return 1;
  break;
 }
 /* Old saves can still earn the old engine credit if already accrued. */
 return condition==144?0:-1;
}
int raven_extract_condition140(R92P world,R92U condition,R92P b){
 int camp=landing_camp2925(world,condition,b);if(camp>=0)return camp;
 int type=condition&0xffff;if(type<140||type>143)return -1;
 Context140 c;if(!context140(&c,b)||clean140(world)!=c.w)return -1;
 Event140 *r=event140(&c,14012);int outcome=r->param;
 if(outcome<1||outcome>6||outcome==4||outcome==6||!event140(&c,14021+(outcome-1)*2)->done)return 0;
 if(type==140)return c.stage==27424;
 if(type==141)return c.stage==27931&&count140(&c,2)>=2;
 if(type==142)return count140(&c,2)>=3;
 /* Extraction at player start 7 follows enemy round 6. */
 int qualified=event140(&c,14013)->target;
 return c.stage==27931&&(qualified?qualified:r->target)<=7;
}
static R92P child140(R92P f,const char *id,R92P b){return f?((R92P (*)(R92P,const char *))(b+0x2e51c4))(f,id):0;}
static void text140(R92P f,const char *id,const char *s,R92P b){R92P n=child140(f,id,b);if(n)((void (*)(R92P,const char *))(b+0x2eb5b4))(n,s);}
static void show140(R92P f,const char *id,int on,R92P b){R92P n=child140(f,id,b);if(n)((void (*)(R92P,int))(b+0x2e5740))(n,on);}
static void append140(char *to,const char *from){unsigned n=0;while(to[n]&&n<2047)n++;while(*from&&n<2047)to[n++]=*from++;to[n]=0;}
static void number140(char *to,int v){char n[16],s[16];unsigned count=0,i=0;if(v<0)v=0;do{n[count++]='0'+v%10;v/=10;}while(v&&count<15);while(count)s[i++]=n[--count];s[i]=0;append140(to,s);}
static void render140(const Context140 *c,Runtime140 *r){
 r->text[0]=0;append140(r->text,"第 ");number140(r->text,c->round);append140(r->text," / ");number140(r->text,c->limit);
 append140(r->text," 轮　接应：");append140(r->text,event140(c,14010)->param?"已启用":"已暂停");
 append140(r->text,"\n等待撤离 ");number140(r->text,count140(c,1));append140(r->text,"　已安全撤出 ");number140(r->text,count140(c,2));
 if(c->stage==27424)append140(r->text,event140(c,14011)->param?"\n第13轮后卫：已完成掩护":"\n第13轮后卫：尚未完成掩护");
 else append140(r->text,"\n撤出两支后可点“完成撤离”过关，也可继续接应第三支。");
 text140(r->form,"lbl_orders_summary138",r->text,c->b);
 text140(r->form,"lbl_orders_description138",c->stage==27424?
  "击破两艘关键敌舰可直接获胜。撤离须在西撤水口及邻接水格等待一轮；第13轮敌方结束时保有锚地，并有正规舰船在其邻格掩护。第15轮后结算：三舰保全主力，两舰重损后撤。":
  "将己方正规陆军移到“撤离区·埃克斯渡船”或相邻陆格，再结束回合。守过敌军完整行动，下次己方开始时自动离场；离开、失守或接敌会取消等待。撤出两支即可主动结束；三支、无人可救或期限结束时自动结算。两支在第6轮末前完成接应即可保留速度星。",c->b);
 text140(r->form,"lbl_orders_status138",event140(c,14015)->param?
  "撤离记录已满或移出未完成；未完成的部队不会计数。":r->choice==2?
  "确认完成后按已撤出的部队结算；尚在地图上的部队不会冒充撤离人数。也可以关闭窗口继续救援第三支。":r->choice?
  "确认启用后，从本次己方结束开始接应。途中离开、失守或敌军接触会取消等待；撤离不计阵亡。":
  "确认暂停会取消仍在等待的接应。已撤出的部队不会返回，也不会重复计数。",c->b);
}
static int ui140(Context140 *c,R92P scene,R92P k,R92P b){scene=clean140(scene);k=clean140(k);Runtime140 *r=runtime140(b);return r->open&&r->scene==scene&&r->k==k&&ptr140(scene,0x60)==clean140(r->form)&&context140(c,b)&&c->w==r->w;}
static void choose140(R92P k,R92P s,int choice){R92P b=ui_base50();Context140 c;if(!ui140(&c,s,k,b))return;Runtime140 *r=runtime140(b);r->choice=choice;render140(&c,r);}
static void enable_ui140(R92P k,R92P e,R92P s){(void)e;choose140(k,s,1);}
static void pause_ui140(R92P k,R92P e,R92P s){(void)e;choose140(k,s,0);}
static void finish_ui140(R92P k,R92P e,R92P s){(void)e;choose140(k,s,2);}
static void confirm_ui140(R92P k,R92P e,R92P s){
 (void)e;R92P b=ui_base50();Context140 c;if(!ui140(&c,s,k,b))return;Runtime140 *r=runtime140(b);
 if(!event140(&c,14012)->param&&c.round<=c.limit&&turns_native92(c.player,182,0,b)==2){
  if(r->choice==2){
   if(c.stage==27931&&count140(&c,2)>=2){event140(&c,14015)->target=1;r->open=0;show140(r->form,"gbox_orders138",0,b);return;}
  }else{
   event140(&c,14010)->param=r->choice;
   if(!r->choice)for(int i=0;i<64;i++){Event140 *e=event140(&c,14100+i*3);if(e->param==1)e->param=0;}
  }
 }
 render140(&c,r);
}
int raven_extract_back140(R92P scene,R92P k,R92P b){scene=clean140(scene);k=clean140(k);Runtime140 *r=runtime140(b);if(!r->open||r->scene!=scene||r->k!=k||ptr140(scene,0x60)!=clean140(r->form))return 0;r->open=0;show140(r->form,"gbox_orders138",0,b);return 1;}
static void close_ui140(R92P k,R92P e,R92P s){(void)e;raven_extract_back140(s,k,ui_base50());}
int raven_extract_open140(R92P scene,R92P k,R92P b){k=clean140(k);
 Context140 c;if(!context140(&c,b)||c.k!=k)return 0;R92P form=raw140(scene,0x60);
 if(!scene||ptr140(scene,8)!=k||!child140(form,"gbox_orders138",b))return 1;
 Runtime140 *r=runtime140(b);r->scene=clean140(scene);r->k=k;r->w=c.w;r->form=form;r->open=1;r->choice=event140(&c,14010)->param;
 void (*bind)(R92P,int,const char *,void *)=(void *)(b+0x1e5ba0);
 bind(scene,0,"btn_orders_reserve138",enable_ui140);bind(scene,0,"btn_orders_withdraw138",pause_ui140);bind(scene,0,"btn_orders_confirm138",confirm_ui140);
 bind(scene,0,"btn_orders_abort138",finish_ui140);
 bind(scene,0,"btn_orders_close138",close_ui140);bind(scene,0,"btn_orders_mask138",close_ui140);
 text140(form,"lbl_orders_title138",c.stage==27424?"索伦特海战 · 撤离接应":"埃克塞特突围 · 撤离接应",b);
 text140(form,"lbl_orders_reserve138","启用接应",b);text140(form,"lbl_orders_withdraw138","暂停接应",b);text140(form,"lbl_orders_confirm138","确认选择",b);
 text140(form,"lbl_orders_abort138","完成撤离",b);
 show140(form,"btn_orders_withdraw138",1,b);show140(form,"btn_orders_abort138",c.stage==27931&&count140(&c,2)>=2&&!event140(&c,14012)->param,b);show140(form,"btn_orders_confirm138",!event140(&c,14012)->param&&c.round<=c.limit,b);
 render140(&c,r);show140(form,"gbox_orders138",1,b);return 1;
}
