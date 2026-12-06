/* Scenario aliases live in read-only records. Never mutate a global CountrySettings name. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "frontier_name_rows2926.h"

static __attribute__((noinline)) const FrontierName2926 *frontier_name2926(U era,U country) {
    U lo=0,hi=sizeof(frontier_rows2926)/sizeof(*frontier_rows2926);
    U composite=era*1024u+country;
    if(era>31u||country>=1024u)return 0;
    while(lo<hi){
        U mid=lo+(hi-lo)/2u;
        const FrontierName2926 *row=frontier_rows2926+mid;
        U current=row->era*1024u+row->country;
        if(current==composite)return row;
        if(current<composite)lo=mid+1u;else hi=mid;
    }
    return 0;
}

static __attribute__((noinline,used)) const char *frontier_seat_key2926(U record){
    if(record<41000u||record>=44968u)return 0;
    U era=1u+(record-41000u)/128u;
    for(U i=0;i<sizeof(frontier_rows2926)/sizeof(*frontier_rows2926);i++)
        if(frontier_rows2926[i].era==era&&frontier_rows2926[i].row==record)
            return frontier_rows2926[i].capital_key;
    return 0;
}

static const char *frontier_stock_text2926(A b,A kernel,const char *key){
    /* This was the target of CKernel::GetString's original entry branch. Keep
     * the edition's own special keys, language changes and fallback intact. */
    return ((const char *(*)(A,const char*))(b+0x6f17b8cul))(kernel,key);
}

static __attribute__((noinline)) const char *frontier_menu_name2926(U era,U country,const char *originalKey,A b){
    A k=((A(*)(void))(b+0x1dcb3c))();
    if(!k||!originalKey)return 0;
    const FrontierName2926 *r=frontier_name2926(era,country);
    if(r){
        const char *title=frontier_stock_text2926(b,k,r->name_key);
        if(title&&*title&&!same_str(title,r->name_key))return title;
    }
    const char *title=frontier_stock_text2926(b,k,originalKey);
    return title&&*title&&!same_str(title,originalKey)?title:0;
}

static U frontier_key_country2926(const char *key){
    const char *prefix="country_";
    if(!key)return 0;
    for(U i=0;prefix[i];i++)if(key[i]!=prefix[i])return 0;
    /* All scenario aliases currently use existing three-digit templates.
     * Reject keys with any other spelling before asking the game for a world. */
    U result=0;
    for(U i=8;i<=10;i++){
        U digit=(U)(unsigned char)key[i]-(unsigned)'0';
        if(digit>9u)return 0;
        result=result*10u+digit;
    }
    if(key[11]||!(result==568u||result==670u||result==767u||result==769u))return 0;
    return result;
}

static A frontier_ptr2926(A p,U off){
    p&=0x00fffffffffffffful;
    if(p<65536ul||(p&7ul))return 0;
    return (*(const A*)(p+off))&0x00fffffffffffffful;
}

/* The world country vector is consulted only for four known templates and
 * only while reading a country name. An old save without that actor retains
 * its original vocabulary even if the user chose the same year. */
__attribute__((used,noinline)) const char *frontier_get_string2926(A kernel,const char *key){
    A b=ui_base50();
    U id=frontier_key_country2926(key);
    if(id&&kernel){
        A world=((A(*)(A,const char*))(b+0x1dd674))(kernel,"Battle")&0x00fffffffffffffful;
        if(world>=65536ul&&!(world&7ul)&&frontier_ptr2926(world,8)==(kernel&0x00fffffffffffffful)&&word(world,0x1f4)==2u&&
           !*(const unsigned char*)(world+0x254)){
            const FrontierName2926 *r=frontier_name2926(word(world,0x1f8),id);
            if(r){
                A mgr=frontier_ptr2926(world,0x290),first=frontier_ptr2926(mgr,0x28),end=frontier_ptr2926(mgr,0x30);
                if(first>=65536ul&&!(first&7ul)&&end>first&&end-first<=256u*sizeof(A)&&(end-first)%sizeof(A)==0){
                    for(A at=first;at<end;at+=sizeof(A)){
                        A c=frontier_ptr2926(at,0),def=frontier_ptr2926(c,8);
                        if(def>=65536ul&&!(def&7ul)&&word(def,0)==id){
                            const char *title=frontier_stock_text2926(b,kernel,r->name_key);
                            if(title&&*title&&!same_str(title,r->name_key))return title;
                            break;
                        }
                    }
                }
            }
        }
    }
    return frontier_stock_text2926(b,kernel,key);
}

#pragma clang section text=".text2913" rodata=".rodata2913"
