#ifndef CROWNLESS_VICTORY_STRATEGY2936_H
#define CROWNLESS_VICTORY_STRATEGY2936_H
/* These rules describe a military campaign, not an income or recruitment
 * shortcut. Captures count only cities which belonged to another political
 * country in this era's authenticated opening; constructing a city cannot
 * manufacture a foreign conquest. */
typedef struct {unsigned cities,captures,centres,opponents,hold,turn;} MilitaryRule2936;
typedef struct {unsigned cities,captures,centres,opponents,hold,turn;} MilitaryFacts2936;
static unsigned strategy_ratio2936(unsigned have,unsigned need,unsigned weight){
 if(!need)return weight;
 if(have>=need)return weight;
 return (unsigned)((unsigned long)have*weight/need);
}
static int strategy_military_ready2936(const MilitaryRule2936*r,const MilitaryFacts2936*f){
 return r->cities&&r->captures&&r->centres&&r->opponents&&r->hold&&r->turn&&
  f->cities>=r->cities&&f->captures>=r->captures&&f->centres>=r->centres&&
  f->opponents>=r->opponents&&f->turn>=r->turn;
}
static int strategy_complete2936(const MilitaryRule2936*r,const MilitaryFacts2936*f){
 return strategy_military_ready2936(r,f)&&f->hold>=r->hold;
}
static unsigned strategy_progress2936(const MilitaryRule2936*r,const MilitaryFacts2936*f){
 return strategy_ratio2936(f->captures,r->captures,25)+strategy_ratio2936(f->cities,r->cities,10)+
  strategy_ratio2936(f->centres,r->centres,25)+strategy_ratio2936(f->opponents,r->opponents,25)+
  strategy_ratio2936(f->hold,r->hold,15);
}
/* The original conquest prize table consumes an integer campaign score.
 * Keep it in its real 1..999999 intervals. More territory alone cannot buy
 * top rank: strategic centres, defeated opponents and durable control
 * account for 80,000 points, and speed for at most 15,000. */
static unsigned strategy_score2936(const MilitaryRule2936*r,const MilitaryFacts2936*f,
                                   unsigned allCentres,unsigned allOpponents){
 unsigned score=45000;
 score+=strategy_ratio2936(f->cities,r->cities*2,20000);
 score+=strategy_ratio2936(f->captures,r->captures*2,25000);
 score+=strategy_ratio2936(f->centres,allCentres,30000);
 score+=strategy_ratio2936(f->opponents,allOpponents,35000);
 score+=strategy_ratio2936(f->hold,r->hold*2,15000);
 unsigned fast=r->turn*2,slow=r->turn*6;
 if(f->turn<=fast)score+=15000;
 else if(f->turn<slow)score+=(unsigned)((unsigned long)(slow-f->turn)*15000/(slow-fast));
 return score>185000?185000:score;
}
/* One qualifying observation in each successive player round. Repeated
 * renders do not advance time. A skipped/unobserved round or a regression
 * resets the streak, including loading an older save without this domain. */
static unsigned strategy_next_hold2936(unsigned lastTurn,unsigned oldCount,
                                       unsigned turn,int ready,int exists){
 if(!ready||!exists||turn<lastTurn||turn-lastTurn>1)return 0;
 if(turn==lastTurn)return oldCount;
 return oldCount<65535?oldCount+1:65535;
}
#endif
