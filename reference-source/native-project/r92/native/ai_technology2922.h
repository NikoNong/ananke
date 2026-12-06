#ifndef CROWNLESS_AI_TECHNOLOGY2922_H
#define CROWNLESS_AI_TECHNOLOGY2922_H
#include "receipts92.h"
/* Native completion keeps running. Opted-in countries choose a paid project
 * once at their real turn boundary; other modes keep the original schedule. */
int ai_technology2922_research(R92P technology,int originalId,R92P base);
int ai_technology2922_scheduled(R92P technology,int originalId,R92P base);
void ai_technology2922_country_begin(R92P country,R92P base);
#endif
