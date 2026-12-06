#ifndef CROWNLESS_TURN_TIMING_CORE
#define CROWNLESS_TURN_TIMING_CORE

typedef unsigned long TTWord;
enum { TT_IDLE, TT_PRESSED, TT_RUNNING, TT_PLAYER_RETURN };
enum { TT_PROMPT, TT_AI, TT_GUI, TT_MAP, TT_AI_OTHER, TT_RETURN, TT_SCHEDULER, TT_N };
enum { TT_PLAN_BUSY, TT_LAYOUT_BUSY, TT_MAP_BUSY, TT_BUSY_N };

typedef struct {
    unsigned phase,stage,round,player,owner,owner_is_ai,saw_end,ai_turns,plan_calls,frames;
    unsigned depth[TT_BUSY_N],build_percent,layout_start,skipped_start,layout_count,skipped_count;
    TTWord scene,world,pressed,commit,returned,done,tick,owner_since,ai_longest;
    unsigned longest_country,cpu_ok;
    TTWord thread,commit_cpu,owner_cpu,total_cpu,ai_window,ai_cpu;
    TTWord elapsed[TT_N];
} TurnTiming2930;

static int tt_bucket(const TurnTiming2930 *r){
    if(r->phase==TT_PRESSED)return TT_PROMPT;
    if(r->depth[TT_LAYOUT_BUSY])return TT_GUI;
    if(r->depth[TT_MAP_BUSY])return TT_MAP;
    if(r->depth[TT_PLAN_BUSY])return TT_AI;
    if(r->phase==TT_PLAYER_RETURN)return TT_RETURN;
    return r->owner_is_ai?TT_AI_OTHER:TT_SCHEDULER;
}
static void tt_advance(TurnTiming2930*r,TTWord now){
    if(now<r->tick)return;
    r->elapsed[tt_bucket(r)]+=now-r->tick;r->tick=now;
}
static void tt_pressed(TurnTiming2930*r,TTWord now,TTWord scene,TTWord world,
                       unsigned stage,unsigned round,unsigned player){
    /* A second valid button press replaces a cancelled confirmation. */
    if(r->phase>=TT_RUNNING||!now)return;
    *r=(TurnTiming2930){.phase=TT_PRESSED,.pressed=now,.tick=now,.scene=scene,.world=world,
                        .stage=stage,.round=round,.player=player,.owner=player};
}
static void tt_commit(TurnTiming2930*r,TTWord now,TTWord scene){
    if(r->phase!=TT_PRESSED||r->scene!=scene)return;
    if(now<r->tick)now=r->tick;tt_advance(r,now);r->commit=now;__atomic_store_n(&r->phase,TT_RUNNING,__ATOMIC_RELEASE);
}
static void tt_end_owner(TurnTiming2930*r,TTWord now){
    if(r->owner_is_ai&&now>=r->owner_since&&now-r->owner_since>r->ai_longest){
        r->ai_longest=now-r->owner_since;r->longest_country=r->owner;
    }
    r->owner_is_ai=0;r->owner_since=0;
}
static void tt_owner(TurnTiming2930*r,TTWord now,TTWord world,unsigned country,unsigned begins){
    if(r->phase<TT_RUNNING||r->world!=world)return;
    tt_advance(r,now);
    if(!begins){if(country==r->player)r->saw_end=1;return;}
    tt_end_owner(r,now);r->owner=country;
    if(country!=r->player){r->owner_is_ai=1;r->owner_since=now;r->ai_turns++;return;}
    if(r->saw_end||r->ai_turns){r->phase=TT_PLAYER_RETURN;r->returned=now;}
}
static void tt_busy(TurnTiming2930*r,TTWord now,unsigned type,int entering){
    if(r->phase<TT_RUNNING||type>=TT_BUSY_N)return;
    tt_advance(r,now);
    if(entering){r->depth[type]++;if(type==TT_PLAN_BUSY)r->plan_calls++;}
    else if(r->depth[type])r->depth[type]--;
}
static int tt_ready(TurnTiming2930*r,TTWord now){
    if(r->phase!=TT_PLAYER_RETURN)return 0;
    if(now<r->tick)now=r->tick;tt_advance(r,now);r->done=now;r->phase=TT_IDLE;return 1;
}
#endif
