/* No runtime grants in this module. It owns a durable, default-off preference
 * and the immutable opt-in attached to one newly created conquest world. */
#pragma clang section text=".text2913" rodata=".rodata2913"
#include "opponent2922.h"
#include "difficulty2918.h"
#include "turns92.h"
typedef R92P P;typedef R92U U;
typedef struct {U magic,loaded,enabled,committed;} OpponentPreference2922;
_Static_assert(sizeof(OpponentPreference2922)<=0x1000,"opponent preference reservation");
#ifdef OPPONENT2922_HOST
extern void *opponent2922_host_call(U offset);
extern void *opponent2922_host_state(P base);
#define FN(b,o,t) ((t)opponent2922_host_call(o))
static OpponentPreference2922*state(P b){return opponent2922_host_state(b);}
#else
#define FN(b,o,t) ((t)((b)+(o)))
static OpponentPreference2922*state(P b){return(void*)(b+JL_OPPONENT2922);}
#endif
static U crc(const U *v){
 const unsigned char*p=(const unsigned char*)v;U c=0xffffffffu;
 for(U i=0;i<16;i++){c^=p[i];for(U j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}
 return ~c;
}
static OpponentPreference2922*preference(P b){
 OpponentPreference2922*s=state(b);
 if(s->magic!=OPPONENT2922_MAGIC)*s=(OpponentPreference2922){.magic=OPPONENT2922_MAGIC};
 if(s->loaded)return s;
 U d[6]={0};P f=FN(b,0x1757438,P(*)(const char*,const char*))("cw-opponent2922.dat","rb");
 if(f){
  P n=FN(b,0x15f3d0,P(*)(void*,P,P,P))(d,1,sizeof(d),f);
  int closed=FN(b,0x163740,int(*)(P))(f);
  if(!closed&&n==20&&d[0]==OPPONENT2922_MAGIC&&d[1]==OPPONENT2922_SCHEMA&&
     d[2]<=1&&!d[3]&&d[4]==crc(d)){s->enabled=d[2];s->committed=1;}
 }
 s->loaded=1;return s;
}
__attribute__((used)) U opponent2922_preference(P b){return preference(b)->enabled;}
__attribute__((used)) int opponent2922_set_preference(P b,U enabled){
 if(enabled>1)return 0;
 OpponentPreference2922*s=preference(b);
 if(s->committed&&s->enabled==enabled)return 1;
 U d[5]={OPPONENT2922_MAGIC,OPPONENT2922_SCHEMA,enabled,0,0};d[4]=crc(d);
 P f=FN(b,0x1757438,P(*)(const char*,const char*))("cw-opponent2922.tmp","wb");
 if(!f)return 0;
 P n=FN(b,0x160820,P(*)(const void*,P,P,P))(d,1,sizeof(d),f);
 int flushed=FN(b,0x161930,int(*)(P))(f),fd=FN(b,0x161220,int(*)(P))(f);
 long synced=fd<0?-1:FN(b,0x175a46c,long(*)(long))((long)fd);
 int closed=FN(b,0x163740,int(*)(P))(f);
 if(n!=sizeof(d)||flushed||synced||closed)return 0;
 if(!FN(b,0x17582fc,int(*)(const char*,const char*))("cw-opponent2922.tmp","cw-opponent2922.dat"))return 0;
 s->enabled=enabled;s->committed=1;return 1;
}
static ReceiptKey92 key(U mode,U ident){return(ReceiptKey92){OPPONENT2922_DOMAIN,mode,ident,1};}
int opponent2922_valid_bank(const ReceiptBank92*bank){
 if(!bank||bank->count>R92_CAPACITY)return 0;
 U count=0;
 for(U i=0;i<bank->count;i++){
  const Receipt92*r=bank->rows+i;if(r->key.domain!=OPPONENT2922_DOMAIN)continue;
  if(count++||r->key.entity!=2||r->key.subject>R92_MAX||r->key.field!=1||r->lo>1||
     r->hi!=OPPONENT2922_SCHEMA||receipts_lookup92(bank,r->key)!=r)return 0;
  const Receipt92*d=receipts_lookup92(bank,(ReceiptKey92){DIFFICULTY2918_DOMAIN,2,r->key.subject,1});
  if(!d||d->lo>3||d->hi!=DIFFICULTY2918_SCHEMA)return 0;
 }
 return 1;
}
int opponent2922_stage(Receipts92*s,U token,U mode,U ident,U enabled){
 if(mode!=2)return 1;
 if(!s||enabled>1||ident>R92_MAX||!token||s->activeToken!=token||s->loading||
    s->reserved!=R92_ORIGIN_SCENARIO||s->live.nextEvent||!receipts_can_commit92(s,token))return 0;
 for(U i=0;i<s->live.count;i++){
  U d=s->live.rows[i].key.domain;
  if(d==OPPONENT2922_DOMAIN||d==DIFFICULTY2918_DOMAIN||d==T92_DOMAIN)return 0;
 }
 U paired=0;
 for(U i=0;i<s->stagedCount;i++){
  const Receipt92*r=s->staged+i;
  if(r->key.domain==OPPONENT2922_DOMAIN)return 0;
  if(r->key.domain==DIFFICULTY2918_DOMAIN){
   if(r->key.entity!=2||r->key.subject!=ident||r->key.field!=1||r->lo>3||r->hi!=DIFFICULTY2918_SCHEMA)return 0;
   paired++;
  }
 }
 if(paired!=1)return 0;
 ReceiptKey92 k=key(mode,ident);
 return receipts_command92(s,k.domain,162,k.field)==1&&
        receipts_command92(s,k.entity,163,k.subject)==1&&
        receipts_command92(s,enabled,166,OPPONENT2922_SCHEMA)==1;
}
#ifndef OPPONENT2922_HOST
static P clean(P p){return p&0x00fffffffffffffful;}
__attribute__((used)) int opponent2922_enabled(P b){
 if(difficulty2918_current(b)==DIFFICULTY2918_NO_WORLD)return 0;
 P kernel=((P(*)(void))(b+0x1dcb3c))();
 P world=kernel?clean(((P(*)(P,const char*))(b+0x1dd674))(kernel,"Battle")):0;
 if(!world||clean(*(P*)(world+8))!=clean(kernel)||*(U*)(world+0x1f4)!=2||*(unsigned char*)(world+0x254))return 0;
 Receipts92*s=(void*)(b+JL_RECEIPTS92);if(s->loading)return 0;
 const Receipt92*r=receipts_lookup92(&s->live,key(2,*(U*)(world+0x1f8)));
 return r&&r->lo==1&&r->hi==OPPONENT2922_SCHEMA;
}
__attribute__((used)) int opponent2922_active(P b){return opponent2922_enabled(b);}
#endif
