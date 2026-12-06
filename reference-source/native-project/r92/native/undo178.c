/* 撤回移动守卫（2.9.13 cand6，undo178）。
 *
 * 原版已有一步撤回（Map+0x118..+0x144，函数 0x1bc5a8/0x1bc678/0x1bc6dc/
 * 0x1bc750/0x1bc758/0x1bc760）。这里只做三件事：
 *  1. 记录：BeginUndo 时拍移动前快照（单位字段、国家资源、BTL 事件摘要、
 *     receipts 日志起点）；SetUndoDst 时确认这一步没有发生不可逆的事，
 *     拍移动后快照，进入 READY。READY 后点别处、选别的单位都不清记录。
 *  2. 执行：Undo 前逐项比对“移动后快照”与当前状态，有任何出入就拒绝并
 *     清记录；执行原版 Undo（期间不记移动、不跑剧情观察者），成功后把单位
 *     字段、资源、receipts 回滚到移动前。
 *  3. 显示：READY 时每帧确保原版 btn_undo（act_undo.png，gbox_gamefunc 内）
 *     可见；没有选中时只留 btn_undo。
 * 联机（Battle+0x254 或 BattleMode==4）完全走原版逻辑。
 * 不写存档字段；只占用 JL_UNDO178 内存窗口。 */
#include "undo178.h"
#include "native_layout72.h"
#include "history92.h"
#include "difficulty2918.h"
#include "enemy_strength2918.h"

typedef struct { ReceiptKey92 key; R92U existed,lo,hi; } UndoJournal178;
#define U178_MAGIC 0x55444f31u
#define U178_JOURNAL 192u
#define U178_FIELDS 15u
enum { P178_NONE=0, P178_MOVING=1, P178_READY=2, P178_BLOCKED=3 };
static const R92U field_off178[U178_FIELDS]={0x4c,0x50,0x54,0x58,0x5c,0x60,0x64,0x68,0x6c,0xa4,0xa8,0xbc,0x90,0x94,0x98};
static const unsigned char field_byte178[U178_FIELDS]={0,0,0,0,0,0,0,0,0,1,1,0,0,0,0};
typedef struct {
 R92U magic,phase,inUndo,irreversible,journalCount,journalOverflow,serial,reason;
 R92P map,army,country,srcArea,dstArea,uiMap;
 int src,dst,round,pad0;
 R92U pre[U178_FIELDS],post[U178_FIELDS];
 R92U preRes[3],postRes[3];
 R92U hpPost,nextEntity,nextEvent,revisionPost;
 R92P srcBuildingPost,dstBuildingPost,dstOwnerPost,srcOwnerPost;
 unsigned long long eventsPre,eventsPost;
 R92U forcedButton,forcedBox,forcedViewer,stats[8];
 UndoJournal178 journal[U178_JOURNAL];
} Undo178;
_Static_assert(sizeof(Undo178)<=0x8000,"undo178 state exceeds JL_UNDO178 window");

#ifdef CROWNLESS_UNDO_HOST
/* 单测：宿主提供原版函数与内存。 */
extern Undo178 *undo_host_state178(R92P base);
extern R92P undo_host_call178(R92P base,R92U off,R92P a,R92P b,R92P c);
static Undo178 *st178(R92P b){return undo_host_state178(b);}
#define CALL178(b,off,a,x,y) undo_host_call178((b),(off),(R92P)(a),(R92P)(x),(R92P)(y))
#else
static Undo178 *st178(R92P b){return (Undo178 *)(b+JL_UNDO178);}
static R92P call178(R92P b,R92U off,R92P a,R92P x,R92P y){
 return ((R92P (*)(R92P,R92P,R92P))(b+off))(a,x,y);
}
#define CALL178(b,off,a,x,y) call178((b),(off),(R92P)(a),(R92P)(x),(R92P)(y))
#endif
static Receipts92 *rc178(R92P b){return (Receipts92 *)(b+JL_RECEIPTS92);}
static R92P clean178(R92P p){return p&0x00fffffffffffffful;}
static R92P ptr178(R92P p,R92U o){return p?clean178(*(R92P *)(p+o)):0;}
static R92U u32_178(R92P p,R92U o){return *(R92U *)(p+o);}
static int ok_ptr178(R92P p){return p>=65536&&!(p&7);}

/* 原版地址（引擎 5c949a68…，与 cand4 逐字节一致，见 G-UNDO-1）。 */
#define O178_CLEAR    0x1bc6dc  /* Map::ClearUndo(map) */
#define O178_AREA     0x24aa90  /* AreaTable::Get(map+0x1e0,id) */
#define O178_SELECTED 0x1ba518  /* Map::GetSelectedArea(map) */
#define O178_OBJECT   0x1dd674  /* Kernel::GetObject(kernel,name) */
#define O178_PROP     0x1ddc9c  /* Kernel::GetInt(kernel,name) */
#define O178_KERNEL   0x1dcb3c  /* GetKernel() */
#define O178_SCENE    0x1df63c  /* Kernel::GetScene(kernel,name) */
#define O178_FIND     0x2e51c4  /* GUI find child by id */
#define O178_VISIBLE  0x2e5740  /* GUI set visible */
#define O178_CURRENT  0x1b74dc  /* Country manager: current country */
#define O178_HUMAN    0x200aa4  /* Country::IsLocalHuman */
#define O178_KERNELP  0x94edc0

static R92P kernel178(R92P b){
#ifdef CROWNLESS_UNDO_HOST
 return CALL178(b,O178_KERNEL,0,0,0);
#else
 return ptr178(b+O178_KERNELP,0);
#endif
}
/* Keep the engine-owned pointer for calls back into stock C++ containers.
 * Android tags are irrelevant for identity comparisons, but stripping the tag
 * from Map::this makes its list end() differ from the tagged embedded sentinel.
 * ClearUndo then tries to delete Map+0x118 as though it were an allocated node. */
static R92P raw_object178(R92P b,const char *name){R92P k=kernel178(b);return k?CALL178(b,O178_OBJECT,k,name,0):0;}
static R92P object178(R92P b,const char *name){return clean178(raw_object178(b,name));}
static R92P live_raw_map178(R92P b,R92P map){
 R92P raw=raw_object178(b,"Map");return raw&&clean178(raw)==clean178(map)?raw:0;
}
static int prop178(R92P b,const char *name){R92P k=kernel178(b);return k?(int)CALL178(b,O178_PROP,k,name,0):-1;}
static R92P area178(R92P b,R92P map,int id){R92P t=ptr178(map,0x1e0);return t&&id>=0?clean178(CALL178(b,O178_AREA,t,(R92P)(long)id,0)):0;}
static void clear_stock178(R92P b,R92P map){R92P raw=map?live_raw_map178(b,map):0;if(raw)CALL178(b,O178_CLEAR,raw,0,0);}

static int multiplayer178(R92P b){
 R92P w=object178(b,"Battle");
 if(w&&(*(unsigned char *)(w+0x254)||*(unsigned char *)(w+0x255)))return 1;
 return prop178(b,"BattleMode")==4;
}
static unsigned long long events178(R92P b){
 /* 全部 BTL 事件（原版与 Crownless 剧情同表，0x2c 字节）。 */
 unsigned long long h=1469598103934665603ull;
 R92P w=object178(b,"Battle");R92P m=w?ptr178(w,0x2a0):0;
 if(!m)return h;
 R92P begin=ptr178(m,0x28),end=ptr178(m,0x30);
 if(begin==end)return h; /* Empty event vectors are valid. */
 if(!begin||end<begin||(end-begin)%8||end-begin>8192*8)return 0;
 for(R92P p=begin;p<end;p+=8){
  R92P e=ptr178(p,0);
  h=(h^(unsigned long long)(e?1:0))*1099511628211ull;
  if(!e)continue;
  for(R92U i=0;i<0x2c;i++)h=(h^*(unsigned char *)(e+i))*1099511628211ull;
 }
 return h?h:1;
}
static void fields178(R92P a,R92U *out){
 for(R92U i=0;i<U178_FIELDS;i++)out[i]=field_byte178[i]?*(unsigned char *)(a+field_off178[i]):u32_178(a,field_off178[i]);
}
static void resources178(R92P c,R92U *out){for(R92U i=0;i<3;i++)out[i]=c?u32_178(c,0x70+i*4)^0x7ead3u:0;}

static void reset178(Undo178 *s){
 R92U serial=s->magic==U178_MAGIC?s->serial:0;
 /* The manager must still undo any visibility override after an attack,
  * save/load, or successful undo invalidates the gameplay snapshot. */
 R92P uiMap=s->magic==U178_MAGIC?s->uiMap:0;
 R92U button=s->magic==U178_MAGIC?s->forcedButton:0;
 R92U box=s->magic==U178_MAGIC?s->forcedBox:0;
 R92U viewer=s->magic==U178_MAGIC?s->forcedViewer:0;
 R92U stats[8];for(R92U i=0;i<8;i++)stats[i]=s->magic==U178_MAGIC?s->stats[i]:0;
 unsigned char *p=(unsigned char *)s;for(R92U i=0;i<sizeof(*s);i++)p[i]=0;
 s->magic=U178_MAGIC;s->serial=serial;s->uiMap=uiMap;
 s->forcedButton=button;s->forcedBox=box;s->forcedViewer=viewer;for(R92U i=0;i<8;i++)s->stats[i]=stats[i];
}
static Undo178 *state178(R92P b){Undo178 *s=st178(b);if(s->magic!=U178_MAGIC)reset178(s);return s;}

void undo_reset178(R92P b,int touch_map){
 Undo178 *s=state178(b);R92P map=s->map;int ready=s->phase==P178_READY||s->phase==P178_MOVING;
 reset178(s);
 if(touch_map&&ready&&map&&object178(b,"Map")==map)clear_stock178(b,map);
}
static void drop178(R92P b,Undo178 *s,R92U reason){
 R92P map=s->map;R92U phase=s->phase;
 s->stats[1]++;reset178(s);s->reason=reason;
 if(map&&(phase==P178_READY||phase==P178_MOVING)&&object178(b,"Map")==map)clear_stock178(b,map);
}
void undo_irreversible178(R92P b,R92U reason){
 Undo178 *s=state178(b);if(s->inUndo)return;
 if(s->phase==P178_MOVING){s->irreversible=1;s->reason=reason;return;}
 if(s->phase==P178_READY)drop178(b,s,reason);
}
void undo_move178(R92P a,R92P next,R92P b){
 Undo178 *s=st178(b);if(s->magic!=U178_MAGIC||s->inUndo||s->phase!=P178_READY)return;
 if(clean178(a)==s->army&&clean178(next)==s->dstArea)return;
 drop178(b,s,8);
}
void undo_owner178(R92P area,R92P b){
 Undo178 *s=st178(b);(void)area;if(s->magic!=U178_MAGIC||s->inUndo||s->phase!=P178_READY)return;
 drop178(b,s,9);
}
int undo_in_progress178(R92P b){Undo178 *s=st178(b);return s->magic==U178_MAGIC&&s->inUndo;}

void undo_begin178(R92P map,int src,R92P b){
 Undo178 *s=state178(b);
 reset178(s);s->serial++;
 map=clean178(map);if(!ok_ptr178(map))return;
 if(multiplayer178(b))return; /* 联机：原版行为 */
 Receipts92 *r=rc178(b);
 R92P area=area178(b,map,src),army=area?ptr178(area,0x128):0;
 if(!area||!ok_ptr178(army)||r->loading||r->activeToken){s->phase=P178_BLOCKED;s->map=map;return;}
 s->map=map;s->src=src;s->dst=-1;s->srcArea=area;s->army=army;s->country=ptr178(army,0x28);
 fields178(army,s->pre);resources178(s->country,s->preRes);
 s->eventsPre=events178(b);s->round=prop178(b,"GameRound");
 s->nextEntity=r->live.nextEntity;s->nextEvent=r->live.nextEvent;
 s->phase=s->eventsPre?P178_MOVING:P178_BLOCKED;
}

void undo_moved178(R92P map,int dst,R92P b){
 Undo178 *s=state178(b);map=clean178(map);
 if(s->inUndo||map!=s->map)return; /* 联机对端/原版路径 */
 if(s->phase==P178_BLOCKED){drop178(b,s,1);return;}
 if(s->phase!=P178_MOVING)return;
 Receipts92 *r=rc178(b);
 R92P area=area178(b,map,dst);
 R92U res[3];resources178(s->country,res);
 int fail=s->irreversible||s->journalOverflow||!area||ptr178(area,0x128)!=s->army||
          ptr178(s->army,0xd0)!=area||ptr178(s->army,0x28)!=s->country||
          events178(b)!=s->eventsPre||r->live.nextEntity!=s->nextEntity||
          r->live.nextEvent!=s->nextEvent||r->activeToken||r->loading;
 for(R92U i=0;i<3;i++)if(res[i]>s->preRes[i])fail=1; /* 移动中拿到资源=奖励 */
 if(fail){drop178(b,s,2);return;}
 s->dst=dst;s->dstArea=area;
 fields178(s->army,s->post);resources178(s->country,s->postRes);
 s->hpPost=u32_178(s->army,0x44);s->eventsPost=events178(b);s->revisionPost=r->live.revision;
 s->srcBuildingPost=ptr178(s->srcArea,0xe8);s->dstBuildingPost=ptr178(area,0xe8);
 s->srcOwnerPost=ptr178(s->srcArea,0x120);s->dstOwnerPost=ptr178(area,0x120);
 s->phase=P178_READY;s->stats[0]++;
}

/* 当前是否还能撤（READY 且现场与移动后快照一致）。 */
static int valid178(R92P b,Undo178 *s,int full){
 if(s->phase!=P178_READY||!s->map)return 0;
 R92P map=s->map;
 if(object178(b,"Map")!=map)return 0; /* Never dereference a retired world. */
 if(!*(unsigned char *)(map+0x144)||(int)u32_178(map,0x130)!=s->src||(int)u32_178(map,0x134)!=s->dst)return 0;
 /* 先经由活 Map 取格子，再解引用快照里的指针（防止换局后的悬空指针）。 */
 if(area178(b,map,s->src)!=s->srcArea||area178(b,map,s->dst)!=s->dstArea)return 0;
 if(ptr178(s->dstArea,0x128)!=s->army||ptr178(s->srcArea,0x128)||ptr178(s->army,0xd0)!=s->dstArea)return 0;
 if(ptr178(s->army,0x28)!=s->country||u32_178(s->army,0x44)!=s->hpPost||!s->hpPost||s->hpPost>=0x80000000u)return 0;
 if(!full)return 1;
 Receipts92 *r=rc178(b);
 R92U now[U178_FIELDS],res[3];fields178(s->army,now);resources178(s->country,res);
 for(R92U i=0;i<U178_FIELDS;i++)if(now[i]!=s->post[i])return 0;
 for(R92U i=0;i<3;i++)if(res[i]!=s->postRes[i])return 0;
 if(ptr178(s->srcArea,0xe8)!=s->srcBuildingPost||ptr178(s->dstArea,0xe8)!=s->dstBuildingPost)return 0;
 if(ptr178(s->srcArea,0x120)!=s->srcOwnerPost||ptr178(s->dstArea,0x120)!=s->dstOwnerPost)return 0;
 if(r->loading||r->activeToken||r->live.revision!=s->revisionPost||r->live.nextEntity!=s->nextEntity||r->live.nextEvent!=s->nextEvent)return 0;
 if(events178(b)!=s->eventsPost||prop178(b,"GameRound")!=s->round||multiplayer178(b))return 0;
 return 1;
}

/* receipts 发布前：MOVING/撤回期间记日志；READY 后出现任何提交=不可逆。 */
void undo_receipts178(Receipts92 *r){
 R92P b=(R92P)r-JL_RECEIPTS92;Undo178 *s=st178(b);
 if(s->magic!=U178_MAGIC||s->phase==P178_NONE||s->phase==P178_BLOCKED)return;
 /* A refresh can republish an identical map of receipts or commit an
  * empty query. receipts_command92 still increments its revision. Keep the
  * ready move when the entire committed state is byte-for-byte equivalent.
  * A new key (even zeros), counter allocation or changed value is gameplay. */
 if(s->phase==P178_READY&&!s->inUndo&&s->revisionPost==r->live.revision&&
    r->nextEntity==r->live.nextEntity&&r->nextEvent==r->live.nextEvent){
  R92U i=0;
  for(;i<r->stagedCount;i++){
   const Receipt92 *candidate=r->staged+i;
   const Receipt92 *old=receipts_lookup92(&r->live,candidate->key);
   if(!old||old->lo!=candidate->lo||old->hi!=candidate->hi)break;
  }
  if(i==r->stagedCount){s->revisionPost=r->live.revision+1;return;}
 }
 /* World policy and captured enemy growth cannot be undone after runtime
  * changes. Clear MOVING too, before original Undo could move any objects. */
 for(R92U i=0;i<r->stagedCount;i++){
  R92U d=r->staged[i].key.domain;
  if(d==DIFFICULTY2918_DOMAIN||d==DIFFICULTY2918_STRENGTH_DOMAIN||d==ENEMY_STRENGTH2918_DOMAIN){drop178(b,s,3);return;}
 }
 if(s->phase==P178_READY&&!s->inUndo){drop178(b,s,3);return;}
 for(R92U i=0;i<r->stagedCount;i++){
  /* Keep the value before the first write to a key. Forward and reverse
   * ownership changes can publish the same key many times on long paths. */
  ReceiptKey92 k=r->staged[i].key;R92U known=0;
  for(R92U n=0;n<s->journalCount;n++){
   ReceiptKey92 j=s->journal[n].key;
   if(j.domain==k.domain&&j.entity==k.entity&&j.subject==k.subject&&j.field==k.field){known=1;break;}
  }
  if(known)continue;
  if(s->journalCount>=U178_JOURNAL){s->journalOverflow=1;return;}
  const Receipt92 *old=receipts_lookup92(&r->live,r->staged[i].key);
  UndoJournal178 *j=s->journal+s->journalCount++;
  j->key=r->staged[i].key;j->existed=old?1:0;j->lo=old?old->lo:0;j->hi=old?old->hi:0;
 }
}
static int rollback178(R92P b,Undo178 *s){
 Receipts92 *r=rc178(b);
 if(r->activeToken||r->loading||s->journalOverflow||s->journalCount>U178_JOURNAL)return 0;
 /* Check every key before touching the bank. A damaged/missing journal row
  * must not leave a half-restored receipt bank. */
 for(R92U n=0;n<s->journalCount;n++)
  if(!receipts_lookup92(&r->live,s->journal[n].key))return 0;
 for(R92U n=s->journalCount;n>0;n--){
  const UndoJournal178 *j=s->journal+n-1;
  if(j->existed){
   Receipt92 *row=(Receipt92 *)receipts_lookup92(&r->live,j->key);
   if(!row)return 0;
   row->lo=j->lo;row->hi=j->hi;
  }else if(!receipts_remove92(&r->live,j->key))return 0;
 }
 if(s->journalCount&&r->live.revision<R92_MAX)r->live.revision++;
 return 1;
}

extern int undo_original178(R92P map); /* undo178.S：原版 Undo 首条指令 + 跳回 */
int undo_run178(R92P map,R92P b){
 Undo178 *s=state178(b);R92P raw=live_raw_map178(b,map);map=clean178(map);
 if(!raw){s->stats[2]++;drop178(b,s,4);return 0;}
 if(s->phase==P178_NONE&&multiplayer178(b))return undo_original178(raw); /* 联机对端 */
 if(map!=s->map||!valid178(b,s,1)){s->stats[2]++;drop178(b,s,4);clear_stock178(b,map);return 0;}
 R92P army=s->army;
 s->inUndo=1;
 int done=undo_original178(raw)&1;
 s->inUndo=0;
 if(!done||ptr178(s->srcArea,0x128)!=army){drop178(b,s,5);return done;}
 /* The stock undo also clears flags that may already be set before this
  * step. Restore every field, even when pre == post, or a second move can
  * undo into a fresh-action state. */
 for(R92U i=0;i<U178_FIELDS;i++){
  if(field_byte178[i])*(unsigned char *)(army+field_off178[i])=(unsigned char)s->pre[i];
  else *(R92U *)(army+field_off178[i])=s->pre[i];
 }
 for(R92U i=0;i<3;i++)if(s->country)*(R92U *)(s->country+0x70+i*4)=s->preRes[i]^0x7ead3u;
 int ok=rollback178(b,s);
 s->stats[3]++;
 R92U stats[8];for(R92U i=0;i<8;i++)stats[i]=s->stats[i];
 reset178(s);for(R92U i=0;i<8;i++)s->stats[i]=stats[i];
 if(!ok)history_fault92(b); /* 回滚失败：拒绝存档，不发奖励 */
 return 1;
}

void undo_select_clear178(R92P map,R92P b){
 Undo178 *s=state178(b);map=clean178(map);
 if(map==s->map&&valid178(b,s,0))return; /* 点别处、选别的单位：保留 */
 clear_stock178(b,map);
 if(s->phase==P178_READY)drop178(b,s,6);
}

#ifndef CROWNLESS_UNDO_HOST
static int shown178(R92P p){return p&&*(unsigned char *)(clean178(p)+0x154);}
static void visible178(R92P b,R92P p,int v){if(p&&shown178(p)!=!!v)CALL178(b,O178_VISIBLE,p,(R92P)(long)v,0);}
#endif
void undo_tick178(R92P b){
#ifndef CROWNLESS_UNDO_HOST
 Undo178 *s=st178(b);
 if(s->magic!=U178_MAGIC||(s->phase!=P178_READY&&!s->forcedButton&&!s->forcedBox&&!s->forcedViewer))return;
 R92P k=clean178(CALL178(b,O178_KERNEL,0,0,0));if(!k)return;
 R92P scene=clean178(CALL178(b,O178_SCENE,k,"SceneBattle",0));
 R92P panel=scene?ptr178(scene,0x2e0):0;
 if(!panel)return;
 R92P liveMap=ptr178(panel,0x138);
 if(liveMap!=s->map&&liveMap!=s->uiMap){
  s->forcedButton=s->forcedBox=s->forcedViewer=0;s->uiMap=0;return;
 }
 R92P btn=ptr178(panel,0x98),form=ptr178(panel,0x18);
 R92P box=form?clean178(CALL178(b,O178_FIND,form,"gbox_gamefunc",0)):0;
 R92P viewer=form?clean178(CALL178(b,O178_FIND,form,"hud176_actions_scroll",0)):0;
 if(!btn||!box)return;
 R92P cur=clean178(CALL178(b,O178_CURRENT,ptr178(panel,0x140),0,0));
 int ok=valid178(b,s,0)&&cur==s->country&&(CALL178(b,O178_HUMAN,cur,0,0)&1);
 if(ok){
  s->uiMap=liveMap;
  if(!shown178(btn)){visible178(b,btn,1);s->forcedButton=1;}
  if(!shown178(box)){
   if(!clean178(CALL178(b,O178_SELECTED,s->map,0,0))){
    R92U n=0;for(R92P c=ptr178(box,0x120);c&&n++<128;c=ptr178(c,0x138))if(c!=btn)visible178(b,c,0);
   }
   visible178(b,box,1);s->forcedBox=1;
  }
  if(viewer&&!shown178(viewer)){visible178(b,viewer,1);s->forcedViewer=1;}
 }else if(s->forcedButton||s->forcedBox||s->forcedViewer){
  if(s->forcedButton)visible178(b,btn,0);
  if(!clean178(CALL178(b,O178_SELECTED,liveMap,0,0))){
   if(s->forcedBox)visible178(b,box,0);
   if(s->forcedViewer)visible178(b,viewer,0);
  }
  s->forcedButton=s->forcedBox=s->forcedViewer=0;s->uiMap=0;
  if(s->phase==P178_READY)drop178(b,s,7);
 }
#else
 (void)b;
#endif
}
