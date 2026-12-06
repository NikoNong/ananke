/* Reachable, paid VI upgrades. Original and weapon-activated grades stay stock. */
#include "search48.h"
#include "upgrade_caps67.h"
extern qs_u32 search_id48(void *);
static qs_u32 word67(void *p,qs_uptr o){return *(qs_u32 *)((qs_uptr)p+o);}
static void *ptr67(void *p,qs_uptr o){return *(void **)((qs_uptr)p+o);}
static qs_u32 record67(unsigned i){const unsigned char *p=caps67+i*3;return p[0]|((qs_u32)p[1]<<8)|((qs_u32)p[2]<<16);}
static unsigned ceiling67(void *g){
 if(!g)return 0;qs_u32 id=search_id48(g),lo=0,hi=sizeof(caps67)/3;
 while(lo<hi){qs_u32 mid=lo+(hi-lo)/2;if((record67(mid)>>5)<id)lo=mid+1;else hi=mid;}
 return lo<sizeof(caps67)/3&&(record67(lo)>>5)==id?record67(lo)&31u:0;
}
static int independent67(void *s){
 if(!s)return 0;qs_u32 id=word67(s,0),lv=word67(s,0x28);
 return id>=700001u&&id<=700524u&&(id-700001u)%100u<24u&&lv>=1u&&lv<=6u;
}
unsigned skill_ceiling67(void *g,void *s){
 void *t=g?ptr67(g,0x88):0;if(!t)return 0;
 unsigned cap=word67(t,0x9c),natural=ceiling67(g);
 if(cap==5&&natural&&independent67(s)&&word67(t,4)>=natural)return 6;
 return cap;
}
unsigned skill_requirement67(void *cfg,unsigned level,void *g,void *s,qs_uptr b){
 unsigned natural=ceiling67(g);
 if(level==6&&natural&&independent67(s))return natural;
 return ((unsigned (*)(void *,unsigned))(b+0x19c154))(cfg,level);
}
