/* Star recovery reads the saved stage records. Claim still runs the complete
 * original achievement transaction; previously claimed rows are untouched. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "receipts92.h"
#include "stage_tree165.h"
#include "reward_stars157.h"
static R92P p148(R92P p,int off){return p?(*(R92P *)(p+off)&0x00fffffffffffffful):0;}
static int i148(R92P p,int off){return *(int *)(p+off);}
static R92P reward148(R92P m,int id){
 R92P end=m+0x40,n=p148(m,0x40);
 for(int count=0;n&&n!=end&&count<4096;count++){
  int k=i148(n,0x20);if(k==id)return p148(n,0x28);
  n=p148(n,id<k?0:8);
 }return 0;
}
extern void ember_reward_retry142(R92P game, R92P base);
void raven_stars_sync148(R92P game,R92P b){
 if(!game)return;
 ember_reward_retry142(game, b);
 R92P (*find)(R92P,const char *)=(void *)(b+0x1dd674);
 R92P stage=find(game,"Stage"),a=find(game,"Achievement");
 stage&=0x00fffffffffffffful;a&=0x00fffffffffffffful;
 if(!stage||!a)return;stage-=8;a-=8;
 R92P end=stage+0x38,node=p148(stage,0x30);unsigned seen=0;int stars[4]={0,0,0,0};
 for(unsigned count=0;node&&node!=end&&count<4096;count++){
  R92P row=p148(node,0x28);if(!row)return;
  int id=i148(row,0),grade=i148(row,4),index=-1;
  int group=3;
  if(id>=27401&&id<=27404){index=id-27401;group=0;}
  else if(id>=27411&&id<=27414){index=4+id-27411;group=1;}
  else if(id>=27421&&id<=27424){index=8+id-27421;group=2;}
  else if(id>=27931&&id<=27934)index=12+id-27931;
  else if(id>=27951&&id<=27954)index=16+id-27951;
  else if(id>=27961&&id<=27964)index=20+id-27961;
  if(index>=0){
   if(grade<0||grade>3||(seen&(1u<<index)))return;
   seen|=1u<<index;stars[group]+=grade;
  }
  node=stage_next165(node,end);
 }
 if(node!=end)return;
 int visible=1;
 for(unsigned n=0;n<sizeof(star_rows157)/sizeof(*star_rows157);n++){
  int id=star_rows157[n].id,kind=star_rows157[n].kind,need=star_rows157[n].threshold;
  if(star_rows157[n].first)visible=1;
  R92P row=reward148(a,id),cfg=p148(row,0);
  if(!row||!cfg||i148(row,8)!=id||i148(cfg,0)!=id||i148(cfg,0xc)!=kind||i148(cfg,0x14)!=kind||i148(cfg,0x18)!=need){visible=0;continue;}
  if(i148(row,0xc)==-1){visible=1;continue;}
  int total=stars[kind==40?3:kind-32];
  *(R92P *)(row+0x10)=(R92P)total;
  *(int *)(row+0xc)=total>=need?1:0;
  *(unsigned char *)(row+0x1c)=(unsigned char)visible;
  visible=0;
 }
}
static R92P widget148(R92P form,const char *id,R92P b){return form?((R92P (*)(R92P,const char *))(b+0x2e51c4))(form,id):0;}
extern const char *string92(R92P);
extern const char *crownless_text92(const char*,R92P);
extern unsigned append92(char*,unsigned,unsigned,const char*);
extern unsigned number92(char*,unsigned,unsigned,unsigned);
static void text166(R92P parent,const char*id,const char*text,R92P b){
 R92P w=widget148(parent,id,b);if(w)((void(*)(R92P,const char*))(b+0x2eb5b4))(w,text);
}
static unsigned number166(R92P p){
 unsigned *w=(void*)p,seed=w[4],v=w[seed&3]^(seed+0x24d4e5u),h=0;
 for(unsigned i=0;i<4;i++)h=h*131+((v>>(i*8))&255);
 return (h^(unsigned)p)==w[5]?v:0;
}
/* These are the actual Item/Princess vectors populated by 18a318/18d9e0.
 * Bounded read-only lookup: no copies, ownership changes or side rewards. */
static R92P config166(R92P manager,unsigned off,unsigned id){
 if(!manager||!id)return 0;
 R92P first=p148(manager,off),last=p148(manager,off+8),cap=p148(manager,off+16);
 if(!first||((first|last|cap)&7)||last<first||cap<last||last-first>4096*8)return 0;
 for(R92P at=first;at<last;at+=8){R92P row=p148(at,0);if(row&&*(unsigned*)row==id)return row;}
 return 0;
}
static void resource166(R92P custom,const char*id,unsigned value,R92P b){
 R92P cell=widget148(custom,id,b);if(!cell)return;
 ((void(*)(R92P,int))(b+0x2e5740))(cell,value>0);
 char text[24];number92(text,0,sizeof(text),value);text166(cell,"count",text,b);
}
static int prize166(R92P custom,unsigned slot,unsigned kind,unsigned id,unsigned count,R92P manager,int en,R92P b){
 if(slot>=2||!id||!count)return 0;
 R92P cfg=kind==1?((R92P(*)(R92P,unsigned))(b+0x19ac50))(manager,id):
          kind==2?((R92P(*)(R92P,unsigned))(b+0x19c590))(manager,id):
          config166(manager,kind==3?0x1da8:0x17e0,id);
 cfg&=0x00fffffffffffffful;if(!cfg||*(unsigned*)cfg!=id)return 0;
 R92P cell=widget148(custom,slot?"stage166_prize1":"stage166_prize0",b);
 R92P icon=widget148(cell,"icon",b);if(!cell||!icon)return 0;
 char path[192],value[80];unsigned n=0;int face=0;
 if(kind==2){
  n=append92(path,0,sizeof(path),"image/smallheads/");
  n=append92(path,n,sizeof(path),string92(cfg+0x38));append92(path,n,sizeof(path),".png");
  ((void(*)(R92P,const char*))(b+0x2ea57c))(icon,path);
  /* The author's smallheads adapter uses the complete dynamic portrait.
   * In these four 64px reward cells use the same inspected face regions as
   * map_heads157, via the existing texture source and sub-image renderer. */
  static const unsigned crops[4][3]={{192,28,240},{165,26,244},{158,24,258},{171,25,244}};
  R92P t=p148(icon,0x1b8);const char *photo=string92(cfg+0x38);
  char expected[32];unsigned e=append92(expected,0,sizeof(expected),"ew7dyn_");number92(expected,e,sizeof(expected),id);
  unsigned equal=1,i=0;while(photo&&expected[i]&&photo[i]==expected[i])i++;
  if(!photo||photo[i]!=expected[i])equal=0;
  if(t&&equal&&id>=32760&&id<=32763){
   unsigned tw=*(unsigned*)(t+0x18),th=*(unsigned*)(t+0x1c);const unsigned*c=crops[id-32760];
   if(tw&&th&&tw<=4096&&th<=4096){
    float crop[6]={c[0]*(float)tw/560.f,c[1]*(float)th/560.f,c[2]*(float)tw/560.f,c[2]*(float)th/560.f,0,0};
    n=append92(path,0,sizeof(path),"image/generalphoto/");n=append92(path,n,sizeof(path),photo);append92(path,n,sizeof(path),".png");
    face=((int(*)(R92P,const char*,float*,int))(b+0x2ea7b8))(icon,path,crop,0);
   }
  }
 }else if(kind==3){
  unsigned photo=*(unsigned*)(cfg+0x50);if(!photo)photo=*(unsigned*)(cfg+0x20);
  n=append92(path,0,sizeof(path),"image/princess/Princess_");
  n=number92(path,n,sizeof(path),photo);append92(path,n,sizeof(path),".png");
  ((void(*)(R92P,const char*))(b+0x2ea57c))(icon,path);
 }else{
  n=append92(path,0,sizeof(path),"Equipment_");n=number92(path,n,sizeof(path),id);append92(path,n,sizeof(path),".png");
  ((void(*)(R92P,const char*))(b+0x2ea954))(icon,path);
 }
 /* Raw portrait textures may be rectangular. Preserve their aspect inside
  * the same 64-square prize slot instead of stretching their faces. */
 float iw=64.f,ih=64.f;R92P texture=p148(icon,0x1b8);
 if(texture&&!face){unsigned tw=*(unsigned*)(texture+0x18),th=*(unsigned*)(texture+0x1c);
  if(tw&&th&&tw<=16384&&th<=16384){if(tw>th)ih=64.f*(float)th/(float)tw;else iw=64.f*(float)tw/(float)th;}}
 float margins[4]={(64.f-iw)/2.f,6.f+(64.f-ih)/2.f,0,0};
 ((void(*)(R92P,const float*))(b+0x2e4e64))(icon,margins);
 ((void(*)(R92P,float,float))(b+0x2e5ce8))(icon,iw,ih);
 const char*name=string92(cfg+8);if(kind==2)name=crownless_text92(name,b);
 text166(cell,"name",name?name:"",b);
 n=append92(value,0,sizeof(value),kind==1||kind==2?(en?"First clear ":"首通 "):
                          kind==3?(en?"Advisor ":"顾问 "):(en?"Item ":"物品 "));
 n=append92(value,n,sizeof(value),"×");number92(value,n,sizeof(value),count);
 text166(cell,"count",value,b);((void(*)(R92P,int))(b+0x2e5740))(cell,1);return 1;
}
/* A locked chapter may preview a record without making it the scene's battle
 * selection. The renderer never writes saved progress or claim state. Keep
 * engine object pointers intact; mask only our local memory dereferences. */
static R92P raw173(R92P p,int off){return p?*(R92P*)((p&0x00fffffffffffffful)+off):0;}
static void stage_preview173(R92P scene,R92P record,int locked,R92P b){
 R92P form=raw173(scene,0x60);record&=0x00fffffffffffffful;if(!form)return;
 R92P custom=widget148(form,"stage_reward148",b),old=widget148(form,"group_reward",b);
 if(!custom||!old)return;
 int id=record?i148(record,0):0;
 int authored=(id>=27401&&id<=27404)||(id>=27411&&id<=27414)||(id>=27421&&id<=27424)||
              (id>=27931&&id<=27934)||(id>=27951&&id<=27954)||(id>=27961&&id<=27964);
 void (*show)(R92P,int)=(void *)(b+0x2e5740);
 show(custom,authored);show(old,!authored);if(!authored)return;
 for(unsigned i=0;i<2;i++){
  R92P cell=widget148(custom,i?"stage166_prize1":"stage166_prize0",b),icon=widget148(cell,"icon",b);
  if(cell)show(cell,0);
  /* CImage's raw-texture setter dereferences its filename. The sprite setter
   * owns the null/clear branch and releases either prior binding safely. */
  if(icon)((void(*)(R92P,const char*))(b+0x2ea954))(icon,0);
 }
 R92P game=raw173(scene,8),manager=raw173(game,0x168);
 R92P cfg=manager?((R92P(*)(R92P,unsigned))(b+0x196618))(manager,(unsigned)id):0;
 cfg&=0x00fffffffffffffful;
 if(!cfg||i148(cfg,0)!=id){show(custom,0);show(old,!locked);return;}
 int grade=i148(record,4),en=*(unsigned char *)(b+JL_PLATE_LANG110)==2;
 const char *status=locked?(en?"Locked · complete the preceding stages":"尚未解锁 · 完成前置关卡后开启"):
   grade>=3?(en?"Three stars earned":"已获得三星"):
   grade>0?(en?"Cleared; improve your star rating":"已通关，可继续挑战更高星级"):
   (en?"Complete the stage to earn rewards":"尚未通关，完成关卡可获得奖励");
 text166(custom,"stage_reward148_status",status,b);
 text166(custom,"stage166_total",en?"Total rewards at three stars":"本关三星累计奖励",b);
 resource166(custom,"stage166_gold",number166(cfg+0x6c),b);
 resource166(custom,"stage166_medals",number166(cfg+0x84),b);
 resource166(custom,"stage166_xp",number166(cfg+0xfc),b);
 unsigned slot=0;
 R92P first=p148(cfg,0x1b0),last=p148(cfg,0x1b8),cap=p148(cfg,0x1c0);
 if(first&&!(first&3)&&last>=first&&cap>=last&&(last-first)%12==0&&last-first<=32*12){
  for(R92P p=first;p<last&&slot<2;p+=12)
   if(i148(p,4)==100&&i148(p,8)==-100)slot+=prize166(custom,slot,1,*(unsigned*)p,1,manager,en,b);
 }
 slot+=prize166(custom,slot,2,number166(cfg+0x9c),1,manager,en,b);
 slot+=prize166(custom,slot,3,number166(cfg+0xb4),1,manager,en,b);
 prize166(custom,slot,4,number166(cfg+0xcc),number166(cfg+0xe4),manager,en,b);
}
void stage_preview148(R92P scene,R92P b){stage_preview173(scene,raw173(scene,0x2d0),0,b);}
void stage_locked_preview173(R92P scene,R92P record,R92P b){stage_preview173(scene,record,1,b);}

/* Forward special milestones through the original public Raven entry. */
#define pointer142 p148
#define value142 i148
#define reward142 reward148
#include "ember_reward.h"
#include "ember_reward.inc"
#include "ember_native_adapter.inc"

int ember_reward_dispatch142(R92P manager,int id,R92P b){
 const EmberReward *milestone = ember_reward_find((unsigned)id);
 if (milestone) {
    EmberState *s = (void *)(b + JL_REWARDS142);
    if (!manager || s->busy) return 0;
    R92P kernel = pointer142(manager, 0x10);
    if (!kernel) return 0;
    raven_stars_sync148(kernel, b);
    EmberContext ctx = {
        .base=b, .kernel=kernel, .manager=manager, .row=reward142(manager,id),
        .inventory=ember_inventory(kernel,b), .state=s
    };
    if (!ctx.row || !ctx.inventory) return 0;
    EmberRewardOps ops;
    ember_claim_ops(&ops);
    int next = 0;
    s->busy = 1;
    if (ember_flush(&ctx)) ember_reward_claim(&ops, &ctx, (unsigned)id, &next);
    s->busy = 0;
    return next;
 }
 return 0;
}
#undef pointer142
#undef value142
#undef reward142
