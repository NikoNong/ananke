/* Mod5 派系特性。数值与归属全部来自 faction_ops_config.json，
 * 不改战斗公式，不改 policy_data195.h，不覆盖原版七项临时国策。 */
#include "undo178.h"
#include "faction_ops291305.h"
#ifndef CROWNLESS_FACTION_OPS_HOST
#include "faction_runtime2913.h"
#endif
#include "actions92.h"
#include "turns92.h"
#include "entities92.h"
#include "raven_asset108.h"
/* Freestanding: no libc string.h. */
static void *f5_memcpy(void *d, const void *s, unsigned n){
 unsigned char *dd=d; const unsigned char *ss=s;
 while(n--) *dd++=*ss++;
 return d;
}
static void *f5_memset(void *d, int c, unsigned n){
 unsigned char *dd=d;
 while(n--) *dd++=(unsigned char)c;
 return d;
}

/* Compiler may emit memcpy for F5Arch assignment; provide freestanding copies
 * so the linker does not pull compiler-rt (SHT_NOBITS spinlocks). */
void *memcpy(void *d, const void *s, unsigned long n){return f5_memcpy(d,s,(unsigned)n);}
void *memset(void *d, int c, unsigned long n){return f5_memset(d,c,(unsigned)n);}

#define F5_RAW_MAX 65536u
#define F5_RULE_MAX 12u
#define F5_ID_POOL_MAX 1024u
#define F5_CAMP0_MAX 32u
#define F5_REGEX_MAX 64u
#define F5_NAME_MAX 48u
#define F5_ID_MAX 40u
#define F5_BLURB_MAX 160u
#define F5_RES_MAX 2147483647u
#define F5_ASSET "crownless/mod5/faction_ops_config.json"
#define F5_MAGIC 0x46353135u /* "F515" */

typedef struct {
    char id[F5_ID_MAX];
    char name_zh[F5_NAME_MAX];
    char blurb_zh[F5_BLURB_MAX];
    unsigned produce_q[3];
    unsigned upkeep_q, recruit_q, exchange_q;
    int cap_eco, cap_mat;
    unsigned mob_every, mob_mat, mob_eco;
    unsigned levy_every, levy_mat, levy_eco;
    unsigned present;
} F5Arch;

typedef struct {
    unsigned arch;
    unsigned id_off, id_n;
    char regex[F5_REGEX_MAX];
    unsigned present;
} F5Rule;

typedef struct {
    unsigned loaded, apply_ai, default_arch, n_arch, n_rules, n_camp0;
    unsigned snap_owner, snap_seq, snap_valid;
    unsigned snap[3];
    unsigned n_ids;
    unsigned short ids[F5_ID_POOL_MAX];
    F5Arch arch[F5_ARCH_MAX+1];
    F5Rule rules[F5_RULE_MAX];
    unsigned camp0[F5_CAMP0_MAX];
} F5State;

_Static_assert(sizeof(F5State)<=0x2000,"mod5 state exceeds JL_FACTION_OPS 8KiB window");

extern R92P ui_base50(void);
#ifdef CROWNLESS_FACTION_OPS_HOST
static F5State f5_host_state;
static F5State *st5(R92P b){(void)b;return &f5_host_state;}
#else
static F5State *st5(R92P b){
 if(!b)b=ui_base50();
 return b?(F5State*)(b+JL_FACTION_OPS):0;
}
#endif

extern void actions_notify_resource92(R92P country, R92U index, R92U value, R92P base);

static R92P clean5(R92P p){return p&0x00fffffffffffffful;}
static R92P ptr5(R92P p, unsigned off){return p?*(R92P*)(clean5(p)+off):0;}
static Receipts92 *store5(R92P b){return (void*)(b+JL_RECEIPTS92);}
static R92U balance5(R92P c, R92U i){return *(R92U*)(c+0x70+i*4)^0x7ead3u;}

static unsigned copy_str(char *dst, unsigned cap, const char *s){
    unsigned i=0;
    if(!dst||!cap)return 0;
    if(!s)s="";
    for(;s[i]&&i+1<cap;i++)dst[i]=s[i];
    dst[i]=0;return i;
}
static int same_str(const char *a, const char *b){
    if(!a||!b)return a==b;
    while(*a&&*a==*b){a++;b++;}
    return *a==*b;
}
static int starts_str(const char *s, const char *p){
    if(!s||!p)return 0;
    while(*p){if(*s!=*p)return 0;s++;p++;}
    return 1;
}
static int contains_str(const char *hay, const char *needle){
    unsigned i,j;
    if(!hay||!needle||!*needle)return 0;
    for(i=0;hay[i];i++){
        for(j=0;needle[j]&&hay[i+j]&&hay[i+j]==needle[j];j++){}
        if(!needle[j])return 1;
    }
    return 0;
}
static unsigned arch_from_id(const char *id){
    if(same_str(id,"nomad_living_off_war"))return F5_ARCH_NOMAD;
    if(same_str(id,"crusade_mobilization"))return F5_ARCH_CRUSADE;
    if(same_str(id,"maritime_republic_trade"))return F5_ARCH_MARITIME;
    if(same_str(id,"imperial_provincial_levy"))return F5_ARCH_IMPERIAL;
    if(same_str(id,"feudal_levy"))return F5_ARCH_FEUDAL;
    if(same_str(id,"iqta_military_grant"))return F5_ARCH_IQTA;
    if(same_str(id,"reconquista_frontier"))return F5_ARCH_RECONQUISTA;
    if(same_str(id,"rus_princely_tribute"))return F5_ARCH_RUS;
    if(same_str(id,"tribal_warband_raid"))return F5_ARCH_TRIBAL;
    return 0;
}

/* ---- minimal JSON walker (this schema only) ---- */
typedef struct {const char *p,*end;} J5;
static void jsk(J5 *j){
    while(j->p<j->end){
        char c=*j->p;
        if(c!=' '&&c!='\t'&&c!='\n'&&c!='\r')break;
        j->p++;
    }
}
static int jhave(J5 *j, char c){jsk(j);return j->p<j->end&&*j->p==c;}
static int jtake(J5 *j, char c){if(!jhave(j,c))return 0;j->p++;return 1;}
static int jstr(J5 *j, char *dst, unsigned cap){
    unsigned i=0,hex; unsigned char h;
    if(!jtake(j,'"'))return 0;
    while(j->p<j->end&&*j->p!='"'){
        char c=*j->p++;
        if(c=='\\'&&j->p<j->end){
            c=*j->p++;
            if(c=='n')c='\n';
            else if(c=='t')c='\t';
            else if(c=='u'&&j->p+4<=j->end){
                hex=0;
                for(h=0;h<4;h++){
                    char d=*j->p++;
                    hex<<=4;
                    if(d>='0'&&d<='9')hex+=(unsigned)(d-'0');
                    else if(d>='a'&&d<='f')hex+=(unsigned)(d-'a'+10);
                    else if(d>='A'&&d<='F')hex+=(unsigned)(d-'A'+10);
                }
                if(hex>=0x80){
                    /* BMP utf-8, 2 or 3 bytes */
                    if(hex<0x800){
                        if(i+2<cap){dst[i++]=(char)(0xc0|(hex>>6));dst[i++]=(char)(0x80|(hex&0x3f));}
                    }else if(i+3<cap){
                        dst[i++]=(char)(0xe0|(hex>>12));
                        dst[i++]=(char)(0x80|((hex>>6)&0x3f));
                        dst[i++]=(char)(0x80|(hex&0x3f));
                    }
                    continue;
                }
                c=(char)hex;
            }
        }
        if(i+1<cap)dst[i++]=c;
    }
    if(!jtake(j,'"'))return 0;
    if(dst&&cap)dst[i]=0;
    return 1;
}
static int jnum(J5 *j, int *out){
    int sign=1,n=0,any=0;
    jsk(j);
    if(jtake(j,'-'))sign=-1;
    while(j->p<j->end&&*j->p>='0'&&*j->p<='9'){n=n*10+(*j->p-'0');j->p++;any=1;}
    if(jtake(j,'.')){
        /* keep integer thousandths if we see 0.85 etc. Callers use jfrac. */
        while(j->p<j->end&&*j->p>='0'&&*j->p<='9')j->p++;
    }
    if(out)*out=sign*n;
    return any;
}
/* Parse a JSON number as thousandths (1.2 -> 1200, 0.85 -> 850, 40 -> 40000? no: integers stay as-is).
 * We use jfrac only for multipliers; bonuses use jnum. */
static int jfrac(J5 *j, unsigned *q){
    int sign=1,ip=0,fp=0,scale=1,any=0;
    jsk(j);
    if(jtake(j,'-'))sign=-1;
    while(j->p<j->end&&*j->p>='0'&&*j->p<='9'){ip=ip*10+(*j->p-'0');j->p++;any=1;}
    if(jtake(j,'.')){
        while(j->p<j->end&&*j->p>='0'&&*j->p<='9'){
            if(scale<1000){fp=fp*10+(*j->p-'0');scale*=10;}
            j->p++;any=1;
        }
        while(scale<1000){fp*=10;scale*=10;}
    }else fp=0;
    if(!any)return 0;
    {
        int v=sign*(ip*1000+fp);
        if(v<0)v=0;
        if(q)*q=(unsigned)v;
    }
    return 1;
}
static int jbool(J5 *j, unsigned *v){
    jsk(j);
    if(j->p+4<=j->end&&starts_str(j->p,"true")){j->p+=4;if(v)*v=1;return 1;}
    if(j->p+5<=j->end&&starts_str(j->p,"false")){j->p+=5;if(v)*v=0;return 1;}
    return 0;
}
static int jskip(J5 *j);
static int jskip_obj(J5 *j){
    if(!jtake(j,'{'))return 0;
    jsk(j);
    if(jtake(j,'}'))return 1;
    for(;;){
        char k[64];
        if(!jstr(j,k,sizeof k)||!jtake(j,':')||!jskip(j))return 0;
        jsk(j);
        if(jtake(j,'}'))return 1;
        if(!jtake(j,','))return 0;
    }
}
static int jskip_arr(J5 *j){
    if(!jtake(j,'['))return 0;
    jsk(j);
    if(jtake(j,']'))return 1;
    for(;;){
        if(!jskip(j))return 0;
        jsk(j);
        if(jtake(j,']'))return 1;
        if(!jtake(j,','))return 0;
    }
}
static int jskip(J5 *j){
    jsk(j);
    if(j->p>=j->end)return 0;
    if(*j->p=='"')return jstr(j,0,0);
    if(*j->p=='{')return jskip_obj(j);
    if(*j->p=='[')return jskip_arr(j);
    if(*j->p=='t'||*j->p=='f')return jbool(j,0);
    if(*j->p=='n'&&j->p+4<=j->end&&starts_str(j->p,"null")){j->p+=4;return 1;}
    {int tmp;unsigned q;const char *save=j->p;if(jfrac(j,&q))return 1;j->p=save;return jnum(j,&tmp);}
}

static void arch_defaults(F5Arch *a){
    a->produce_q[0]=a->produce_q[1]=a->produce_q[2]=F5_Q_ONE;
    a->upkeep_q=a->recruit_q=a->exchange_q=F5_Q_ONE;
    a->cap_eco=a->cap_mat=0;
    a->mob_every=a->mob_mat=a->mob_eco=0;
    a->levy_every=a->levy_mat=a->levy_eco=0;
}

static int parse_params(J5 *j, F5Arch *a){
    if(!jtake(j,'{'))return 0;
    jsk(j);
    if(jtake(j,'}'))return 1;
    for(;;){
        char key[40];
        if(!jstr(j,key,sizeof key)||!jtake(j,':'))return 0;
        if(same_str(key,"produce_mult")){
            if(!jtake(j,'{'))return 0;
            jsk(j);
            if(!jtake(j,'}')){
                for(;;){
                    char ik[8]; unsigned q; int kind;
                    if(!jstr(j,ik,sizeof ik)||!jtake(j,':')||!jfrac(j,&q))return 0;
                    kind=ik[0]=='0'?0:ik[0]=='1'?1:ik[0]=='2'?2:-1;
                    if(kind>=0)a->produce_q[kind]=q;
                    jsk(j);
                    if(jtake(j,'}'))break;
                    if(!jtake(j,','))return 0;
                }
            }
        }else if(same_str(key,"upkeep_mult")){
            if(!jfrac(j,&a->upkeep_q))return 0;
        }else if(same_str(key,"recruit_cost_mult")){
            if(!jfrac(j,&a->recruit_q))return 0;
        }else if(same_str(key,"exchange_cost_mult")){
            if(!jfrac(j,&a->exchange_q))return 0;
        }else if(same_str(key,"capture_economy_bonus")){
            if(!jnum(j,&a->cap_eco))return 0;
        }else if(same_str(key,"capture_material_bonus")){
            if(!jnum(j,&a->cap_mat))return 0;
        }else if(same_str(key,"mobilization_every_rounds")){
            int n=0;if(!jnum(j,&n))return 0;a->mob_every=n>0?(unsigned)n:0;
        }else if(same_str(key,"mobilization_material")){
            int n=0;if(!jnum(j,&n))return 0;a->mob_mat=n>0?(unsigned)n:0;
        }else if(same_str(key,"mobilization_economy")){
            int n=0;if(!jnum(j,&n))return 0;a->mob_eco=n>0?(unsigned)n:0;
        }else if(same_str(key,"levy_every_rounds")){
            int n=0;if(!jnum(j,&n))return 0;a->levy_every=n>0?(unsigned)n:0;
        }else if(same_str(key,"levy_material")){
            int n=0;if(!jnum(j,&n))return 0;a->levy_mat=n>0?(unsigned)n:0;
        }else if(same_str(key,"levy_economy")){
            int n=0;if(!jnum(j,&n))return 0;a->levy_eco=n>0?(unsigned)n:0;
        }else if(!jskip(j))return 0;
        jsk(j);
        if(jtake(j,'}'))return 1;
        if(!jtake(j,','))return 0;
    }
}

static int parse_one_arch(J5 *j, F5Arch *a){
    arch_defaults(a);
    if(!jtake(j,'{'))return 0;
    jsk(j);
    if(jtake(j,'}'))return 1;
    for(;;){
        char key[32];
        if(!jstr(j,key,sizeof key)||!jtake(j,':'))return 0;
        if(same_str(key,"id")){if(!jstr(j,a->id,sizeof a->id))return 0;}
        else if(same_str(key,"name_zh")){if(!jstr(j,a->name_zh,sizeof a->name_zh))return 0;}
        else if(same_str(key,"ui_blurb_zh")||same_str(key,"blurb_zh")){if(!jstr(j,a->blurb_zh,sizeof a->blurb_zh))return 0;}
        else if(same_str(key,"params")){if(!parse_params(j,a))return 0;}
        else if(!jskip(j))return 0;
        jsk(j);
        if(jtake(j,'}'))return 1;
        if(!jtake(j,','))return 0;
    }
}

static int pool_add(F5State *S, F5Rule *r, unsigned v){
    unsigned i;
    if(!v||v>65535u)return 1;
    if(S->n_ids>=F5_ID_POOL_MAX)return 0;
    /* de-dup within this rule */
    for(i=0;i<r->id_n;i++)if(S->ids[r->id_off+i]==(unsigned short)v)return 1;
    if(r->id_n==0)r->id_off=S->n_ids;
    else if(r->id_off+r->id_n!=S->n_ids)return 0; /* rule ids must be a suffix of the pool */
    S->ids[S->n_ids++]=(unsigned short)v;
    r->id_n++;
    return 1;
}
static int parse_exact_ids(J5 *j, F5State *S, F5Rule *r){
    jsk(j);
    if(jhave(j,'[')){
        if(!jtake(j,'['))return 0;
        jsk(j);
        if(jtake(j,']'))return 1;
        for(;;){
            int n=0;
            if(!jnum(j,&n))return 0;
            if(n>0&&!pool_add(S,r,(unsigned)n))return 0;
            jsk(j);
            if(jtake(j,']'))return 1;
            if(!jtake(j,','))return 0;
        }
    }
    if(!jtake(j,'{'))return 0;
    jsk(j);
    if(jtake(j,'}'))return 1;
    for(;;){
        char k[16];
        if(!jstr(j,k,sizeof k)||!jtake(j,':'))return 0;
        {unsigned i=0,v=0;for(;k[i]>='0'&&k[i]<='9';i++)v=v*10+(unsigned)(k[i]-'0');
         if(v&&!pool_add(S,r,v))return 0;}
        if(!jskip(j))return 0;
        jsk(j);
        if(jtake(j,'}'))return 1;
        if(!jtake(j,','))return 0;
    }
}

static int parse_one_rule(J5 *j, F5State *S, F5Rule *r){
    r->arch=0;r->id_off=S->n_ids;r->id_n=0;r->regex[0]=0;
    if(!jtake(j,'{'))return 0;
    jsk(j);
    if(jtake(j,'}'))return 1;
    for(;;){
        char key[48];
        if(!jstr(j,key,sizeof key)||!jtake(j,':'))return 0;
        if(same_str(key,"archetype")){
            char id[F5_ID_MAX];
            if(!jstr(j,id,sizeof id))return 0;
            r->arch=arch_from_id(id);
        }else if(same_str(key,"name_regex")){
            jsk(j);
            if(jhave(j,'n')||jhave(j,'"')){
                if(jhave(j,'n')){if(!jskip(j))return 0;r->regex[0]=0;}
                else if(!jstr(j,r->regex,sizeof r->regex))return 0;
            }else if(!jskip(j))return 0;
        }else if(same_str(key,"exact_country_ids")||same_str(key,"exact_country_ids_verified_examples")){
            if(!parse_exact_ids(j,S,r))return 0;
        }else if(!jskip(j))return 0;
        jsk(j);
        if(jtake(j,'}'))return 1;
        if(!jtake(j,','))return 0;
    }
}

static int parse_camp0(J5 *j, F5State *S){
    if(!jtake(j,'['))return 0;
    jsk(j);
    if(jtake(j,']'))return 1;
    for(;;){
        unsigned packed=0;
        jsk(j);
        if(jhave(j,'[')){
            int a=0,b=0;
            if(!jtake(j,'[')||!jnum(j,&a)||!jtake(j,',')||!jnum(j,&b)||!jtake(j,']'))return 0;
            if(a>0&&a<65536&&b>0&&b<65536)packed=((unsigned)a<<16)|(unsigned)b;
        }else{
            int n=0;if(!jnum(j,&n))return 0;
            if(n>0)packed=(unsigned)n;
        }
        if(packed&&S->n_camp0<F5_CAMP0_MAX)S->camp0[S->n_camp0++]=packed;
        jsk(j);
        if(jtake(j,']'))return 1;
        if(!jtake(j,','))return 0;
    }
}

static int parse_root(J5 *j, F5State *S){
    if(!jtake(j,'{'))return 0;
    jsk(j);
    if(jtake(j,'}'))return 1;
    for(;;){
        char key[40];
        if(!jstr(j,key,sizeof key)||!jtake(j,':'))return 0;
        if(same_str(key,"default_archetype")){
            char id[F5_ID_MAX];
            if(!jstr(j,id,sizeof id))return 0;
            S->default_arch=arch_from_id(id);
        }else if(same_str(key,"apply_to_ai")){
            jsk(j);
            if(jhave(j,'{')){
                if(!jtake(j,'{'))return 0;
                jsk(j);
                if(!jtake(j,'}')){
                    for(;;){
                        char k2[32];
                        if(!jstr(j,k2,sizeof k2)||!jtake(j,':'))return 0;
                        if(same_str(k2,"default")){if(!jbool(j,&S->apply_ai)&&!jskip(j))return 0;}
                        else if(!jskip(j))return 0;
                        jsk(j);
                        if(jtake(j,'}'))break;
                        if(!jtake(j,','))return 0;
                    }
                }
            }else if(!jbool(j,&S->apply_ai)&&!jskip(j))return 0;
        }else if(same_str(key,"archetypes")){
            if(!jtake(j,'{'))return 0;
            jsk(j);
            if(!jtake(j,'}')){
                for(;;){
                    char id[F5_ID_MAX]; unsigned slot; F5Arch tmp;
                    if(!jstr(j,id,sizeof id)||!jtake(j,':'))return 0;
                    f5_memset(&tmp,0,sizeof tmp);
                    if(!parse_one_arch(j,&tmp))return 0;
                    if(!tmp.id[0])copy_str(tmp.id,sizeof tmp.id,id);
                    slot=arch_from_id(tmp.id[0]?tmp.id:id);
                    if(slot&&slot<=F5_ARCH_MAX){
                        S->arch[slot]=tmp;S->arch[slot].present=1;
                        if(slot>S->n_arch)S->n_arch=slot;
                    }
                    jsk(j);
                    if(jtake(j,'}'))break;
                    if(!jtake(j,','))return 0;
                }
            }
        }else if(same_str(key,"assignment_rules")){
            if(!jtake(j,'['))return 0;
            jsk(j);
            if(!jtake(j,']')){
                for(;;){
                    if(S->n_rules>=F5_RULE_MAX){if(!jskip(j))return 0;}
                    else if(!parse_one_rule(j,S,&S->rules[S->n_rules]))return 0;
                    else {S->rules[S->n_rules].present=1;S->n_rules++;}
                    jsk(j);
                    if(jtake(j,']'))break;
                    if(!jtake(j,','))return 0;
                }
            }
        }else if(same_str(key,"camp0_pairs")||same_str(key,"camp0_keys")){
            if(!parse_camp0(j,S))return 0;
        }else if(same_str(key,"ui_blurbs")){
            if(!jtake(j,'{'))return 0;
            jsk(j);
            if(!jtake(j,'}')){
                for(;;){
                    char id[F5_ID_MAX]; unsigned slot;
                    if(!jstr(j,id,sizeof id)||!jtake(j,':'))return 0;
                    slot=arch_from_id(id);
                    if(slot){if(!jstr(j,S->arch[slot].blurb_zh,sizeof S->arch[slot].blurb_zh))return 0;}
                    else if(!jskip(j))return 0;
                    jsk(j);
                    if(jtake(j,'}'))break;
                    if(!jtake(j,','))return 0;
                }
            }
        }else if(!jskip(j))return 0;
        jsk(j);
        if(jtake(j,'}'))return 1;
        if(!jtake(j,','))return 0;
    }
}

static void sort_all_ids(F5State *S);

__attribute__((used)) void faction_ops_reset(void){
 F5State *S=st5(0);if(!S)return;
 f5_memset(S,0,sizeof *S);S->apply_ai=1;S->default_arch=F5_ARCH_FEUDAL;
}

__attribute__((used)) int faction_ops_load_bytes(const void *data, unsigned size){
    J5 j; F5State *S;
    faction_ops_reset();
    S=st5(0);if(!S)return 0;
    if(!data||!size||size>=F5_RAW_MAX)return 0;
    j.p=(const char*)data;j.end=j.p+size;
    if(!parse_root(&j,S)){faction_ops_reset();return 0;}
    if(!S->default_arch)S->default_arch=F5_ARCH_FEUDAL;
    if(!S->arch[S->default_arch].present)return 0;
    sort_all_ids(S);
    S->loaded=F5_MAGIC;
    return 1;
}

__attribute__((used)) int faction_ops_loaded(void){F5State *S=st5(0);return S&&S->loaded==F5_MAGIC?1:0;}

__attribute__((used)) int faction_ops_ensure(R92P base){
    size_t n=0;char *plan; F5State *S=st5(base);
    if(S&&S->loaded==F5_MAGIC)return 1;
    if(!base)return 0;
    plan=raven_asset108((uintptr_t)base,F5_ASSET,F5_RAW_MAX-1,&n);
    if(!plan||!n)return 0;
    {int ok=faction_ops_load_bytes(plan,(unsigned)n);
     ((void(*)(void*))(base+0x1580f0))(plan);
     return ok;}
}

static int excluded_name(const char *name){
    return contains_str(name,"墙")||contains_str(name,"工具人");
}
static int regex_hit(const char *pat, const char *name){
    char tok[64]; unsigned i=0,n=0;
    if(!pat||!pat[0]||!name||!name[0])return 0;
    for(i=0;;i++){
        char c=pat[i];
        if(c&&c!='|'){
            if(n+1<sizeof tok)tok[n++]=c;
            continue;
        }
        tok[n]=0;
        if(n&&contains_str(name,tok))return 1;
        n=0;
        if(!c)break;
    }
    return 0;
}
static void sort_id_slice(unsigned short *a, unsigned n){
    unsigned i,j; unsigned short v;
    for(i=1;i<n;i++){
        v=a[i]; j=i;
        while(j&&a[j-1]>v){a[j]=a[j-1];j--;}
        a[j]=v;
    }
}
static void sort_all_ids(F5State *S){
    unsigned i,n=S->n_rules; if(n>F5_RULE_MAX)n=F5_RULE_MAX;
    for(i=0;i<n;i++)
        if(S->rules[i].id_n)sort_id_slice(S->ids+S->rules[i].id_off,S->rules[i].id_n);
}
static int has_id(const F5State *S, const F5Rule *r, unsigned country_id){
    unsigned lo=0,hi=r->id_n;
    const unsigned short *a;
    if(!country_id||!r->id_n)return 0;
    a=S->ids+r->id_off;
    while(lo<hi){
        unsigned mid=lo+((hi-lo)>>1);
        unsigned v=a[mid];
        if(v==country_id)return 1;
        if(v<country_id)lo=mid+1;else hi=mid;
    }
    return 0;
}

__attribute__((used)) unsigned faction_ops_assign(unsigned country_id, const char *name, unsigned camp){
    unsigned i,n; F5State *S=st5(0);
    if(!S||S->loaded!=F5_MAGIC)return 0;
    if(camp==0)return 0;
    n=S->n_rules; if(n>F5_RULE_MAX)n=F5_RULE_MAX;
    for(i=0;i<n;i++){
        const F5Rule *r=&S->rules[i];
        if(!r->present||!r->arch)continue;
        if(country_id&&has_id(S,r,country_id))return r->arch;
        if(name&&r->regex[0]&&regex_hit(r->regex,name)){
            if(excluded_name(name))continue;
            return r->arch;
        }
    }
    return S->default_arch;
}

static const F5Arch *arch_at(unsigned arch){
    F5State *S=st5(0);
    if(!S||S->loaded!=F5_MAGIC||arch<1||arch>F5_ARCH_MAX||!S->arch[arch].present)return 0;
    return &S->arch[arch];
}
__attribute__((used)) unsigned faction_ops_produce_q(unsigned arch, unsigned kind){
    const F5Arch *a=arch_at(arch);
    if(!a||kind>2)return F5_Q_ONE;
    return a->produce_q[kind]?a->produce_q[kind]:F5_Q_ONE;
}
__attribute__((used)) unsigned faction_ops_upkeep_q(unsigned arch){const F5Arch *a=arch_at(arch);return a&&a->upkeep_q?a->upkeep_q:F5_Q_ONE;}
__attribute__((used)) unsigned faction_ops_recruit_q(unsigned arch){const F5Arch *a=arch_at(arch);return a&&a->recruit_q?a->recruit_q:F5_Q_ONE;}
__attribute__((used)) unsigned faction_ops_exchange_q(unsigned arch){const F5Arch *a=arch_at(arch);return a&&a->exchange_q?a->exchange_q:F5_Q_ONE;}
__attribute__((used)) unsigned faction_ops_capture_eco(unsigned arch){const F5Arch *a=arch_at(arch);return a&&a->cap_eco>0?(unsigned)a->cap_eco:0;}
__attribute__((used)) unsigned faction_ops_capture_mat(unsigned arch){const F5Arch *a=arch_at(arch);return a&&a->cap_mat>0?(unsigned)a->cap_mat:0;}
__attribute__((used)) unsigned faction_ops_mob_every(unsigned arch){const F5Arch *a=arch_at(arch);return a?a->mob_every:0;}
__attribute__((used)) unsigned faction_ops_mob_mat(unsigned arch){const F5Arch *a=arch_at(arch);return a?a->mob_mat:0;}
__attribute__((used)) unsigned faction_ops_mob_eco(unsigned arch){const F5Arch *a=arch_at(arch);return a?a->mob_eco:0;}
__attribute__((used)) unsigned faction_ops_levy_every(unsigned arch){const F5Arch *a=arch_at(arch);return a?a->levy_every:0;}
__attribute__((used)) unsigned faction_ops_levy_mat(unsigned arch){const F5Arch *a=arch_at(arch);return a?a->levy_mat:0;}
__attribute__((used)) unsigned faction_ops_levy_eco(unsigned arch){const F5Arch *a=arch_at(arch);return a?a->levy_eco:0;}
__attribute__((used)) const char *faction_ops_id(unsigned arch){const F5Arch *a=arch_at(arch);return a?a->id:"";}
__attribute__((used)) const char *faction_ops_name_zh(unsigned arch){const F5Arch *a=arch_at(arch);return a&&a->name_zh[0]?a->name_zh:"";}
__attribute__((used)) const char *faction_ops_blurb_zh(unsigned arch){const F5Arch *a=arch_at(arch);return a&&a->blurb_zh[0]?a->blurb_zh:"";}

__attribute__((used)) int faction_ops_adjust_delta(unsigned arch, unsigned kind, int delta){
    unsigned q=faction_ops_produce_q(arch,kind);
    long long v;
    if(q==F5_Q_ONE)return delta;
    v=(long long)delta*(long long)q;
    if(v>=0)v=(v+500)/1000;
    else v=(v-500)/1000;
    if(v>2147483647ll)v=2147483647ll;
    if(v<-2147483647ll)v=-2147483647ll;
    return (int)v;
}

__attribute__((used)) int faction_ops_ui_copy(unsigned country_id, const char *name, unsigned camp,
                        char *id, unsigned icap, char *title, unsigned tcap,
                        char *desc, unsigned dcap){
    unsigned arch=faction_ops_assign(country_id,name,camp);
    if(!arch)return 0;
    if(id)copy_str(id,icap,faction_ops_id(arch));
    if(title)copy_str(title,tcap,faction_ops_name_zh(arch));
    if(desc)copy_str(desc,dcap,faction_ops_blurb_zh(arch));
    return (int)arch;
}

#ifndef CROWNLESS_FACTION_OPS_HOST
static const Receipt92 *row5(const Receipts92 *s, R92U owner, R92U field){
    return receipts_lookup92(&s->live,(ReceiptKey92){F5_DOMAIN_ID,owner,0,field});
}
static int put5(Receipts92 *s, R92U owner, R92U field, R92U lo, R92U hi){
    return receipts_command92(s,F5_DOMAIN_ID,162,field)==1&&
           receipts_command92(s,owner,163,0)==1&&
           receipts_command92(s,lo,166,hi)==1;
}
static R92P game5(R92P b){return clean5(((R92P(*)(void))(b+0x1dcb3c))());}
static R92U prop5(R92P k, const char *name, R92P b){
    return k?((R92U(*)(R92P,const char*))(b+0x1ddc9c))(k,name):0;
}
static const char *dict5(R92P b, const char *key){
    R92P k=game5(b);
    const char *t=k&&key?((const char*(*)(R92P,const char*))(b+0x1de71c))(k,key):0;
    if(!t||!*t||!key)return 0;
    return same_str(t,key)?0:t;
}
static unsigned settings_id5(R92P c){
    R92P cfg=ptr5(c,8);
    return cfg?*(R92U*)cfg:0;
}
static int camp0_hit(unsigned conquest, unsigned country){
    unsigned key,i; F5State *S=st5(0);
    if(!conquest||!country||!S)return 0;
    key=(conquest<<16)|country;
    {unsigned n=S->n_camp0; if(n>F5_CAMP0_MAX)n=F5_CAMP0_MAX;
    for(i=0;i<n;i++)if(S->camp0[i]==key)return 1;}
    return 0;
}
static unsigned resolve_live(R92P c, R92P b){
    unsigned cid,conquest,camp=1;
    char key[48]; unsigned at=0; const char *name=0;
    R92P k;
    if(!c||!faction_ops_ensure(b))return 0;
    k=game5(b);
    if(k&&prop5(k,"BattleMode",b)&&prop5(k,"BattleMode",b)!=2)return 0;
    cid=settings_id5(c);
    if(!cid)return 0;
    {F5State *S=st5(b);
    if(S&&!S->apply_ai){
        /* 0x200aa4 = CCountry_IsPlayer. When apply_to_ai is false, skip AI. */
        unsigned long ok=((unsigned long(*)(R92P))(b+0x200aa4))(c);
        if((ok&1)==0)return 0;
    }
    conquest=k?prop5(k,"BattleIdent",b):0;
    if(camp0_hit(conquest,cid))camp=0;
    copy_str(key,sizeof key,"country_");
    at=0;while(key[at])at++;
    {unsigned v=cid,d[10],n=0;if(!v)key[at++]='0';else{while(v&&n<10){d[n++]=v%10;v/=10;}while(n)key[at++]=(char)('0'+d[--n]);}key[at]=0;}
    name=dict5(b,key);
    return faction_ops_assign(cid,name,camp);
    }
}
static void write_bal5(R92P c, R92U i, R92U v, R92P b){
    R92U enc;
    if(v>F5_RES_MAX)v=F5_RES_MAX;
    enc=v^0x7ead3u;
    ((void(*)(R92P,R92U,R92U))(b+0x1f13088))(c,0x70+i*4,enc);
    *(R92U*)(c+0x70+i*4)=enc;
    actions_notify_resource92(c,i,v,b);
}
static void add_res5(R92P c, R92U i, int delta, R92P b){
    R92U cur,nxt;
    if(!c||!delta||i>2)return;
    cur=balance5(c,i);
    if(cur>F5_RES_MAX)cur=0;
    if(delta>0){
        unsigned room=F5_RES_MAX-cur;
        unsigned add=(unsigned)delta<room?(unsigned)delta:room;
        nxt=cur+add;
    }else{
        unsigned take=(unsigned)(-delta);
        nxt=take<cur?cur-take:0;
    }
    if(nxt==cur)return;
    write_bal5(c,i,nxt,b);
}

void faction_ops_snapshot(R92P c, R92P b){
    R92U owner,seq,i; F5State *S=st5(b);
    c=clean5(c);
    if(!S)return;
    S->snap_valid=0;
    if(!c||!faction_ops_ensure(b))return;
    if(store5(b)->loading)return;
    owner=turns_native92(c,184,0,b);seq=turns_native92(c,181,0,b);
    if(!owner||!seq)return;
    for(i=0;i<3;i++)S->snap[i]=balance5(c,i);
    S->snap_owner=owner;S->snap_seq=seq;S->snap_valid=1;
}

void faction_ops_apply_produce(R92P c, R92P b){
    unsigned arch; R92U owner,seq,i; F5State *S=st5(b);
    c=clean5(c);
    if(!c||!S||!S->snap_valid||!faction_ops_ensure(b))return;
    if(store5(b)->loading)return;
    owner=turns_native92(c,184,0,b);seq=turns_native92(c,181,0,b);
    if(!owner||owner!=S->snap_owner||seq!=S->snap_seq){S->snap_valid=0;return;}
    arch=resolve_live(c,b);
    S->snap_valid=0;
    if(!arch)return;
    for(i=0;i<3;i++){
        R92U now=balance5(c,i),was=S->snap[i];
        int delta,adj,extra;
        if(now>F5_RES_MAX||was>F5_RES_MAX)continue;
        delta=(int)now-(int)was;
        /* Only scale the already-applied original produce (positive net).
         * upkeep_mult is reserved: the upkeep VA is not confirmed. */
        if(delta<=0)continue;
        adj=faction_ops_adjust_delta(arch,i,delta);
        extra=adj-delta;
        if(extra)add_res5(c,i,extra,b);
    }
}

void faction_ops_periodic(R92P c, R92P b){
    c=clean5(c);if(!c||!turns_begin_settling92(c,b)||!faction_ops_ensure(b))return;
    Receipts92 *s=store5(b);if(s->loading||s->activeToken||faction_runtime_profile2913(c,b))return;
    R92U owner=turns_native92(c,184,0,b),seq=turns_native92(c,181,0,b);
    if(!owner||!seq)return;
    unsigned arch=resolve_live(c,b);if(!arch)return;
    const Receipt92 *r=row5(s,owner,3);
    unsigned last_mob=r?r->lo:0,last_levy=r?r->hi:0;
    unsigned every=faction_ops_mob_every(arch);
    int mob=every&&seq%every==0&&last_mob!=seq;
    every=faction_ops_levy_every(arch);
    int levy=every&&seq%every==0&&last_levy!=seq;
    if(!mob&&!levy)return;
    /* Close the persistent claim before publishing either resource change. */
    R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return;
    if(!put5(s,owner,3,mob?seq:last_mob,levy?seq:last_levy)||receipts_command92(s,token,168,0)!=1){
        receipts_command92(s,token,169,0);return;
    }
    undo_irreversible178(b,30);
    if(mob){add_res5(c,0,(int)faction_ops_mob_eco(arch),b);add_res5(c,1,(int)faction_ops_mob_mat(arch),b);}
    if(levy){add_res5(c,0,(int)faction_ops_levy_eco(arch),b);add_res5(c,1,(int)faction_ops_levy_mat(arch),b);}
}

void faction_ops_on_capture(R92P neu, R92P old, R92P b){
    unsigned arch;
    neu=clean5(neu);old=clean5(old);
    if(!neu||neu==old||store5(b)->loading||faction_runtime_profile2913(neu,b)||!faction_ops_ensure(b))return;
    undo_irreversible178(b,30); /* 占领奖励：不可撤 */
    if(store5(b)->loading)return;
    arch=resolve_live(neu,b);
    if(!arch)return;
    if(faction_ops_capture_eco(arch))add_res5(neu,0,(int)faction_ops_capture_eco(arch),b);
    if(faction_ops_capture_mat(arch))add_res5(neu,1,(int)faction_ops_capture_mat(arch),b);
}
#endif
