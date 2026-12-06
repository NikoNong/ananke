/* Presentation-only shuffle bags. No calls to the game's random stream, no
 * campaign/HQ writes, and no work in a battle simulation or per-frame loop. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "native_layout72.h"
#include "music_shuffle2922.h"
#include "music_pools2922.h"
typedef unsigned U;typedef unsigned long P;
typedef struct {unsigned char order[16];U next,ready;} Bag;
typedef struct {U magic,random;Bag bags[5];P lastTime;U lastGroup,lastCue;} Shuffle;
_Static_assert(sizeof(Shuffle)<=384,"music shuffle reservation");
static P now(P b){
 long time[2]={0,0};
 if(((int(*)(int,long*))(b+0x159520))(1,time)||time[0]<0||time[1]<0||time[1]>=1000000000)return 0;
 return (P)time[0]*1000000000ul+(P)time[1];
}
static U random_next(Shuffle*s){U x=s->random;x^=x<<13;x^=x>>17;x^=x<<5;s->random=x;return x;}
static void refill(Shuffle*s,Bag*bag,U group,U last){
 U count=music_pools2922[group].count;
 for(U i=0;i<count;i++)bag->order[i]=music_pools2922[group].tracks[i];
 for(U i=count-1;i;i--){U j=random_next(s)%(i+1);unsigned char v=bag->order[i];bag->order[i]=bag->order[j];bag->order[j]=v;}
 if(count>1&&bag->order[0]==last){unsigned char v=bag->order[0];bag->order[0]=bag->order[1];bag->order[1]=v;}
 bag->next=0;bag->ready=1;
}
int music_shuffle2922_contains(U group,U cue){
 if(group>=5)return 0;
 for(U i=0;i<music_pools2922[group].count;i++)if(music_pools2922[group].tracks[i]==cue)return 1;
 return 0;
}
U music_shuffle2922_pick(P b,U group,U playing,int advance){
 if(group>=5)return 0;
 Shuffle*s=(void*)(b+JL_MUSIC_SHUFFLE2922);P time=now(b);
 if(s->magic!=0x4d323932u){
  U seed=(U)time^(U)(time>>32)^(U)(b>>12)^0x92da157bu;
  *s=(Shuffle){.magic=0x4d323932u,.random=seed?seed:0x9e3779b9u,.lastGroup=5};
 }
 /* Repeated Open/probe callbacks within one scene transition must not
  * restart several different tracks before the first frame is shown. */
 if(time&&s->lastTime&&time>=s->lastTime&&time-s->lastTime<350000000ul&&
    s->lastGroup==group&&s->lastCue==playing)return playing;
 Bag*bag=s->bags+group;U count=music_pools2922[group].count;
 if(!bag->ready||bag->next>=count)refill(s,bag,group,playing);
 if(bag->order[bag->next]==playing){
  U different=bag->next+1;
  while(different<count&&bag->order[different]==playing)different++;
  if(different<count){unsigned char v=bag->order[bag->next];bag->order[bag->next]=bag->order[different];bag->order[different]=v;}
  else refill(s,bag,group,playing);
 }
 U cue=bag->order[bag->next];
 if(advance){bag->next++;s->lastGroup=group;s->lastCue=cue;s->lastTime=time;}
 return cue;
}
