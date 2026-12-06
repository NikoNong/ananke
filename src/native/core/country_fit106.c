/* Read the reviewed CM07 v2 data using the SHA-256 supplied by the host.
 * All integer reads are alignment-independent, including the reference table.
 * The returned view is valid only for the lifetime of its immutable buffer. */
#include "country_fit106.h"

enum { SCENARIO, COUNTRY, TROOP, TECHNOLOGY, GENERAL, REFERENCE, STRING };
static const unsigned step106[7] = {16,64,32,16,32,4,1};
static uint16_t u16(const uint8_t *p){return (uint16_t)(p[0] | (uint16_t)p[1]<<8);}
static uint32_t u32(const uint8_t *p){return (uint32_t)u16(p) | (uint32_t)u16(p+2)<<16;}
static const uint8_t *rec(const CountryFit106 *t,int section,uint32_t i){
    return t->section[section]+(size_t)i*step106[section];
}
static int range_ok(uint32_t start,uint32_t count,uint32_t limit){return start<=limit&&count<=limit-start;}
static int valid_feature(const CountryFit106 *t,uint32_t value){
    return value==UINT32_MAX || (value&0x7fffffffu)<t->count[(value>>31)?TECHNOLOGY:TROOP];
}
static int valid_rows(const CountryFit106 *t){
    if(!t->count[STRING]||t->section[STRING][0]||
       t->section[STRING][t->count[STRING]-1])return 0;
    for(uint32_t i=0;i<t->count[SCENARIO];i++){
        const uint8_t *r=rec(t,SCENARIO,i);
        uint32_t start=u32(r+4),count=u32(r+8),sid=u32(r);
        if(!range_ok(start,count,t->count[COUNTRY]))return 0;
        if(count&&(u32(rec(t,COUNTRY,start)+4)!=sid||u32(rec(t,COUNTRY,start+count-1)+4)!=sid))return 0;
    }
    uint32_t previous_scenario=0,previous_id=0,reference_end=0;
    for(uint32_t i=0;i<t->count[COUNTRY];i++){
        const uint8_t *r=rec(t,COUNTRY,i);
        uint32_t id=u32(r),scenario=u32(r+4),ts=u32(r+24),tc=u16(r+28),ks=u32(r+32),kc=u16(r+30);
        if(i&&(scenario<previous_scenario||(scenario==previous_scenario&&id<=previous_id)))return 0;
        previous_scenario=scenario;previous_id=id;
        if(u32(r+12)>=t->count[STRING]||!valid_feature(t,u32(r+16))||!valid_feature(t,u32(r+60)))return 0;
        if(ts!=reference_end||!range_ok(ts,tc,t->count[REFERENCE])||ks!=ts+tc||!range_ok(ks,kc,t->count[REFERENCE]))return 0;
        reference_end=ks+kc;
        for(uint32_t k=0;k<tc;k++)if(u32(rec(t,REFERENCE,ts+k))>=t->count[TROOP])return 0;
        for(uint32_t k=0;k<kc;k++)if(u32(rec(t,REFERENCE,ks+k))>=t->count[TECHNOLOGY])return 0;
        uint32_t total=0;for(unsigned k=0;k<8;k++)total+=u16(r+40+2*k);
        if(total!=u32(r+36)||!!total!=!!(r[23]&1u))return 0;
    }
    if(reference_end!=t->count[REFERENCE])return 0;
    for(int section=TROOP;section<=TECHNOLOGY;section++){
        for(uint32_t i=0;i<t->count[section];i++)
            if(u32(rec(t,section,i)+4)>=t->count[STRING])return 0;
    }
    for(uint32_t i=0;i<t->count[GENERAL];i++){
        const uint8_t *g=rec(t,GENERAL,i);
        if(u32(g+28)>=t->count[STRING])return 0;
        for(unsigned j=0;j<8;j++)if(g[4+j]>200)return 0;
    }
    return 1;
}
int country_fit_open106(CountryFit106 *out,const uint8_t *p,size_t size,CountryDigest106 sha){
    if(!out)return 0;
    *out=(CountryFit106){0};
    if(!p||!sha||size<80||size>8u*1024u*1024u)return 0;
    if(u32(p)!=0x37304d43u||u16(p+4)!=2||u16(p+6)||!(u32(p+36)&1u))return 0;
    CountryFit106 t={0};t.low=u16(p+40);t.high=u16(p+42);
    if(t.low>t.high||t.high>10000)return 0;
    size_t at=48,body=size-32;
    for(unsigned i=0;i<7;i++){
        uint32_t n=u32(p+8+4*i);
        if(n>(body-at)/step106[i])return 0;
        t.section[i]=p+at;t.count[i]=n;at+=(size_t)n*step106[i];
    }
    if(at!=body)return 0;
    uint8_t digest[32];
    if(!sha(p,body,digest))return 0;
    for(unsigned i=0;i<32;i++)if(digest[i]!=p[body+i])return 0;
    if(!valid_rows(&t))return 0;
    *out=t;
    return 1;
}
const uint8_t *country_fit_row106(const CountryFit106 *t,uint32_t scenario,uint32_t id){
    uint32_t lo=0,hi=t->count[COUNTRY];
    while(lo<hi){
        uint32_t mid=lo+(hi-lo)/2;const uint8_t *r=rec(t,COUNTRY,mid);uint32_t s=u32(r+4),k=u32(r);
        if(s==scenario&&k==id)return r;
        if(s<scenario||(s==scenario&&k<id))lo=mid+1;else hi=mid;
    }
    return 0;
}
const uint8_t *country_fit_general106(const CountryFit106 *t,uint32_t id){
    for(uint32_t i=0;i<t->count[GENERAL];i++){
        const uint8_t *g=rec(t,GENERAL,i);if(u32(g)==id)return g;
    }
    return 0;
}
int country_fit_quantize106(uint64_t n,uint64_t d){
    if(!d||n>d||d>UINT64_MAX/20001)return -1;
    return (int)((20000*n+d)/(2*d));
}
int country_fit_grade106(const CountryFit106 *t,int q){
    return !t||q<0||q>10000?3:q>=t->high?0:q>=t->low?1:2;
}
uint32_t country_fit_den106(const uint8_t *r){return u32(r+36);}
uint16_t country_fit_weight106(const uint8_t *r,unsigned i){return i<8?u16(r+40+2*i):0;}
CountryTier106 country_fit_tier106(const CountryFit106 *t,const uint8_t *r,const uint8_t *g,const int stars[8]){
    CountryTier106 result={3,-1,{0,0}};
    if(!t||!r||!g||!stars||(g[23]&12u)||!(r[23]&1u))return result;
    uint64_t sum=0;uint32_t strongest=0,second=0;uint8_t first=0,next=0;
    for(unsigned i=0;i<8;i++){
        if(stars[i]<0||stars[i]>200)return result;
        uint32_t contribution=country_fit_weight106(r,i)*(unsigned)stars[i];
        sum+=contribution;
        if(contribution>strongest){second=strongest;next=first;strongest=contribution;first=(uint8_t)(i+1);}
        else if(contribution>second){second=contribution;next=(uint8_t)(i+1);}
    }
    result.q=country_fit_quantize106(sum,(uint64_t)country_fit_den106(r)*200);
    result.tier=country_fit_grade106(t,result.q);
    result.strongest[0]=first;result.strongest[1]=next;
    return result;
}
const char *country_fit_name106(const CountryFit106 *t,const uint8_t *row){
    return (const char *)t->section[STRING]+u32(row+12);
}
const char *country_fit_trait106(const CountryFit106 *t,const uint8_t *r,unsigned i,int *technology){
    if(!r||i>1||!technology)return 0;
    uint32_t k=u32(r+(i?60:16));
    if(k==UINT32_MAX)return 0;
    *technology=(int)(k>>31);
    const uint8_t *entry=rec(t,*technology?TECHNOLOGY:TROOP,k&0x7fffffffu);
    return (const char *)t->section[STRING]+u32(entry+4);
}
