#include "turn_timing_core2930.h"
#include "perf_q.h"
#include "speed_protocol17.h"
#define TT_STATE (JL_TURNS92+0x100ul)
_Static_assert(TT_STATE+sizeof(TurnTiming2930)<=JL_ENTITIES92,"turn timing must fit the turn observer page");
static TurnTiming2930*tt_state(TTWord b){return (void*)(b+TT_STATE);}
static TTWord tt_clean(TTWord p){return p&0x00fffffffffffffful;}
static TTWord tt_ptr(TTWord p,unsigned o){return p?*(TTWord*)(tt_clean(p)+o):0;}
static TTWord tt_clock(TTWord b,int type){
    long t[2];return ((int(*)(int,long*))(b+0x159520))(type,t)?0:(TTWord)t[0]*1000000ul+t[1]/1000;
}
static TTWord tt_usec(TTWord b){return tt_clock(b,1);}
static TTWord tt_thread(TTWord b){return ((TTWord(*)(void))(*(TTWord*)(b+0x8ef3d0)))();}
static TTWord tt_thread_clock(TurnTiming2930*r,TTWord b){
    if(!r->cpu_ok||r->thread!=tt_thread(b)){r->cpu_ok=0;return 0;}
    TTWord v=tt_clock(b,3);if(!v)r->cpu_ok=0;return v;
}
void turn_timing_reset2930(TTWord b){tt_state(b)->phase=TT_IDLE;}
void turn_timing_pressed2930(TTWord scene,TTWord b){
    TurnTiming2930*r=tt_state(b);if(!scene)return;
    TTWord kernel=tt_ptr(scene,8),world=tt_ptr(scene,0x2d0),manager=tt_ptr(world,0x290);
    if(!kernel||!world||!manager)return;
    if(r->phase>=TT_RUNNING){
        if(tt_clean(r->scene)==tt_clean(scene)&&r->world==tt_clean(world))return;
        r->phase=TT_IDLE;
    }
    TTWord player=((TTWord(*)(TTWord))(b+0x1b7578))(manager);
    TTWord current=((TTWord(*)(TTWord))(b+0x1b74dc))(manager);
    if(!player||tt_clean(current)!=tt_clean(player))return;
    int round=((int(*)(TTWord,const char*))(b+0x1ddc9c))(kernel,"GameRound");
    tt_pressed(r,tt_usec(b),scene,tt_clean(world),*(unsigned*)(tt_clean(world)+0x1f8),
               round,*(unsigned*)tt_clean(player));
    PerfQ*q=(void*)(b+PERF_Q_OFFSET);
    if(q->magic==PERF_Q_MAGIC){r->layout_start=q->layouts;r->skipped_start=q->skipped;}
    JunlueSpeed*s=(void*)(b+JUNLUE_SPEED_OFFSET);
    r->build_percent=s->applied_percent?s->applied_percent:100;
}
void turn_timing_commit2930(TTWord scene,TTWord b){
    TurnTiming2930*r=tt_state(b);if(r->phase!=TT_PRESSED||r->scene!=scene)return;
    r->thread=tt_thread(b);r->cpu_ok=1;r->commit_cpu=tt_thread_clock(r,b);tt_commit(r,tt_usec(b),scene);
}
static void turn_timing_owner2930(TTWord country,TTWord world,unsigned phase,TTWord b){
    TurnTiming2930*r=tt_state(b);if(r->phase!=TT_RUNNING||!country||r->world!=world)return;
    if(phase!=1&&phase!=3)return;
    TTWord now=tt_usec(b);unsigned id=*(unsigned*)tt_clean(country);
    if(phase==1){
        TTWord cpu=tt_thread_clock(r,b);
        if(r->owner_is_ai&&now>=r->owner_since){
            TTWord wall=now-r->owner_since;r->ai_window+=wall;
            if(r->cpu_ok&&cpu>=r->owner_cpu){TTWord diff=cpu-r->owner_cpu;r->ai_cpu+=diff<wall?diff:wall;}}
        r->owner_cpu=cpu;
    }
    tt_owner(r,now,world,id,phase==1);
}
void turn_timing_busy2930(unsigned type,int enter,TTWord b){
    TurnTiming2930*r=tt_state(b);
    if(__atomic_load_n(&r->phase,__ATOMIC_ACQUIRE)>=TT_RUNNING && r->thread==tt_thread(b))
        tt_busy(r,tt_usec(b),type,enter);
}
static void tt_write(TTWord b,const TurnTiming2930*r){
    /* Begin/end/input observers never touch the save or the game's RNG. A single
     * bounded numeric record is written after the next player input gate opens. */
    const char*root=(const char*)(b+0x9600e0);if(root[0]!='/')return;
    char path[384],prev[384],line[640];unsigned n=0;
    while(n<255&&root[n])n++;if(root[n])return;
    int(*format)(char*,TTWord,const char*,...)=(void*)(b+0x158f10);
    format(path,sizeof(path),"%s/crownless-turn2930.csv",root);
    format(prev,sizeof(prev),"%s/crownless-turn2930-prev.csv",root);
    int len=format(line,sizeof(line),"CW_TURN_1,%u,%u,%u,%u,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%u,%u,%u,%u,%u,%u,%lu,%u,%lu,%lu,%lu\n",
        r->stage,r->round,r->player,r->build_percent,r->done-r->pressed,r->done-r->commit,
        r->elapsed[TT_PROMPT],r->elapsed[TT_AI],r->elapsed[TT_GUI],r->elapsed[TT_MAP],
        r->elapsed[TT_AI_OTHER],r->elapsed[TT_RETURN],r->elapsed[TT_SCHEDULER],r->ai_turns,r->plan_calls,
        r->frames,r->layout_count,r->skipped_count,r->longest_country,r->ai_longest,r->cpu_ok,r->total_cpu,r->ai_window,r->ai_cpu);
    if(len<=0||(unsigned)len>=sizeof(line))return;
    int*error=((int*(*)(void))(*(TTWord*)(b+0x8f0ea8)))();int old=*error;
    int(*openfile)(const char*,int,...)=(void*)(b+0x1564a0);
    int(*closefile)(int)=(void*)(b+0x157760);
    int fd=openfile(path,0xa0441,0600);
    if(fd>=0&&((long(*)(int,long,int))(*(TTWord*)(b+0x8ef5c0)))(fd,0,2)>=64*1024){
        closefile(fd);
        int moved=((int(*)(const char*,const char*))(*(TTWord*)(b+0x8ebf18)))(path,prev);
        fd=moved? -1:openfile(path,0xa0441,0600);
    }
    if(fd>=0){unsigned pos=0;
        for(unsigned i=0;i<8&&pos<(unsigned)len;i++){long w=((long(*)(int,const void*,TTWord))(b+0x155ec0))(fd,line+pos,len-pos);
            if(w<=0||w>len-pos)break;pos+=(unsigned)w;}
        closefile(fd);}
    *error=old;
}
void turn_timing_frame2930(TTWord b){
    TurnTiming2930*r=tt_state(b);if(r->phase<TT_RUNNING)return;
    r->frames++;if(r->phase!=TT_PLAYER_RETURN)return;
    TTWord kernel=((TTWord(*)(void))(b+0x1dcb3c))();if(!kernel)return;
    TTWord scene=((TTWord(*)(TTWord))(b+0x1df644))(kernel);
    if(!scene||tt_clean(scene)!=tt_clean(r->scene)||tt_clean(tt_ptr(scene,0x2d0))!=r->world)return;
    if(!((int(*)(TTWord))(b+0x1e8ae4))(scene))return;
    PerfQ*q=(void*)(b+PERF_Q_OFFSET);
    if(q->magic==PERF_Q_MAGIC){r->layout_count=q->layouts-r->layout_start;r->skipped_count=q->skipped-r->skipped_start;}
    TTWord cpu=tt_thread_clock(r,b);
    if(r->cpu_ok&&cpu>=r->commit_cpu)r->total_cpu=cpu-r->commit_cpu;else r->cpu_ok=0;
    if(tt_ready(r,tt_usec(b)))tt_write(b,r);
}
