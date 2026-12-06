/* Version-specific, player-only hooks for the user's offline game. */
typedef unsigned int u32;
typedef unsigned long uptr;
typedef unsigned long usize;
typedef struct { char magic[8]; u32 version, flags, seats, rank, skills, commander, check; } Options;
typedef struct { u32 id, base_id; unsigned char cap, count, expanded_count; u32 skills[8], expanded[8], gear[3]; } Preset;
_Static_assert(sizeof(Preset)==88,"preset layout");
#include "presets10.h"
#include "release_profile73.h"
#include "tactics26.h"
#include "speed_protocol17.h"
#include "perf_q.h"
extern u32 equipment_for50(uptr base,u32 general,u32 original);

static inline void *field(void *p, uptr o) { return *(void **)((uptr)p+o); }
static inline u32 word(void *p, uptr o) { return *(u32 *)((uptr)p+o); }

/* The original UI interprets SkillLevelMax as the last upgradeable level.
 * A level-1 fixed signature therefore has max=0, not max=1. Independently
 * validate the next definition before either the arrow or detail page uses it.
 */
int can_upgrade29(void *skill) {
    if(!skill || word(skill,0x28)>word(skill,0x80))return 0;
    void *next=field(skill,0x68);
    if(!next || next==skill || !word(skill,0))return 0;
    /* Follow UpgradeId links, including edges with equal Lv or a new Type.
     * Reject cycles instead of presenting an arrow that can never finish. */
    void *seen[128];unsigned n=0;
    for(void *p=skill;p;p=field(p,0x68)){
        if(!word(p,0)||n==128)return 0;
        for(unsigned i=0;i<n;i++)if(seen[i]==p||word(seen[i],0)==word(p,0))return 0;
        seen[n++]=p;
    }
    return 1;
}
int detail_can_upgrade29(void *owned,void *selected) {
    return can_upgrade29(owned) && can_upgrade29(selected)
        && word(owned,0)==word(selected,0);
}
#include "native_layout72.h"
#include "skill_level_badge2930.h"

const char *skill_level_text29(void *skill,uptr base) {
    u32 level=word(skill,0x28);
    if(fixed_signature_badge2930(word(skill,0),level,word(skill,0x80)))
        return fixed_signature_word2930(*(const unsigned char*)(base+JL_PLATE_LANG110)==2);
    return ((const char*(*)(u32))(base+0x36adac))(level);
}
static u32 hash32(const void *data, u32 size) {
    const unsigned char *p=data; u32 h=2166136261u;
    for(u32 i=0;i<size;i++) h=(h^p[i])*16777619u;
    return h;
}

__attribute__((used,section(".rodata.options")))
const Options options10_default={{'T','T','Z','L','W','1','0',0},2,15,32,1,2,0,0};

#include "public55.h"

static Options options(uptr base) {
#ifdef TTZL_PUBLIC55
    /* Fixed public policy ignores old private-edition ttzlwork.cfg files. */
    Options public_options={{'T','T','Z','L','W','1','0',0},2,9,0,0,2,0,0};
    return public_options;
#else
    Options out=options10_default, tmp;
    void *(*open)(const char *,const char *)=(void *)(base+0x1757438);
    usize (*read)(void *,usize,usize,void *)=*(void **)(base+0x8efe50);
    int (*close)(void *)=*(void **)(base+0x8f2008);
    void *f=open("ttzlwork.cfg","rb");
    if(!f) return out;
    usize got=read(&tmp,1,sizeof(tmp),f);
    close(f);
    if(got!=sizeof(tmp)) return out;
    for(u32 i=0;i<8;i++)if(tmp.magic[i]!=out.magic[i])return out;
    if((tmp.version!=1&&tmp.version!=2) || (tmp.flags&~31u) || tmp.rank>14 || tmp.skills>2 || (tmp.version==2&&(tmp.commander&255u)>3)) return out;
    if(tmp.seats>512) return out; /* 2.3.8: any base seat count 1..512 */
    if(tmp.check!=hash32(&tmp,sizeof(tmp)-4)) return out;
    if(tmp.version==1){tmp.version=2;tmp.flags|=8;tmp.skills=2;tmp.commander=0;}
    return tmp;
#endif
}

__attribute__((visibility("hidden")))
u32 quota10(u32 original, uptr base) {
    Options o=options(base);
    return o.seats ? o.seats : original;
}

__attribute__((visibility("hidden")))
static int apply_profile26(void *general, u32 id, void *manager, uptr base,Options o,int skills_only) {
    /* Legacy one-shot refits cannot grant an unselected 2.4.3 kit on 11.14. */
    if(!PUF_AUTOMATIC_LEGACY_PRESETS73)return 0;
    if(!general || !manager) return 0;
    void *game=field(manager,0);
    if(!game) return 0;
    void *state=field(game,0x2f8);
    if(!state) return 0;
    void *hq=field(state,0x70);
    if(!hq || field(hq,0x80)!=manager) return 0;
    if(skills_only){o.rank=0;o.flags&=~2u;}
    u32 lookup_id=id;
    void *definition=field(general,0x78);
    if(definition)lookup_id=word(definition,0);
    /* Read the same active-skin arrays used by the stock HQ skin callback. */
    u32 skin_count=*(u32 *)(base+0x15b0000);
    if(skin_count && skin_count<=256){
        u32 *ids=*(u32 **)(base+0x1e40050),*bases=*(u32 **)(base+0x1e40058);
        unsigned char *active=*(unsigned char **)(base+0x1e40068);
        unsigned char *modes=*(unsigned char **)(base+0x1e40078);
        if(ids && bases && active)for(u32 i=0;i<skin_count;i++)if(bases[i]==id && active[i]){lookup_id=modes&&(modes[i]|4)==5?id:ids[i];break;}
    }
    const Preset *p=0;
    for(u32 attempt=0;attempt<2;attempt++){
        u32 lo=0,hi=sizeof(presets10)/sizeof(presets10[0]);
        while(lo<hi){u32 mid=lo+(hi-lo)/2;if(presets10[mid].id<lookup_id)lo=mid+1;else hi=mid;}
        if(lo<sizeof(presets10)/sizeof(presets10[0]) && presets10[lo].id==lookup_id && presets10[lo].base_id==id){p=&presets10[lo];break;}
        lookup_id=id;
    }
    if(!p)return 0;
    void *cfg=field(game,0x168), *inv=field(hq,0x70);
    if(!cfg || !inv) return 0;
#ifdef TTZL_PUBLIC55
    return public_skills55(general,p,cfg,base);
#else
    /* Automatic old-save adaptation is a one-time merge in both editions.
     * The private edition's explicit full refit still uses its chosen options. */
    if(skills_only&&o.skills==2&&!(o.commander&255u))return public_skills55(general,p,cfg,base);
    void *(*skill)(void *,u32)=(void *)(base+0x19bea4);
    void *(*rank)(void *,u32)=(void *)(base+0x19c7e4);
    /* 2.3.6.4: 0x1a0d24 is not a function: it is the author's trampoline "mov x2,x19; b 0x1c6380"
     * that takes the General from the CALLER's x19. Call 0x1c6380(cfg,id,general) explicitly. */
    void *(*title)(void *,u32,void *)=(void *)(base+0x1c6380);
    void *(*gear)(void *,u32)=(void *)(base+0x19ac50);
    int (*inventory_count)(void *,u32)=(void *)(base+0x228104);
    void (*inventory_add)(void *,u32,u32)=(void *)(base+0x227b2c);
    int (*equip)(void *,u32)=(void *)(base+0x206f0c);
    int (*unequip)(void *,u32)=(void *)(base+0x20701c);
    void *new_rank=0,*new_title=0;
    if(o.rank){
        u32 target_rank=o.rank<=2?10:11+(o.rank-3)/2;
        int extended_title=o.rank==2||(o.rank>=3&&(o.rank-3)%2==1);
        new_rank=rank(cfg,target_rank);new_title=title(cfg,extended_title?30:p->cap,general);
        void *earned_rank=field(general,0x80);
        if(earned_rank&&word(earned_rank,0x20)>target_rank&&word(earned_rank,0x20)<=16)new_rank=earned_rank;
        if(!new_rank || !new_title) return 0;
    }
    u32 count=o.skills==2?p->expanded_count:p->count;
    const u32 *source_ids=o.skills==2?p->expanded:p->skills;
    if(count>8 || !count) return 0;
    u32 ids[8];for(u32 i=0;i<count;i++)ids[i]=source_ids[i];
    u32 tactic=o.commander&255u;
    if(o.skills&&tactic){
        const u32 choices[]={0,10606,14906,15406};void *desired=skill(cfg,choices[tactic]);
        if(desired){
            u32 type=word(desired,0x20);int present=0,replace=-1;
            for(u32 i=0;i<count;i++){
                void *current=skill(cfg,ids[i]);if(current&&word(current,0x20)==type)present=1;
                if(i)for(u32 j=0;j<sizeof(generic_skills26)/sizeof(generic_skills26[0]);j++)if(ids[i]==generic_skills26[j]){replace=(int)i;break;}
            }
            if(!present&&replace>=0)ids[replace]=choices[tactic];
        }
    }
    void *skills[8];
    for(u32 i=0;i<count;i++){
        skills[i]=skill(cfg,ids[i]);
        if(!skills[i] || word(skills[i],0)!=ids[i]) return 0;
    }
    void **begin=field(general,0xb0),**end=field(general,0xb8),**cap=field(general,0xc0);
    if(!begin || end<begin || cap<end) return 0;
    void **replacement=begin;
    if(o.skills && (uptr)(cap-begin)<count){
        void *(*allocate)(usize)=(void *)(base+0x158ee0);
        replacement=allocate(8*count);
        if(!replacement)return 0;
    }
    if(new_rank){*(void **)((uptr)general+0x80)=new_rank;*(void **)((uptr)general+0x88)=new_title;}
    if(o.skills){
        for(u32 i=0;i<count;i++) replacement[i]=skills[i];
        if(replacement!=begin){
            void (*release)(void *)=(void *)(base+0x159f50);
            *(void ***)((uptr)general+0xb0)=replacement;
            *(void ***)((uptr)general+0xc0)=replacement+count;
            release(begin);
        }
        *(void ***)((uptr)general+0xb8)=replacement+count;
    }
    if(!(o.flags&2))return 1;
    void *rank_now=field(general,0x80);
    u32 slots=rank_now?word(rank_now,0x5c):0;
    if(slots>3)slots=3;
    if(!slots)return 1;
    u32 old[3]={0,0,0},desired[3]={p->gear[0],p->gear[1],p->gear[2]};
    if(o.skills==2)desired[0]=equipment_for50(base,id,desired[0]);
    void *fourth=((void*(*)(void*,u32))(base+0x206ef0))(general,3);
    if(fourth){u32 extra=word(fourth,0);for(u32 i=0;i<slots;i++)if(desired[i]==extra)return 1;}
    for(u32 i=0;i<slots;i++){
        void *item=gear(cfg,desired[i]);
        if(!item || word(item,0)!=desired[i] || word(item,0x20)!=(i==0?1u:0u))return 1;
        for(u32 j=0;j<i;j++)if(desired[i]==desired[j])return 1;
        void *was=field(general,0x98+8*i);old[i]=was?word(was,0):0;
        if(!(o.flags&4) && inventory_count(inv,desired[i])<1 && old[i]!=desired[i])return 1;
    }
    for(u32 i=0;i<slots;i++)if(old[i])unequip(general,old[i]);
    for(u32 i=0;i<slots;i++){
        if(inventory_count(inv,desired[i])<1 && (o.flags&4))inventory_add(inv,desired[i],0);
        if(!equip(general,desired[i])){
            for(u32 j=0;j<i;j++)unequip(general,desired[j]);
            for(u32 j=0;j<slots;j++)if(old[j])equip(general,old[j]);
            return -1;
        }
    }
    return 1;
#endif
}

/* 2.3.4.1: keep the stock recruit call chain free of profile work.
 * The hook only (a) repairs a null rank/title that stock General::init
 * leaves when a definition has InitMilitary=0 (stock code then reads
 * [rank+0x20] at 0x1c93e0), and (b) queues the general. The full profile
 * is applied on the next engine update, in the same checked context that
 * sync_existing26 uses for existing HQ generals. */
typedef struct {
    u32 magic, version, crash_installed, crash_count;
    u32 head, tail, applied, dropped, guarded, stage, last_id, frames_seen;
    struct { unsigned long general, manager; u32 id, pad; } queue[8];
    unsigned char old_actions[6][32];
    char crash_path[320];
    /* 2.3.6.3 breadcrumbs: which TTZL routine is running, engine frame, handler upkeep. */
    u32 where, crash_frames, reinstalls, installed_frame;
} Ext35;
#define EXT35_OFFSET (JL_SPEED72+0x100ul) /* JUNLUE_SPEED_OFFSET+0x100 */
_Static_assert(sizeof(Ext35)<=0x300,"Ext35 must end before PerfQ at JL_SPEED72+0x400");
#define EXT35_MAGIC 0x3533584au
static Ext35 *ext35(uptr base){Ext35 *e=(Ext35 *)(base+EXT35_OFFSET);if(e->magic!=EXT35_MAGIC){e->magic=EXT35_MAGIC;e->version=1;}return e;}

int profile10(void *general,u32 id,void *manager,uptr base){
    Ext35 *e=ext35(base);
    u32 where_before=e->where;e->where=5;
    e->stage=1;e->last_id=id;
    if(general&&manager){
        void *game=field(manager,0);void *cfg=game?field(game,0x168):0;
        if(cfg&&(!field(general,0x80)||!field(general,0x88))){
            void *(*rank)(void *,u32)=(void *)(base+0x19c7e4);
            void *(*title)(void *,u32,void *)=(void *)(base+0x1c6380); /* 2.3.6.4: explicit General, see apply_profile26 */
            void *definition=field(general,0x78);
            u32 r=definition?word(definition,0x7c):0,t=definition?word(definition,0x70):0;
            if(!field(general,0x80)){void *v=r?rank(cfg,r):0;if(!v)v=rank(cfg,1);if(v)*(void **)((uptr)general+0x80)=v;}
            if(!field(general,0x88)){void *v=t?title(cfg,t,general):0;if(!v)v=title(cfg,1,general);if(v)*(void **)((uptr)general+0x88)=v;}
            e->guarded++;
        }
    }
    Options o=options(base);
    if(PUF_AUTOMATIC_LEGACY_PRESETS73&&(o.flags&1)&&general&&manager){
        if(e->head-e->tail>=8){e->tail++;e->dropped++;}
        u32 at=e->head%8;e->queue[at].general=(uptr)general;e->queue[at].manager=(uptr)manager;e->queue[at].id=id;
        e->head++;
    }
    e->stage=2;e->where=where_before;
    return 0;
}

__attribute__((noinline)) static void pending35(void *game,uptr base,JunlueSpeed *s){
    Ext35 *e=ext35(base);
    if(!PUF_AUTOMATIC_LEGACY_PRESETS73){e->tail=e->head;return;}
    if(e->head==e->tail)return;
    /* 2.3.6.3: queued recruits wait until sync26's two-pass HQ gate has accepted the loaded HQ. */
    if(!s->gate_manager||s->gate_ready<2)return;
    if(!game||!word(game,0x90)||!field(game,0x168))return;
    void *(*component)(void *,const char *)=(void *)(base+0x1dd674);
    void *headquarters=component(game,"Headquarters");
    if(!headquarters||field(headquarters,8)!=game||!*((unsigned char *)headquarters+0x28)||*((unsigned char *)headquarters+0x29))return;
    void *state=field(game,0x2f8);if(!state)return;
    void *hq=field(state,0x70);if(!hq)return;
    void *manager=field(hq,0x80);if(!manager||field(manager,0)!=game)return;
    void **begin=field(manager,0x10),**end=field(manager,0x18);
    if(!begin||(uptr)end<(uptr)begin||(uptr)(end-begin)>512)return;
    Options o=options(base);
    while(e->tail!=e->head){
        u32 at=e->tail%8;void *g=(void *)e->queue[at].general;u32 id=e->queue[at].id;
        int owned=(uptr)manager==e->queue[at].manager;
        e->tail++;
        if(owned){owned=0;for(void **it=begin;it<end;it++)if(*it==g){owned=1;break;}}
        if(!owned||!(o.flags&1)){e->dropped++;continue;}
        e->stage=3;e->last_id=id;
        int r=apply_profile26(g,id,manager,base,o,0);
        e->stage=4;
        if(r>0)e->applied++;else e->dropped++;
    }
}

/* Native crash record. Installed lazily from the first engine update, so the
 * Java startup safety chain is untouched. On a fault the record is written
 * with raw open/write/close, the previous handler is restored, and the fault
 * re-executes into it (debuggerd or the game's own handler). */
static char hex35(u32 v){v&=15u;return (char)(v<10?'0'+v:'a'+v-10);}
__attribute__((noinline)) static usize put35(char *b,usize n,usize cap,const char *t){while(*t&&n+1<cap)b[n++]=*t++;return n;}
__attribute__((noinline)) static usize hex64(char *b,usize n,usize cap,unsigned long v){
    n=put35(b,n,cap,"0x");int started=0;
    for(int i=15;i>=0;i--){u32 d=(u32)(v>>(i*4))&15u;if(d||started||i==0){started=1;if(n+1<cap)b[n++]=hex35(d);}}
    return n;
}
__attribute__((noinline)) static usize dec35(char *b,usize n,usize cap,u32 v){char t[12];int k=0;do{t[k++]=(char)('0'+v%10);v/=10;}while(v&&k<11);while(k&&n+1<cap)b[n++]=t[--k];return n;}
static usize offline35(char *b,usize n,usize cap,unsigned long v,uptr base){
    n=hex64(b,n,cap,v);
    if(v>=base&&v<base+JL_END72){n=put35(b,n,cap," (游戏库+");n=hex64(b,n,cap,v-base);n=put35(b,n,cap,")");}
    return n;
}
static const int signals35[6]={11,7,4,6,8,5};
__attribute__((used)) void crash_record35(int sig,void *info,void *uc,uptr base){
    Ext35 *e=(Ext35 *)(base+EXT35_OFFSET);
    int (*sigaction_)(int,const void *,void *)=*(void **)(base+0x8eecd8);
    int slot=-1;for(int i=0;i<6;i++)if(signals35[i]==sig)slot=i;
    /* 2.3.6.4: a handler that was registered after ours saved OURS as its previous handler; once
     * crash_keep35 re-armed us, chaining to it bounced the fault back here forever (2.3.6.3 hung
     * at the splash screen). Chain once; on any re-entry restore the default action for all six
     * signals and return, so the faulting instruction terminates the process normally. */
    if(e->crash_count){
        struct {int flags,pad;void *handler;unsigned long mask;void *restorer;} dfl;
        dfl.flags=0;dfl.pad=0;dfl.handler=0;dfl.mask=0;dfl.restorer=0;
        for(int i=0;i<6;i++)sigaction_(signals35[i],&dfl,0);
        e->crash_count++;
        return;
    }
    if(slot>=0)sigaction_(sig,e->old_actions[slot],0);
    e->crash_count++;
    char b[2048];usize n=0,cap=sizeof(b);
    n=put35(b,n,cap,"Purgatory: The Undying Flame\n原生崩溃记录\n信号：");n=dec35(b,n,cap,(u32)sig);
    int code=info?*(int *)((uptr)info+8):0;
    n=put35(b,n,cap,"\n代码：");n=dec35(b,n,cap,(u32)code);
    n=put35(b,n,cap,"\n故障地址：");n=hex64(b,n,cap,info?*(unsigned long *)((uptr)info+16):0);
    n=put35(b,n,cap,"\n模块基址：");n=hex64(b,n,cap,base);
    n=put35(b,n,cap,"\n阶段：");n=dec35(b,n,cap,e->stage);n=put35(b,n,cap,"  最近将领：");n=dec35(b,n,cap,e->last_id);
    n=put35(b,n,cap,"  队列：");n=dec35(b,n,cap,e->head);n=put35(b,n,cap,"/");n=dec35(b,n,cap,e->tail);
    n=put35(b,n,cap,"  补全：");n=dec35(b,n,cap,e->applied);n=put35(b,n,cap,"  兜底：");n=dec35(b,n,cap,e->guarded);
    {
        JunlueSpeed *js=(JunlueSpeed *)(base+JUNLUE_SPEED_OFFSET);
        /* No pointer tables here: this code runs at a load address unknown at link time. */
        u32 wh=e->where;
        n=put35(b,n,cap,"\n军略代码位置：");
        if(wh==0)n=put35(b,n,cap,"无（原版代码）");else if(wh==1)n=put35(b,n,cap,"招募后补全");
        else if(wh==2)n=put35(b,n,cap,"整军同步");else if(wh==3)n=put35(b,n,cap,"同袍宿敌");
        else if(wh==4)n=put35(b,n,cap,"存档写出");else if(wh==5)n=put35(b,n,cap,"招募钩子");
        else {n=put35(b,n,cap,"未知");n=dec35(b,n,cap,wh);}
        n=put35(b,n,cap,"  主帧：");n=dec35(b,n,cap,js->frames);
        n=put35(b,n,cap,"  引擎活动：");n=dec35(b,n,cap,js->active);
        n=put35(b,n,cap,"  整军门槛：");n=dec35(b,n,cap,js->gate_ready);
        n=put35(b,n,cap,"  整军状态：");n=dec35(b,n,cap,js->sync_status);
        /* Read-only speed context; values below belong to the last completed
         * frame, not a claim that this frame caused the crash. */
        n=put35(b,n,cap,"\n速度百分比 请求/确认：");n=dec35(b,n,cap,js->requested_percent);
        n=put35(b,n,cap,"/");n=dec35(b,n,cap,js->applied_percent);
        n=put35(b,n,cap,"  最近完成帧微秒 输入/推进：");n=dec35(b,n,cap,js->input_us);
        n=put35(b,n,cap,"/");n=dec35(b,n,cap,js->output_us);
        n=put35(b,n,cap,"  累计分步：");n=dec35(b,n,cap,js->steps);
        n=put35(b,n,cap,"\n记录器安装帧：");n=dec35(b,n,cap,e->installed_frame);
        n=put35(b,n,cap,"  重新挂接：");n=dec35(b,n,cap,e->reinstalls);
    }
    if(uc){
        unsigned long *regs=(unsigned long *)((uptr)uc+184);
        unsigned long sp=*(unsigned long *)((uptr)uc+432),pc=*(unsigned long *)((uptr)uc+440);
        n=put35(b,n,cap,"\nPC：");n=offline35(b,n,cap,pc,base);
        n=put35(b,n,cap,"\nLR：");n=offline35(b,n,cap,regs[30],base);
        n=put35(b,n,cap,"\nSP：");n=hex64(b,n,cap,sp);
        for(int i=0;i<29;i++){n=put35(b,n,cap,i%4?"  x":"\nx");n=dec35(b,n,cap,(u32)i);n=put35(b,n,cap,"=");n=hex64(b,n,cap,regs[i]);}
        n=put35(b,n,cap,"\n帧回溯：");
        unsigned long fp=regs[29];
        for(int depth=0;depth<16;depth++){
            if(!fp||(fp&15ul)||fp<sp||fp>sp+0x100000ul)break;
            unsigned long next=((unsigned long *)fp)[0],lr=((unsigned long *)fp)[1];
            n=put35(b,n,cap,"\n  ");n=offline35(b,n,cap,lr,base);
            if(next<=fp)break;fp=next;
        }
    }
    n=put35(b,n,cap,"\n");
    if(e->crash_path[0]){
        int (*open_)(const char *,int,...)=*(void **)(base+0x8eb6b8);
        long (*write_)(int,const void *,usize)=*(void **)(base+0x8eb3c8);
        int (*close_)(int)=*(void **)(base+0x8ec018);
        int fd=open_(e->crash_path,0x241|0x80000,0600);
        if(fd>=0){write_(fd,b,n);close_(fd);}
    }
    if(code<=0){
        /* Sent by kill/raise: re-deliver to the restored handler. */
        register long x8 __asm__("x8")=172;register long x0 __asm__("x0");
        __asm__ volatile("svc #0":"=r"(x0):"r"(x8):"memory");
        long pid=x0;
        register long y8 __asm__("x8")=129;register long y0 __asm__("x0")=pid;register long y1 __asm__("x1")=sig;
        __asm__ volatile("svc #0":"+r"(y0):"r"(y8),"r"(y1):"memory");
    }
}
void crash_handler_entry35(int,void *,void *);
static void crash_install35(uptr base,u32 frame){
    Ext35 *e=ext35(base);
    if(e->crash_installed)return;
    const char *root=(const char *)(base+0x9600e0ul);
    if(root[0]!='/')return; /* save directory not resolved yet; retry next frame */
    usize i=0;for(;i<255&&root[i];i++){if((unsigned char)root[i]<32)return;e->crash_path[i]=root[i];}
    if(root[i])return;
    if(i&&e->crash_path[i-1]!='/')e->crash_path[i++]='/';
    const char *name="junlue-native-crash.txt";for(usize k=0;name[k];k++)e->crash_path[i++]=name[k];
    e->crash_path[i]=0;
    e->crash_installed=1;
    int (*sigaction_)(int,const void *,void *)=*(void **)(base+0x8eecd8);
    struct {int flags,pad;void *handler;unsigned long mask;void *restorer;} act;
    act.flags=0x4|0x08000000|0x10000000;act.pad=0;act.handler=(void *)crash_handler_entry35;act.mask=0;act.restorer=0;
    for(int k=0;k<6;k++)if(sigaction_(signals35[k],&act,e->old_actions[k])!=0)e->crash_installed=2;
    e->installed_frame=frame;
}
/* 2.3.6.3: a handler registered later at startup (game, guard or system library) would sit in
 * front of ours, so startup faults would never be recorded. Every 64 frames, if a signal's
 * current handler is no longer ours, keep it as the handler we chain to and re-register ours. */
static void crash_keep35(uptr base){
    Ext35 *e=ext35(base);
    if(e->crash_installed!=1)return;
    int (*sigaction_)(int,const void *,void *)=*(void **)(base+0x8eecd8);
    struct {int flags,pad;void *handler;unsigned long mask;void *restorer;} act,cur;
    act.flags=0x4|0x08000000|0x10000000;act.pad=0;act.handler=(void *)crash_handler_entry35;act.mask=0;act.restorer=0;
    for(int k=0;k<6;k++){
        if(sigaction_(signals35[k],0,&cur)!=0)continue;
        if(cur.handler==(void *)crash_handler_entry35)continue;
        unsigned char *src=(unsigned char *)&cur,tmp[32];
        for(int i=0;i<32;i++)tmp[i]=src[i];
        if(sigaction_(signals35[k],&act,0)==0){for(int i=0;i<32;i++)e->old_actions[k][i]=tmp[i];e->reinstalls++;}
    }
}

#include "sync26.c"
/* 2.3.5 bonds: generals whose ORIGINAL-package Relationship partner is also
 * in the HQ get one mechanism skill (899001 同袍 / 899002 宿敌), appended at
 * the end of the kit, never past 8 skills, never duplicating a skill Type.
 * Runs only after sync_existing26 has completed for this exact HQ (same
 * manager and count, same gate), under the same sync enable bits, so it
 * never races the preset refit. Idempotent: unchanged kits are not written. */
#include "bonds35.h"
typedef struct { u32 magic, poll, runs, added, removed, full, clash, missing, last_count, with_bond, with_rival, status, saves, stripped, restored; } Bond35;
#define BOND35_OFFSET (JL_SPEED72+0x800ul)
#define BOND35_MAGIC 0x3533444au
static u32 base35(u32 id){
    u32 lo=0,hi=sizeof(presets10)/sizeof(presets10[0]);
    while(lo<hi){u32 mid=lo+(hi-lo)/2;if(presets10[mid].id<id)lo=mid+1;else hi=mid;}
    return lo<sizeof(presets10)/sizeof(presets10[0])&&presets10[lo].id==id?presets10[lo].base_id:id;
}
static int in35(const u32 *v,u32 n,u32 x){u32 lo=0,hi=n;while(lo<hi){u32 m=lo+(hi-lo)/2;if(v[m]<x)lo=m+1;else hi=m;}return lo<n&&v[lo]==x;}
/* 2.3.6.1 save identity. A save is a 军略 save iff it holds ttzl-junlue.id. The settings
 * screen never writes this file, so changing the rank setting cannot turn an 原版 save into
 * a 军略 save. Saves from before 2.3.6.1 have neither the id nor the decision file; they are
 * classified once: the shipped 军略 save is the only one that came with BOTH ttzlspeed.cfg
 * and a valid ttzlwork.cfg of rank 2. The decision is recorded in ttzl-junlue.chk and is not
 * re-evaluated while that file exists (except right after a 军略 save import, see below). */
static void junlue_write36(uptr base,const char *name,u32 a,u32 b){
    void *(*open)(const char *,const char *)=(void *)(base+0x1757438);
    usize (*write)(const void *,usize,usize,void *)=*(void **)(base+0x8f0878);
    int (*close)(void *)=*(void **)(base+0x8f2008);
    u32 data[2]={a,b};void *f=open(name,"wb");if(f){write(data,4,2,f);close(f);}
}
static int junlue36(uptr base){
    u32 v[2];
    if(sync_read26(base,"ttzl-junlue.id",v,2)&&v[0]==0x36324c4au&&v[1]==0x44494c4au)return 1;
    /* The shipped 军略 save also carries ttzl-refit.pause as 8 zero bytes; the settings screen deletes
     * that file and CheckpointStore writes it with a magic, so a zero pause file means the 军略 save
     * was (re)imported since the last decision: decide again even if a decision file exists. */
    u32 pz[2];int fresh=sync_read26(base,"ttzl-refit.pause",pz,2)&&!pz[0]&&!pz[1];
    int had=sync_read26(base,"ttzl-junlue.chk",v,2)&&v[0]==0x36324c4au;
    if(had&&!fresh)return 0;
    u32 sp[2];int jl=options(base).rank==2&&sync_read26(base,"ttzlspeed.cfg",sp,2);
    if(jl)junlue_write36(base,"ttzl-junlue.id",0x36324c4au,0x44494c4au);
    if(!had||v[1]!=(u32)jl)junlue_write36(base,"ttzl-junlue.chk",0x36324c4au,(u32)jl);
    return jl;
}
__attribute__((noinline)) static void bonds35(void *game,uptr base,JunlueSpeed *s){
    Bond35 *b=(Bond35 *)(base+BOND35_OFFSET);
    if(b->magic!=BOND35_MAGIC){b->magic=BOND35_MAGIC;b->poll=0;}
    if(++b->poll%60!=31)return;
    /* 2.3.8: 同袍之谊/宿敌相争 withdrawn at the user's request. They were only ever attached at run time and
     * stripped before every save, so not attaching them removes them from every save on the next launch. */
    b->status=7;return;
    /* 2.3.6.3: do not query engine components until sync26's two-pass gate accepted a loaded HQ. */
    if(!s->gate_manager||s->gate_ready<2){b->status=2;return;}
    if(!game||!word(game,0x90)||!field(game,0x168)){b->status=1;return;}
    void *(*component)(void *,const char *)=(void *)(base+0x1dd674);
    void *headquarters=component(game,"Headquarters");
    if(!headquarters||field(headquarters,8)!=game||!*((unsigned char *)headquarters+0x28)||*((unsigned char *)headquarters+0x29)){b->status=1;return;}
    void *state=field(game,0x2f8);if(!state)return;
    void *hq=field(state,0x70);if(!hq)return;
    void *manager=field(hq,0x80);if(!manager||field(manager,0)!=game)return;
    void **begin=field(manager,0x10),**end=field(manager,0x18);
    if(!begin||(uptr)end<(uptr)begin||(uptr)(end-begin)>512)return;
    u32 count=(u32)(end-begin);
    if(!count||s->gate_manager!=(uptr)manager||s->gate_ready<2||s->sync_manager!=(uptr)manager||s->sync_count!=count){b->status=2;return;}
    Options o=options(base);
    if(!(o.flags&24)||!o.skills){b->status=3;return;}
    /* 2.3.6.1: 同袍/宿敌 only in a save that carries the 军略 identity file (see junlue36). */
    if(!junlue36(base)){b->status=6;return;}
    u32 paused[2];if(sync_read26(base,"ttzl-refit.pause",paused,2)&&paused[0]==0x36324c4a){b->status=3;return;}
    void *cfg=field(game,0x168);
    void *(*skill)(void *,u32)=(void *)(base+0x19bea4);
    void *bond=skill(cfg,899001u),*rival=skill(cfg,899002u);
    if(!bond||word(bond,0)!=899001u||!rival||word(rival,0)!=899002u){b->status=4;b->missing++;return;}
    u32 tb=word(bond,0x20),tr=word(rival,0x20);
    u32 present[512];u32 n=0;
    for(u32 i=0;i<count;i++){void *g=begin[i];void *def=g?field(g,0x78):0;if(!def)continue;
        u32 x=base35(word(def,0)),j=n++;while(j&&present[j-1]>x){present[j]=present[j-1];j--;}present[j]=x;}
    u32 nb=0,nr=0;
    for(u32 i=0;i<count;i++){
        void *g=begin[i];void *def=g?field(g,0x78):0;if(!def)continue;
        u32 id=base35(word(def,0));int want_b=0,want_r=0;
        u32 lo=0,hi=sizeof(bond_table35)/sizeof(bond_table35[0]);
        while(lo<hi){u32 m=lo+(hi-lo)/2;if(bond_table35[m][0]<id)lo=m+1;else hi=m;}
        for(u32 k=lo;k<sizeof(bond_table35)/sizeof(bond_table35[0])&&bond_table35[k][0]==id;k++)
            if(bond_table35[k][1]!=id&&in35(present,n,bond_table35[k][1])){if(bond_table35[k][2]==1)want_b=1;else want_r=1;}
        void **sb=field(g,0xb0),**se=field(g,0xb8),**sc=field(g,0xc0);
        if(!sb||se<sb||sc<se||(uptr)(se-sb)>8)continue;
        u32 old=(u32)(se-sb),m=0;void *out[10];int have_b=0,have_r=0,clash_b=0,clash_r=0,bad=0;
        for(u32 k=0;k<old;k++){void *sk=sb[k];if(!sk){bad=1;break;}u32 sid=word(sk,0);
            if(sid==899001u){if(want_b&&!have_b){out[m++]=sk;have_b=1;}continue;}
            if(sid==899002u){if(want_r&&!have_r){out[m++]=sk;have_r=1;}continue;}
            out[m++]=sk;u32 t=word(sk,0x20);if(t==tb)clash_b=1;if(t==tr)clash_r=1;}
        if(bad)continue;
        if(want_b&&!have_b){if(clash_b)b->clash++;else if(m>=8)b->full++;else{out[m++]=bond;have_b=1;b->added++;}}
        if(want_r&&!have_r){if(clash_r)b->clash++;else if(m>=8)b->full++;else{out[m++]=rival;have_r=1;b->added++;}}
        nb+=have_b;nr+=have_r;
        int same=m==old;for(u32 k=0;same&&k<m;k++)if(out[k]!=sb[k])same=0;
        if(same)continue;
        if(m<old)b->removed+=old-m;
        void **dst=sb;
        if((uptr)(sc-sb)<m){void *(*allocate)(usize)=(void *)(base+0x158ee0);dst=allocate(8*m);if(!dst)continue;}
        for(u32 k=0;k<m;k++)dst[k]=out[k];
        if(dst!=sb){void (*release)(void *)=(void *)(base+0x159f50);
            *(void ***)((uptr)g+0xb0)=dst;*(void ***)((uptr)g+0xc0)=dst+m;release(sb);}
        *(void ***)((uptr)g+0xb8)=dst+m;
    }
    b->runs++;b->last_count=count;b->with_bond=nb;b->with_rival=nr;b->status=5;
}
/* 2.3.5: the mechanism skills are derived state and are never written to the
 * save. Headquarters save calls GeneralManager save at 0x218e5c; the call is
 * redirected here: 899001/899002 are removed in place, the stock serializer
 * runs, and the same pointers are put back (capacity is unchanged, so no
 * allocation). A save made by 2.3.5 therefore loads in 2.3.4.1 unchanged, and
 * bonds are recomputed from the HQ after every load. */
void save_manager35(void *manager,void *root,uptr base){
    void (*save)(void *,void *)=(void *)(base+0x1c855c);
    Bond35 *b=(Bond35 *)(base+BOND35_OFFSET);
    Ext35 *e=ext35(base);u32 where_before=e->where;e->where=4;
    /* 2.3.6.3: 4 bytes per general instead of 32 (2 KB of stack, was 16 KB). The two
     * mechanism skills are shared definitions, so only their order needs remembering. */
    struct { unsigned short index; unsigned char n, first_rival; } kept[512]; u32 nk=0;
    void *bond=0,*rival=0;
    void **begin=manager?field(manager,0x10):0,**end=manager?field(manager,0x18):0;
    if(begin&&(uptr)end>=(uptr)begin&&(uptr)(end-begin)<=512){
        for(u32 i=0;i<(u32)(end-begin);i++){
            void *g=begin[i];if(!g)continue;
            void **sb=field(g,0xb0),**se=field(g,0xb8),**sc=field(g,0xc0);
            if(!sb||se<sb||sc<se||(uptr)(se-sb)>8)continue;
            u32 w=0,n=0;int bad=0,first_rival=0;
            for(void **k=sb;k<se;k++)if(!*k){bad=1;break;}
            if(bad)continue;
            for(void **k=sb;k<se;k++){u32 sid=word(*k,0);
                if((sid==899001u&&(!bond||*k==bond))||(sid==899002u&&(!rival||*k==rival))){
                    if(n<2){if(sid==899001u)bond=*k;else{rival=*k;if(!n)first_rival=1;}n++;continue;}
                }
                sb[w++]=*k;}
            if(!n)continue;
            *(void ***)((uptr)g+0xb8)=sb+w;
            kept[nk].index=(unsigned short)i;kept[nk].n=(unsigned char)n;kept[nk].first_rival=(unsigned char)first_rival;nk++;
            if(b->magic==BOND35_MAGIC)b->stripped+=n;
        }
    }
    save(manager,root);
    for(u32 i=0;i<nk;i++){
        if(!begin||kept[i].index>=(u32)(end-begin))continue;
        void *g=begin[kept[i].index];if(!g)continue;
        void **se=field(g,0xb8),**sc=field(g,0xc0);
        if((uptr)(sc-se)<kept[i].n)continue;
        void *order[2];
        if(kept[i].n==2){order[0]=kept[i].first_rival?rival:bond;order[1]=kept[i].first_rival?bond:rival;}
        else order[0]=kept[i].first_rival?rival:bond;
        int ok=1;for(u32 k=0;k<kept[i].n;k++)if(!order[k])ok=0;
        if(!ok)continue;
        for(u32 k=0;k<kept[i].n;k++)se[k]=order[k];
        *(void ***)((uptr)g+0xb8)=se+kept[i].n;
        if(b->magic==BOND35_MAGIC)b->restored+=kept[i].n;
    }
    if(b->magic==BOND35_MAGIC)b->saves++;
    e->where=where_before;
}
extern void turn_timing_frame2930(unsigned long base);
__attribute__((visibility("hidden")))
void speed_tick(void *game,uptr base,float seconds){
    JunlueSpeed *s=(JunlueSpeed *)(base+JUNLUE_SPEED_OFFSET);
    /* r95: restore the remembered rate once, on the first live game frame,
     * unless the player already picked one in this run. */
    if(game&&s->reserved!=JUNLUE_SPEED_LOADED&&word(game,0x90)){
        s->reserved=JUNLUE_SPEED_LOADED;
        void *(*open)(const char *,const char *)=(void *)(base+0x1757438);
        usize (*read)(void *,usize,usize,void *)=*(void **)(base+0x8efe50);
        int (*close)(void *)=*(void **)(base+0x8f2008);
        char name[]="crownless_speed.cfg",mode[]="rb";
        u32 v[3]={0,0,0};void *f=open(name,mode);
        if(f){
            usize n=read(v,4,3,f);close(f);
            if(n==3&&v[0]==JUNLUE_SPEED_FILE_MAGIC&&(v[1]^v[2])==JUNLUE_SPEED_FILE_CHECK){
                u32 p=v[1];int ok=1;
                switch(p){case 100:case 200:case 300:case 400:case 500:case 600:case 800:case 1000:break;default:ok=0;}
                if(!__atomic_load_n(&s->requested_token,__ATOMIC_ACQUIRE)){
                    s->requested_percent=ok?p:100;
                    __atomic_fetch_add(&s->requested_token,1,__ATOMIC_RELEASE);
                }
            }
        }
    }
    u32 token=__atomic_load_n(&s->requested_token,__ATOMIC_ACQUIRE);
    u32 percent=__atomic_load_n(&s->requested_percent,__ATOMIC_RELAXED);
    if(!junlue_valid_rate(percent))percent=100;
    if(!(seconds>=0.0f))seconds=0.0f;
    if(seconds>0.05f)seconds=0.05f;
    float total=seconds*((float)percent*0.01f);
    /* Q: ceil(total/0.05), not floor+1. Same total simulated time and the same
     * <=0.05 s step bound, but a frame that was clamped to 0.05 s at 1x runs one
     * update (as the original engine does) instead of two half steps. */
    u32 count=(u32)(total/0.05f);
    if((float)count*0.05f<total)count++;
    if(count>10)count=10;
    if(count<1)count=1;
    void (*update)(void *,float)=(void *)(base+0x1dd230);
    float step=total/(float)count;
    /* Q: update() tail-calls the GUI layout pass (0x27899c -> gui_layout165).
     * Only the last sub-step's layout is visible (one render per frame), so the
     * earlier sub-steps each skip exactly one layout pass. Simulation untouched. */
    PerfQ *q=perf_q(base);
    q->substeps=count;
    for(u32 i=0;i<count;i++){q->substep=i+1;q->skip_layout=i+1<count;update(game,step);}
    q->skip_layout=0;q->substep=0;q->substeps=0;
    turn_timing_frame2930(base);
    /* 2.3.6.3: the crash record is armed from the first engine frame whose save
     * directory is known (it no longer waits for the HQ gate, so startup faults are
     * recorded), and re-armed if a later handler was registered in front of it. */
    Ext35 *e=ext35(base);
    u32 frame=__atomic_load_n(&s->frames,__ATOMIC_RELAXED);
    (void)frame;

    /* All original frame/component work completes before modifying the HQ. */



    e->where=0;
    __atomic_store_n(&s->applied_percent,percent,__ATOMIC_RELAXED);
    __atomic_store_n(&s->input_us,(u32)(seconds*1000000.0f),__ATOMIC_RELAXED);
    __atomic_store_n(&s->output_us,(u32)(total*1000000.0f),__ATOMIC_RELAXED);
    __atomic_store_n(&s->active,game&&word(game,0x90),__ATOMIC_RELAXED);
    __atomic_fetch_add(&s->frames,1,__ATOMIC_RELAXED);
    __atomic_fetch_add(&s->steps,count,__ATOMIC_RELAXED);
    __atomic_store_n(&s->applied_token,token,__ATOMIC_RELEASE);
}

/* The author's animation effects use an elapsed monotonic clock separately
 * from the game's frame delta. Accumulate increments to avoid jumps when the
 * selected rate changes. Only this clock function is changed; coordinate
 * conversions sharing its 0.001 constant remain untouched. */
__attribute__((visibility("hidden")))
float animation_clock(uptr base,float current){
    JunlueSpeed *s=(JunlueSpeed *)(base+JUNLUE_SPEED_OFFSET);
    u32 percent=__atomic_load_n(&s->requested_percent,__ATOMIC_RELAXED);
    if(!junlue_valid_rate(percent))percent=100;
    if(!s->clock_ready || current<s->clock_real){
        s->clock_virtual=current;s->clock_ready=1;
    }else{
        s->clock_virtual+=(current-s->clock_real)*((float)percent*0.01f);
    }
    s->clock_real=current;
    __atomic_fetch_add(&s->clock_reads,1,__ATOMIC_RELAXED);
    return s->clock_virtual;
}
