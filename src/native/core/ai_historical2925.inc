#include "ai_historical2925.h"
extern int historical_fit2925(U realm, U general);
#define HIST_COUNT2925 (sizeof(ai_historical2925)/sizeof(ai_historical2925[0]))
typedef struct { U used[(HIST_COUNT2925+31u)/32u]; } HistoricalUsed2925;
static U historical_index2925(U id){
 U lo=0,hi=sizeof(ai_alias2925)/sizeof(ai_alias2925[0]);
 while(lo<hi){
  U mid=lo+(hi-lo)/2;
  if(ai_alias2925[mid].id<id)lo=mid+1;else hi=mid;
 }
 return lo<sizeof(ai_alias2925)/sizeof(ai_alias2925[0])&&ai_alias2925[lo].id==id?
        ai_alias2925[lo].index:HIST_COUNT2925;
}
static int historical_mark2925(HistoricalUsed2925*seen,U id){
 U i=historical_index2925(id);
 if(i>=HIST_COUNT2925)return 0;
 U bit=1u<<(i%32u),*word=seen->used+i/32u;
 int fresh=(*word&bit)==0;*word|=bit;return fresh;
}
static int historical_valid2925(U era,U polity,U gid){
 U i=historical_index2925(gid);
 return era>=1&&era<=31&&era!=18&&era!=27&&polity&&polity<1024&&
  i<HIST_COUNT2925&&ai_historical2925[i].id==gid&&
  !(ai_historical2925[i].scriptedEras&(1u<<era))&&historical_fit2925((era<<10)|polity,gid);
}
static U historical_candidate2925(const HistoricalUsed2925*seen,U era,U polity,U role){
 if(!era||era>31||!polity||polity>=1024)return 0;
 U realm=(era<<10)|polity;
 for(U i=0;i<HIST_COUNT2925;i++){
  const AiHistorical2925*g=ai_historical2925+i;
  if(!(seen->used[i/32]&(1u<<(i%32)))&&g->role==role&&
     !(g->scriptedEras&(1u<<era))&&historical_fit2925(realm,g->id))return g->id;
 }
 return 0;
}
static U historical_era2925(P c,P b){
 P k=game(b);if(!valid(k))return 0;
 P w=((P(*)(P,const char*))(b+0x1dd674))(k,"Battle");
 return valid(w)&&val(w,0x1f4)==2&&ptr(w,0x288)==ptr(c,0x3e0)?val(w,0x1f8):0;
}
