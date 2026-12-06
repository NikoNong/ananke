#ifndef CROWNLESS_HARBOR_CLOCK136_H
#define CROWNLESS_HARBOR_CLOCK136_H
#include "receipts92.h"
/* A skipped country keeps its place in the original scheduler. This callback
 * observes that slot; it never advances the base game's country or round. */
int harbor_virtual_slot136(R92P world,R92P base);
#endif
