#include "equipment107.h"

_Static_assert(sizeof(GearRow107)==32,"ordinary equipment row size");

int gear_catalog107(GearCatalog107 *catalog,const void *bytes,size_t length){
    *catalog=(GearCatalog107){0};
    if(!bytes || (uintptr_t)bytes%4 || length<24)return 0;
    const uint32_t *head=bytes;
    if(head[0]!=0x31454743u || head[1]!=1 || head[2]!=32 || !head[3] || head[3]>GEAR_LIMIT107 ||
       head[4]>head[3]*64u || !head[5] || head[5]>head[3]*96u)return 0;
    if(length!=24u+head[3]*32u+head[4]*4u+head[5])return 0;
    const GearRow107 *rows=(const GearRow107 *)(head+6);
    const uint32_t *effects=(const uint32_t *)(rows+head[3]);
    const char *names=(const char *)(effects+head[4]);
    uint32_t next_name=0,next_effect=0;
    for(uint32_t i=0;i<head[3];i++){
        const GearRow107 *r=rows+i;
        if(!r->id || (i&&r->id<=rows[i-1].id) || r->name_offset!=next_name ||
           r->effect_start!=next_effect || r->effect_count>64 ||
           next_effect+r->effect_count>head[4])return 0;
        uint32_t start=next_name;
        while(next_name<head[5]&&names[next_name])next_name++;
        if(next_name==start || next_name==head[5] || next_name-start>95)return 0;
        next_name++;
        for(uint32_t j=0;j<r->effect_count;j++,next_effect++)
            if(!effects[next_effect] || (j&&effects[next_effect]<=effects[next_effect-1]))return 0;
        if(r->attack < -100000 || r->attack > 100000 || r->defense < -100000 || r->defense > 100000 ||
           r->recovery < -100000 || r->recovery > 100000 ||
           r->hp < -100000 || r->hp > 100000)return 0;
    }
    if(next_name!=head[5] || next_effect!=head[4])return 0;
    *catalog=(GearCatalog107){rows,effects,names,head[3]};
    return 1;
}

int gear_index107(const GearCatalog107 *c,uint32_t id){
    uint32_t lo=0,hi=c->count;
    while(lo<hi){
        uint32_t mid=lo+(hi-lo)/2;
        if(c->rows[mid].id<id)lo=mid+1;else hi=mid;
    }
    return lo<c->count&&c->rows[lo].id==id?(int)lo:-1;
}

static int value107(const GearCatalog107 *c,const GearRow107 *r,const GearView107 *v,enum GearGoal107 goal){
    if(goal==GEAR_ATTACK107)return r->attack;
    if(goal==GEAR_DEFENSE107)return r->defense;
    if(goal==GEAR_RECOVERY107)return r->recovery;
    int hits=0;
    for(unsigned j=0;j<r->effect_count;j++)
        for(unsigned i=0;i<v->skill_count;i++)
            if(c->effects[r->effect_start+j]==v->skills[i]){hits++;break;}
    return hits;
}

int gear_choose107(const GearCatalog107 *c,const GearView107 *v,enum GearGoal107 goal,GearProposal107 *out){
    *out=(GearProposal107){0};
    if(!v->general||v->slots<2||v->slots>3||v->skill_count>GEAR_SKILLS107||(unsigned)goal>=GEAR_GOALS107)return 0;
    int best_gain=0;
    for(unsigned slot=1;slot<v->slots;slot++){
        uint32_t old=v->items[slot];
        if(v->locks[slot] || (slot==2&&(!v->items[1]||old==v->items[1])))continue;
        int prior=gear_index107(c,old);
        if(old&&prior<0)continue;
        int old_value=old?value107(c,c->rows+prior,v,goal):0;
        for(unsigned i=0;i<c->count;i++){
            const GearRow107 *r=c->rows+i;
            if(!v->loose[i] || (r->only==1&&v->worn[i]) ||
               r->id==v->items[0] || r->id==v->items[1] || r->id==v->items[2] || r->id==v->extra_item)continue;
            int value=value107(c,r,v,goal),gain=value-old_value;
            /* Removing a penalty is an improvement too. An empty slot starts
             * at zero, so this still cannot offer zero/negative-value filler. */
            if(gain<=0)continue;
            if(gain<best_gain || (gain==best_gain && (old || !out->before)))continue;
            *out=(GearProposal107){slot,old,r->id,old_value,value};
            best_gain=gain;
        }
    }
    return best_gain>0;
}

int gear_same107(const GearCatalog107 *c,const GearView107 *a,const GearView107 *b){
    if(a->instance_hash!=b->instance_hash||a->instance_revision!=b->instance_revision)return 0;
    for(unsigned i=0;i<4;i++)if(a->uid[i]!=b->uid[i]||a->serial[i]!=b->serial[i]||a->level[i]!=b->level[i])return 0;
    if(a->general!=b->general || a->slots!=b->slots || a->extra_item!=b->extra_item || a->skill_count!=b->skill_count ||
       a->skill_count>GEAR_SKILLS107)return 0;
    for(unsigned i=0;i<3;i++)if(a->items[i]!=b->items[i] || a->locks[i]!=b->locks[i])return 0;
    for(unsigned i=0;i<a->skill_count;i++)if(a->skills[i]!=b->skills[i])return 0;
    for(unsigned i=0;i<c->count;i++)if(a->loose[i]!=b->loose[i] || a->worn[i]!=b->worn[i])return 0;
    return 1;
}
