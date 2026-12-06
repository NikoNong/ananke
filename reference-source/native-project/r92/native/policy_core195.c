/* 需求H 国策：不碰引擎的纯逻辑。主机单测（r195/test_policy195.py）与 ARM64 共用同一份源码。 */
#include "policy195.h"
#include "policy_data195.h"
_Static_assert(P195_DOMAIN==P195_DOMAIN_ID,"policy receipt domain");
_Static_assert(P195_BONUS_TURNS==P195_BONUS_TURNS_UI,"policy bonus turns");
_Static_assert(P195_POLICIES==P195_POLICY_COUNT,"policy count");
void policy_decode195(PolicyState195 *s,int has1,R92U lo1,R92U hi1,int has2,R92U lo2,R92U hi2){
 *s=(PolicyState195){0};
 R92U p=lo1&15u,w=(lo1>>4)&1u;
 /* 不认识的写法一律当作「没有国策」：不崩溃，也不阻止重新颁布。 */
 if(!has1||p<1||p>P195_POLICIES||(lo1>>5)||!hi1)return;
 s->policy=p;s->weak=w;s->enactSeq=hi1;s->valid=1;
 if(has2){s->settledSeq=lo2;s->clearedSeq=hi2;}
}
R92U policy_phase195(const PolicyState195 *s,R92U seq,R92U *left){
 if(left)*left=0;
 if(!s||!s->valid||seq<s->enactSeq)return P195_NONE;
 R92U k=seq-s->enactSeq,debuff=s->weak?P195_DEBUFF_WEAK:P195_DEBUFF_NORMAL;
 if(k<P195_BONUS_TURNS){if(left)*left=P195_BONUS_TURNS-k;return P195_BONUS;}
 if(s->clearedSeq&&s->clearedSeq>=s->enactSeq)return P195_NONE;
 if(k-P195_BONUS_TURNS<debuff){if(left)*left=P195_BONUS_TURNS+debuff-k;return P195_DEBUFF;}
 return P195_NONE;
}
R92U policy_can_enact195(const PolicyState195 *s,R92U seq){
 if(!seq)return P195_TURN;
 if(policy_phase195(s,seq,0)!=P195_NONE)return P195_BUSY;
 if(s&&s->valid&&s->clearedSeq==seq)return P195_CLEARED_TODAY;
 return P195_OK;
}
int policy_can_clear195(const PolicyState195 *s,R92U seq){
 return s&&s->valid&&!s->weak&&policy_phase195(s,seq,0)==P195_DEBUFF;
}
void policy_cost195(R92U policy,R92U weak,int discount,R92U out[3]){
 for(R92U i=0;i<3;i++)out[i]=0;
 if(policy<1||policy>P195_POLICIES)return;
 const PolicyVariant195 *v=&policy_rows195[policy-1].v[weak?1:0];
 for(R92U i=0;i<3;i++){
  R92U c=v->cost[i];
  /* −25% 向下取整：折后价 = floor(c×75/100)，每种资源各自计算。 */
  out[i]=discount?c*(100u-P195_DISCOUNT)/100u:c;
 }
}
int policy_tick195(R92U policy,R92U weak,R92U phase,R92U *kind,R92U *amount,int *gain){
 *kind=3;*amount=0;*gain=0;
 if(policy<1||policy>P195_POLICIES)return 0;
 const PolicyVariant195 *v=&policy_rows195[policy-1].v[weak?1:0];
 if(phase==P195_BONUS&&v->gainKind<3&&v->gain){*kind=v->gainKind;*amount=v->gain;*gain=1;return 1;}
 if(phase==P195_DEBUFF&&v->lossKind<3&&v->loss){*kind=v->lossKind;*amount=v->loss;*gain=0;return 1;}
 return 0;
}
int policy_weak_pair195(R92U conquest,R92U country,R92U *row){
 if(row)*row=0;
 if(!conquest||!country||conquest>65535u||country>65535u)return 0;
 R92U key=(conquest<<16)|country,lo=0,hi=P195_WEAK_ROWS;
 while(lo<hi){
  R92U mid=(lo+hi)/2,v=policy_weak195[mid][0];
  if(v==key){if(row)*row=policy_weak195[mid][1];return 1;}
  if(v<key)lo=mid+1;else hi=mid;
 }
 return 0;
}
R92U policy_for_skill195(R92U skill){
 R92U lo=0,hi=P195_SKILL_ROWS;
 while(lo<hi){
  R92U mid=(lo+hi)/2,v=policy_skill195[mid][0];
  if(v==skill)return policy_skill195[mid][1];
  if(v<skill)lo=mid+1;else hi=mid;
 }
 return 0;
}
__attribute__((used)) const char *policy_name195(R92U policy){
 return policy>=1&&policy<=P195_POLICIES?policy_rows195[policy-1].name:"";
}
R92U policy_morale_bits195(R92U policy,R92U weak){
 return policy>=1&&policy<=P195_POLICIES?policy_rows195[policy-1].v[weak?1:0].morale:0;
}
