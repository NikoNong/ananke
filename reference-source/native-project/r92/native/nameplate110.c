/* Officer ribbons bind reviewed names to the current game's character records.
 * Skill labels, city names and unrelated cards use their own text setters. */
#include <stdint.h>
#include "native_layout72.h"
#include "raven_tables105.h"
#include "nameplate_data110.h"

#define LENGTH110(a) (sizeof(a)/sizeof((a)[0]))
typedef uintptr_t Addr;
static const char *word110(unsigned n){return (const char *)plate_words110+n;}
static int compare110(const char *a,const char *b){
    const unsigned char *x=(const unsigned char *)a,*y=(const unsigned char *)b;
    while(*x && *x==*y){x++;y++;}
    return *x-*y;
}
static const char *str110(Addr at){
    return (*(unsigned char *)at&1)?*(const char **)(at+16):(const char *)(at+1);
}
static int same110(const char *a,const char *b){return a&&b&&!compare110(a,b);}
void plate_language110(const char *path,Addr b){
    if(!path)return;
    if(same110(path,"stringtable_tw.ini")||same110(path,"language/stringtable_tw.ini")||
       same110(path,"data/stringtable_tw.ini"))*(unsigned char *)(b+JL_PLATE_LANG110)=1;
    else if(same110(path,"stringtable_en.ini"))*(unsigned char *)(b+JL_PLATE_LANG110)=2;
    else *(unsigned char *)(b+JL_PLATE_LANG110)=0;
}
static const PlateAlias110 *aliases110(const char *s){
    unsigned lo=0,hi=LENGTH110(plate_alias110);
    while(lo<hi){
        unsigned mid=lo+(hi-lo)/2;
        int cmp=compare110(s,word110(plate_alias110[mid].key));
        if(!cmp)return plate_alias110+mid;
        if(cmp<0)hi=mid;else lo=mid+1;
    }
    return 0;
}
static int numbered110(const char *tag,const char *prefix){
    if(!tag||!prefix)return 0;
    while(*prefix)if(*tag++!=*prefix++)return 0;
    return tag[0]>='0'&&tag[0]<='7'&&same110(tag+1,"_92");
}
static unsigned numeric_key110(const char *s){
    const char *prefix="rg_general_name_";
    while(*prefix)if(*s++!=*prefix++)return 0;
    unsigned id=0;
    for(;*s;s++){
        if(*s<'0'||*s>'9'||id>999999)return 0;
        id=id*10+(*s-'0');
    }
    return id;
}
static int matches_person110(Addr cfg,const PlatePerson110 *p){
    return cfg && *(unsigned *)cfg==p->id && same110(str110(cfg+8),word110(p->key)) &&
           same110(str110(cfg+32),word110(p->en_key)) && same110(str110(cfg+56),word110(p->photo));
}
static int different110(const PlatePerson110 *a,const PlatePerson110 *b,int english){
    return english?(a->en!=b->en||a->en_title!=b->en_title):
                   (a->name!=b->name||a->title!=b->title);
}
static const PlatePerson110 *resolve110(const char *text,Addr b,int english){
    unsigned id=numeric_key110(text),i=0,n=0;
    const PlateAlias110 *a=0;
    if(id){
        unsigned hi=LENGTH110(plate_people110);
        while(i<hi){unsigned m=i+(hi-i)/2;if(plate_people110[m].id<id)i=m+1;else hi=m;}
        while(i+n<LENGTH110(plate_people110)&&plate_people110[i+n].id==id)n++;
    }else{
        a=aliases110(text);if(!a)return 0;
        n=a->count;
    }
    Addr game=*(Addr *)(b+0x94edc0),manager=game?*(Addr *)(game+0x168):0;
    if(!manager)return 0;
    Addr *begin=*(Addr **)(manager+0x1878),*end=*(Addr **)(manager+0x1880);
    if(!begin||(Addr)end<(Addr)begin||(((Addr)end-(Addr)begin)&7))return 0;
    unsigned long count=((Addr)end-(Addr)begin)/8;
    if(!count||count>65536)return 0;
    unsigned long stock=raven_original_count105(begin,count,PLATE_JSON110,PLATE_DATA110);
    if(!stock){
        static const unsigned last[][3]={{58022,58023,58024},{58016,58018,58019}};
        const unsigned candidates[]={PLATE_JSON110,PLATE_DATA110};
        for(unsigned e=0;e<2;e++){
            unsigned n=candidates[e];if(count<n)continue;
            unsigned correct=0;
            for(unsigned j=0;j<3;j++){
                Addr row=begin[n-3+j];if(row&&*(unsigned*)row==last[e][j])correct++;
            }
            if(correct==3){stock=n;break;}
        }
    }
    const PlatePerson110 *chosen=0,*pinned=0;int ambiguous=0,pinned_ambiguous=0;
    for(unsigned j=0;j<n;j++){
        const PlatePerson110 *p=plate_people110+(a?plate_refs110[a->offset+j]:i+j);
        int row=stock==PLATE_JSON110?p->json:stock==PLATE_DATA110?p->data:-1;
        /* The two upstream editions can share every identity field while
         * giving the record different titles. An absent row in the known
         * edition is not a candidate for the reordered-record fallback. */
        if(stock && row<0)continue;
        int pointer_match=0;
        Addr cfg=(row>=0&&(unsigned)row<count)?begin[row]:0;
        if(!matches_person110(cfg,p)){
            /* An upstream release can insert or reorder records. The id, both
             * name keys and the portrait must still belong to the same row. */
            cfg=0;
            for(unsigned long k=0;k<count;k++){
                if(!matches_person110(begin[k],p))continue;
                cfg=begin[k];
                if(text==str110(cfg+8)||text==str110(cfg+32))pointer_match=1;
            }
            if(!cfg)continue;
        }else if(text==str110(cfg+8)||text==str110(cfg+32))pointer_match=1;
        if(pointer_match){
            /* A future unknown edition must not borrow the first title
             * when several reviewed variants share the source pointer. */
            if(pinned&&different110(pinned,p,english))pinned_ambiguous=1;
            pinned=p;
        }
        if(chosen&&different110(chosen,p,english))ambiguous=1;
        chosen=p;
    }
    if(pinned)return pinned_ambiguous?0:pinned;
    return ambiguous?0:chosen;
}
/* Read-only use by compact era recommendations. Keep the same language,
 * source-record identity and ambiguity checks as existing officer ribbons. */
const char *nameplate_resolved_name110(const char *text,Addr b){
    if(!text)return 0;
    int locale=*(unsigned char *)(b+JL_PLATE_LANG110);
    if(locale!=1&&locale!=2)return 0;
    const PlatePerson110 *p=resolve110(text,b,locale==2);
    return p?word110(locale==1?p->name:p->en):0;
}
static void write110(Addr label,const char *value,Addr b){
    ((void (*)(Addr,const char *))(b+0x2eb5b8))(label,value);
}
/* The stock font layout supplies the measured advance after text binding.
 * Change only this label's font, and restore its normal size on cell reuse. */
static void fit110(Addr label, const char *value, float room, unsigned primary, Addr b){
    static const char fonts[3][12]={"font_text_1","font_text_2","font_text_3"};
    void (*setfont)(Addr,const char *)=(void *)(b+0x2eb980);
    float (*measure)(Addr)=(void *)(b+0x2ebb40);
    for(unsigned size=primary;;--size){
        if(!same110(str110(label+0x168),fonts[size]))setfont(label,fonts[size]);
        write110(label,value,b);
        if(size==0||room<=0||measure(label)<=room)break;
    }
}
static int stock_ribbon110(Addr parent){
    static const char tags[][20]={"img_name","img_general_name","img_bg_name","bg_name",
                                 "img_general_name_bg","leader_name_self","leader_name_enemy"};
    const char *tag=str110(parent+0xd0);
    for(unsigned i=0;i<LENGTH110(tags);i++)if(same110(tag,tags[i]))return 1;
    return 0;
}
static unsigned append_line110(char *out,unsigned available,const char *value){
    unsigned n=0;
    while(value[n]&&n+1<available){out[n]=value[n];n++;}
    if(value[n])return 0;
    out[n]=0;return n;
}
static float extent110(Addr widget,unsigned measured,unsigned requested){
    float value=*(float *)(widget+measured);
    if(!(value>0.f&&value<=5000.f))value=*(float *)(widget+requested);
    return value>0.f&&value<=5000.f?value:0.f;
}
static void bind_stock_ribbon110(Addr label,Addr parent,const PlatePerson110 *p,int locale,Addr b){
    if(!p){
        if(same110(str110(label+0x168),"font_text_1"))
            ((void (*)(Addr,const char *))(b+0x2eb980))(label,"font_text_2");
        return;
    }
    const char *name=word110(locale==1?p->name:p->en);
    const char *title=word110(locale==1?p->title:p->en_title);
    if(!*name)return;
    const float *padding=(const float *)(label+0x5c);
    float width=extent110(label,0x4c,0x3c);
    if(width==0.f)width=extent110(parent,0x4c,0x3c)-padding[0]-padding[2];
    float band=extent110(parent,0x50,0x40),height=extent110(label,0x50,0x40);
    if(height==0.f)height=band-padding[1]-padding[3];
    if(!(width>=48.f&&band>=24.f&&height>0.f)||!*title){write110(label,name,b);return;}
    char pair[384];
    unsigned n=append_line110(pair,sizeof(pair),name);
    if(!n||n+2>=sizeof(pair)){write110(label,name,b);return;}
    pair[n++]='\n';
    if(!append_line110(pair+n,sizeof(pair)-n,title)){write110(label,name,b);return;}
    /* Ask this label's own renderer for both measurements. A single-line
     * renderer or a title that wraps beyond two rows keeps the name legible. */
    float (*text_height)(Addr)=(void *)(b+0x2ebbb8);
    float (*text_width)(Addr)=(void *)(b+0x2ebb40);
    void (*setfont)(Addr,const char *)=(void *)(b+0x2eb980);
    for(unsigned i=0;i<2;i++){
        setfont(label,i?"font_text_1":"font_text_2");
        write110(label,name,b);
        float line=text_height(label);
        write110(label,pair,b);
        float both=text_height(label);
        if(!(line>0.f&&both>=line*1.5f&&both<=line*2.4f&&text_width(label)<=width))continue;
        float growth=both-height;
        if(growth>0.f){
            if(growth>14.f||band+growth>68.f)continue;
            void (*set_height)(Addr,float)=(void *)(b+0x2e5cbc);
            set_height(parent,band+growth);
            set_height(label,both);
        }
        return;
    }
    fit110(label,name,width,1,b);
}
static int officer_tag2927(const char *tag){
    return same110(tag,"lbl_name")||same110(tag,"lbl_general_name")||same110(tag,"ew6_fit_general_name")
        ||numbered110(tag,"m07_name_")||numbered110(tag,"lbl_recommend_name");
}
extern int gold_match98(const char *,Addr);
int officer_match_label2927(const char *text,Addr b,Addr label){
    return label&&text&&officer_tag2927(str110(label+0xd0))?gold_match98(text,b):0;
}
#include "officer_epithets2927.inc"
extern unsigned officer_worn_for_text2927(const char*,Addr);
extern unsigned officer_skin_owner2927(unsigned);
unsigned nameplate_bind110(Addr label,const char *text,Addr b){
    if(!label||!text)return 0;
    const char *tag=str110(label+0xd0);
    if(!officer_tag2927(tag))return 0;
    Addr parent=*(Addr *)(label+0x118);if(!parent)return 0;
    Addr (*find)(Addr,const char *)=(void *)(b+0x2e51c4);
    Addr sub=find(parent,"cl_officer_epithet");
    if(sub&&*(Addr *)(sub+0x118)!=parent)return 0;
    if(!sub&&!stock_ribbon110(parent))return 0;
    int locale=*(unsigned char *)(b+JL_PLATE_LANG110);
    const PlatePerson110 *p=locale?resolve110(text,b,locale==2):0;
    if(!sub){bind_stock_ribbon110(label,parent,p,locale,b);return p?p->id:~0u;}
    const char *title=p?word110(locale==1?p->title:p->en_title):"";
    float width=*(float *)(parent+0x3c),name_h=*(float *)(label+0x40),sub_h=*(float *)(sub+0x40);
    if(width<1||width>5000)width=*(float *)(parent+0x4c);
    const float *sub_margin=(const float *)(sub+0x5c);
    float top=sub_margin[1]-name_h;
    float margin[4]={sub_margin[0],top+(*title?0.f:sub_h*.5f),sub_margin[2],0.f};
    float room=*(float *)(label+0x4c);
    if(!(room>0 && room<=width))room=width-margin[0]-margin[2];
    ((void (*)(Addr,const float *))(b+0x2e4e64))(label,margin);
    ((void (*)(Addr,int))(b+0x2e5740))(sub,*title!=0);
    if(p){
        const char *name=word110(locale==1?p->name:p->en);
        if(*name)fit110(label,name,room,name_h>29.f?2:1,b);
    }else{
        /* A recycled cell may now be an empty slot or a player-renamed officer. */
        const char *current=str110(label+0x180);
        if(current&&*current && !same110(str110(label+0x168),name_h>29.f?"font_text_3":"font_text_2")){
            /* setFont does not modify the label's current text storage. */
            ((void (*)(Addr,const char *))(b+0x2eb980))(label,name_h>29.f?"font_text_3":"font_text_2");
        }
    }
    write110(sub,title,b);
    if(locale==1||locale==2){
        unsigned skin=officer_worn_for_text2927(text,b);
        if(skin)officer_update_title2927(label,officer_skin_owner2927(skin),skin,b);
    }
    return p?p->id:~0u;
}
