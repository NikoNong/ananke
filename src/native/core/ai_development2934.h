#ifndef AI_DEVELOPMENT2934_H
#define AI_DEVELOPMENT2934_H
/* A spending preference, never a new unit quota or an engine price. Values
 * represent this AI policy's reserves; native fees/legality stay authoritative. */
typedef struct {
 unsigned balance[3],cost[3],project[3];
 unsigned cities,ports,units,kind[16],candidateKind;
 unsigned wars,frontier,visibleEnemies,threatenedCities;
} DevelopmentFacts2934;
typedef struct {unsigned reserve[3],desired,reason;} DevelopmentQuote2934;
enum {DEV_ALLOW2934,DEV_INVALID2934,DEV_UNAFFORDABLE2934,DEV_RESERVE2934};
static unsigned dev_min2934(unsigned a,unsigned b){return a<b?a:b;}
static unsigned dev_bound2934(unsigned long v){return v>0x7ffffffful?0x7fffffffu:(unsigned)v;}
static DevelopmentQuote2934 development_quote2934(const DevelopmentFacts2934*f){
 DevelopmentQuote2934 q={{0,0,0},0,DEV_INVALID2934};
 if(!f||f->candidateKind>=16||!f->candidateKind||f->cities>32768||f->ports>32768||f->units>65536||f->wars>256||f->frontier>32769||f->visibleEnemies>128||f->threatenedCities>32769)return q;
 for(unsigned i=0;i<16;i++)if(f->kind[i]>f->units)return q;
 for(unsigned i=0;i<3;i++){
  if(f->balance[i]>0x7fffffffu||f->cost[i]>0x7fffffffu||f->project[i]>0x7fffffffu)return q;
  if(f->cost[i]>f->balance[i]){q.reason=DEV_UNAFFORDABLE2934;return q;}
 }
 unsigned urgent=f->threatenedCities&&f->visibleEnemies;
 unsigned population=f->candidateKind==4?f->kind[4]:f->units-f->kind[4];
 unsigned founding=!population;
 /* Desired coverage raises a marginal reserve; it is NEVER a hard army cap.
  * Only own holdings and observed enemies contribute, not hidden armies. */
 unsigned need=f->cities+1;
 if(f->wars)need+=f->cities+f->frontier+f->visibleEnemies;
 if(f->candidateKind==4)need=f->ports+1+(f->wars?f->ports+f->visibleEnemies:0);
 q.desired=need;
 unsigned surplus=population>need?population-need:0;
 unsigned long excess=(unsigned long)surplus*surplus;
 unsigned gold=founding?dev_min2934(20,f->balance[0]/10):urgent?20+2*f->cities:f->wars?40+5*f->cities:80+10*f->cities;
 unsigned material=founding?dev_min2934(5,f->balance[1]/10):urgent?8+f->cities:f->wars?15+2*f->cities:30+3*f->cities;
 unsigned fraction=founding?0:urgent?1:f->wars?2:4;
 q.reserve[0]=dev_bound2934(gold+excess*(f->wars?10ul:20ul)+(unsigned long)f->project[0]*fraction/4);
 q.reserve[1]=dev_bound2934(material+excess*(f->wars?2ul:5ul)+(unsigned long)f->project[1]*fraction/4);
 q.reserve[2]=dev_bound2934((founding?0:urgent?5:10)+(unsigned long)f->project[2]*fraction/4);
 /* Specialist-heavy forces require stronger finances for another of that
  * kind. A specialist-only roster is not forbidden; wealthy states may buy. */
 if(!urgent&&f->units>=4&&f->candidateKind!=1&&f->kind[f->candidateKind]*2>f->units){
  unsigned over=f->kind[f->candidateKind]*2-f->units;
  for(unsigned i=0;i<2;i++)q.reserve[i]=dev_bound2934((unsigned long)q.reserve[i]+(unsigned long)f->cost[i]*dev_min2934(over,8)/4);
 }
 q.reason=DEV_ALLOW2934;
 for(unsigned i=0;i<3;i++)if(f->cost[i]&&f->balance[i]-f->cost[i]<q.reserve[i])q.reason=DEV_RESERVE2934;
 return q;
}
#endif
