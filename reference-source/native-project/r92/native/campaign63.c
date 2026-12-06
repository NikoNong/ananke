#include "raven_orders138.h"
/* Per-world strategy state. Only the additional state is shared with Android;
 * no JNI thread accesses a live engine object or changes a country field. */
#include "campaign63.h"
#include "campaign63_defs.h"
#include "battle72.h"
#include "receipts92.h"
#include "difficulty2918_internal.h"
#include "enemy_strength2918.h"
#include "turns92.h"
#include "entities92.h"
#include "progression104.h"
#include "progression_data104.h"
#include "actions92.h"
#include "active92.h"
#include "policy195.h"
#include "history92.h"
#include "counter92.h"
#include "world105.h"
#include "harbor_events136.h"
extern unsigned crownless_mechanic92(unsigned long,unsigned long);
static int enter(Campaign63 *s){C63U expected=0;return __atomic_compare_exchange_n(&s->lock,&expected,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);}
static void leave(Campaign63 *s){__atomic_store_n(&s->lock,0,__ATOMIC_RELEASE);}
static void lifecycle_enter(Campaign63 *s){while(!enter(s)){
#if defined(__aarch64__)
 __asm__ volatile("yield");
#endif
}}
static void zero(C63U *v){for(C63U i=0;i<C63_WORDS;i++)v[i]=0;}
static int ready(Campaign63 *s){return s&&s->magic==C63_MAGIC&&s->version==C63_VERSION;}
static C63U pop(C63U x){C63U n=0;while(x){n+=x&1;x>>=1;}return n;}
static void advance(Campaign63 *s){C63U e=s->epoch+1;if(!e||e>0x7fffffffu)e=1;s->epoch=e;}
static void init(Campaign63 *s){s->magic=C63_MAGIC;s->version=C63_VERSION;advance(s);zero(s->v);s->killCount=0;s->killRound=0;}
Campaign63 *campaign_state63(C63P b){return (void *)(b+C63_OFFSET);}
void campaign_clear63(C63P b){Campaign63 *s=campaign_state63(b);/* JNI holds this lock only for bounded integer writes. Never skip a world reset. */lifecycle_enter(s);init(s);leave(s);
#ifndef TTZL_HOST63
 battle_clear72(b);
 receipts_clear92(b);
 turns_clear92(b);
 entities_clear92(b);
 actions_clear92(b);
 active_clear92(b);
 history_clear92(b);
#endif
}
static C63U elapsed(const C63U *v){return v[C_ROUND]>=v[C_START]?v[C_ROUND]-v[C_START]:0;}
static void achievements(Campaign63 *s){C63U *v=s->v;const C63U rewards[6]=C63_REWARDS;int done[6]={v[C_KILLS]>=C63_TARGET0,v[C_MIXED]>=C63_TARGET1,v[C_GUARD_DAYS]>=C63_TARGET2,pop(v[C_GENERAL_MASK])>=C63_TARGET3,v[C_KILLS]>=C63_TARGET4,v[C_RANGED_KILLS]>=C63_TARGET5};for(C63U i=0;i<6;i++)if(done[i]&&!(v[C_CLAIMED]&(1u<<i))){v[C_CLAIMED]|=1u<<i;v[C_MERIT]+=rewards[i];v[C_TOTAL_MERIT]+=rewards[i];v[C_NOTICES]|=1u<<i;}}
static void expire(C63U *v){const C63U at[3]=C63_EVENT_AT;C63U age=elapsed(v);for(C63U i=0;i<3;i++)if(!v[C_EVENT0+i]&&age>=at[i]+C63_EVENT_WINDOW)v[C_EVENT0+i]=4;if(v[C_ACTIVE_EVENT]&&v[C_ROUND]>=v[C_EVENT_UNTIL]){v[C_ACTIVE_EVENT]=0;v[C_EVENT_UNTIL]=0;}}
int campaign_sync63(Campaign63 *s,C63U scenario,C63U country,C63U round,int enabled){
 if(!s||scenario<1||scenario>=1000000||country<1||country>=1048576||round>1000000||!enter(s))return 0;
 if(!ready(s))init(s);
 if(!enabled){if(s->v[C_SCENARIO]){zero(s->v);advance(s);}leave(s);return 0;}
 C63U *v=s->v;
 if(v[C_SCENARIO]!=scenario||v[C_COUNTRY]!=country){zero(v);v[C_SCENARIO]=scenario;v[C_COUNTRY]=country;v[C_START]=v[C_ROUND]=round;v[C_ROUTE]=1;s->killCount=0;advance(s);}
 if(round<v[C_ROUND]){leave(s);return 0;}
 if(v[C_RESERVED19]){v[C_START]=round;v[C_RESERVED19]=0;}
 v[C_ROUND]=round;expire(v);achievements(s);leave(s);return 1;
}
__attribute__((used)) int campaign_action63(Campaign63 *s,C63U epoch,C63U action,C63U choice){
 if(!ready(s)||choice<1||choice>3||!enter(s))return 0;
 C63U *v=s->v;int result=0;
 if(s->epoch!=epoch||!v[C_SCENARIO]){leave(s);return -1;}
 if(action==1){if(!v[C_CHOSEN]){v[C_ROUTE]=choice;v[C_CHOSEN]=1;result=1;}else result=-2;}
 else if(action==2){if(v[C_DOCTRINE])result=-2;else if(v[C_MERIT]<C63_COST2)result=-3;else{v[C_DOCTRINE]=choice;v[C_MERIT]-=C63_COST2;result=1;}}
 else if(action==3){if(v[C_LEGACY])result=-2;else if(!v[C_DOCTRINE]||v[C_MERIT]<C63_COST3||elapsed(v)<C63_PHASE3)result=-3;else{v[C_LEGACY]=choice;v[C_MERIT]-=C63_COST3;result=1;}}
 else if(action>=10&&action<=12){C63U i=action-10;const C63U at[3]=C63_EVENT_AT;C63U age=elapsed(v);if(v[C_EVENT0+i])result=-2;else if(age<at[i]||age>=at[i]+C63_EVENT_WINDOW)result=-4;else{v[C_EVENT0+i]=choice;if(choice!=3){v[C_ACTIVE_EVENT]=i*3+choice;v[C_EVENT_UNTIL]=v[C_ROUND]+C63_EVENT_DURATION;}result=1;}}
 leave(s);return result;
}
__attribute__((used)) int campaign_snapshot63(Campaign63 *s,C63U *out){if(!out||!ready(s)||!enter(s))return 0;out[0]=s->epoch;for(C63U i=0;i<C63_WORDS;i++)out[i+1]=s->v[i];leave(s);return 1;}
int campaign_event63(Campaign63 *s,C63U kind,C63P unit,C63U bits){
 if(!ready(s)||unit<65536||bits>4095||!enter(s))return 0;C63U *v=s->v;C63U type=bits&255u;if(!v[C_SCENARIO]||type<1||type>6){leave(s);return 0;}
 if(kind==1){
  if(s->killRound!=v[C_ROUND]+1){s->killRound=v[C_ROUND]+1;s->killCount=0;}
  for(C63U i=0;i<s->killCount;i++)if(s->killed[i]==unit){leave(s);return 0;}
  if(s->killCount>=1024){leave(s);return 0;}s->killed[s->killCount++]=unit;
  if(v[C_KILLS]<1000000)v[C_KILLS]++;
  if((type==3||type==4)&&v[C_RANGED_KILLS]<1000000)v[C_RANGED_KILLS]++;
 }else if(kind==2){
  if(v[C_MIX_STAMP]!=v[C_ROUND]+1){v[C_MIX_STAMP]=v[C_ROUND]+1;v[C_MIX_MASK]=0;}
  v[C_MIX_MASK]|=1u<<(type-1);if((v[C_MIX_MASK]&7u)==7u)v[C_MIXED]=1;
  if(bits&512u)v[C_GENERAL_MASK]|=1u<<(type-1);
  if((bits&256u)&&v[C_LASTGUARD]!=v[C_ROUND]+1){v[C_LASTGUARD]=v[C_ROUND]+1;if(v[C_GUARD_DAYS]<1000000)v[C_GUARD_DAYS]++;}
 }else{leave(s);return 0;}
 achievements(s);leave(s);return 1;
}
int campaign_valid63(const C63U *v){
 if(!v[C_SCENARIO]||v[C_SCENARIO]>=1000000||!v[C_COUNTRY]||v[C_COUNTRY]>=1048576||v[C_ROUND]>1000000||v[C_START]>v[C_ROUND]||v[C_ROUTE]<1||v[C_ROUTE]>3||v[C_CHOSEN]>1||v[C_DOCTRINE]>3||v[C_LEGACY]>3||v[C_MERIT]>C63_MAX_MERIT||v[C_TOTAL_MERIT]>C63_MAX_MERIT||(v[C_CLAIMED]&~63u)||v[C_KILLS]>1000000||v[C_MIXED]>1||v[C_GUARD_DAYS]>1000000||(v[C_GENERAL_MASK]&~63u)||v[C_STRIKES]||v[C_RANGED_KILLS]>v[C_KILLS]||v[C_LASTGUARD]>v[C_ROUND]+1||(v[C_MIX_MASK]&~63u)||v[C_MIX_STAMP]>v[C_ROUND]+1||v[C_ACTIVE_EVENT]>8||v[C_ACTIVE_EVENT]==3||v[C_ACTIVE_EVENT]==6||v[C_EVENT_UNTIL]>v[C_ROUND]+C63_EVENT_DURATION||(v[C_NOTICES]&~63u))return 0;
 for(C63U i=0;i<3;i++)if(v[C_EVENT0+i]>4)return 0;
 for(C63U i=27;i<C63_WORDS;i++)if(v[i])return 0;
 if(v[C_RESERVED19]>1)return 0;
 C63U earned=0;const C63U rewards[6]=C63_REWARDS;for(C63U i=0;i<6;i++)if(v[C_CLAIMED]&(1u<<i))earned+=rewards[i];
 return earned==v[C_TOTAL_MERIT]&&v[C_MERIT]+(v[C_DOCTRINE]?C63_COST2:0)+(v[C_LEGACY]?C63_COST3:0)==earned&&(!v[C_LEGACY]||v[C_DOCTRINE]);
}

#ifndef TTZL_HOST63
static int identity(C63P b){void *(*open)(const char *,const char *)=(void *)(b+0x1757438);C63P (*read)(void *,C63P,C63P,void *)=*(void **)(b+0x8efe50);int (*close)(void *)=*(void **)(b+0x8f2008);void *f=open("ttzl-junlue.id","rb");if(!f)return 0;unsigned char s[9]={0};C63P n=read(s,1,9,f);close(f);const unsigned char wanted[8]={'J','L','2','6','J','L','I','D'};if(n!=8)return 0;for(C63U i=0;i<8;i++)if(s[i]!=wanted[i])return 0;return 1;}
/* The upstream archive-version gate pins eleven main-library instructions.
 * Four are deliberately replaced by Crownless lifecycle wrappers. Verify
 * those exact local targets plus every untouched upstream instruction before
 * reporting compatibility; the upstream greenbox resolver must also pass.
 * Unknown/missing hooks remain unavailable. No archive validation is skipped. */
extern void campaign_save_entry63(void),campaign_load_entry63(void);
extern void identity_army_ctor_entry92(void),identity_army_dtor_entry92(void);
static int archive_branch2917(C63P b,C63U at,C63P expected){
 C63U word=*(const C63U *)(b+at);
 if((word&0xfc000000u)!=0x14000000u)return 0;
 long delta=(long)((int)(word<<6)>>6)*4;
 return b+at+delta==expected;
}
__attribute__((used)) int archive_available2917(C63P b){
 static const C63U original[][2]={
  {0x1f7c7c,0x14573661},{0x1f7f1c,0x15f87fcb},
  {0x1ac101c,0x94000230},{0x1ac18dc,0x17f40c09},
  {0x1ac15f8,0x940000ba},{0x1ac18e0,0x17f40d08},
  {0x184bcec,0x97fde6c5}};
 for(C63U i=0;i<sizeof(original)/sizeof(original[0]);i++)
  if(*(const C63U *)(b+original[i][0])!=original[i][1])return 0;
 if(!archive_branch2917(b,0x1b0cf4,(C63P)campaign_save_entry63)||
    !archive_branch2917(b,0x1af614,(C63P)campaign_load_entry63)||
    !archive_branch2917(b,0x1f4a48,(C63P)identity_army_ctor_entry92)||
    !archive_branch2917(b,0x1f4a94,(C63P)identity_army_dtor_entry92))return 0;
 return ((int (*)(void))(b+0x17c4600))()?615:0;
}
int campaign_native63(C63P a,C63U op,C63U value,C63P b){
 if(op==178)return !a&&!value?archive_available2917(b):0;
 if(op>=273&&op<=287)return harbor_native136(a,op,value,b);
 if(op==288)return value?0:policy_scope195(a,b);
 if(op>=254&&op<=262)return history_native92(a,op,value,b);
 if(op==264||op==265)return active_area_native92(a,op,value,b);
 if(op==263)return value?0:counter_ready92(a,b);
 if(op==266||op==267||op==271)return battle_control72(a,op,value,b);
 if((op>=230&&op<=253)||op==272)return actions_native92(a,op,value,b);
 if(op>=186&&op<=196)return entities_native92(a,op,value,b);
 if(op>=210&&op<=226)return entities_native92(a,op,value,b);
 if(op==268)return P104_ENABLED&&!a&&!value?P104_SCHEMA:0;
 if(op==269)return progression_unit104(a,value,b);
 if(op==270)return !a&&!value?progression_snapshot104(b):0;
 if(op>=181&&op<=185)return turns_native92(a,op,value,b);
 if(op==180)return value?0:(int)crownless_mechanic92(a,b);
 if(op>=160&&op<=177)return receipts_native92(a,op,value,b);
 if(op>=72&&op<=94)return battle_control72(a,op,value,b);
 Campaign63 *s=campaign_state63(b);if(op==0)return C63_VERSION;
 if(op==1){C63U scenario=a/1048576ul,country=a%1048576ul;int enabled=ready(s)&&s->v[C_SCENARIO]==scenario&&s->v[C_COUNTRY]==country?1:identity(b);return campaign_sync63(s,scenario,country,value,enabled);}
 if(op==2){C63U out[C63_WORDS+1];if(value>C63_WORDS||!campaign_snapshot63(s,out))return 0;return out[value];}
 if(op==3||op==4)return campaign_event63(s,op-2,a,value);
 if(op==5){if(!ready(s)||!enter(s))return 0;C63U *v=s->v;C63U age=elapsed(v);C63U packed=v[C_SCENARIO]?(v[C_ROUTE]|v[C_DOCTRINE]<<3|v[C_LEGACY]<<6|v[C_ACTIVE_EVENT]<<9|(age>=C63_PHASE3?2u:age>=C63_PHASE2?1u:0u)<<13):0;leave(s);return packed;}
 return 0;
}
__attribute__((used)) int campaign_open63(void *kernel,C63P b){if(!kernel)return 0;C63U (*get)(void *,const char *)=(void *)(b+0x1ddc9c);if(get(kernel,"BattleMode")!=2)return 0;Campaign63 *s=campaign_state63(b);C63U mode=get(kernel,"BattleIdent"),country=get(kernel,"PlayerCountryID");/* Opening alone earns nothing and cannot treat an old turn-90 save as 90 new turns. */int known=ready(s)&&s->v[C_SCENARIO]==mode&&s->v[C_COUNTRY]==country;int enabled=identity(b);if(known&&enabled)return 1;C63U round=known?s->v[C_ROUND]:0;int result=campaign_sync63(s,mode,country,round,enabled);if(result&&!known&&enter(s)){s->v[C_RESERVED19]=1;leave(s);}return result;}
extern C63P roster_save_world61(C63P,C63U *,C63U,C63P);
extern int roster_load_world_reason61(C63P,const unsigned char *,C63U,C63U,C63U,C63P,C63U *);
extern void crownless_trace161(unsigned,unsigned,unsigned);
extern C63U entities_load_detail92(C63P);
static C63U word(const unsigned char *p){return (C63U)p[0]|(C63U)p[1]<<8|(C63U)p[2]<<16|(C63U)p[3]<<24;}
static void put(unsigned char *p,C63U v){for(C63U i=0;i<4;i++)p[i]=(unsigned char)(v>>(8*i));}
static C63U hash(const unsigned char *p,C63U n){C63U h=2166136261u;for(C63U i=0;i<n;i++)h=(h^p[i])*16777619u;return h;}
#include "east95_route_select.inc"
static const unsigned char magic[8]={'J','L','C','6','3','S','A','V'};
static C63P campaign_save_legacy63(C63P world,C63U *size,C63U mode,C63P b){
 C63P raw=roster_save_world61(world,size,mode,b);if(!raw||!size||!*size||(mode&1))return raw;
 C63U snapshot[C63_WORDS+1];Campaign63 *state=campaign_state63(b);if(!ready(state))return raw;if(!campaign_snapshot63(state,snapshot))goto fail;if(!snapshot[1])return raw;
 if(*size<136||*size>40u*1024*1024||!campaign_valid63(snapshot+1))goto fail;
 C63U old=*size,bytes=C63_WORDS*4;unsigned char *out=((void *(*)(C63P))(b+0x1770c00))((C63P)old+bytes+32);if(!out)goto fail;
 for(C63U i=0;i<old;i++)out[i]=((unsigned char *)raw)[i];for(C63U i=0;i<C63_WORDS;i++)put(out+old+i*4,snapshot[i+1]);unsigned char *f=out+old+bytes;for(C63U i=0;i<8;i++)f[i]=magic[i];put(f+8,1);put(f+12,old);put(f+16,bytes);put(f+20,hash(out,136));put(f+24,hash(out+old,bytes));put(f+28,0);*size=old+bytes+32;((void (*)(C63P))(b+0x1580f0))(raw);return (C63P)out;
 fail:*size=0;((void (*)(C63P))(b+0x1580f0))(raw);return 0;
}
static int campaign_load_legacy63(C63P world,const unsigned char *raw,C63U size,C63U mode,C63U flags,C63P b,C63U *why){
 C63U v[C63_WORDS],old=size;int tagged=0;
 if(raw&&size>=32){const unsigned char *f=raw+size-32;tagged=1;for(C63U i=0;i<8;i++)if(f[i]!=magic[i])tagged=0;if(tagged){old=word(f+12);if(word(f+8)!=1||word(f+28)||old<136||old>size-32||size-old-32!=C63_WORDS*4||word(f+16)!=C63_WORDS*4||hash(raw,136)!=word(f+20)||hash(raw+old,C63_WORDS*4)!=word(f+24)){*why=13;return 0;}for(C63U i=0;i<C63_WORDS;i++)v[i]=word(raw+old+i*4);if(!campaign_valid63(v)){*why=13;return 0;}}}
 int result=roster_load_world_reason61(world,raw,old,mode,flags,b,why);if(!result)return result;
 Campaign63 *s=campaign_state63(b);lifecycle_enter(s);init(s);if(tagged&&identity(b))for(C63U i=0;i<C63_WORDS;i++)s->v[i]=v[i];leave(s);return result;
}
C63P campaign_save63(C63P world,C63U *size,C63U mode,C63P b){
 /* R177: refusals are logged (event save_refused); behaviour is unchanged. */
 if(!(mode&1)){C63U code=!battle_idle72(b)?1:!turns_save_allowed92(b)?2:!entities_save_allowed92(b)?3:!actions_save_allowed92(b)?4:!history_save_allowed92(b)?5:!raven_orders_idle138(b)?6:0;
  if(code){crownless_trace161(17,code,mode);if(size)*size=0;return 0;}}
 C63P raw=campaign_save_legacy63(world,size,mode,b);
 if(!(mode&1)&&!raw)crownless_trace161(17,7,mode);
 if(!(mode&1)&&(!entities_save_allowed92(b)||!actions_save_allowed92(b)||!history_save_allowed92(b))){
  crownless_trace161(17,8,mode);
  if(raw)((void (*)(C63P))(b+0x1580f0))(raw);
  if(size)*size=0;
  return 0;
 }
 raw=battle_wrap_save72(raw,size,mode,b);
 if(!(mode&1)&&!raw)crownless_trace161(17,9,mode);
 C63P out=receipts_save92(raw,size,mode,b);
 if(!(mode&1)&&raw&&!out)crownless_trace161(17,10,mode);
 return out;
}
static C63U footer63(const unsigned char *raw,C63U size){
 if(!raw||size<32)return 0;const unsigned char *f=raw+size-32;
 if(f[0]=='C'&&f[1]=='W'&&f[2]=='R'&&f[3]=='9'&&f[4]=='2')return 1;
 if(f[0]=='J'&&f[1]=='L'&&f[2]=='B'&&f[3]=='7'&&f[4]=='2')return 2;
 if(f[0]=='J'&&f[1]=='L'&&f[2]=='C'&&f[3]=='6'&&f[4]=='3')return 3;
 if(f[0]=='J'&&f[1]=='L'&&f[2]=='R'&&f[3]=='6'&&f[4]=='1')return 4;
 return 0;
}
/* R177: every refusal records event load_reason (code, detail). The checks
 * and their order are unchanged; code 0 means the Crownless layers accepted. */
extern void rep_history_load_begin2934(C63P,C63P);
extern int rep_history_load_finish2934(C63P,C63U,int,C63P);
int campaign_load63(C63P world,const unsigned char *raw,C63U size,C63U mode,C63U flags,C63P b){
 BattleLedger72 ledger;C63U old,withoutReceipts,why=0,detail=0,choice=DIFFICULTY2918_NO_WORLD;int result=0;
 Receipts92 *rs=(Receipts92 *)(b+JL_RECEIPTS92);
 rep_history_load_begin2934(world,b);
 crownless_trace161(15,size,(mode&15u)|(flags&15u)<<4|footer63(raw,size)<<8);
 if(!battle_idle72(b)){why=1;goto done;}
 if(!actions_idle92(b)){why=2;goto done;}
 if(!raven_orders_idle138(b)){why=3;goto done;}
 detail=(rs->activeToken?1u:0u)|(rs->loading?2u:0u);
 if(!receipts_load_begin92(raw,size,&withoutReceipts,b)){why=4;goto done;}
 detail=0;
 if(!turns_load_candidate92(b)){receipts_load_end92(b,0);why=5;goto done;}
 if(!entities_begin_load92(b)){receipts_load_end92(b,0);why=6;goto done;}
 if(!world_valid105(&rs->pending)){why=7;}
 else if(!actions_valid_bank92(&rs->pending)){why=8;}
 else if(!active_valid_bank92(&rs->pending)){why=9;}
 else if(!history_valid_bank92(&rs->pending)){why=10;}
 else if(!counter_valid_bank92(&rs->pending)){why=11;}
 if(why){receipts_load_end92(b,0);goto done;}
 if(!battle_peel72(raw,withoutReceipts,&old,&ledger)){receipts_load_end92(b,0);why=12;goto done;}
 choice=difficulty2918_load_begin(world,mode,b);
 C63U read_size=old;
 unsigned char *expanded=old==size?east95_new_stage(world,raw,old,mode,b,&read_size):0;
 result=campaign_load_legacy63(world,expanded?expanded:raw,read_size,mode,flags,b,&why);
 east95_free(b,expanded);
 if(result&&!entities_load_ok92(b)){result=0;why=17;detail=entities_load_detail92(b);}
 if(result){battle_clear72(b);battle_restore72(b,&ledger);}
 receipts_load_end92(b,result);
 if(result&&!entities_stage_birth138(world,mode,b)){result=0;why=18;}
 /* Compact scenario mode is a new map, not an archived battle. Mark only
  * after both the complete original reader and birth binding have succeeded.
  * This transient distinction authorizes the already chosen new-game option;
  * saved worlds, failed candidates and ordinary legacy saves remain restored. */
 if(result&&(mode&1))rs->reserved=R92_ORIGIN_SCENARIO;
 if(!difficulty2918_load_finish(world,mode,result,choice,b)){if(result)why=19;result=0;}
 if(result)enemy_strength2918_world(world,mode&1,b);
 if(result)turns_clear92(b);
 if(result){actions_clear92(b);active_clear92(b);history_clear92(b);}
 done:
 if(!rep_history_load_finish2934(world,mode,result,b)){result=0;why=20;}
 if(!result&&!why)why=99;
 crownless_trace161(16,result?0:why,detail);
 return result;
}
#endif
