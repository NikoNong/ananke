#pragma clang section text=".text147" rodata=".rodata147"
#include "goldskin2928.h"
/* Original appearances keep their historical heading. The second line belongs
 * to this skin only; a military rank or noble title is a different widget. */
const char *officer_epithet2927(unsigned skin,int english){
    /* Static C pointers would need dynamic relocations in an original PIE.
     * Each switch arm below uses PC-relative string literals. */
    if(skin>=65009&&skin<=65025)return gold_field2928(skin,GS_EPITHET2928,english);
    switch(skin){
    case 65001:return english?"Shield of Rome":"罗马之盾";
    case 65002:return english?"Young King of Montgisard":"蒙吉萨的少年王";
    case 65003:return english?"Commander at the Sajó":"绍约河畔的统帅";
    case 65004:return english?"Hammer of the Franks":"法兰克之锤";
    case 65005:return english?"Commander in Africa":"远征非洲的统帅";
    case 65006:return english?"Lord of Valencia":"瓦伦西亚的领主";
    case 65007:return english?"Vanguard of Ain Jalut":"艾因贾鲁特的先锋";
    case 65008:return english?"Commander of the High Passes":"葱岭上的远征将军";
    default:return 0;
    }
}
static const PlatePerson110 *officer_person2927(unsigned owner,Addr b,int locale){
    char key[]="rg_general_name_0000000000";
    unsigned first=sizeof("rg_general_name_")-1,n=owner,last=first+1;
    if(!owner||(locale!=1&&locale!=2))return 0;
    while(n>=10){n/=10;last++;}
    key[last]=0;
    do{key[--last]='0'+(owner%10);owner/=10;}while(owner);
    return resolve110(key,b,locale==2);
}
const char *officer_base_title2927(unsigned owner,Addr b){
    int locale=*(unsigned char *)(b+JL_PLATE_LANG110);
    const PlatePerson110 *p=officer_person2927(owner,b,locale);
    return p?word110(locale==2?p->en_title:p->title):0;
}
void officer_update_title2927(Addr label,unsigned owner,unsigned skin,Addr b){
    int locale=*(unsigned char *)(b+JL_PLATE_LANG110);
    if(!label||!skin||(locale!=1&&locale!=2))return;
    const char *title=officer_epithet2927(skin,locale==2);
    if(!title||!officer_tag2927(str110(label+0xd0)))return;
    Addr parent=*(Addr *)(label+0x118);if(!parent)return;
    Addr sub=((Addr(*)(Addr,const char*))(b+0x2e51c4))(parent,"cl_officer_epithet");
    if(!sub||*(Addr *)(sub+0x118)!=parent||!same110(str110(sub+0xd0),"cl_officer_epithet"))return;
    const float *padding=(const float *)(sub+0x5c);
    float mainH=extent110(label,0x40,0x50),width=extent110(sub,0x4c,0x3c);
    if(!width)width=extent110(parent,0x4c,0x3c)-padding[0]-padding[2];
    float margins[]={padding[0],padding[1]-mainH,padding[2],0.f};
    ((void (*)(Addr,const float*))(b+0x2e4e64))(label,margins);
    ((void (*)(Addr,int))(b+0x2e5740))(sub,1);
    fit110(sub,title,width,0,b);
    const PlatePerson110 *p=officer_person2927(owner,b,locale);
    if(p){const char *name=word110(locale==2?p->en:p->name);if(*name)fit110(label,name,width,mainH>29.f?2:1,b);}
}
