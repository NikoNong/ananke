#ifndef CROWNLESS_DIPLOMACY_POLICY2934_H
#define CROWNLESS_DIPLOMACY_POLICY2934_H
/* One policy for any recipient. The caller supplies observed facts, never
 * scenario camps, player identity, a scripted target or an entry date. */
enum { D34_NONE=6,D34_WAR=0,D34_PEACE=1,D34_PASSAGE=2,D34_ALLIANCE=3,D34_BREAK=4 };
typedef struct {
 unsigned grade,ownLand,otherLand,ownWars,otherWars,warAge,ownLoss,otherLoss;
 unsigned reputation,otherReputation,adjacent,sharedEnemy,truce,ownPower,otherPower;
 int opinion;
} DiplomacyFacts2934;
static unsigned diplomacy_acceptance2934(const DiplomacyFacts2934*f,unsigned action){
 int score=0;unsigned own=f->ownPower?f->ownPower:f->ownLand,other=f->otherPower?f->otherPower:f->otherLand;
 if(action==D34_WAR)return f->grade>0&&!f->truce?100:0;
 if(action==D34_BREAK)return f->grade==3?100:0;
 if(action==D34_PEACE){
  if(f->grade)return 0;
  /* The recipient weighs its own losses, fronts and continued prospects.
   * A winning army can decline an early peace; time alone never starts war. */
  score=10+(int)(f->warAge>30?60:f->warAge*2)+
        (int)f->otherLoss+(int)(f->otherWars>1?20:0);
  if((unsigned long)own*100u>(unsigned long)other*135u)score+=20;
  if((unsigned long)other*100u>(unsigned long)own*175u&&f->otherLoss<10)score-=30;
 }else{
  if(!f->grade||f->grade>3||f->reputation<15)return 0;
  if(action==D34_ALLIANCE){
   if(f->grade==3||f->reputation<30)return 0;
   score=f->opinion-45+(int)(f->sharedEnemy?35:0);
  }else if(action==D34_PASSAGE){
   if(f->grade!=1)return 0;
   score=f->opinion-5+(int)(f->sharedEnemy?15:0);
  }else return 0;
  score+=(int)(f->reputation/5)-10;
 }
 return score<0?0:score>100?100:(unsigned)score;
}
static unsigned diplomacy_choose2934(const DiplomacyFacts2934*f){
 if(!f->ownLand||!f->otherLand)return D34_NONE;
 unsigned own=f->ownPower?f->ownPower:f->ownLand,other=f->otherPower?f->otherPower:f->otherLand;
 if(!f->grade){
  unsigned burden=f->warAge+(f->ownLoss/2)+(f->ownWars>1?8:0);
  if(burden>=12&&(f->ownLoss>=15||f->ownWars>1||f->warAge>=18))return D34_PEACE;
  return D34_NONE;
 }
 if(f->grade==3)return f->opinion<-80&&!f->sharedEnemy?D34_BREAK:D34_NONE;
 /* No suicidal, distant, treaty-breaking, automatic or date-triggered wars. */
 if(f->ownPower&&f->otherPower&&f->adjacent&&!f->truce&&f->grade==1&&f->reputation>=35&&f->ownWars<2&&
    f->opinion<=-70&&(unsigned long)own*100u>=(unsigned long)other*115u&&
    f->ownLoss<15)return D34_WAR;
 if(f->opinion>=85||(f->sharedEnemy&&f->opinion>=45))return D34_ALLIANCE;
 if(f->grade==1&&f->opinion>=45)return D34_PASSAGE;
 return D34_NONE;
}
/* A fixed feud/permanent-alliance bit is a starting rule, not a continuing
 * treaty. The actual military grade and opinion are intentionally untouched. */
static unsigned diplomacy_dynamic_flags2934(unsigned flags){return flags&~(8u|32u);}
static unsigned diplomacy_loss2934(unsigned oldLand,unsigned currentLand){
 return oldLand&&currentLand<oldLand?(oldLand-currentLand)*100u/oldLand:0;
}
#endif
