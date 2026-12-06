#ifndef CROWNLESS_POLICY195_H
#define CROWNLESS_POLICY195_H
/* 需求H 国策：国家级状态机。状态只存在现有 receipts92 世界账本里
 * （domain P195_DOMAIN=195001，entity = turns92 的国家 owner 键，subject 0）：
 *   field 1: lo = 国策号(1..7) | 弱国快照<<4，hi = 颁布时的本国回合序号 enactSeq
 *   field 2: lo = 最近一次回合开始结算的序号 settledSeq，hi = 晋升解除的序号 clearedSeq
 *   field 3: lo = 累计颁布次数，hi = 累计解除次数
 *   field 4: lo = 回合开始找不到结算部队而跳过资源结算的次数（诊断）
 *   field 5: lo = 拟人 AI 最近正常回合选择序号，hi = 0；没有此行的旧档不追补。
 *   field 10+p: lo = 国策 p 颁布次数，hi = 国策 p 解除次数
 * 阶段只由「当前本国回合序号 − enactSeq」推出，不另存剩余回合，读档无需迁移。 */
#ifndef CROWNLESS_POLICY_HOST195
#include "receipts92.h"
#else
typedef unsigned R92U;
typedef unsigned long R92P;
#endif
#define P195_DOMAIN_ID 195001u
#define P195_BONUS_TURNS_UI 3u
#define P195_POLICY_COUNT 7u
enum { P195_NONE=0u, P195_BONUS=1u, P195_DEBUFF=2u };
enum { P195_OK=0u, P195_BUSY=1u, P195_CLEARED_TODAY=2u, P195_SHORT=3u, P195_TURN=4u, P195_ACTOR=5u, P195_MODE=6u, P195_FAULT=7u };
typedef struct { R92U policy,weak,enactSeq,settledSeq,clearedSeq,valid; } PolicyState195;
R92U policy_phase195(const PolicyState195 *s,R92U seq,R92U *left);
R92U policy_can_enact195(const PolicyState195 *s,R92U seq);
int policy_can_clear195(const PolicyState195 *s,R92U seq);
void policy_cost195(R92U policy,R92U weak,int discount,R92U out[3]);
int policy_tick195(R92U policy,R92U weak,R92U phase,R92U *kind,R92U *amount,int *gain);
int policy_weak_pair195(R92U conquest,R92U country,R92U *row);
R92U policy_for_skill195(R92U skill);
void policy_decode195(PolicyState195 *s,int has1,R92U lo1,R92U hi1,int has2,R92U lo2,R92U hi2);
const char *policy_name195(R92U policy);
R92U policy_morale_bits195(R92U policy,R92U weak);
#ifndef CROWNLESS_POLICY_HOST195
int policy_state195(R92P country,PolicyState195 *s,R92U *seq,R92P base);
R92U policy_enact195(R92P country,R92U policy,R92U weak,int discount,R92P base);
void policy_begin195(R92P country,R92P base);
void policy_promotion195(R92P area,R92P base);
int policy_actor_ready195(R92P country,R92P base);
/* Shared with the player's existing UI: exact authored weak-country rows
 * and the deployed General's actual active-mechanic discount. */
R92U policy_weak_now195(R92P kernel,R92P country,R92P base);
int policy_discount195(R92P country,R92U policy,R92P base);
/* Lua opcode288 and native effects share the exact live-world scope. */
int policy_scope195(R92P country,R92P base);
/* Explicit opt-in AI path. The player enact entry remains player-only.
 * attempt durably admits one decision in the real normal-begin window;
 * enact rechecks that window and uses the same resource/state transaction. */
int policy_ai_attempt195(R92P country,R92P base);
R92U policy_ai_enact195(R92P country,R92U policy,R92P base);
#endif
#endif
