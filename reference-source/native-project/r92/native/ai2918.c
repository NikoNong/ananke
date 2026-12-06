/* 2.9.18 AI decision scoring. Original legal candidate generation, orders,
 * objective value and damage/RNG paths stay authoritative. See
 * takeover/difficulty2918/ai for actual ARM64 ABI and differential evidence.
 * Local exposure is an estimate from valid map cells and current attack range;
 * it is not a guarantee that an unobserved tile is safe. */
#include "ai2918.h"
#include "difficulty2918.h"
#include "battle72.h"
#include "vision2918.h"
#include "enemy_strength2918.h"
#include "ai_player2922.h"
#include "ai_tactics2922.h"
typedef AIBase2918 P;
typedef struct { P tile;int exposure;unsigned pad; } Exposure2918;
typedef struct { P unit,country;int hp,minimum,maximum,hostile; } Unit2918;
typedef struct { P tile;unsigned visible,pad; } Seen2918;
typedef struct {
 unsigned magic,token,profile,exposureCount,unitCount,active;
 P planner,actor;
 Exposure2918 exposure[128];Unit2918 units[128];
 unsigned seenCount,pad;Seen2918 seen[128];
 /* Decision-local indexes into the original bounded arrays. A zero entry
  * is empty, otherwise it is row+1. Full caches still recompute exactly as
  * before; no candidate, result or stale world pointer is retained. */
 unsigned short exposureIndex[256],unitIndex[256],seenIndex[256];
} AI2918;
_Static_assert(sizeof(AI2918)<=0x4000,"AI transient state exceeds reserved window");
static AI2918 *state(P base){return (AI2918 *)(base+JL_AI2918);}
static P raw(P p,unsigned off){return p?*(P *)(p+off):0;}
static P ptr(P p,unsigned off){return raw(p,off)&0x00ffffffffffffffUL;}
static int val(P p,unsigned off){return p?*(int *)(p+off):0;}
static int byte(P p,unsigned off){return p?*(unsigned char *)(p+off):0;}
static int clip(long value,int low,int high){return value<low?low:value>high?high:(int)value;}
static P area(P planner,int id,P base){P map=raw(planner,0x80);return map&&id>=0?((P(*)(P,int))(base+0x1b9948))(map,id):0;}
static P army(P area){return ptr(area,0x128);}
static int percent(P a){int hp=val(a,0x44),cap=val(a,0x48);return hp>0&&cap>0?clip((long)hp*100/cap,1,100):0;}
static int free_actor(P a){
 P country=ptr(a,0x28);
 return a&&country&&byte(country,0x138)&&percent(a)&&
   val(a,0xb4)==0&&val(a,0xc4)<0;
}
static unsigned key2918(P p){return (unsigned)((p>>4)^(p>>13)^(p>>23))&255u;}
static unsigned exposure_slot2918(AI2918*s,P p){
 unsigned i=key2918(p);
 for(unsigned n=0;n<256;n++,i=(i+1)&255u){unsigned k=s->exposureIndex[i];
  if(!k)return i;if(k>s->exposureCount)return 256;if(s->exposure[k-1].tile==p)return i;}
 return 256;
}
static unsigned unit_slot2918(AI2918*s,P p){
 unsigned i=key2918(p);
 for(unsigned n=0;n<256;n++,i=(i+1)&255u){unsigned k=s->unitIndex[i];
  if(!k)return i;if(k>s->unitCount)return 256;if(s->units[k-1].unit==p)return i;}
 return 256;
}
static unsigned seen_slot2918(AI2918*s,P p){
 unsigned i=key2918(p);
 for(unsigned n=0;n<256;n++,i=(i+1)&255u){unsigned k=s->seenIndex[i];
  if(!k)return i;if(k>s->seenCount)return 256;if(s->seen[k-1].tile==p)return i;}
 return 256;
}
/* Do not reject a serialized +bc target here: ordinary conquest records
 * commonly contain target zero. The original 0x23b9bc target-path planner
 * emits its fixed-priority candidate and returns before either score hook
 * when an explicit order is executable. Only its existing free-plan fallback
 * reaches our attack/move hooks. Script/guard roles remain excluded above. */
extern void turn_timing_busy2930(unsigned,int,unsigned long);
unsigned ai2918_plan_begin(P planner,P source,P base){
 turn_timing_busy2930(0,1,base);
 /* Keep the original planner's return/iteration semantics. A successful
  * intrinsic has already changed action flags before that planner checks. */
 if(planner)ai_tactics2922_try(source,base);
 AI2918 *s=state(base);unsigned token=s->magic==0x41493238u?s->token:0;
 s->magic=0x41493238u;s->token=token%2147483646u+1;
 s->active=0;s->profile=0;s->exposureCount=s->unitCount=s->seenCount=0;s->planner=s->actor=0;
 unsigned profile=difficulty2918_ai_profile(base);
 if(profile==3&&planner)vision2918_invalidate_observer(raw(army(source),0x28),base);
 /* Optional conquest opponents use the existing restrained tactical model
  * on Ordinary, without enabling difficulty's separate growth rules. */
 int human=ai_player2922_plan_begin(planner,source,base);
 if(!profile&&human)profile=1;
 if(profile<1||profile>3||!planner)return 0;
 P actor=army(source),country=ptr(actor,0x28);
 if(!actor||!country||!byte(country,0x138)||!percent(actor))return 0;
 enemy_strength2918_unit(actor,1,base);
 /* Realistic information limits apply to every AI role. Tactical score
  * changes still exclude scripted/guard/route roles through free_actor. */
 if(profile!=3&&!free_actor(actor))return 0;
 for(unsigned i=0;i<256;i++)s->exposureIndex[i]=s->unitIndex[i]=s->seenIndex[i]=0;
 /* A planner decision is read-only, but the preceding engine callback may
  * have changed visibility without a history receipt. Share vision queries
  * within this decision only after observing that boundary. */
 s->planner=planner;s->actor=actor;s->profile=profile;s->active=1;return s->token;
}
void ai2918_plan_end(unsigned token,P base){
 turn_timing_busy2930(0,0,base);
 AI2918 *s=state(base);if(s->magic!=0x41493238u||!token||s->token!=token)return;
 s->active=0;s->profile=0;s->planner=s->actor=0;s->exposureCount=s->unitCount=s->seenCount=0;
 ai_player2922_plan_end(base);
}
static AI2918 *scope(P planner,P actor,P base){
 AI2918 *s=state(base);
 return s->magic==0x41493238u&&s->active==1&&s->planner==planner&&s->actor==actor&&
        s->profile>=1&&s->profile<=3&&s->exposureCount<=128&&s->unitCount<=128&&s->seenCount<=128?s:0;
}
static int visible(AI2918 *s,P tile,P base){
 if(s->profile!=3)return 1;
 unsigned slot=seen_slot2918(s,tile),index=slot<256?s->seenIndex[slot]:0;
 if(index)return s->seen[index-1].visible!=0;
 int result=vision2918_visible(ptr(s->actor,0x28),tile,base);
 if(slot<256&&s->seenCount<128){Seen2918*r=s->seen+s->seenCount++;r->tile=tile;r->visible=result!=0;r->pad=0;s->seenIndex[slot]=(unsigned short)s->seenCount;}
 return result;
}
static int intelligence_read(P caller,P base){
 P pc=caller-base;
 /* Preserve all occupancy/path/collision readers, including 23c640 and
  * 23ca00 (handled as destination admission below). Only actual
  * target/nearby/strategic-pressure query sites hide
  * intelligence. An unseen occupied tile must never become an empty move. */
 return (pc>=0x239cb8&&pc<0x23b198)||(pc>=0x23cf80&&pc<0x23dfe8)||
        (pc>=0x23ea34&&pc<0x23ef08)||pc==0x23c9b0||pc==0x23ccac;
}
/* These seven return addresses consume GetArmy solely as an occupancy
 * boolean while selecting an already legal path/reachable-cell destination.
 * Unobserved EMPTY cells are unavailable destinations, not fake world armies.
 * Returning the actor as a non-null token makes the original reverse path
 * loops continue to the farthest observed cell; +bc/+c4 orders stay intact. */
__attribute__((section(".text2913")))
P ai2918_get_army(P tile,P caller,P base){
 AI2918*s=state(base);P raw=tile?*(P *)(tile+0x128):0,pc=caller-base;
 if(s->magic!=0x41493238u||s->active!=1||s->profile!=3||!scope(s->planner,s->actor,base))return raw;
 if(pc==0x23ba6c||pc==0x23c0d8||pc==0x23c3ac||pc==0x23c640||
    pc==0x23ca00||pc==0x23dad8||pc==0x23e0b8){
  if(raw)return raw; /* Actual occupied cells never become legal empty moves. */
  return visible(s,tile,base)?0:s->actor;
 }
 if(!raw||!intelligence_read(caller,base))return raw;
 return visible(s,tile,base)?raw:0;
}
P ai2918_get_garrison(P tile,P caller,P base){
 P building=ptr(tile,0xe8),raw=building?*(P *)(building+0xd8):0;
 if(!raw||val(raw&0x00ffffffffffffffUL,0x44)<=0)return 0;
 AI2918*s=state(base);
 if(!intelligence_read(caller,base)||s->magic!=0x41493238u||s->active!=1||s->profile!=3||!scope(s->planner,s->actor,base))return raw;
 return visible(s,tile,base)?raw:0;
}
void ai2918_filter_targets(P map,int source,P vector,P base){
 if(difficulty2918_ai_profile(base)!=3||!map||!vector||source<0)return;
 P from=((P(*)(P,int))(base+0x1b9948))(map,source),actor=army(from),observer=ptr(actor,0x28);
 if(!actor||!observer)return;
 P first=ptr(vector,0),last=ptr(vector,8),cap=ptr(vector,16),tag=*(P *)(vector+8)&0xff00000000000000UL;
 if(!first&&!last&&!cap)return;
 if(!first||last<first||cap<last||((first|last|cap)&3)||(last-first)>65536UL*4||(cap-first)>0x1000000UL)return;
 AI2918*s=state(base);int cached=s->magic==0x41493238u&&s->profile==3&&scope(s->planner,actor,base);
 int *input=(int *)first,*output=input;unsigned count=(unsigned)((last-first)/4);
 for(unsigned i=0;i<count;i++){
  P target=input[i]>=0?((P(*)(P,int))(base+0x1b9948))(map,input[i]):0;
  if(target&&(cached?visible(s,target,base):vision2918_visible(observer,target,base)))*output++=input[i];
 }
 /* Retain the original vector's tag and capacity; compact in its existing
  * buffer. Never allocate, change ownership, or move an actual unit. */
 *(P *)(vector+8)=tag|(P)output;
}
static int enemy(P a,P b,P base){
 return a&&b&&a!=b&&((int(*)(P,P))(base+0x205310))(a,b);
}

/* Deterministic geometric/range failures are as reusable as a numeric
 * estimate during one read-only planner call. Lua failures stay uncached so
 * a transient unavailable bridge keeps its existing retry behavior. */
static int remember_exposure2934(AI2918*s,unsigned slot,P centre,int result){
 if(slot<256&&s->exposureCount<128){Exposure2918*r=s->exposure+s->exposureCount++;r->tile=centre;r->exposure=result;r->pad=0;s->exposureIndex[slot]=(unsigned short)s->exposureCount;}
 return result;
}

/* Bounded radius-three hex snapshot. Do not walk arbitrary vectors or cache
 * pointers across decisions. Duplicates/edge sentinels are excluded. Offset
 * area+0x14 is a valid-map-cell flag, NOT a fog/visibility flag. The
 * engine predicate supplies current diplomacy, including neutral relations. */
static int exposure(P planner,P actor,P centre,P base){
 if(!centre)return -1;
 AI2918 *s=scope(planner,actor,base);if(!s)return -1;
 unsigned exposureSlot=exposure_slot2918(s,centre),exposureIndex=exposureSlot<256?s->exposureIndex[exposureSlot]:0;
 if(exposureIndex)return s->exposure[exposureIndex-1].exposure;
 /* At most 37 unique cells. The bounded pointer set avoids quadratic
  * duplicate scans at every candidate; never retain it after this query. */
 P nodes[37],seen[128]={0};unsigned char depths[37];unsigned count=1;
 nodes[0]=centre;depths[0]=0;
 seen[((centre>>4)^(centre>>10))&127]=centre;
 for(unsigned i=0;i<count;i++)if(depths[i]<3){
  for(unsigned d=0;d<6;d++){
   P next=ptr(nodes[i],0x20+d*8);if(!next)continue;
   unsigned slot=(unsigned)((next>>4)^(next>>10))&127,probes=0;
   while(seen[slot]&&seen[slot]!=next&&probes<128){slot=(slot+1)&127;probes++;}
   if(probes==128)return remember_exposure2934(s,exposureSlot,centre,-1);
   if(!seen[slot]){
    if(count==37)return remember_exposure2934(s,exposureSlot,centre,-1); /* malformed topology is not a safe square */
    seen[slot]=next;nodes[count]=next;depths[count]=(unsigned char)(depths[i]+1);count++;
   }
  }
 }
 P own=ptr(actor,0x28),map=raw(planner,0x80);long strength=0;
 if(!own||!map)return -1;
 for(unsigned i=0;i<count;i++){
  P other=army(nodes[i]);if(!other||other==actor||!byte(nodes[i],0x14)||!percent(other)||!visible(s,nodes[i],base))continue;
  /* Same current attack-state gates as Map::CanAttackFrom 0x1bb8f4..918.
   * This is current exposure, not a prediction of a future turn refresh. */
  if(val(other,0x6c)>0||byte(other,0xa4)||val(other,0x64)==-3)continue;
  Unit2918 temp,*info=&temp;unsigned unitSlot=unit_slot2918(s,other),unitIndex=unitSlot<256?s->unitIndex[unitSlot]:0;
  if(unitIndex)info=s->units+unitIndex-1;
  if(info==&temp){
   info->unit=other;info->country=ptr(other,0x28);info->hp=val(other,0x44);
   info->hostile=enemy(raw(actor,0x28),raw(other,0x28),base);info->minimum=info->maximum=0;
   if(info->hostile){
    info->minimum=((int(*)(P))(base+0x1f60e0))(raw(nodes[i],0x128));
    info->maximum=((int(*)(P))(base+0x270e94))(raw(nodes[i],0x128));
   }
   if(unitSlot<256&&s->unitCount<128){s->units[s->unitCount]=temp;info=s->units+s->unitCount++;s->unitIndex[unitSlot]=(unsigned short)s->unitCount;}
  }
  if(!info->hostile)continue;
  /* Submarines only attack sea targets in the original CanAttackFrom
   * predicate (0x1bb924..938 / 0x1f5c60). Do not count them against land. */
  if(val(ptr(other,8),0x58)==36&&byte(centre,0x6c)!=1)continue;
  int distance=((int(*)(P,int,int))(base+0x1bc1bc))(map,val(nodes[i],8),val(centre,8));
  int minimum=info->minimum,maximum=info->maximum;
  if(distance<0||minimum<0||maximum<minimum||maximum>64)return remember_exposure2934(s,exposureSlot,centre,-1);
  /* A spotted long-range unit can still cover a destination outside our
   * radius-three snapshot. Decline this local adjustment instead of calling
   * that destination safer merely because the unit fell outside the scan. */
  if(maximum>3)return remember_exposure2934(s,exposureSlot,centre,-1);
  if(distance>=minimum&&distance<=maximum){
   P args[3]={other,actor,centre};int ok=0;
   long enabled=battle_lua92("EW6_AIThreatEnabled2918",args,3,&ok,base);
   if(!ok||enabled<0||enabled>1)return -1; /* unknown is not a safe square */
   if(enabled)strength+=info->hp;
  }
 }
 int hp=val(actor,0x44);
 int result=hp>0?clip(strength*100/hp,0,600):0;
 return remember_exposure2934(s,exposureSlot,centre,result);
}

int ai2918_attack_score(P planner,int source,int target,int destination,int original,P base){
 AI2918 *s=state(base);
 if(s->magic!=0x41493238u||s->active!=1||s->planner!=planner||original<=0)return original;
 P from=area(planner,source,base),to=area(planner,target,base),a=army(from),b=army(to);
 s=scope(planner,a,base);
 if(s&&s->profile==3&&(!visible(s,to,base)||(destination>=0&&!visible(s,area(planner,destination,base),base))))return -1000000000;
 if(!s||!free_actor(a)||!b||!percent(b)||!byte(to,0x14)||!enemy(ptr(a,0x28),ptr(b,0x28),base))return original;
 unsigned profile=s->profile;
 P landing=destination>=0?area(planner,destination,base):from;
 if(!landing)return original;
 int hp=percent(a),missing=100-percent(b);
 int counter=hp<60?((int(*)(P,int,int,int))(base+0x23e8c8))(planner,source,target,destination):0;
 /* Hard: finish damaged targets and reduce wounded counterattack trades.
  * Inferno: stronger target focus and compare exposure at the landing tile.
  * Realistic uses the same tactics as Inferno, subject to symmetric vision.
  * Supply/attrition are separate shared rules; no AI-only stat advantage. */
 long focus=(long)missing*(profile!=1?50:30)/100;
 /* Preserve strategic objective scale: the target-health tie breaker is
  * bounded to 1/4 (Inferno) or 1/6 (Hard) of the original positive score. */
 long focusCap=original/(profile!=1?4:6);
 long change=focus<focusCap?focus:focusCap;
 if(counter&&hp<60){
  long loss=(60-hp)*(profile!=1?3:2),limit=original/(profile!=1?2:3);
  change-=loss<limit?loss:limit;
 }
 if(profile!=1&&landing!=from){
  int before=exposure(planner,a,from,base);if(before<0)return original;
  int after=exposure(planner,a,landing,base);if(after<0)return original;
  if(after>before)change-=(long)(after-before)*(hp<45?3:1)/4;
 }
 /* Never turn an original rejection into an attack; preserve score bounds. */
 return clip((long)original+change,1,1000000000);
}

int ai2918_move_score(P planner,P from,P destination,int original,P base){
 AI2918 *s=state(base);
 if(s->magic!=0x41493238u||s->active!=1||!from||!destination||from==destination)return original;
 P a=army(from);s=scope(planner,a,base);if(!s||!free_actor(a)||army(destination))return original;
 unsigned profile=s->profile;
 /* Scripted/guarded units are excluded above. These are already reachable
  * empty destinations from the real movement planner. Do not score a
  * rejected/sentinel candidate back into existence. */
 if(original<=-1000)return original;
 int hp=percent(a);
 /* Hard only adds local retreat evaluation for wounded units. Inferno adds
  * destination exposure for healthy units too; avoid an unnecessary map/Lua
  * scan for the usual healthy-unit Hard decision. */
 if(profile==1&&hp>45)return ai_player2922_retreat_score(planner,from,destination,original,base);
 int before=exposure(planner,a,from,base);if(before<0)return original;
 int after=exposure(planner,a,destination,base);if(after<0)return original;
 long change=0;
 if(after>before)change=-(long)(after-before)*(profile!=1?2:1)/4;
 else if(hp<=45&&before>after&&!ptr(from,0xe8)&&!val(from,0x68))
  change=clip((long)(before-after)*(profile!=1?3:2)/4,0,profile!=1?120:80);
 return ai_player2922_retreat_score(planner,from,destination,clip((long)original+change,-1000000000,1000000000),base);
}
