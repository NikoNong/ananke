/* Latest upstream's UID table and transaction are authoritative. This adapter
 * never edits an instance, inventory row, equipment slot or preset file. */
#include "equipment_instances2937.h"
#include "native_layout72.h"
typedef uint32_t U; typedef GearPtr2937 P;
static P ptr(P a){return *(const P *)a&0x00fffffffffffffful;}
static U word(P a){return *(const U *)a;}
static U mix(U h,U x){return (h^x)*16777619u;}
static const GearInstance2937 *table(P b,U *n){
    *n=word(b+0x5430000);
    if(*n>0x40000u)return 0;
    P p=ptr(b+0x5430008);
    if((*n&&!p)||(p&7))return 0;
    return (const void *)p;
}
const GearInstance2937 *gear_instance2937(unsigned uid,P b){
    U n;const GearInstance2937 *rows=table(b,&n);
    if(!uid||uid>n||!rows)return 0;
    const GearInstance2937 *r=rows+uid-1;
    return r->uid==uid&&r->valid&&r->id&&r->serial?r:0;
}
unsigned gear_instance_level2937(const GearInstance2937 *r,P b){
    if(!r)return 1;
    /* The author enables upgrading for a fixed native whitelist. A table row
     * having UpgradeLevels alone does not make a non-whitelisted item levelled. */
    P eligible=((P(*)(U))(b+0x8036440))(r->uid);
    if(eligible!=(P)r)return 1;
    P detail=((P(*)(const GearInstance2937 *))(b+0x803bd68))(r);
    U level=detail?word(detail+0x18):1;
    return level>=1&&level<=10?level:1;
}
int gear_instances_view2937(P k,P g,GearView107 *v,P b){
    if(!k||!g||!v||((int(*)(P))(b+0x5422d9c))(k)!=1)return 0;
    U owner=((U(*)(P))(b+0x542005c))(g),n;
    const GearInstance2937 *rows=table(b,&n);
    if(!owner||(!rows&&n))return 0;
    for(U s=0;s<4;s++){v->uid[s]=v->serial[s]=0;v->level[s]=1;}
    U h=mix(2166136261u,n);
    for(U i=0;i<n;i++){
        const GearInstance2937 *r=rows+i;
        h=mix(h,r->uid);h=mix(h,r->id);h=mix(h,r->serial);
        h=mix(h,r->owner);h=mix(h,r->slot);h=mix(h,r->valid);
        if(!r->valid)continue;
        if(r->uid!=i+1||!r->id||!r->serial)return 0;
        if(r->owner!=owner)continue;
        if(r->slot>3||v->uid[r->slot])return 0;
        U id=r->slot==3?v->extra_item:v->items[r->slot];
        if(r->id!=id)return 0;
        v->uid[r->slot]=r->uid;v->serial[r->slot]=r->serial;
    }
    for(U s=0;s<4;s++){
        U id=s==3?v->extra_item:v->items[s];
        if((id!=0)!=(v->uid[s]!=0))return 0;
        if(id)v->level[s]=((U(*)(P,U,U))(b+0x80382e8))(g,s,id);
    }
    v->general=owner;v->instance_hash=h;
    v->instance_revision=word(b+0x5430030);
    return 1;
}
/* Same point-query and exclusive-owner adjustment as 0x8034054. No legacy
 * scalar is used as a surrogate for an upgraded V2 bonus. */
static int bonus(P r,U level,U owner,U kind,U key,P b){
    if(!r)return 0;
    int (*get)(P,U,U,U,U)=(void *)(b+0x803a598);
    int eligible=((int(*)(P,U))(b+0x803a5fc))(r,owner);
    int value=get(r,level,0,kind,key);
    if(owner&&word(r+0xc)&&!eligible&&kind<=24)
        value=value<0?-((1-value)/2):(value+1)/2;
    if(eligible)value+=get(r,level,1,kind,key);
    return value;
}
static void metrics(U id,U level,const GearView107 *v,int out[5],P b){
    P r=id?((P(*)(U,U))(b+0x8036870))(id,0):0;
    if(r&&!word(r+0x10))level=1;
    static const U kinds[]={13,3,7,2};
    for(U i=0;i<4;i++)out[i]=bonus(r,level,v->general,kinds[i],0,b);
    out[4]=0;
    for(U i=0;i<v->skill_count;i++){
        int seen=0;for(U j=0;j<i;j++)if(v->skills[j]==v->skills[i])seen=1;
        if(!seen)out[4]+=bonus(r,level,v->general,25,v->skills[i],b);
    }
}
int gear_instances_choose2937(const GearCatalog107 *c,const GearView107 *v,unsigned goal,GearProposal107 *out,P b){
    *out=(GearProposal107){0};
    if(!v->general||v->slots<2||v->slots>3||v->skill_count>GEAR_SKILLS107||goal>=GEAR_GOALS107)return 0;
    U n;const GearInstance2937 *rows=table(b,&n);if(!rows)return 0;
    int best=0;U metric=goal==GEAR_SKILL107?4:goal;
    for(U slot=1;slot<v->slots;slot++){
        if(v->locks[slot])continue;
        U old=v->items[slot];int before[5];metrics(old,v->level[slot],v,before,b);
        for(U i=0;i<n;i++){
            const GearInstance2937 *r=rows+i;
            if(r->uid!=i+1||!r->valid||!r->serial||r->owner)continue;
            int index=gear_index107(c,r->id);if(index<0)continue;
            const GearRow107 *row=c->rows+index;
            U others=v->worn[index]-(old==r->id&&v->worn[index]?1:0);
            if(row->only==1&&others)continue;
            int duplicate=0;
            for(U s=0;s<4;s++)if(s!=slot&&(s==3?v->extra_item:v->items[s])==r->id)duplicate=1;
            if(duplicate)continue;
            U level=gear_instance_level2937(r,b);int after[5];metrics(r->id,level,v,after,b);
            int gain=after[metric]-before[metric];
            if(gain<=0||gain<best||(gain==best&&(old||!out->before)))continue;
            *out=(GearProposal107){.slot=slot,.before=old,.after=r->id,
                .from_value=before[metric],.to_value=after[metric],
                .before_uid=v->uid[slot],.after_uid=r->uid,.after_serial=r->serial,
                .before_level=v->level[slot],.after_level=level};
            for(U j=0;j<4;j++){out->before_metrics[j]=before[j];out->after_metrics[j]=after[j];}
            best=gain;
        }
    }
    return best>0;
}
/* Three-slot authored presets retain the author's exact transaction and file
 * format. Slot 3 is explicitly observed, never moved or written by this path. */
int gear_instances_apply2937(P k,P g,const GearView107 *v,const GearProposal107 *p,P b){
    volatile U *busy=(volatile U *)(b+JL_GEAR_VIEW107+0xf000);
    if(*busy||!k||!g||!v||!p||p->slot<1||p->slot>=v->slots||p->slot>=3)return -7;
    const GearInstance2937 *r=gear_instance2937(p->after_uid,b);
    if(!r||r->id!=p->after||r->serial!=p->after_serial||r->owner||
       v->uid[p->slot]!=p->before_uid||gear_instance_level2937(r,b)!=p->after_level)return -7;
    U desired[3]={v->uid[0],v->uid[1],v->uid[2]};desired[p->slot]=p->after_uid;
    for(U i=0;i<3;i++){
        if(desired[i]&&desired[i]==v->uid[3])return -7;
        for(U j=0;j<i;j++)if(desired[i]&&desired[i]==desired[j])return -7;
    }
    P fourth=((P(*)(P,U))(b+0x206ef0))(g,3);
    const GearInstance2937 *extra=gear_instance2937(v->uid[3],b);
    if((v->extra_item!=0)!=(extra!=0)||
       (extra&&(extra->id!=v->extra_item||extra->serial!=v->serial[3]||extra->owner!=v->general||extra->slot!=3)))return -7;
    *busy=1;GearNativePlan2937 plan;
    int result=((int(*)(P,P,const U*,GearNativePlan2937*))(b+0x5420268))(k,g,desired,&plan);
    if(result==1){
        /* Recommendations do not transfer another officer's equipment. */
        if(*(const U *)((const char *)&plan+0x94)||
           ((P(*)(P,U))(b+0x206ef0))(g,3)!=fourth)result=-7;
        else result=((int(*)(const GearNativePlan2937*))(b+0x542087c))(&plan);
    }
    *busy=0;return result;
}
