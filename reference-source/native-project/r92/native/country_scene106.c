/* Country selection only. Reading an owned roster and displaying general
 * details use the same live objects as the appointment window. */
#include "country_fit106.h"
#include "country_scenarios106.h"
#include "recommend_widgets106.h"
#include "native_layout72.h"
#define MAX_COUNTRY_ROWS106 8192u
#define PER_PAGE106 6u

extern RP92 ui_base50(void);
extern RU92 search_id48(void *);
extern const char *crownless_text92(const char *,RP92);
typedef struct {
    RP92 general,definition;
    RU92 id,index;
    uint8_t tier,reason[2],stars[2];
} CountryCandidate106;
typedef struct {
    CountryFit106 table;
    const uint8_t *asset,*row;
    RP92 scene,kernel,form,country,manager;
    RU92 scenario,config,loaded,opened,page,count,has_roster;
    CountryCandidate106 rows[MAX_COUNTRY_ROWS106];
    RU92 detailId08;
} CountryScene106;
_Static_assert(sizeof(CountryScene106)<=JL_GEAR_LOCKS107-JL_COUNTRY_FIT106,"country advice reservation");

static CountryScene106 *state106(RP92 b){return (void *)(b+JL_COUNTRY_FIT106);}
static RP92 ptr106(RP92 p,unsigned offset){return *(RP92 *)(p+offset)&0x00fffffffffffffful;}
static unsigned word106(RP92 p,unsigned offset){return *(unsigned *)(p+offset);}
static const char names106[][12]={"","步兵","骑兵","弓兵","器械","火枪","火炮","要塞","舰船"};
static const char tiers106[][40]={"兵种适配　高","兵种适配　中","兵种适配　低","资料不足"};

/* This project-owned optional asset is read through public Android NDK
 * functions. An asset of another format is rejected by the CM07 reader. */
static void load106(CountryScene106 *s,RP92 b){
    if(s->loaded)return;
    RP92 manager_global=*(RP92 *)(b+0x8f2970);
    if(!manager_global||!*(RP92 *)manager_global)return;
    RP92 asset=((RP92 (*)(RP92,const char *,int))(b+0x15b2a0))(*(RP92 *)manager_global,"crownless/m07_recommend.bin",2);
    if(!asset){s->loaded=1;return;}
    s->loaded=2;
    long length=((long (*)(RP92))(b+0x15b5b0))(asset);
    uint8_t *buf=0;
    if(length>=80&&length<=8*1024*1024){
        buf=((void *(*)(size_t))(b+0x158ee0))((size_t)length);
        if(buf){
            long done=0;
            while(done<length){
                int got=((int (*)(RP92,void *,size_t))(b+0x1576f0))(asset,buf+done,(size_t)(length-done));
                if(got<=0||got>length-done)break;
                done+=got;
            }
            if(done==length&&country_fit_open106(&s->table,buf,(size_t)length,(CountryDigest106)(b+0x51d77c))){
                s->asset=buf;s->loaded=3;buf=0;
            }
        }
    }
    ((void (*)(RP92))(b+0x157420))(asset);
    if(buf)((void (*)(void *))(b+0x159f50))(buf);
}
static RP92 manager106(RP92 k){
    RP92 world=k?ptr106(k,0x2f8):0,hq=world?ptr106(world,0x70):0;
    return hq?ptr106(hq,0x80):0;
}
static int context106(CountryScene106 *s,RP92 k,RP92 scene,RP92 b){
    if(scene!=s->scene||k!=s->kernel||!scene||ptr106(scene,8)!=k||ptr106(scene,0x60)!=s->form)return 0;
    RP92 country=ptr106(scene,0x270),def=country?ptr106(country,8):0,cfg=ptr106(k,0x168);
    if(!def||!cfg||country!=s->country||word106(scene,0x278)!=s->scenario)return 0;
    RP92 row=((RP92 (*)(RP92,RU92,RU92))(b+0x19eb5c))(cfg,s->scenario,word106(def,0));
    return row&&word106(row,0)==s->config;
}
static int before106(const CountryCandidate106 *x,const CountryCandidate106 *y){
    return x->tier<y->tier||(x->tier==y->tier&&(x->id<y->id||(x->id==y->id&&x->index<y->index)));
}
static void sift106(CountryCandidate106 *r,unsigned n,unsigned parent){
    for(;;){
        unsigned child=parent*2+1;if(child>=n)return;
        if(child+1<n&&before106(&r[child],&r[child+1]))child++;
        if(!before106(&r[parent],&r[child]))return;
        CountryCandidate106 tmp=r[parent];r[parent]=r[child];r[child]=tmp;parent=child;
    }
}
static void collect106(CountryScene106 *s,RP92 b){
    s->count=0;s->has_roster=0;s->manager=manager106(s->kernel);
    if(!s->manager||!s->row)return;
    RP92 begin=ptr106(s->manager,0x10),end=ptr106(s->manager,0x18),cap=ptr106(s->manager,0x20);
    if((begin|end|cap)&7||end<begin||cap<end||end-begin>8ul*MAX_COUNTRY_ROWS106||(!begin&&end))return;
    s->has_roster=1;
    for(RP92 it=begin;it<end;it+=8){
        RP92 g=ptr106(it,0);if(!g)continue;
        RU92 id=search_id48((void *)g);RP92 def=ptr106(g,0x78);
        if(!id||!def||((RP92 (*)(RP92,RU92))(b+0x1c8d58))(s->manager,id)!=g)continue;
        const uint8_t *record=country_fit_general106(&s->table,id);
        RU92 ability=((RU92 (*)(RP92))(b+0x6f13658))(def);
        int stars[8];
        for(unsigned i=0;i<8;i++)stars[i]=ability&&ability<=65535&&*(RP92 *)(b+0x6f9a050+8ul*ability)?
            ((int (*)(RP92,RU92,RU92))(b+0x6f0026c))(b+0x6f9a050,ability,i+1):-1;
        CountryTier106 result=country_fit_tier106(&s->table,s->row,record,stars);
        CountryCandidate106 *r=&s->rows[s->count++];
        *r=(CountryCandidate106){.general=g,.definition=def,.id=id,.index=(RU92)((it-begin)/8),.tier=(uint8_t)result.tier};
        for(unsigned j=0;j<2;j++){
            r->reason[j]=result.strongest[j];
            if(r->reason[j])r->stars[j]=(uint8_t)stars[r->reason[j]-1];
        }
    }
    for(unsigned i=s->count/2;i;i--)sift106(s->rows,s->count,i-1);
    for(unsigned i=s->count;i>1;i--){
        CountryCandidate106 t=s->rows[0];s->rows[0]=s->rows[i-1];s->rows[i-1]=t;sift106(s->rows,i-1,0);
    }
    unsigned write=0;
    for(unsigned read=0;read<s->count;read++){
        if(write&&s->rows[read].id==s->rows[write-1].id)continue;
        s->rows[write++]=s->rows[read];
    }
    s->count=write;
}
static void render106(CountryScene106 *s,RP92 b){
    unsigned pages=s->count?(s->count+PER_PAGE106-1)/PER_PAGE106:1;
    if(s->page>=pages)s->page=pages-1;
    char key[48],label[300];
    for(unsigned i=0;i<PER_PAGE106;i++){
        unsigned pos=s->page*PER_PAGE106+i;
        widget92(key,"card_m07_",i);show92(s->form,key,pos<s->count,b);
        if(pos>=s->count)continue;
        CountryCandidate106 *r=&s->rows[pos];
        widget92(key,"m07_name_",i);text92(s->form,key,crownless_text92(string92(r->definition+8),b),b);
        widget92(key,"m07_tier_",i);text92(s->form,key,tiers106[r->tier],b);
        unsigned len=0;label[0]=0;
        for(unsigned j=0;j<2&&r->reason[j];j++){
            unsigned index=r->reason[j];
            if(j)len=append92(label,len,sizeof(label),"　");
            len=append92(label,len,sizeof(label),names106[index]);len=append92(label,len,sizeof(label)," ");
            unsigned den=country_fit_den106(s->row),weight=country_fit_weight106(s->row,index-1);
            len=number92(label,len,sizeof(label),weight);len=append92(label,len,sizeof(label),"/");
            len=number92(label,len,sizeof(label),den);len=append92(label,len,sizeof(label)," · ");
            len=number92(label,len,sizeof(label),r->stars[j]/10);
            if(r->stars[j]%10){len=append92(label,len,sizeof(label),".");len=number92(label,len,sizeof(label),r->stars[j]%10);}
            len=append92(label,len,sizeof(label),"星");
        }
        widget92(key,"m07_reason_",i);text92(s->form,key,label,b);
    }
    const char *status="";
    if(!s->row)status="暂时无法读取兵种适配资料";
    else if(!s->has_roster)status="暂时无法读取总部名单";
    else if(!s->count)status="总部尚无可查看的将领";
    text92(s->form,"m07_status",status,b);
    unsigned len=number92(label,0,sizeof(label),s->page+1);
    len=append92(label,len,sizeof(label)," / ");number92(label,len,sizeof(label),pages);
    text92(s->form,"m07_page",label,b);
    show92(s->form,"m07_prev",s->page>0,b);show92(s->form,"m07_next",s->page+1<pages,b);
}
static void close106(RP92 k,RP92 e,RP92 scene){
    (void)e;RP92 b=ui_base50();CountryScene106 *s=state106(b);
    if(s->scene==scene&&s->kernel==k&&ptr106(scene,0x60)==s->form){
        show92(s->form,"gbox_m07",0,b);s->opened=0;s->detailId08=0;
    }
}
static void open106(RP92 k,RP92 e,RP92 scene){
    (void)e;RP92 b=ui_base50();CountryScene106 *s=state106(b);
    if(!context106(s,k,scene,b))return;
    s->row=s->loaded==3?country_fit_row106(&s->table,s->scenario,s->config):0;
    collect106(s,b);s->page=0;s->detailId08=0;
    char title[216],traits[360];unsigned n=0;title[0]=traits[0]=0;
    if(s->row){
        /* The native scene's selected country row is the authoritative identity. */
        unsigned at=0;
        for(unsigned i=0;i<sizeof(scenarios106)/sizeof(*scenarios106);i++)if(scenarios106[i].id==s->scenario){
            at=append92(title,at,sizeof(title),crownless_text92(scenarios106[i].name,b));
            at=append92(title,at,sizeof(title)," · ");break;
        }
        at=append92(title,at,sizeof(title),crownless_text92(country_fit_name106(&s->table,s->row),b));
        append92(title,at,sizeof(title),"　兵种适配");
        for(unsigned i=0;i<2;i++){
            int tech=0;const char *trait=country_fit_trait106(&s->table,s->row,i,&tech);if(!trait)continue;
            if(n)n=append92(traits,n,sizeof(traits),"　");
            n=append92(traits,n,sizeof(traits),tech?"国家科技　":"特色兵种　");
            n=append92(traits,n,sizeof(traits),crownless_text92(trait,b));
        }
    }
    text92(s->form,"m07_title",title[0]?title:"兵种适配",b);text92(s->form,"m07_traits",traits,b);
    render106(s,b);show92(s->form,"gbox_m07",1,b);s->opened=1;
}
static void page106(RP92 k,RP92 scene,int change){
    RP92 b=ui_base50();CountryScene106 *s=state106(b);
    if(!s->opened||!context106(s,k,scene,b)){close106(k,0,scene);return;}
    collect106(s,b);
    s->detailId08=0;
    if(change<0){if(s->page)s->page--;}else s->page++;
    render106(s,b);
}
static void prev106(RP92 k,RP92 e,RP92 scene){(void)e;page106(k,scene,-1);}
static void next106(RP92 k,RP92 e,RP92 scene){(void)e;page106(k,scene,1);}
static void detail106(RP92 k,RP92 scene,unsigned index){
    RP92 b=ui_base50();CountryScene106 *s=state106(b);
    if(!s->opened||!context106(s,k,scene,b)){close106(k,0,scene);return;}
    unsigned n=s->page*PER_PAGE106+index;
    if(n>=s->count)return;
    CountryCandidate106 row=s->rows[n];RP92 m=manager106(k);
    if(m!=s->manager||!m||((RP92 (*)(RP92,RU92))(b+0x1c8d58))(m,row.id)!=row.general||
       ptr106(row.general,0x78)!=row.definition||search_id48((void *)row.general)!=row.id){
        collect106(s,b);render106(s,b);return;
    }
    s->detailId08=row.id;
    if(!open_general_info106(k,row.general,b))s->detailId08=0;
}
#define INFO106(N) static void info##N##106(RP92 k,RP92 e,RP92 scene){(void)e;detail106(k,scene,N);}
INFO106(0) INFO106(1) INFO106(2) INFO106(3) INFO106(4) INFO106(5)
void country_bind106(RP92 scene,RP92 config,RP92 b){
    if(!scene||!config||!ptr106(scene,0x60))return;
    CountryScene106 *s=state106(b);
    RU92 id=s->detailId08;
    if(s->scene!=scene||s->kernel!=ptr106(scene,8)||s->country!=ptr106(scene,0x270)||
       s->scenario!=word106(scene,0x278)||s->config!=word106(config,0)||s->manager!=manager106(ptr106(scene,8)))id=0;
    s->detailId08=0;
    s->scene=scene;s->kernel=ptr106(scene,8);s->form=ptr106(scene,0x60);s->country=ptr106(scene,0x270);
    s->scenario=word106(scene,0x278);s->config=word106(config,0);s->opened=0;s->count=0;s->row=0;
    load106(s,b);show92(s->form,"gbox_m07",0,b);
    int present=s->loaded>=2&&s->country&&s->scenario&&s->config;
    show92(s->form,"m07_open",present,b);
    if(!present)return;
    void (*bind)(RP92,int,const char *,void (*)(RP92,RP92,RP92))=(void *)(b+0x1e5ba0);
    bind(scene,0,"m07_open",open106);bind(scene,0,"m07_close",close106);
    bind(scene,0,"m07_mask",close106);bind(scene,0,"m07_prev",prev106);bind(scene,0,"m07_next",next106);
    bind(scene,0,"m07_info_0_92",info0106);bind(scene,0,"m07_info_1_92",info1106);
    bind(scene,0,"m07_info_2_92",info2106);bind(scene,0,"m07_info_3_92",info3106);
    bind(scene,0,"m07_info_4_92",info4106);bind(scene,0,"m07_info_5_92",info5106);
    if(id&&context106(s,s->kernel,scene,b)){
        unsigned previous=s->page;open106(s->kernel,0,scene);s->page=previous;
        for(unsigned i=0;i<s->count;i++)if(s->rows[i].id==id){s->page=i/PER_PAGE106;break;}
        render106(s,b);
    }
}
int country_back106(RP92 scene,RP92 kernel,RP92 b){
    CountryScene106 *s=state106(b);
    if(!s->opened||s->scene!=scene||s->kernel!=kernel||ptr106(scene,0x60)!=s->form)return 0;
    RP92 panel=child92(s->form,"gbox_m07",b);
    if(!panel||!*(unsigned char *)(panel+0x154)){s->opened=0;return 0;}
    close106(kernel,0,scene);return 1;
}
