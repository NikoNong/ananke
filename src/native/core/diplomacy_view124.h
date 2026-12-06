#ifndef CROWNLESS_DIPLOMACY_VIEW124_H
#define CROWNLESS_DIPLOMACY_VIEW124_H
/* Kept common to the rendering and input TUs: a recycled row is never an ID. */
#define DIP_AD_ROWS 9u
#define REP_LIST_GESTURE124 300u
static inline float dip_scroll_limit124(float content,float viewport){
 return content>viewport&&viewport>0.f&&content<1000000.f?content-viewport:0.f;
}
static inline float dip_scroll_offset124(float offset,float content,float viewport){
 float limit=dip_scroll_limit124(content,viewport);
 if(!(offset>=0.f))return 0.f;return offset>limit?limit:offset;
}
static inline float dip_scroll_thumb124(float content,float viewport){
 if(!(viewport>0.f))return 0.f;
 if(!(content>viewport))return viewport;
 float thumb=viewport*viewport/content,minimum=viewport<24.f?viewport:24.f;
 return thumb<minimum?minimum:thumb;
}
static inline unsigned dip_scroll_first124(float offset,float rowHeight,unsigned count){
 if(!count||!(rowHeight>0.f)||!(offset>=0.f)||offset>=1000000.f)return 0;
 unsigned first=(unsigned)(offset/rowHeight);if(first>=count)first=count-1;
 return first;
}
static inline float dip_strength_fraction124(unsigned long ours,unsigned long theirs){
 /* Each nation has <=49,152 units, each with signed-positive 32-bit HP. */
 double total=(double)ours+(double)theirs;
 return total>0.?(float)((double)ours/total):0.5f;
}
static inline int dip_opinion_band124(int opinion){
 return opinion==-1000?0:opinion<-50?-2:opinion<0?-1:opinion>50?2:opinion>0?1:0;
}
#endif
