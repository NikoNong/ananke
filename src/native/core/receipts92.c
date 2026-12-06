/* A single-game-thread transaction store. No live object pointers, borrowed
 * strings, template-ID aliases, or JNI writes are allowed in its schema.
 * This supplies persistence; lifecycle/owner-turn adapters must separately
 * prove where persistent entity and event IDs originate. */
#include "receipts92.h"
#include "difficulty2918.h"
#include "difficulty2917.h"
#include "turns92.h"
#include "enemy_strength2918.h"
#include "entities92.h"
#include "opponent2922.h"
#define R92_MAGIC 0x32395243u
static const unsigned char footer92[8]={'C','W','R','9','2','S','A','V'};
static int key_valid92(ReceiptKey92 k){return k.domain&&k.domain<=R92_MAX&&k.entity<=R92_MAX&&k.subject<=R92_MAX&&k.field&&k.field<=R92_MAX;}
static int equal92(ReceiptKey92 a,ReceiptKey92 b){return a.domain==b.domain&&a.entity==b.entity&&a.subject==b.subject&&a.field==b.field;}
static R92U key_hash92(ReceiptKey92 k){
 R92U h=2166136261u;
 const R92U values[4]={k.domain,k.entity,k.subject,k.field};
 for(R92U i=0;i<4;i++){h=(h^values[i])*16777619u;h^=h>>16;}
 return h&(R92_SLOTS-1);
}
static R92U slot92(const ReceiptBank92 *b,ReceiptKey92 k){
 R92U at=key_hash92(k);
 for(R92U i=0;i<R92_SLOTS;i++){
  R92U n=b->slots[at];
  if(!n||(n<=b->count&&equal92(b->rows[n-1].key,k)))return at;
  at=(at+1)&(R92_SLOTS-1);
 }
 return R92_SLOTS;
}
static const Receipt92 *get92(const ReceiptBank92 *b,ReceiptKey92 k){
 R92U at=slot92(b,k);if(at==R92_SLOTS)return 0;
 R92U n=b->slots[at];return n&&n<=b->count?b->rows+n-1:0;
}
const Receipt92 *receipts_lookup92(const ReceiptBank92 *b,ReceiptKey92 k){
 return b&&b->count<=R92_CAPACITY&&key_valid92(k)?get92(b,k):0;
}
int receipts_remove92(ReceiptBank92 *b,ReceiptKey92 k){
 if(!b||b->count>R92_CAPACITY||!key_valid92(k))return 0;
 if(k.domain==DIFFICULTY2918_DOMAIN||k.domain==DIFFICULTY2918_STRENGTH_DOMAIN||k.domain==ENEMY_STRENGTH2918_DOMAIN||k.domain==OPPONENT2922_DOMAIN)return 0;
 R92U at=slot92(b,k);if(at==R92_SLOTS)return 0;
 R92U n=b->slots[at];if(!n||n>b->count)return 0;
 b->rows[n-1]=b->rows[b->count-1];b->count--;
 for(R92U i=0;i<R92_SLOTS;i++)b->slots[i]=0;
 for(R92U i=0;i<b->count;i++){R92U s=slot92(b,b->rows[i].key);if(s==R92_SLOTS||b->slots[s])return 0;b->slots[s]=i+1;}
 return 1;
}
static void bank_clear92(ReceiptBank92 *b){
 b->count=b->nextEntity=b->nextEvent=0;b->revision=1;
 for(R92U i=0;i<R92_SLOTS;i++)b->slots[i]=0;
}
static int ready92(const Receipts92 *s){return s->magic==R92_MAGIC&&s->version==R92_VERSION;}
static void abort92(Receipts92 *s){s->activeToken=s->error=s->stagedCount=s->cursorMask=0;}
void receipts_reset92(Receipts92 *s){
 /* Preserve loading/pending: the original loader invokes world reset after
  * candidate validation and before we publish the candidate. */
 R92U loading=ready92(s)?s->loading:0,seq=ready92(s)?s->tokenSequence:0;
 s->magic=R92_MAGIC;s->version=R92_VERSION;s->tokenSequence=seq;
 abort92(s);s->loading=loading;s->reserved=0;bank_clear92(&s->live);
}
static int reject92(Receipts92 *s){if(s->activeToken)s->error=1;return 0;}
static const Receipt92 *view92(const Receipts92 *s){
 if(s->activeToken)for(R92U i=0;i<s->stagedCount;i++)if(equal92(s->cursor,s->staged[i].key))return s->staged+i;
 return get92(&s->live,s->cursor);
}
/* Enemy instance targets are immutable except the first appointment of a
 * battle-owned general to a previously general-less unit. Publication must
 * contain a complete target; no partial seven-row snapshot can escape. */
static const Receipt92 *staged_key92(const Receipts92*s,ReceiptKey92 k){
 for(R92U i=0;i<s->stagedCount;i++)if(equal92(s->staged[i].key,k))return s->staged+i;
 return 0;
}
static int strength_stage_complete92(const Receipts92*s){
 for(R92U i=0;i<s->stagedCount;i++){
  const Receipt92 *first=s->staged+i;
  if(first->key.domain!=ENEMY_STRENGTH2918_DOMAIN||first->key.field!=1)continue;
  ReceiptKey92 k=first->key;const Receipt92*old=get92(&s->live,k),*v[7];
  for(R92U f=1;f<=7;f++){
   k.field=f;v[f-1]=staged_key92(s,k);
   if(!v[f-1]&&old)v[f-1]=get92(&s->live,k);
   if(!v[f-1])return 0;
  }
  if(first->hi!=ENEMY_STRENGTH2918_SCHEMA||v[1]->lo>16||v[1]->hi>40||!v[2]->lo||v[2]->hi<1||v[2]->hi>6)return 0;
  if(first->lo){if(!v[1]->lo||!v[1]->hi)return 0;}
  else if(v[1]->lo||v[1]->hi)return 0;
  R92U empty=0;
  for(R92U f=3;f<7;f++)for(R92U h=0;h<2;h++){
   R92U skill=h?v[f]->hi:v[f]->lo;
   if(!skill)empty=1;else if(empty||!first->lo)return 0;
  }
 }
 return 1;
}
int receipts_can_commit92(const Receipts92 *s,R92U token){
 if(!s||!ready92(s)||s->loading||!token||token!=s->activeToken||s->error||
    s->live.revision!=s->baseRevision||s->live.count>R92_CAPACITY||s->stagedCount>R92_STAGED)return 0;
 R92U additions=0;
 for(R92U i=0;i<s->stagedCount;i++){
  R92U at=slot92(&s->live,s->staged[i].key);
  if(at==R92_SLOTS)return 0;
  if(!s->live.slots[at])additions++;
 }
 return additions<=R92_CAPACITY-s->live.count&&strength_stage_complete92(s);
}
int receipts_command92(Receipts92 *s,R92P a,R92U op,R92U value){
 if(op==160){if(a!=R92_VERSION||value)return 0;if(!ready92(s))receipts_reset92(s);return R92_VERSION;}
 if(!ready92(s)||s->loading)return 0;
 if(op==172)return (int)s->live.count;
 if(op==173)return (int)s->live.revision;
 /* The upstream Lua binding returns uintptr_t, so statuses stay positive. */
 if(op==175)return s->activeToken?(s->error?2:1):0;
 if(op==161){
  if(s->activeToken||value||a!=s->live.revision||s->tokenSequence==R92_MAX||s->live.revision==R92_MAX)return 0;
  s->activeToken=++s->tokenSequence;s->baseRevision=s->live.revision;
  s->nextEntity=s->live.nextEntity;s->nextEvent=s->live.nextEvent;
  s->error=s->stagedCount=s->cursorMask=0;return (int)s->activeToken;
 }
 if(op==169){if(!s->activeToken||a!=s->activeToken||value)return 0;abort92(s);return 1;}
 if(op==168){
  if(!s->activeToken||a!=s->activeToken||value)return 0;
  if(!receipts_can_commit92(s,(R92U)a)){abort92(s);return 0;}
#ifndef CROWNLESS_RECEIPTS_HOST92
  undo_receipts178(s); /* 撤回日志：移动期间记旧值；撤回就绪后任何提交都使撤回失效 */
#endif
  /* Every potentially failing check is complete. Single-threaded bounded
   * publication cannot allocate, call Lua, or yield halfway through. */
  for(R92U i=0;i<s->stagedCount;i++){
   R92U at=slot92(&s->live,s->staged[i].key),n=s->live.slots[at];
   if(!n){n=++s->live.count;s->live.slots[at]=n;}
   s->live.rows[n-1]=s->staged[i];
  }
  s->live.nextEntity=s->nextEntity;s->live.nextEvent=s->nextEvent;s->live.revision++;
  abort92(s);return 1;
 }
 if(op==170||op==171){
  if(!s->activeToken||s->error||a!=s->activeToken||value)return reject92(s);
  R92U *next=op==170?&s->nextEntity:&s->nextEvent;
  if(*next==R92_MAX)return reject92(s);
  return (int)++*next;
 }
 if(op==162){
  if(!a||a>R92_MAX||!value||value>R92_MAX){s->cursorMask=0;return reject92(s);}
  s->cursor.domain=(R92U)a;s->cursor.field=value;s->cursorMask=1;return 1;
 }
 if(op==163){
  if(s->cursorMask!=1||a>R92_MAX||value>R92_MAX){s->cursorMask=0;return reject92(s);}
  s->cursor.entity=(R92U)a;s->cursor.subject=value;s->cursorMask=3;return 1;
 }
 if(s->cursorMask!=3||!key_valid92(s->cursor))return reject92(s);
 const Receipt92 *r=view92(s);
 if(op==164)return r?(int)r->lo:0;
 if(op==165)return r?(int)r->hi:0;
 if(op==176)return r?1:0;
 if(!s->activeToken||s->error)return reject92(s);
 if(op==177)return !r&&a==0&&value==0?1:reject92(s);
 if(a>R92_MAX||value>R92_MAX)return reject92(s);
 if(op==167)return r&&r->lo==a&&r->hi==value?1:reject92(s);
 if(op!=166)return reject92(s);
 /* A new instance is born in one token. A general-less target may acquire
  * its first general once, without changing its previously fixed army level. */
 if(s->cursor.domain==ENEMY_STRENGTH2918_DOMAIN){
  ReceiptKey92 k=s->cursor;
  if(!k.entity||k.subject||k.field>7)return reject92(s);
  if(r&&r->lo==a&&r->hi==value)return 1;
  const Receipt92*id=get92(&s->live,(ReceiptKey92){E92_UNIT_DOMAIN,k.entity,0,2});
  if(!id||id->hi!=1)return reject92(s);
  ReceiptKey92 firstkey={ENEMY_STRENGTH2918_DOMAIN,k.entity,0,1};
  const Receipt92*old=get92(&s->live,firstkey),*first=staged_key92(s,firstkey);
  if(k.field==1){
   if(first||value!=ENEMY_STRENGTH2918_SCHEMA)return reject92(s);
   if(old){
    if(old->lo||old->hi!=ENEMY_STRENGTH2918_SCHEMA||!a)return reject92(s);
    for(R92U f=2;f<=7;f++){
     const Receipt92*q=get92(&s->live,(ReceiptKey92){ENEMY_STRENGTH2918_DOMAIN,k.entity,0,f});
     if(!q||(f!=3&&(q->lo||q->hi)))return reject92(s);
    }
   }else{
    R92U marker=0;
    for(R92U i=0;i<s->live.count;i++){
     const Receipt92*q=s->live.rows+i;
     if(q->key.domain==DIFFICULTY2918_STRENGTH_DOMAIN&&q->key.field==1&&q->lo==DIFFICULTY2918_STRENGTH_VERSION&&q->hi==DIFFICULTY2918_STRENGTH_SCHEMA)marker++;
    }
    if(marker!=1)return reject92(s);
   }
  }else{
   if(!first)return reject92(s);
   if(old&&(old->lo||!first->lo||k.field==3||!r||r->lo||r->hi))return reject92(s);
   if(k.field==2&&(a>16||value>40))return reject92(s);
   if(k.field==3&&(!a||value<1||value>6))return reject92(s);
  }
 }
 /* New difficulty is immutable once published, including NORMAL=0. Generic
  * Lua transactions cannot alter it between turns or insert a second key. */
 if(s->cursor.domain==DIFFICULTY2917_DOMAIN){
  for(R92U i=0;i<s->live.count;i++)if(s->live.rows[i].key.domain==DIFFICULTY2918_DOMAIN||s->live.rows[i].key.domain==DIFFICULTY2918_STRENGTH_DOMAIN)return reject92(s);
  for(R92U i=0;i<s->stagedCount;i++)if(s->staged[i].key.domain==DIFFICULTY2918_DOMAIN||s->staged[i].key.domain==DIFFICULTY2918_STRENGTH_DOMAIN)return reject92(s);
 }
 if(s->cursor.domain==DIFFICULTY2918_DOMAIN){
  if(r)return reject92(s);
  if(s->reserved!=R92_ORIGIN_SCENARIO||s->live.nextEvent)return reject92(s);
  for(R92U i=0;i<s->live.count;i++){
   R92U d=s->live.rows[i].key.domain;
   if(d==DIFFICULTY2918_DOMAIN||d==DIFFICULTY2918_STRENGTH_DOMAIN||d==DIFFICULTY2917_DOMAIN||d==T92_DOMAIN)return reject92(s);
  }
  for(R92U i=0;i<s->stagedCount;i++){
   R92U d=s->staged[i].key.domain;
   if(d==DIFFICULTY2918_DOMAIN||d==DIFFICULTY2918_STRENGTH_DOMAIN||d==DIFFICULTY2917_DOMAIN||d==T92_DOMAIN)return reject92(s);
  }
 }
 /* The optional opponent mode is declared in the same fresh-world token as
  * difficulty. Generic transactions cannot enable it on an old save, toggle
  * it during play, or insert a second scenario identity. */
 if(s->cursor.domain==OPPONENT2922_DOMAIN){
  if(r||s->reserved!=R92_ORIGIN_SCENARIO||s->live.nextEvent||s->cursor.entity!=2||
     s->cursor.field!=1||a>1||value!=OPPONENT2922_SCHEMA)return reject92(s);
  for(R92U i=0;i<s->live.count;i++){
   R92U d=s->live.rows[i].key.domain;
   if(d==OPPONENT2922_DOMAIN||d==DIFFICULTY2918_DOMAIN||d==T92_DOMAIN)return reject92(s);
  }
  R92U paired=0;
  for(R92U i=0;i<s->stagedCount;i++){
   const Receipt92*q=s->staged+i;
   if(q->key.domain==OPPONENT2922_DOMAIN)return reject92(s);
   if(q->key.domain==DIFFICULTY2918_DOMAIN){
    if(q->key.entity!=2||q->key.subject!=s->cursor.subject||q->key.field!=1||
       q->lo>3||q->hi!=DIFFICULTY2918_SCHEMA)return reject92(s);
    paired++;
   }
  }
  if(paired!=1)return reject92(s);
 }
 if(s->cursor.domain==DIFFICULTY2918_STRENGTH_DOMAIN){
  if(r||s->reserved!=R92_ORIGIN_SCENARIO||s->live.nextEvent||s->cursor.field!=1||
     a!=DIFFICULTY2918_STRENGTH_VERSION||value!=DIFFICULTY2918_STRENGTH_SCHEMA)return reject92(s);
  for(R92U i=0;i<s->live.count;i++){
   R92U d=s->live.rows[i].key.domain;
   if(d==DIFFICULTY2918_DOMAIN||d==DIFFICULTY2918_STRENGTH_DOMAIN||d==DIFFICULTY2917_DOMAIN||d==T92_DOMAIN)return reject92(s);
  }
  R92U paired=0;
  for(R92U i=0;i<s->stagedCount;i++){
   const Receipt92*q=s->staged+i;R92U d=q->key.domain;
   if(d==DIFFICULTY2918_STRENGTH_DOMAIN||d==DIFFICULTY2917_DOMAIN||d==T92_DOMAIN)return reject92(s);
   if(d==DIFFICULTY2918_DOMAIN){
    if(q->key.entity!=s->cursor.entity||q->key.subject!=s->cursor.subject||q->key.field!=1||
       q->lo<1||q->lo>3||q->hi!=DIFFICULTY2918_SCHEMA)return reject92(s);
    paired++;
   }
  }
  if(paired!=1)return reject92(s);
 }
 for(R92U i=0;i<s->stagedCount;i++)if(equal92(s->staged[i].key,s->cursor)){
  s->staged[i].lo=(R92U)a;s->staged[i].hi=value;return 1;
 }
 if(s->stagedCount==R92_STAGED)return reject92(s);
 Receipt92 *v=s->staged+s->stagedCount++;v->key=s->cursor;v->lo=(R92U)a;v->hi=value;return 1;
}
static R92U word92(const unsigned char *p){return p[0]|(R92U)p[1]<<8|(R92U)p[2]<<16|(R92U)p[3]<<24;}
static void put92(unsigned char *p,R92U v){for(R92U i=0;i<4;i++)p[i]=(unsigned char)(v>>(8*i));}
static R92U hash92(const unsigned char *p,R92U n){R92U h=2166136261u;for(R92U i=0;i<n;i++)h=(h^p[i])*16777619u;return h;}
__attribute__((used)) R92U receipts_encoded_size92(const ReceiptBank92 *b){
 if(b->count>R92_CAPACITY||!b->revision||b->revision>R92_MAX||b->nextEntity>R92_MAX||b->nextEvent>R92_MAX)return 0;
 return 16+b->count*24+32;
}
int receipts_encode92(const ReceiptBank92 *b,const unsigned char *raw,R92U size,unsigned char *out,R92U capacity){
 R92U extra=receipts_encoded_size92(b);
 if(!extra||!raw||!out||size<136||size>48u*1024*1024||capacity<size||capacity-size<extra)return 0;
 for(R92U i=0;i<b->count;i++){
  const Receipt92 *r=b->rows+i;
  if(!key_valid92(r->key)||r->lo>R92_MAX||r->hi>R92_MAX||get92(b,r->key)!=r)return 0;
 }
 for(R92U i=0;i<size;i++)out[i]=raw[i];
 unsigned char *p=out+size;put92(p,b->count);put92(p+4,b->revision);put92(p+8,b->nextEntity);put92(p+12,b->nextEvent);
 for(R92U i=0;i<b->count;i++){
  const Receipt92 *r=b->rows+i;unsigned char *v=p+16+i*24;
  put92(v,r->key.domain);put92(v+4,r->key.entity);put92(v+8,r->key.subject);put92(v+12,r->key.field);
  put92(v+16,r->lo);put92(v+20,r->hi);
 }
 unsigned char *f=p+extra-32;
 for(R92U i=0;i<8;i++)f[i]=footer92[i];
 put92(f+8,1);put92(f+12,size);put92(f+16,extra-32);
 /* Bind to ALL original bytes, not only a header shared by many saves. */
 put92(f+20,hash92(raw,size));put92(f+24,hash92(p,extra-32));put92(f+28,0);return 1;
}
int receipts_decode92(const unsigned char *raw,R92U size,R92U *old,ReceiptBank92 *b){
 if(!raw||!old||!b||size<136||size>50u*1024*1024)return 0;
 bank_clear92(b);*old=size;
 const unsigned char *f=raw+size-32;
 int tagged=1;for(R92U i=0;i<8;i++)if(f[i]!=footer92[i])tagged=0;
 if(!tagged)return f[0]=='C'&&f[1]=='W'&&f[2]=='R'?0:1;
 R92U before=word92(f+12),bytes=word92(f+16);
 if(word92(f+8)!=1||word92(f+28)||before<136||before>size-32||bytes!=size-before-32||bytes<16||bytes>16+R92_CAPACITY*24||hash92(raw,before)!=word92(f+20)||hash92(raw+before,bytes)!=word92(f+24))return 0;
 const unsigned char *p=raw+before;
 R92U count=word92(p),revision=word92(p+4),entity=word92(p+8),event=word92(p+12);
 if(count>R92_CAPACITY||bytes!=16+count*24||!revision||revision>R92_MAX||entity>R92_MAX||event>R92_MAX)return 0;
 for(R92U i=0;i<count;i++){
  const unsigned char *v=p+16+i*24;
  Receipt92 r={{word92(v),word92(v+4),word92(v+8),word92(v+12)},word92(v+16),word92(v+20)};
  if(!key_valid92(r.key)||r.lo>R92_MAX||r.hi>R92_MAX)return 0;
  R92U at=slot92(b,r.key);if(at==R92_SLOTS||b->slots[at])return 0;
  b->rows[b->count++]=r;b->slots[at]=b->count;
 }
 b->revision=revision;b->nextEntity=entity;b->nextEvent=event;*old=before;return 1;
}
#ifndef CROWNLESS_RECEIPTS_HOST92
#include "faction_runtime2913.h"
#include "difficulty2917.h"
#include "difficulty2918_internal.h"
#include "ai_player2922.h"
static Receipts92 *state92(R92P base){return (void *)(base+JL_RECEIPTS92);}
int receipts_native92(R92P a,R92U op,R92U value,R92P base){return receipts_command92(state92(base),a,op,value);}
void receipts_clear92(R92P base){difficulty2918_clear_world(base);undo_reset178(base,0);faction_runtime_clear2913(base);ai_player2922_clear(base);receipts_reset92(state92(base));}
__attribute__((used)) R92P receipts_save92(R92P raw,R92U *size,R92U mode,R92P base){
 Receipts92 *s=state92(base);
 undo_reset178(base,1); /* 存档后不保留撤回 */
 if(!raw||!size||!*size||(mode&1)||!ready92(s))return raw;
 if(s->activeToken||s->loading||!difficulty2918_valid_bank(&s->live)||!faction_runtime_save_allowed2913(base)||!ai_player2922_save_allowed(base))goto fail;
 if(!s->live.count&&!s->live.nextEntity&&!s->live.nextEvent)return raw;
 R92U extra=receipts_encoded_size92(&s->live);
 if(!extra||*size<136||*size>48u*1024*1024)goto fail;
 unsigned char *out=((void *(*)(R92P))(base+0x1770c00))((R92P)*size+extra);
 if(!out)goto fail;
 if(!receipts_encode92(&s->live,(void *)raw,*size,out,*size+extra)){
  ((void (*)(R92P))(base+0x1580f0))((R92P)out);goto fail;
 }
 *size+=extra;((void (*)(R92P))(base+0x1580f0))(raw);return (R92P)out;
 fail:*size=0;((void (*)(R92P))(base+0x1580f0))(raw);return 0;
}
__attribute__((used)) int receipts_load_begin92(const unsigned char *raw,R92U size,R92U *old,R92P base){
 Receipts92 *s=state92(base);if(!ready92(s))receipts_reset92(s);
 undo_reset178(base,0); /* 读档：旧 Map 已不可信，只清内存 */
 if(s->activeToken||s->loading||!faction_runtime_idle2913(base))return 0;
 if(!receipts_decode92(raw,size,old,&s->pending)||!difficulty2918_valid_bank(&s->pending)||!faction_runtime_valid2913(&s->pending)||!ai_player2922_valid_bank(&s->pending))return 0;
 faction_runtime_clear2913(base);ai_player2922_clear(base);
 s->loading=1;return 1;
}
void receipts_load_end92(R92P base,int success){
 Receipts92 *s=state92(base);if(!ready92(s)||!s->loading)return;
 if(success){
  s->reserved=R92_ORIGIN_RESTORED; /* Never infer ownership from a saved battle. */
  s->live.count=s->pending.count;s->live.revision=s->pending.revision;
  s->live.nextEntity=s->pending.nextEntity;s->live.nextEvent=s->pending.nextEvent;
  for(R92U i=0;i<s->pending.count;i++)s->live.rows[i]=s->pending.rows[i];
  for(R92U i=0;i<R92_SLOTS;i++)s->live.slots[i]=s->pending.slots[i];
 }
 abort92(s);s->loading=0;faction_runtime_clear2913(base);
}
#endif
