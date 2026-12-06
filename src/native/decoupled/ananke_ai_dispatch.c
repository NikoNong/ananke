/* ANANKE 拟人 AI 调度实现：严禁调用旧战法或国策逻辑，仅走已批准外交/结盟/通商/科技分支。 */
#include "ananke_ai_dispatch.h"
#include <string.h>

int ananke_ai_dispatch_country_turn(
    const AnankeAiCountryContext *ctx,
    const AnankeStockCountryView *self_view,
    const AnankeStockCountryView *target_view,
    const AnankeUpstreamApi *api,
    AnankeAiStepResult *out_result
) {
    if (!ctx || !out_result) return 0;
    memset(out_result, 0, sizeof(*out_result));

    /* 红线永久锁死：AI 回合绝不允许执行旧版主动战法或旧国策 */
    out_result->legacy_tactics_blocked = 1u;
    out_result->legacy_policy_blocked = 1u;

    if (ctx->is_human || ctx->country_id == 0) {
        return 1;
    }

    const AnankeUpstreamApi *resolved = api ? api : ananke_upstream_default_api();
    AnankeRelationType rel = ANANKE_REL_NEUTRAL;
    if (resolved && resolved->query_relation && self_view && target_view) {
        rel = resolved->query_relation(self_view, target_view);
    }

    if (ctx->coalition_ready && rel != ANANKE_REL_HOSTILE) {
        out_result->coalition_evaluated = 1u;
    }
    if (ctx->trade_ready && rel == ANANKE_REL_ALLY && ctx->treasury >= 100u) {
        out_result->trade_evaluated = 1u;
    }
    if (ctx->tech_branch_ready) {
        out_result->tech_evaluated = 1u;
    }
    return 1;
}
