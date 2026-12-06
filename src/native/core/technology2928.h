#ifndef CROWNLESS_TECHNOLOGY2928_H
#define CROWNLESS_TECHNOLOGY2928_H
#include "receipts92.h"
#define TECH_ENTRY2928 __attribute__((used,noinline))
typedef struct {
 const char *titleZh,*titleEn,*leftZh,*leftEn,*rightZh,*rightEn;
 R92U techIds[10]; /* tier-major: tier one left/right, tier two left/right, ... */
} TechnologyPreview2928;
TECH_ENTRY2928 int technology_preview2928(R92U era,int actorIndex,R92U country,TechnologyPreview2928 *out,R92P base);
TECH_ENTRY2928 int technology_claimed2928(R92P technology,R92P base);
TECH_ENTRY2928 int technology_stage2928(R92P world, Receipts92 *journal, R92U token, R92P base);
TECH_ENTRY2928 int technology_activate2928(R92P world, R92P base);
TECH_ENTRY2928 void technology_restore2928(R92P technology, R92P base);
TECH_ENTRY2928 void technology_layout2928(R92P form,float width,float height,R92P base);
TECH_ENTRY2928 void technology_detail2928(R92P scene,R92P row,R92P base);
TECH_ENTRY2928 void technology_node2928(R92P scene, R92P cell, R92P row, R92P base);
#endif
