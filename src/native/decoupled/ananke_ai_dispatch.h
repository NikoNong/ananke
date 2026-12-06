/* ANANKE 拟人 AI 调度模块：保留结盟/通商/科技/拟人决策，彻底禁止电脑施放旧主动战法或国策。 */
#ifndef ANANKE_AI_DISPATCH_H
#define ANANKE_AI_DISPATCH_H

#include "ananke_upstream_bindings.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t country_id;
    uint8_t is_human;
    uint8_t coalition_ready;
    uint8_t trade_ready;
    uint8_t tech_branch_ready;
    uint32_t treasury;
} AnankeAiCountryContext;

typedef struct {
    uint8_t coalition_evaluated;
    uint8_t trade_evaluated;
    uint8_t tech_evaluated;
    uint8_t legacy_tactics_blocked;
    uint8_t legacy_policy_blocked;
} AnankeAiStepResult;

int ananke_ai_dispatch_country_turn(
    const AnankeAiCountryContext *ctx,
    const AnankeStockCountryView *self_view,
    const AnankeStockCountryView *target_view,
    const AnankeUpstreamApi *api,
    AnankeAiStepResult *out_result
);

#ifdef __cplusplus
}
#endif

#endif /* ANANKE_AI_DISPATCH_H */
