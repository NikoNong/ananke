#ifndef CROWNLESS_FACTION_QUOTE2913_H
#define CROWNLESS_FACTION_QUOTE2913_H
#include "receipts92.h"

/* The original 12-byte Building quotation is returned in x0/w1. */
typedef struct { int economy,supplies,culture; } FactionCost2913;
_Static_assert(sizeof(FactionCost2913)==12,"original recruitment quotation ABI");

/* Transient state only. Runtime clear/save hooks call these at world boundaries. */
void faction_quote_clear2913(R92P base);
int faction_quote_idle2913(R92P base);

FactionCost2913 faction_quote_cost2913(R92P building,R92U army_id,R92P base);
int faction_quote_buy2913(R92P country,R92U army_id,R92U tile,R92U mode,R92P base);
void faction_trade_init2913(R92P scene,R92P base);
void faction_trade_add2913(R92P kernel,R92P element,R92P scene,R92P base);
void faction_trade_sub2913(R92P kernel,R92P element,R92P scene,R92P base);
int faction_trade_commit2913(R92P scene,R92P base);

/* One original + / - lot, including the level-6 float32 calculation. Pure,
 * bounded and shared by the player draft validator and the optional AI. */
int faction_trade_lot2922(R92U balance,R92U rate,R92U level,R92U boost,R92U *paid,R92U *gained);
typedef struct {
 R92P country,area,building,country_cfg,building_cfg;
 R92U country_id,tile,source,target,level,rate,boost[3],balance[3],paid,gained;
} FactionTradeQuote2922;
R92U faction_trade_market2922(R92P country,R92P area,R92P base);
int faction_trade_quote2922(R92P country,R92P area,R92U source,R92U target,FactionTradeQuote2922 *quote,R92P base);
/* Requires the opted-in AI's normal begin and a durable attempt receipt.
 * Revalidates the full quote and calls the same three original resource
 * writers used by SceneConquestTrade, with saving/reentry blocked. */
int faction_trade_pay2922(const FactionTradeQuote2922 *quote,R92P base);
#endif
