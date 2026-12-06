/* Upgrade transactions and all persistent codecs remain the original game.
 * New catalogue IDs require actual enabled V2 growth data; an international
 * legacy row sharing an ID cannot acquire levels just by entering this list. */
#include "native_layout72.h"
#include "equipment_growth2937_data.h"
typedef unsigned U;
typedef unsigned long P;
extern P ui_base50(void);
extern P equipment_growth_uid_original2937(U);
extern U equipment_growth_worn_original2937(P,U,U);
_Static_assert(EQUIPMENT_GROWTH_COUNT2937<=EQUIPMENT_GROWTH_CAPACITY2937,"catalogue reservation");
_Static_assert(EQUIPMENT_GROWTH_CAPACITY2937*4<=EQUIPMENT_GROWTH_RECORD_OFFSET2937,"counter reservation");
_Static_assert(EQUIPMENT_GROWTH_RECORD_OFFSET2937+EQUIPMENT_GROWTH_CAPACITY2937*0x68<=EQUIPMENT_GROWTH_COST_OFFSET2937,"record reservation");
_Static_assert(EQUIPMENT_GROWTH_COST_OFFSET2937+EQUIPMENT_GROWTH_CAPACITY2937*0x168<=0x20000,"cost reservation");
_Static_assert(JL_EQUIPMENT_GROWTH2937+0x20000<=JL_END72,"growth state boundary");
static int added(U id){
    U lo=0,hi=EQUIPMENT_GROWTH_ADDED2937;
    while(lo<hi){U mid=lo+(hi-lo)/2;if(equipment_growth_added2937[mid]<id)lo=mid+1;else hi=mid;}
    return lo<EQUIPMENT_GROWTH_ADDED2937&&equipment_growth_added2937[lo]==id;
}
static int enabled(U id,P b){
    if(!added(id))return 1;
    P config=((P(*)(U))(b+0x8034ac8))(id);
    if(!config||!*(U*)(config)||*(U*)(config+4)!=1)return 0;
    P bonus=((P(*)(U,U))(b+0x8036870))(id,0);
    return bonus&&*(U*)(bonus+0x10)!=0;
}
P equipment_growth_uid2937(U uid){
    P result=equipment_growth_uid_original2937(uid);
    return result&&enabled(*(U*)(result+4),ui_base50())?result:0;
}
U equipment_growth_worn_level2937(P general,U slot,U id){
    if(!enabled(id,ui_base50()))return 1;
    return equipment_growth_worn_original2937(general,slot,id);
}
