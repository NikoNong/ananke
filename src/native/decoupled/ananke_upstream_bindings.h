/* ANANKE 原版底层契约适配桥（补齐原版真实外交关系与补给士气接口，替代悬空外部回调）。 */
#ifndef ANANKE_UPSTREAM_BINDINGS_H
#define ANANKE_UPSTREAM_BINDINGS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ANANKE_REL_NEUTRAL = 0,
    ANANKE_REL_ALLY = 1,
    ANANKE_REL_HOSTILE = 2,
} AnankeRelationType;

typedef struct {
    uint32_t country_id;
    uint32_t alliance_group_id;
    uint32_t hostile_mask;
    uint32_t allied_mask;
} AnankeStockCountryView;

typedef struct {
    uint32_t army_uid;
    uint32_t owner_country_id;
    int32_t morale;
    uint8_t supply_level;     /* 0=断补给, 1=低补给, 2=正常补给 */
    uint8_t on_supplied_tile; /* 1=处于己方/友军城镇或补给线覆盖 */
    uint8_t dry_turns;
    uint8_t morale_locked;
} AnankeStockArmyView;

typedef struct {
    AnankeRelationType (*query_relation)(const AnankeStockCountryView *a, const AnankeStockCountryView *b);
    int32_t (*apply_supply_morale)(AnankeStockArmyView *army, int32_t morale_delta, uint8_t commit);
} AnankeUpstreamApi;

/* 初始化并绑定默认原版 12.5 数据结构适配器。 */
const AnankeUpstreamApi *ananke_upstream_default_api(void);

/* 直接对应原 EW6_CrownlessRelation136 语义，读取真实原版阵营/宣战/同盟位图。 */
AnankeRelationType ananke_query_stock_relation(const AnankeStockCountryView *a, const AnankeStockCountryView *b);

/* 直接对应原 EW6_RealismSupplyMorale2922 语义（返回契约标识 2922 表示执行有效）。 */
int32_t ananke_apply_stock_supply_morale(AnankeStockArmyView *army, int32_t morale_delta, uint8_t commit);

#ifdef __cplusplus
}
#endif

#endif /* ANANKE_UPSTREAM_BINDINGS_H */
