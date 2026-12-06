#ifndef CROWNLESS_EQUIPMENT_INSTANCES2937
#define CROWNLESS_EQUIPMENT_INSTANCES2937
#include "equipment107.h"
typedef unsigned long GearPtr2937;
typedef struct { uint32_t uid,id,serial,owner,slot,valid; } GearInstance2937;
_Static_assert(sizeof(GearInstance2937)==24,"upstream individual equipment record");
typedef struct { uint64_t words[29]; } GearNativePlan2937;
_Static_assert(sizeof(GearNativePlan2937)==232,"upstream three-slot transaction plan");
int gear_instances_view2937(GearPtr2937 kernel,GearPtr2937 general,GearView107 *,GearPtr2937 base);
int gear_instances_choose2937(const GearCatalog107 *,const GearView107 *,unsigned goal,GearProposal107 *,GearPtr2937 base);
int gear_instances_apply2937(GearPtr2937 kernel,GearPtr2937 general,const GearView107 *,const GearProposal107 *,GearPtr2937 base);
unsigned gear_instance_level2937(const GearInstance2937 *,GearPtr2937 base);
const GearInstance2937 *gear_instance2937(unsigned uid,GearPtr2937 base);
#endif
