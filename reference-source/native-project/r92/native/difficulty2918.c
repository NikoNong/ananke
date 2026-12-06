#include "difficulty2918_internal.h"
#include "technology2928.h"
#include "difficulty2917.h"
#include "turns92.h"
#include "opponent2922.h"
typedef R92P P;typedef R92U U;
#ifndef CROWNLESS_RECEIPTS_HOST92
static P clean(P p){return p&0x00fffffffffffffful;}
#endif
DifficultyState2918 *difficulty2918_state(P b){
#ifdef DIFFICULTY2918_HOST
 extern DifficultyState2918 *difficulty2918_host_state(P);
 DifficultyState2918*s=difficulty2918_host_state(b);
#else
 DifficultyState2918*s=(void*)(b+JL_DIFFICULTY2918);
#endif
 if(s->magic!=DIFFICULTY2918_MAGIC){unsigned char*p=(void*)s;for(U i=0;i<sizeof(*s);i++)p[i]=0;s->magic=DIFFICULTY2918_MAGIC;}
 return s;
}
/* Verified public local modes: campaign/history/custom chapter, conquest and
 * expedition. The stock fortest mode uses the same local reader. Multiplayer
 * mode4 has no negotiated difficulty; obsolete/unknown modes stay untouched. */
int difficulty2918_supported(U mode){return mode==1||mode==2||mode==3||mode==5;}
static ReceiptKey92 key(U mode,U ident){return (ReceiptKey92){DIFFICULTY2918_DOMAIN,mode,ident,1};}
static ReceiptKey92 strength_key(U mode,U ident){return (ReceiptKey92){DIFFICULTY2918_STRENGTH_DOMAIN,mode,ident,1};}
int difficulty2918_valid_bank(const ReceiptBank92 *bank){
 if(!bank||bank->count>R92_CAPACITY||!difficulty_valid2917(bank))return 0;
 U found=0,strength=0,legacy=difficulty_level2917(bank);
 for(U i=0;i<bank->count;i++){
  const Receipt92*r=bank->rows+i;if(r->key.domain!=DIFFICULTY2918_DOMAIN)continue;
  if(found++||legacy||!difficulty2918_supported(r->key.entity)||
     r->key.subject>R92_MAX||r->key.field!=1||r->lo>3||r->hi!=DIFFICULTY2918_SCHEMA||
     receipts_lookup92(bank,r->key)!=r)return 0;
 }
 for(U i=0;i<bank->count;i++){
  const Receipt92*r=bank->rows+i;if(r->key.domain!=DIFFICULTY2918_STRENGTH_DOMAIN)continue;
  const Receipt92*d=receipts_lookup92(bank,key(r->key.entity,r->key.subject));
  if(strength++||legacy||r->key.field!=1||!d||d->lo<1||d->lo>3||
     r->lo!=DIFFICULTY2918_STRENGTH_VERSION||r->hi!=DIFFICULTY2918_STRENGTH_SCHEMA||
     receipts_lookup92(bank,r->key)!=r)return 0;
 }
 return opponent2922_valid_bank(bank);
}
U difficulty2918_bank_mode(const ReceiptBank92 *bank,U mode,U ident){
 if(!difficulty2918_valid_bank(bank))return DIFFICULTY2918_NO_WORLD;
 for(U i=0;i<bank->count;i++){
  const Receipt92*r=bank->rows+i;if(r->key.domain!=DIFFICULTY2918_DOMAIN)continue;
  return r->key.entity==mode&&r->key.subject==ident?r->lo:DIFFICULTY2918_NO_WORLD;
 }
 return difficulty_level2917(bank)?DIFFICULTY2918_LEGACY_CHALLENGE:DIFFICULTY2918_NORMAL;
}
int difficulty2918_stage(Receipts92*s,U token,U mode,U ident,U choice){
 if(!s||choice>3||!difficulty2918_supported(mode)||ident>R92_MAX||
    s->reserved!=R92_ORIGIN_SCENARIO||s->activeToken!=token||!token||s->loading||
    s->live.nextEvent||!receipts_can_commit92(s,token)||!difficulty2918_valid_bank(&s->live))return 0;
 for(U i=0;i<s->live.count;i++){
  U d=s->live.rows[i].key.domain;if(d==DIFFICULTY2918_DOMAIN||d==DIFFICULTY2918_STRENGTH_DOMAIN||d==DIFFICULTY2917_DOMAIN||d==T92_DOMAIN)return 0;
 }
 for(U i=0;i<s->stagedCount;i++){
  U d=s->staged[i].key.domain;if(d==DIFFICULTY2918_DOMAIN||d==DIFFICULTY2918_STRENGTH_DOMAIN||d==DIFFICULTY2917_DOMAIN||d==T92_DOMAIN)return 0;
 }
 ReceiptKey92 k=key(mode,ident);
 if(!(receipts_command92(s,k.domain,162,k.field)==1&&
        receipts_command92(s,k.entity,163,k.subject)==1&&
        receipts_command92(s,choice,166,DIFFICULTY2918_SCHEMA)==1))return 0;
 if(!choice)return 1;
 /* Pair the version with the initial difficulty transaction. Restored worlds
  * never enter this path, and no subsequent transaction may add the version. */
 k=strength_key(mode,ident);
 return receipts_command92(s,k.domain,162,k.field)==1&&
        receipts_command92(s,k.entity,163,k.subject)==1&&
        receipts_command92(s,DIFFICULTY2918_STRENGTH_VERSION,166,DIFFICULTY2918_STRENGTH_SCHEMA)==1;
}
void difficulty2918_clear_world(P b){DifficultyState2918*s=difficulty2918_state(b);s->world=0;s->worldReady=s->worldMode=s->worldIdent=s->worldChoice=s->worldHasRecord=0;}
#ifndef CROWNLESS_RECEIPTS_HOST92
U difficulty2918_load_begin(P world,U compactMode,P b){
 (void)world;difficulty2918_clear_world(b);
 return compactMode&1u?difficulty2918_setting(b):DIFFICULTY2918_NO_WORLD;
}
int difficulty2918_load_finish(P world,U compactMode,int success,U choice,P b){
 if(!success){difficulty2918_clear_world(b);return 0;}
 world=clean(world);if(!world)return 0;
 U mode=*(U*)(world+0x1f4),ident=*(U*)(world+0x1f8);
 Receipts92*rs=(void*)(b+JL_RECEIPTS92);
 if((compactMode&1u)&&difficulty2918_supported(mode)){
  U token=(U)receipts_command92(rs,rs->live.revision,161,0);
  U opponent=mode==2&&!*(unsigned char*)(world+0x254)?opponent2922_preference(b):0;
  if(!token||!difficulty2918_stage(rs,token,mode,ident,choice)||
     !opponent2922_stage(rs,token,mode,ident,opponent)||
     !technology_stage2928(world,rs,token,b)||receipts_command92(rs,token,168,0)!=1){
   if(token&&rs->activeToken==token)receipts_command92(rs,token,169,0);
   difficulty2918_clear_world(b);return 0;
  }
 }
 if(!technology_activate2928(world,b)){difficulty2918_clear_world(b);return 0;}
 U actual=difficulty2918_bank_mode(&rs->live,mode,ident);
 if(actual==DIFFICULTY2918_NO_WORLD){difficulty2918_clear_world(b);return 0;}
 DifficultyState2918*s=difficulty2918_state(b);s->world=world;s->worldMode=mode;s->worldIdent=ident;s->worldChoice=actual;
 s->worldHasRecord=receipts_lookup92(&rs->live,key(mode,ident))?1u:0u;s->worldReady=1;return 1;
}
__attribute__((used)) U difficulty2918_current(P b){
 DifficultyState2918*s=difficulty2918_state(b);if(!s->worldReady||!s->world)return DIFFICULTY2918_NO_WORLD;
 P kernel=clean(((P(*)(void))(b+0x1dcb3c))());
 P world=kernel?clean(((P(*)(P,const char*))(b+0x1dd674))(kernel,"Battle")):0;
 if(!world||world!=s->world||clean(*(P*)(world+8))!=kernel||
    *(U*)(world+0x1f4)!=s->worldMode||*(U*)(world+0x1f8)!=s->worldIdent)return DIFFICULTY2918_NO_WORLD;
 Receipts92*rs=(void*)(b+JL_RECEIPTS92);if(rs->loading)return DIFFICULTY2918_NO_WORLD;
 const Receipt92*r=receipts_lookup92(&rs->live,key(s->worldMode,s->worldIdent));
 if(s->worldHasRecord)return r&&r->lo==s->worldChoice&&r->hi==DIFFICULTY2918_SCHEMA?s->worldChoice:DIFFICULTY2918_NO_WORLD;
 if(r)return DIFFICULTY2918_NO_WORLD;
 U old=difficulty_level2917(&rs->live)?DIFFICULTY2918_LEGACY_CHALLENGE:DIFFICULTY2918_NORMAL;
 return old==s->worldChoice?old:DIFFICULTY2918_NO_WORLD;
}
__attribute__((used)) U difficulty2918_ai_profile(P b){
 DifficultyState2918*s=difficulty2918_state(b);if(!difficulty2918_supported(s->worldMode))return 0;
 U mode=difficulty2918_current(b);
 if(mode>3||!s->world||*(unsigned char*)(s->world+0x254))return 0;
 return mode;
}
__attribute__((used)) U difficulty2918_strength_ruleset(P b){
 U choice=difficulty2918_ai_profile(b);if(choice<1||choice>3)return 0;
 DifficultyState2918*s=difficulty2918_state(b);Receipts92*rs=(void*)(b+JL_RECEIPTS92);
 const Receipt92*r=receipts_lookup92(&rs->live,strength_key(s->worldMode,s->worldIdent));
 return r&&r->lo==DIFFICULTY2918_STRENGTH_VERSION&&r->hi==DIFFICULTY2918_STRENGTH_SCHEMA?r->lo:0;
}
#endif
