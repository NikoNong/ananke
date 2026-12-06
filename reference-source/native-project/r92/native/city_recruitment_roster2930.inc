#pragma clang section text=".textpresentation2928" rodata=".ropresentation2928"
#include "city_recruit_map2930.h"
#include "city_recruitment_roster2930.h"
/* Ask the base game to resolve each Army slot for this country's present
 * identity; a general-exclusive unit is never sold in the city roster. */
__attribute__((noinline)) unsigned city_recruit_roster2930(A k,A c,A b,CRRoster2930 *out){
    A db=ptr(k,0x168),country=ptr(c,8);out->count=0;
    if(!db||!country)return 0;
    unsigned id=word(country,0),mask=0;
    for(unsigned slot=1;slot<=80;slot++){
        A row=troop(b,db,slot,id);unsigned type=(unsigned)cr_army_type2930(row,b);
        if(!cr_troop2930(type))continue;
        unsigned unit=word(row,0),i=0;
        if(!unit||exclusive_general(b,unit))continue;
        while(i<out->count && out->army[i].id!=unit)++i;
        if(i<out->count)continue;
        out->army[out->count++]=(CRListedArmy2930){row,unit,type};mask|=1u<<type;
    }
    return mask;
}
static __attribute__((noinline)) void cr_lookup_label2930(A b,unsigned id,char *out,unsigned cap,const char *prefix){
    char key_text[64];key(key_text,prefix,id);
    /* Recruitment does not require opening the national-claims window.
     * Its owner cache can be absent or stale; use the game's current Kernel. */
    A k=((A(*)(void))(b+0x1dcb3c))();
    const char *name=k?((const char*(*)(A,const char*))(b+0x1de71c))(k,key_text):0;
    out[0]=0;
    if(name&&*name){
        unsigned i=0;while(name[i]&&name[i]==key_text[i])++i;
        if(name[i]!=key_text[i]){add(out,0,cap,name);return;}
    }
    num(out,0,cap,id);
}
void city_recruit_label2930(A b,unsigned id,char *out,unsigned cap){
    cr_lookup_label2930(b,id,out,cap,"unit_name_");
}
void city_recruit_tech_name2930(A b,unsigned id,char *out,unsigned cap){
    cr_lookup_label2930(b,id,out,cap,"country_tech_name_");
}
__attribute__((noinline)) unsigned city_recruit_tech2930(A row,A country,A b){
    A owner=ptr(country,8),tech=ptr(country,0x18);if(!row||!owner||!tech)return 0;
    const unsigned *gate=(const unsigned*)((A(*)(A,unsigned))(b+0x19d5a8))(row,word(owner,0));
    if(!gate||!gate[0]||recruit_tech_has_J(tech,gate[0]))return 0;
    return gate[0];
}
#pragma clang section text=".text147" rodata=".rodata147"
