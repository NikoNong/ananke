/* 需求H 国策：引擎绑定。只用已跑通的原生通路：
 *  - 资源：actions92 资源事务（253 / 回合开始结算窗口 next_turn_settlement，242–244 扣、250–252 加、232/233）。
 *  - 状态：receipts92 世界账本（随世界存档），不新增存档字段、不新增内存段。
 *  - 士气：提交之后逐部队调用 Lua EW6_CrownlessPolicyMorale195 → EW6_Morale.add（受 floorFor 下限保护）。
 * 2.9.22：拟人征服 AI 经独立正常回合入口选择，沿用相同账本、费用和副作用。
 * 普通 AI 与旧档不自动启用；玩家入口仍不接受 AI。 */
#include "policy195.h"
#include "actions92.h"
#include "entities92.h"
#include "turns92.h"
#include "battle72.h"
#include "opponent2922.h"
#include "history92.h"
#include "undo178.h"
static R92P clean195(R92P p){return p&0x00fffffffffffffful;}
static int valid195(R92P p){p=clean195(p);return p>=65536ul&&!(p&7ul);}
static R92P ptr195(R92P p,R92U off){return valid195(p)?clean195(*(R92P *)(clean195(p)+off)):0;}
static Receipts92 *store195(R92P b){return (void *)(b+JL_RECEIPTS92);}
static R92U balance195(R92P c,R92U i){return *(R92U *)(c+0x70+i*4)^0x7ead3u;}
static const Receipt92 *row195(const Receipts92 *s,R92U owner,R92U field){
 return receipts_lookup92(&s->live,(ReceiptKey92){P195_DOMAIN_ID,owner,0,field});
}
static int put195(Receipts92 *s,R92U owner,R92U field,R92U lo,R92U hi){
 return receipts_command92(s,P195_DOMAIN_ID,162,field)==1&&receipts_command92(s,owner,163,0)==1&&
  receipts_command92(s,lo,166,hi)==1;
}
/* Keep the mode restriction in the engine, not just in the button. Old
 * campaign receipts remain stored for preservation but cannot grant effects,
 * charge resources or be refreshed in a story battle. */
__attribute__((used)) int policy_scope195(R92P country,R92P b){
 R92P c=clean195(country);if(!valid195(c)||store195(b)->loading)return 0;
 R92P kernel=clean195(((R92P(*)(void))(b+0x1dcb3c))());
 if(!valid195(kernel)||((R92U(*)(R92P,const char*))(b+0x1ddc9c))(kernel,"BattleMode")!=2)return 0;
 R92P world=clean195(((R92P(*)(R92P,const char*))(b+0x1dd674))(kernel,"Battle"));
 return valid195(world)&&ptr195(world,8)==kernel&&*(R92U*)(world+0x1f4)==2&&
  !*(unsigned char*)(world+0x254)&&valid195(ptr195(world,0x288))&&ptr195(c,0x3e0)==ptr195(world,0x288);
}
int policy_state195(R92P c,PolicyState195 *st,R92U *seq,R92P b){
 Receipts92 *s=store195(b);*st=(PolicyState195){0};*seq=0;
 c=clean195(c);if(!valid195(c)||s->loading||!policy_scope195(c,b))return 0;
 R92U owner=turns_native92(c,184,0,b);*seq=turns_native92(c,181,0,b);
 if(!owner||!*seq)return 0;
 const Receipt92 *r1=row195(s,owner,1),*r2=row195(s,owner,2);
 policy_decode195(st,r1!=0,r1?r1->lo:0,r1?r1->hi:0,r2!=0,r2?r2->lo:0,r2?r2->hi:0);
 return 1;
}
/* 计数类收据：读旧值 +1；溢出时保持不变（只是统计，不影响规则）。 */
static int bump195(Receipts92 *s,R92U owner,R92U field,int high){
 const Receipt92 *r=row195(s,owner,field);R92U lo=r?r->lo:0,hi=r?r->hi:0;
 if(high){if(hi<R92_MAX)hi++;}else if(lo<R92_MAX)lo++;
 return put195(s,owner,field,lo,hi);
}
/* 本国部队：领土上的全部单位 + 不在本国领土上的正规单位（与 active_begin92 同一遍历法）。 */
typedef int (*Visit195)(R92P army,R92P arg,R92P b);
static int each_army195(R92P c,Visit195 visit,R92P arg,int stop,R92P b){
 Receipts92 *s=store195(b);R92U guard=0;int hits=0;
 if(!valid195(c)||s->live.count>R92_CAPACITY)return 0;
 R92P end=c+0x50,node=ptr195(c,0x58);
 for(;node&&node!=end&&guard++<32768;node=ptr195(node,8)){
  R92P area=ptr195(node,0x10),a=ptr195(area,0x128);
  if(!a||ptr195(a,0x28)!=c||ptr195(a,0xd0)!=area)continue;
  if(visit(a,arg,b)){hits++;if(stop)return hits;}
 }
 R92U limit=s->live.count;
 for(R92U i=0;i<limit&&i<R92_CAPACITY;i++){
  const Receipt92 *r=s->live.rows+i;
  if(r->key.domain!=E92_UNIT_DOMAIN||r->key.field!=2||r->hi!=1)continue;
  R92P a=entities_resolve_unit92(r->key.entity,b);
  if(!a||ptr195(a,0x28)!=c)continue;
  R92P area=ptr195(a,0xd0);
  if(!area||ptr195(area,0x120)==c||ptr195(area,0x128)!=a)continue;
  if(visit(a,arg,b)){hits++;if(stop)return hits;}
 }
 return hits;
}
/* 无可写全局：结果经调用方栈上的变量返回。 */
/* 只读预检（与 actions92 eligible92 同一组条件：有将领、将领回指本部队、在格子上、兵力>0），
 * 供面板在点「颁布」之前就给出 guoce_no_actor；真正颁布仍以原生 253 起事务为准。 */
static int actor_ok195(R92P a,R92P arg,R92P b){
 (void)arg;(void)b;R92P g=ptr195(a,0x30),area=ptr195(a,0xd0);
 return a>=65536&&!(a&7)&&ptr195(a,8)&&g&&area&&ptr195(area,0x128)==a&&ptr195(g,0xd0)==a&&*(int *)(a+0x44)>0;
}
int policy_actor_ready195(R92P c,R92P b){c=clean195(c);return c&&each_army195(c,actor_ok195,0,1,b)>0;}
static int actor_now195(R92P a,R92P out,R92P b){int t=actions_native92(a,253,0,b);if(t>0){*(R92U *)out=(R92U)t;return 1;}return 0;}
static int actor_begin195(R92P a,R92P out,R92P b){int t=actions_next_turn_settlement92(a,b);if(t>0){*(R92U *)out=(R92U)t;return 1;}return 0;}
static int morale_one195(R92P a,R92P code,R92P b){
 B72P args[2]={a,code};int ok=0;
 return battle_lua92("EW6_CrownlessPolicyMorale195",args,2,&ok,b)==1&&ok;
}
/* stage: 1 颁布时，2 加成阶段回合开始，3 负面阶段回合开始。 */
static void morale195(R92P c,R92U policy,R92U weak,R92U stage,R92P b){
 R92U bits=policy_morale_bits195(policy,weak),need=stage==1?1u:stage==2?2u:4u;
 if(!(bits&need))return;
 each_army195(c,morale_one195,(R92P)(policy|(weak<<4)|(stage<<8)),0,b);
}
static R92U enact195(R92P c,R92U policy,R92U weak,int discount,int ai,R92P b){
 Receipts92 *s=store195(b);c=clean195(c);
 if(!valid195(c)||policy<1||policy>P195_POLICY_COUNT||weak>1)return P195_FAULT;
 if(s->loading||s->activeToken||!actions_idle92(b))return P195_FAULT;
 if(!!*(unsigned char *)(c+0x138)!=!!ai||turns_native92(c,182,0,b)!=2)return P195_TURN;
 if(ai&&(!opponent2922_enabled(b)||!turns_begin_settling92(c,b)))return P195_TURN;
 PolicyState195 st;R92U seq;
 if(!policy_state195(c,&st,&seq,b))return P195_TURN;
 R92U why=policy_can_enact195(&st,seq);if(why)return why;
 R92U cost[3];policy_cost195(policy,weak,discount,cost);
 for(R92U i=0;i<3;i++)if(balance195(c,i)>2147483647u||balance195(c,i)<cost[i])return P195_SHORT;
 R92U owner=turns_native92(c,184,0,b);
 R92U token=0;
 if(!each_army195(c,ai?actor_begin195:actor_now195,(R92P)&token,1,b)||!token)return P195_ACTOR;
 int ok=1;
 for(R92U i=0;i<3&&ok;i++)if(cost[i])ok=actions_native92(token,242+i,cost[i],b)==1;
 R92U kind,amount;int gain;
 /* 颁布当回合即算加成第 1 回合，立即结算一次。 */
 if(ok&&policy_tick195(policy,weak,P195_BONUS,&kind,&amount,&gain)&&gain)
  ok=actions_native92(token,250+kind,amount,b)>0;
 ok=ok&&put195(s,owner,1,policy|(weak<<4),seq)&&put195(s,owner,2,seq,0)&&
  bump195(s,owner,3,0)&&bump195(s,owner,10+policy,0);
 if(!ok){actions_native92(token,233,0,b);return P195_FAULT;}
 if(actions_native92(token,232,0,b)!=1)return P195_FAULT;
 morale195(c,policy,weak,1,b);
 if(policy_morale_bits195(policy,weak)&2u)morale195(c,policy,weak,2,b);
 return P195_OK;
}
R92U policy_enact195(R92P c,R92U policy,R92U weak,int discount,R92P b){
 return enact195(c,policy,weak,discount,0,b);
}
static int ai_ready195(R92P c,R92P b){
 Receipts92*s=store195(b);c=clean195(c);
 return valid195(c)&&valid195(ptr195(c,8))&&valid195(ptr195(c,0x3e0))&&*(unsigned char*)(c+0x138)&&
  !s->loading&&!s->activeToken&&history_ready92(b)&&actions_idle92(b)&&battle_idle72(b)&&
  !undo_in_progress178(b)&&opponent2922_enabled(b)&&turns_begin_settling92(c,b);
}
int policy_ai_attempt195(R92P c,R92P b){
 c=clean195(c);if(!ai_ready195(c,b))return 0;
 PolicyState195 st;R92U seq=0;if(!policy_state195(c,&st,&seq,b)||policy_can_enact195(&st,seq))return 0;
 Receipts92*s=store195(b);R92U owner=turns_native92(c,184,0,b);
 const Receipt92*last=row195(s,owner,5);
 if(!owner||(last&&(last->hi||last->lo>=seq)))return 0;
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 if(!put195(s,owner,5,seq,0)||receipts_command92(s,token,168,0)!=1){receipts_command92(s,token,169,0);return 0;}
 return 1;
}
R92U policy_ai_enact195(R92P c,R92U policy,R92P b){
 c=clean195(c);if(!ai_ready195(c,b))return P195_TURN;
 R92U owner=turns_native92(c,184,0,b),seq=turns_native92(c,181,0,b);
 const Receipt92*attempt=row195(store195(b),owner,5);
 if(!attempt||attempt->lo!=seq||attempt->hi)return P195_TURN;
 R92P kernel=((R92P(*)(void))(b+0x1dcb3c))();
 return enact195(c,policy,policy_weak_now195(kernel,c,b),policy_discount195(c,policy,b),1,b);
}
void policy_begin195(R92P c,R92P b){
 Receipts92 *s=store195(b);c=clean195(c);
 if(!c||s->loading||s->activeToken)return;
 PolicyState195 st;R92U seq;
 if(!policy_state195(c,&st,&seq,b)||!st.valid||st.settledSeq>=seq)return;
 R92U phase=policy_phase195(&st,seq,0);
 if(phase==P195_NONE)return;
 R92U owner=turns_native92(c,184,0,b),kind,amount;int gain;
 int resource=policy_tick195(st.policy,st.weak,phase,&kind,&amount,&gain);
 R92U token=0;int viaAction=0,ok=1;
 if(resource&&each_army195(c,actor_begin195,(R92P)&token,1,b)&&token)viaAction=1;
 if(!token)token=receipts_command92(s,s->live.revision,161,0);
 if(!token)return;
 if(viaAction){
  if(gain)ok=actions_native92(token,250+kind,amount,b)>0;
  else{
   /* 扣到 0 为止，不欠账。 */
   R92U have=balance195(c,kind);if(have>2147483647u)have=0;
   R92U take=amount<have?amount:have;
   if(take)ok=actions_native92(token,242+kind,take,b)==1;
  }
 }else if(resource)ok=bump195(s,owner,4,0);
 ok=ok&&put195(s,owner,2,seq,st.clearedSeq);
 if(viaAction){
  if(!ok){actions_native92(token,233,0,b);return;}
  if(actions_native92(token,232,0,b)!=1)return;
 }else{
  if(!ok||receipts_command92(s,token,168,0)!=1){receipts_command92(s,token,169,0);return;}
 }
 morale195(c,st.policy,st.weak,phase==P195_BONUS?2:3,b);
}
/* 晋升（CardSettings 1005，BuffSettings Type 108）原效果全部执行完后调用。
 * 国家级：对任意一支己方部队用一张晋升，清掉本国这道国策余下的全部负面回合。弱国不可净化。 */
void policy_promotion195(R92P area,R92P b){
 Receipts92 *s=store195(b);
 if(!area||s->loading||s->activeToken)return;
 R92P a=clean195(((R92P (*)(R92P))(b+0x1f0774))(clean195(area)));
 R92P c=ptr195(a,0x28);
 if(!a||!c||turns_native92(c,182,0,b)!=2)return;
 if(*(unsigned char *)(c+0x138)&&!opponent2922_enabled(b))return;
 PolicyState195 st;R92U seq;
 if(!policy_state195(c,&st,&seq,b)||!policy_can_clear195(&st,seq))return;
 R92U owner=turns_native92(c,184,0,b);
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return;
 int ok=put195(s,owner,2,st.settledSeq,seq)&&bump195(s,owner,3,1)&&bump195(s,owner,10+st.policy,1);
 if(!ok||receipts_command92(s,token,168,0)!=1)receipts_command92(s,token,169,0);
}
