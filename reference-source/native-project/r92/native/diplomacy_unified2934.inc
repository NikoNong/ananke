#include "diplomacy_policy2934.h"
#include "rep_bundle2934.h"
static int d34_bundle_apply(P,U,const RepBundle2934*,U,P);
static int d34_allied_request(P,U,const unsigned char*,const U*,P);
static void d34_war_event124(P,U,U,U,P);
#define D34_DOMAIN 293401u
extern int rep_quote_stock2934(P,U,U,U,U,U*,U);
extern int rep_advance_stock2934(P,U,U);
extern int rep_apply_stock2934(P,const U*,U,int*,U);
static ReceiptKey92 d34_key(U a,U c,U field){return (ReceiptKey92){D34_DOMAIN,a,c,field};}
static P d34_country(P state,U id){
 U n=value(state,24);if(!rep_country_id(id)||!n||n>256)return 0;
 for(U i=0;i<n;i++){P r=state+0x24+28*i;if(value(r,0)==id)return r;}return 0;
}
/* The army is a treasury owner only when there is one surviving corps.
 * The political table remains one polity even if multiple corps survive. */
static P d34_army(P state,U id,P b,U *land){
 P w=ptr(b,0x37c3ad0),m=ptr(w,0x290),start=ptr(m,0x28),end=ptr(m,0x30),result=0;
 U total=0,owners=0;
 if(!valid(start)||end<start||(end-start)%8||end-start>256*8)return 0;
 for(P at=start;at<end;at+=8){P c=ptr(at,0);if(!valid(c))return 0;
  if(value(ptr(c,8),0)!=id)continue;U n=value(c,0x60);if(n>32768-total)return 0;
  total+=n;if(n){result=c;owners++;}}
 if(land)*land=total;return owners==1?result:0;
}
static P d34_index_pair(P state,U a,U c){
 if(a==c)return 0;U hi=a>c?a:c,lo=a>c?c:a;
 return state+0x1c24+32*(hi*(hi-1)/2+lo);
}
static unsigned d34_wars(P state,U id,P b){
 (void)b;P row=d34_country(state,id);if(!row)return 0;
 U own=(U)((row-state-0x24)/28),wars=0,n=value(state,24);
 for(U i=0;i<n;i++){P p=d34_index_pair(state,own,i);
  if(p&&value(p,28)==1&&value(p,20)==0)wars++;}return wars;
}
/* The preserved round wrapper validates this fresh engine snapshot from
 * existing visible/contact information and live unit/holding/income queries.
 * Never consult it outside that synchronous observation window. */
static U d34_power(P state,U id,P b){
 (void)state;if(rep_scope(b)->metricsValid!=1)return 0;
 P stats=b+0x2a4b080;U count=value(stats,0);if(!count||count>256)return 0;
 for(U i=0;i<count;i++)if(value(stats,4+4*i)==id){
  U power=value(stats,0x850+80*i);
  return value(stats,0x404+4*i)==1&&power<=R92_MAX?power:0;
 }return 0;
}
static DiplomacyFacts2934 d34_facts(P state,U a,U c,P b){
 DiplomacyFacts2934 f={0};P pair=bilateral(state,a,c,b);if(!pair){f.grade=4;return f;}
 U round=value(state,32);Receipts92*s=rep_store(b);
 f.grade=value(pair,20);f.opinion=*(int*)pair+rep_pair_adjustment(state,a,c,b);
 d34_army(state,a,b,&f.ownLand);d34_army(state,c,b,&f.otherLand);
 f.ownPower=d34_power(state,a,b);f.otherPower=d34_power(state,c,b);
 f.ownWars=d34_wars(state,a,b);f.otherWars=d34_wars(state,c,b);
 f.reputation=(U)rep_score_at(state,a,b);f.otherReputation=(U)rep_score_at(state,c,b);
 const Receipt92*own=rep_get(s,d34_key(a,0,2)),*other=rep_get(s,d34_key(c,0,2));
 f.ownLoss=diplomacy_loss2934(own?own->lo:0,f.ownLand);
 f.otherLoss=diplomacy_loss2934(other?other->lo:0,f.otherLand);
 const Receipt92*truce=rep_get(s,d34_key(a<c?a:c,a<c?c:a,3));
 f.truce=truce&&truce->lo&&round<truce->lo;
 if(!f.grade){U changed=value(pair,4);if(changed<=round)f.warAge=round-changed;}
 U ai=(U)((d34_country(state,a)-state-0x24)/28),ci=(U)((d34_country(state,c)-state-0x24)/28);
 for(U i=0,n=value(state,24);i<n;i++){if(i==ai||i==ci)continue;
  P ap=d34_index_pair(state,ai,i),cp=d34_index_pair(state,ci,i);
  if(ap&&cp&&!value(ap,20)&&!value(cp,20)){f.sharedEnemy=1;break;}}
 return f;
}
/* Migration is idempotent. It never changes actual war/peace, treaty dates,
 * subjects, treasury, human control or political identity. Old Camp/Team are
 * retained as inert save compatibility fields; their activation and queues
 * already short-circuit when this live dynamic configuration is enabled. */
int rep_detach_legacy2934(P state,P b){
 if(!rep_live(state,b))return 0;Receipts92*s=rep_store(b);
 if(s->loading||s->activeToken)return 0;
 P world=ptr(b,0x37c3ad0),manager=ptr(world,0x290),first=ptr(manager,0x28),end=ptr(manager,0x30);
 U n=value(state,24);
 if(!valid(first)||end<first||(end-first)%8||end-first>256*8)return 0;
 for(P at=first;at<end;at+=8)if(!valid(ptr(at,0)))return 0;
 for(U i=0;i<n;i++)if(!rep_country_id(value(state+0x24+28*i,0)))return 0;
 const Receipt92*schema=rep_get(s,d34_key(0,0,1));
 if(!schema){RepWrite row={d34_key(0,0,1),2934,value(state,32)};if(!rep_commit(s,&row,1))return 0;}
 else if(schema->lo!=2934)return 0;
 for(P at=first;at<end;at+=8)*(U*)(ptr(at,0)+0x34)=0;
 for(U i=0;i<n*(n-1)/2;i++){P pair=state+0x1c24+32*i;
  if(value(pair,28)==1)*(U*)(pair+24)=diplomacy_dynamic_flags2934(value(pair,24));}
 return 1;
}
static int d34_eligible(P state,U a,U c,U action,P b){
 if(a==c||action>5||!rep_independent_party(state,a)||!rep_independent_party(state,c))return 0;
 P pair=bilateral(state,a,c,b);if(!pair)return 0;U grade=value(pair,20);
 if(grade>3||!(value(pair,24)&4))return 0;
 if(action==5)return 1;
 if(action==D34_WAR)return grade>0;
 if(action==D34_PEACE)return grade==0;
 if(action==D34_PASSAGE)return grade==1;
 if(action==D34_ALLIANCE)return grade==1||grade==2;
 return grade==3;
}
/* New quote policy, original stable 14-word ABI. The serializer/UI transport
 * is reused, but no stock diplomatic decision or era camp rule is consulted. */
__attribute__((used)) int rep_quote2934(P state,U a,U c,U action,U fee,U*q,U mode){
 P b=ui_base50();
 if(!rep_live(state,b))return rep_quote_stock2934(state,a,c,action,fee,q,mode);
 if(!q||!d34_eligible(state,a,c,action,b)||fee>0x7fffffffu)return -1;
 P pair=bilateral(state,a,c,b),actor=d34_country(state,a),peer=d34_country(state,c);
 DiplomacyFacts2934 f=d34_facts(state,a,c,b);
 if(action==D34_WAR&&f.truce)return -1;
 U chance=action==5?100:diplomacy_acceptance2934(&f,action);
 /* A human receiver consents explicitly at inbox acceptance. */
 if(c==rep_player(state)&&action!=D34_WAR&&action!=D34_BREAK)chance=100;
 U target=action==5?value(pair,20):action==D34_WAR?0:action==D34_PASSAGE?2:action==D34_ALLIANCE?3:1;
 U result[14]={a,c,action,value(state,32),value(pair,20),value(pair,0),value(pair,4),fee,chance,action==5?15u:0u,0,target,value(actor,4),value(peer,4)};
 for(U i=0;i<14;i++)q[i]=result[i];return 0;
}
static void d34_publish(P state,P b){
 ((void(*)(void))(b+0x203c1b0))();
 extern void harbor_diplomacy136(P,P);harbor_diplomacy136(state,b);
}
/* Returns the same -1 invalid/-2 funds/-3 stale/0 refusal/1 success ABI.
 * Rep receipts commit before military state: a failed receipt transaction
 * cannot charge a purse or publish half a treaty. */
int rep_apply_unified2934(P state,const U*q,U roll,int*fund,U mode,P b){
 if(!rep_live(state,b))return rep_apply_stock2934(state,q,roll,fund,mode);
 if(!q||!fund||roll>99||!rep_detach_legacy2934(state,b))return -1;
 U current[14];if(rep_quote2934(state,q[0],q[1],q[2],q[7],current,mode))return -1;
 for(U i=0;i<14;i++)if(current[i]!=q[i])return -3;
 if(*fund<0||(U)*fund<q[7])return -2;
 const Receipt92*response=rep_get(rep_store(b),d34_key(q[0],q[1],10+q[2]));
 if(response&&response->lo==q[3]+1&&response->hi==1)return -3;
 if(roll>=q[8]){
  RepWrite consumed={d34_key(q[0],q[1],10+q[2]),q[3]+1,1};
  if(!rep_commit(rep_store(b),&consumed,1))return -1;
  *fund-=(int)q[7];return 0;
 }
 Receipts92*s=rep_store(b);U a=q[0],c=q[1],round=q[3],action=q[2];P pair=bilateral(state,a,c,b);
 if(action==D34_WAR){if(!rep_change(s,a,c,round,0,1,q[4]==3))return -1;}
 else if(action==D34_ALLIANCE){if(!rep_sign(s,a,c,REP_ALLIANCE,round,1))return -1;}
 else if(action==D34_BREAK){if(!rep_change(s,a,c,round,REP_ALLIANCE,0,1))return -1;}
 else if(action==5){
  RepWrite completed={d34_key(a,c,15),round+1,1};if(!rep_commit(s,&completed,1))return -1;
 }
 else if(action==D34_PEACE){
  RepWrite truce={d34_key(a<c?a:c,a<c?c:a,3),round+8,0};if(!rep_commit(s,&truce,1))return -1;
 }
 *fund-=(int)q[7];*(U*)(pair+20)=q[11];*(U*)(pair+4)=round;
 int opinion=*(int*)pair;
 if(action==5)opinion+=15;
 if(action==D34_WAR)opinion=opinion>-100?-100:opinion;
 if(action==D34_PEACE)opinion=opinion<-40?-40:opinion;
 if(action==D34_ALLIANCE&&opinion<100)opinion=100;
 if(action==D34_BREAK)opinion-=40;
 *(int*)pair=opinion<-200?-200:opinion>200?200:opinion;
 *(U*)(pair+24)=diplomacy_dynamic_flags2934(value(pair,24));
 if(action==D34_WAR)d34_war_event124(state,a,c,mode==1241?2:1,b);
 d34_publish(state,b);return 1;
}
int rep_military_available2934(P state,U peer,U action,P b){
 return rep_live(state,b)&&d34_eligible(state,rep_player(state),peer,action,b);
}
int rep_military_quote2934(P state,U peer,U action,U*q,P b){
 if(!rep_military_available2934(state,peer,action,b))return 0;
 U fee=0; /* Explicit proposals carry their shown transfer only. */
 return rep_quote2934(state,rep_player(state),peer,action,fee,q,0)==0;
}
int rep_military_decide2934(P state,U peer,U action,U shown_round,U shown_revision,P b){
 if(!rep_live(state,b)||shown_round!=value(state,32)||rep_store(b)->live.revision!=shown_revision)return REP_UNAVAILABLE;
 U q[14],human=rep_player(state);if(!rep_military_quote2934(state,peer,action,q,b))return REP_UNAVAILABLE;
 P army=d34_army(state,human,b,0);if(!army)return REP_UNAVAILABLE;
 int purse=((int(*)(P,U))(b+0x205a0b8))(army,0),balance=purse;
 /* Same deterministic offer roll for any sender at this round. A rejected
 * request cannot be retried for a different result by opening another panel. */
 U entropy=mix(value(state,12))^mix(shown_round)^mix(human*1024+peer)^mix(action);
 int result=rep_apply_unified2934(state,q,mix(entropy)%100,&balance,0,b);
 if(result<0)return REP_UNAVAILABLE;
 ((void(*)(P,int))(b+0x1fcee0))(army,balance);
 return result?REP_SIGNED_NOW:REP_UNWILLING;
}
void rep_dynamic_turn2934(P state,U round,U previous,P b){
 if(round<=previous||!rep_live(state,b)||round!=value(state,32)||!rep_detach_legacy2934(state,b))return;
 U n=value(state,24),human=rep_player(state),slots[1024]={0};
 P world=ptr(b,0x37c3ad0),map=ptr(world,0x288);if(!valid(map))return;
 for(U i=0;i<n;i++){U id=value(state+0x24+28*i,0);if(!rep_country_id(id)||slots[id])return;slots[id]=i+1;}
 /* Every surviving independent AI gets one decision each round. Eight
 * rotating candidate evaluations cap each embassy cost without starving
 * large-era governments. The player never receives autonomous orders. */
 for(U scan=0;scan<n;scan++){
  U i=(round+scan)%n,a=value(state+0x24+28*i,0),land=0;
  if(a==human||!rep_independent_party(state,a))continue;
  P army=d34_army(state,a,b,&land);if(!army||!land)continue;
  unsigned char adjacent[256]={0};if(!frontier(army,map,land,slots,adjacent))continue;
  if(d34_allied_request(state,a,adjacent,slots,b))continue;
  U considered=0;
  for(U step=1;step<n;step++){
   U j=(i+round+step)%n,c=value(state+0x24+28*j,0);if(c==a||!rep_independent_party(state,c))continue;
   P pair=bilateral(state,a,c,b);if(!pair||!(value(pair,24)&4)||(!adjacent[j]&&value(pair,20)!=0&&value(pair,20)!=3))continue;
   if(considered++>=8)break;
   DiplomacyFacts2934 f=d34_facts(state,a,c,b);f.adjacent=adjacent[j];
   /* Interests move opinion gradually; no opinion threshold itself changes
    * military status. These observations apply equally to every neighbour. */
   if(f.grade){
    int step=f.sharedEnemy?2:0;
    if(rep_pair_bonus(rep_store(b),a,c)>0)step++;
    if(f.adjacent&&f.otherLand>3*f.ownLand&&f.opinion<80)step-=2;
    if(f.otherReputation<30)step--;
    if(step){drift(pair,step>0?120:-100,step);f.opinion=*(int*)pair+rep_pair_adjustment(state,a,c,b);}
   }
   unsigned action=diplomacy_choose2934(&f);
   const Receipt92*lastOffer=rep_get(rep_store(b),d34_key(a,c,6));
   if(lastOffer&&lastOffer->lo&&round<lastOffer->lo+8&&action!=D34_WAR&&action!=D34_PEACE&&action!=D34_BREAK)continue;
   if(action==D34_NONE){
    if(f.grade&&c==human&&rep_ai_contract(state,a,c,round,b))break;
    if(f.grade&&c!=human&&f.opinion>=20){
     U bits=0;for(U k=1;k<=3;k++)if(!rep_signed(rep_store(b),a,c,k)){bits=1u<<(k-1);break;}
     if(bits){RepBundle2934 x={c,0,0,bits,0,round,rep_store(b)->live.revision};
      U roll=mix(mix(value(state,12))^mix(round)^mix(a*1024+c)^mix(bits))%100;
      if(d34_bundle_apply(state,a,&x,roll,b)!=REP_UNAVAILABLE)break;}
    }continue;
   }
   if(c==human&&action!=D34_WAR&&action!=D34_BREAK){if(send_letter(state,army,a,c,round,action,b))break;continue;}
   U fee=0,q[14];if(rep_quote2934(state,a,c,action,fee,q,0))continue;
   int purse=((int(*)(P,U))(b+0x205a0b8))(army,0),balance=purse;
   /* Retain half the current funds for domestic/military needs. */
   if(purse<0||fee>(U)purse/2)continue;
   U entropy=mix(value(state,12))^mix(round)^mix(a*1024+c)^mix(action);
   int result=rep_apply_unified2934(state,q,mix(entropy)%100,&balance,0,b);
   if(result>=0){
    ((void(*)(P,int))(b+0x1fcee0))(army,balance);
    RepWrite embassy={d34_key(a,c,6),round+1,action+1};rep_commit(rep_store(b),&embassy,1);break;
   }
  }
 }
 /* Preserve each country's wartime peak until it has no wars. A continuing
 * save starts with its current holdings; migration invents no old losses. */
 for(U i=0;i<n;i++){U id=value(state+0x24+28*i,0),land=0;d34_army(state,id,b,&land);
  const Receipt92*old=rep_get(rep_store(b),d34_key(id,0,2));U peak=old?old->lo:0;
  if(land>peak||!d34_wars(state,id,b))peak=land;
  if(!old||old->lo!=peak){RepWrite row={d34_key(id,0,2),peak,round};rep_commit(rep_store(b),&row,1);}}
}

/* Replaces the old round routine whose opinion thresholds automatically
 * promoted/downgraded AI relations. Only explicit decisions now change grade. */
__attribute__((used)) int rep_advance2934(P state,U round,U mode){
 P b=ui_base50();
 if(!rep_live(state,b))return rep_advance_stock2934(state,round,mode);
 U old=value(state,32);if(old>=R92_MAX)return -1;
 if(round==old)return 0;if(round!=old+1)return -2;
 *(U*)(state+32)=round;
 if(rep_live(state,b)){
  rep_scope(b)->metricsValid=mode==1;ai_coalition_turn2925(state,round,old,b);rep_scope(b)->metricsValid=0;d34_publish(state,b);
 }
 return 1;
}

#include "rep_bundle2934.h"
/* Bundle evaluation is shared by player proposals and autonomous embassies.
 * All contract clauses are bilateral; OFFER/REQUEST retain the user's chosen
 * presentation but never create two competing copies of the same treaty. */
static void d34_bundle_score124(P state,U sender,const RepBundle2934*x,RepBundleQuote2934*q,P b){
 P pair=bilateral(state,sender,x->peer,b);DiplomacyFacts2934 f=d34_facts(state,sender,x->peer,b);Receipts92*s=rep_store(b);U bits=x->offerBits|x->requestBits;
 q->attitude=*(int*)pair;
 q->trust=rep_bonus(f.reputation)+rep_pair_bonus(s,sender,x->peer);
 int cost=bits&REP_BUNDLE_ALLIANCE2934?85:bits&REP_BUNDLE_MARRIAGE2934?70:bits&REP_BUNDLE_PARTNER2934?50:bits&REP_BUNDLE_PASSAGE2934?35:bits&REP_BUNDLE_TRADE2934?15:0;
 q->interests=(f.sharedEnemy?30:0)-cost;
 if(bits&REP_BUNDLE_ALLIANCE2934)q->warPressure=-(int)(f.ownWars>3?30:f.ownWars*10);
 /* Gold has diminishing diplomatic weight and never bypasses eligibility. */
 int net=(int)x->giveGold-(int)x->takeGold,scale=(int)(f.otherLand?f.otherLand:1)*5;
 q->balance=net/scale;if(q->balance>60)q->balance=60;if(q->balance< -60)q->balance=-60;
 if(bits&REP_BUNDLE_PEACE2934)q->warPressure=(int)diplomacy_acceptance2934(&f,D34_PEACE)-50-q->attitude;
 int score=50+q->attitude+q->trust+q->interests+q->balance+q->warPressure;
 q->acceptance=score<0?0:score>100?100:(U)score;q->fee=0;
}
int rep_explain124(P state,const RepBundle2934*x,RepBundleQuote2934*q,P b){
 if(!q)return 0;*q=(RepBundleQuote2934){0};
 if(!x||!rep_live(state,b)||!rep_country_id(x->peer)||!rep_independent_party(state,rep_player(state))||!rep_independent_party(state,x->peer)||!bilateral(state,rep_player(state),x->peer,b))return 0;
 d34_bundle_score124(state,rep_player(state),x,q,b);return 1;
}
static int d34_bundle_quote(P state,U sender,const RepBundle2934*x,RepBundleQuote2934*q,P b){
 if(!q)return 0;*q=(RepBundleQuote2934){0};
 if(!x||!rep_live(state,b)||x->round!=value(state,32)||x->revision!=rep_store(b)->live.revision||
    !rep_independent_party(state,sender)||!rep_independent_party(state,x->peer)||sender==x->peer)return 0;
 U bits=x->offerBits|x->requestBits;
 if((bits&~63u)||(!bits&&!x->giveGold&&!x->takeGold)||x->giveGold>1000000||x->takeGold>1000000)return 0;
 P pair=bilateral(state,sender,x->peer,b);if(!pair||value(pair,20)>3||!(value(pair,24)&4))return 0;
 U grade=value(pair,20);
 if(!grade&&!(bits&REP_BUNDLE_PEACE2934))return 0;
 if(grade&&(bits&REP_BUNDLE_PEACE2934))return 0;
 if((bits&REP_BUNDLE_ALLIANCE2934)&&grade==3)return 0;
 if((bits&REP_BUNDLE_PASSAGE2934)&&grade>=2)return 0;
 if((bits&REP_BUNDLE_ALLIANCE2934)&&(bits&REP_BUNDLE_PASSAGE2934))return 0;
 Receipts92*s=rep_store(b);
 for(U k=1;k<=3;k++)if((bits&(1u<<(k-1)))&&rep_signed(s,sender,x->peer,k))return 0;
 DiplomacyFacts2934 f=d34_facts(state,sender,x->peer,b);
 if(f.reputation<15||((bits&(REP_BUNDLE_MARRIAGE2934|REP_BUNDLE_ALLIANCE2934))&&f.reputation<30))return 0;
 P own=d34_army(state,sender,b,0),peer=d34_army(state,x->peer,b,0);if(!own||!peer)return 0;
 int ownGold=((int(*)(P,U))(b+0x205a0b8))(own,0),peerGold=((int(*)(P,U))(b+0x205a0b8))(peer,0);
 U fee=0; /* Negotiation transfers the displayed gold only after consent. */
 if(ownGold<0||peerGold<0||(unsigned long)x->giveGold+fee>(U)ownGold||x->takeGold>(U)peerGold||
    (unsigned long)(U)ownGold+x->takeGold>0x7fffffffu+x->giveGold+fee||
    (unsigned long)(U)peerGold+x->giveGold>0x7fffffffu+x->takeGold)return 0;
 d34_bundle_score124(state,sender,x,q,b);q->valid=1;return 1;
}
int rep_bundle_quote2934(P state,const RepBundle2934*x,RepBundleQuote2934*q,P b){
 return d34_bundle_quote(state,rep_player(state),x,q,b);
}
static int d34_bundle_apply(P state,U sender,const RepBundle2934*x,U roll,P b){
 RepBundleQuote2934 q;if(roll>99||!d34_bundle_quote(state,sender,x,&q,b))return REP_UNAVAILABLE;
 Receipts92*s=rep_store(b);P own=d34_army(state,sender,b,0),peer=d34_army(state,x->peer,b,0);
 int ownGold=((int(*)(P,U))(b+0x205a0b8))(own,0),peerGold=((int(*)(P,U))(b+0x205a0b8))(peer,0);
 RepWrite writes[10];U n=0,bits=x->offerBits|x->requestBits;
 /* A completed response consumes the displayed revision, even refusal. */
 writes[n++]=(RepWrite){d34_key(sender,x->peer,6),x->round+1,roll<q.acceptance?bits:0};
 if(roll>=q.acceptance){if(!rep_commit(s,writes,n))return REP_UNAVAILABLE;
  ((void(*)(P,int))(b+0x1fcee0))(own,ownGold-(int)q.fee);return REP_UNWILLING;}
 RepScore a,c;if(!rep_settle(s,sender,x->round,&a)||!rep_settle(s,x->peer,x->round,&c))return REP_UNAVAILABLE;
 writes[n++]=rep_score_row(sender,a);writes[n++]=rep_score_row(x->peer,c);
 for(U k=1;k<=4;k++)if(bits&(1u<<(k-1)))writes[n++]=(RepWrite){rep_treaty(sender,x->peer,k),x->round+1,1};
 if(bits&REP_BUNDLE_PEACE2934)writes[n++]=(RepWrite){d34_key(sender<x->peer?sender:x->peer,sender<x->peer?x->peer:sender,3),x->round+8,0};
 if(!rep_commit(s,writes,n))return REP_UNAVAILABLE;
 ((void(*)(P,int))(b+0x1fcee0))(own,(int)((long)ownGold-(long)q.fee-(long)x->giveGold+(long)x->takeGold));
 ((void(*)(P,int))(b+0x1fcee0))(peer,(int)((long)peerGold+(long)x->giveGold-(long)x->takeGold));
 P pair=bilateral(state,sender,x->peer,b);U grade=value(pair,20),next=grade;
 if(bits&REP_BUNDLE_PEACE2934)next=1;
 if(bits&REP_BUNDLE_PASSAGE2934)next=2;
 if(bits&REP_BUNDLE_ALLIANCE2934)next=3;
 if(next!=grade){*(U*)(pair+20)=next;*(U*)(pair+4)=x->round;}
 int opinion=*(int*)pair+(bits&REP_BUNDLE_MARRIAGE2934?10:0)+(x->giveGold>x->takeGold?5:0);
 if((bits&REP_BUNDLE_PEACE2934)&&opinion< -40)opinion=-40;
 *(int*)pair=opinion>200?200:opinion;
 d34_publish(state,b);return REP_SIGNED_NOW;
}
int rep_bundle_decide2934(P state,const RepBundle2934*x,P b){
 if(!x)return REP_UNAVAILABLE;U sender=rep_player(state);
 U entropy=mix(value(state,12))^mix(x->round)^mix(sender*1024+x->peer)^mix(x->offerBits|x->requestBits);
 return d34_bundle_apply(state,sender,x,mix(entropy)%100,b);
}
static int d34_aid_apply(P state,U sender,U peer,U amount,U round,U revision,P b){
 if(!rep_live(state,b)||round!=value(state,32)||rep_store(b)->live.revision!=revision||
    !amount||amount>1000000||sender==peer||!rep_independent_party(state,sender)||!rep_independent_party(state,peer))return REP_UNAVAILABLE;
 P pair=bilateral(state,sender,peer,b);if(!pair||!value(pair,20))return REP_UNAVAILABLE;
 P own=d34_army(state,sender,b,0),other=d34_army(state,peer,b,0);if(!own||!other)return REP_UNAVAILABLE;
 int a=((int(*)(P,U))(b+0x205a0b8))(own,0),c=((int(*)(P,U))(b+0x205a0b8))(other,0);
 if(a<0||c<0||(U)a<amount||(U)c>0x7fffffffu-amount)return REP_UNAVAILABLE;
 RepWrite receipt={d34_key(sender,peer,8),round+1,amount};if(!rep_commit(rep_store(b),&receipt,1))return REP_UNAVAILABLE;
 ((void(*)(P,int))(b+0x1fcee0))(own,a-(int)amount);((void(*)(P,int))(b+0x1fcee0))(other,c+(int)amount);
 unsigned bonus=amount*8/100;if(bonus>40)bonus=40;int opinion=*(int*)pair+(int)bonus;
 *(int*)pair=opinion>200?200:opinion;d34_publish(state,b);return REP_SIGNED_NOW;
}
int rep_aid_decide2934(P state,U peer,U amount,U round,U revision,P b){
 return d34_aid_apply(state,rep_player(state),peer,amount,round,revision,b);
}

#include "diplomacy_history2934.h"
static U d34_era_mode(U era){
 for(U i=0;i<sizeof(diplomacy_eras2934)/sizeof(*diplomacy_eras2934);i++)
  if(diplomacy_eras2934[i].era==era)return diplomacy_eras2934[i].mode;
 return 0;
}
/* Invoked ONLY at the already bound new-world initializer. The successful
 * compact-scenario origin witness comes from campaign_load63, after decoding
 * and birth binding. A receipt is the one-use seed nonce for this World. */
int rep_seed_history2934(P world,P state,P b){
 /* These known eras use the existing native fallback. Missing authored
  * historical rows must never reject their otherwise legitimate load. */
 if(valid(world)&&value(world,0x1f4)==2&&d34_era_mode(value(world,0x1f8))==2)return 1;
 if(!valid(world)||value(world,0x1f4)!=2||state!=b+0x39ffa50||
    value(state,0)!=0x31445045u||value(state,8)!=1||value(state,12)!=value(world,0x1f8))return 0;
 if(*(unsigned char*)(clean(world)+0x254))return 1; /* Online World keeps its original rules. */
 Receipts92*s=rep_store(b);U era=value(state,12),round=value(state,32),n=value(state,24);
 if(s->loading||s->activeToken)return 0;
 if(s->reserved!=R92_ORIGIN_SCENARIO||round>1||s->live.nextEvent||rep_get(s,d34_key(0,0,7)))return 1;
 U mode=d34_era_mode(era);
 if(!mode||!n||n>256)return 0;
 U ids[1024]={0};for(U i=0;i<n;i++){U id=value(state+0x24+28*i,0);if(!rep_country_id(id)||ids[id])return 0;ids[id]=i+1;}
 /* Validate before committing the nonce. All subsequent writes are bounded
 * in-memory table writes; an archived or partially loaded World never enters. */
 for(U i=0;i<n*(n-1)/2;i++)if(value(state+0x1c24+32*i,28)!=1)return 0;
 RepWrite marker={d34_key(0,0,7),era,2934};if(!rep_commit(s,&marker,1))return 0;
 for(U i=0;i<n*(n-1)/2;i++){P pair=state+0x1c24+32*i;
  *(int*)pair=0;*(U*)(pair+4)=round;*(U*)(pair+20)=1;*(U*)(pair+24)=diplomacy_dynamic_flags2934(value(pair,24));}
 for(U i=0;i<DIPLOMACY_HISTORY2934_COUNT;i++){
  const DiplomacyHistory2934*r=diplomacy_history2934+i;
  if(r->era!=era||!ids[r->a]||!ids[r->b])continue;
  P pair=d34_index_pair(state,ids[r->a]-1,ids[r->b]-1);if(!pair)continue;
  *(int*)pair=r->opinion;*(U*)(pair+20)=r->grade;
 }
 for(U i=0;i<DIPLOMACY_GROUP_RESET2934_COUNT;i++){
  const DiplomacyGroupReset2934*r=diplomacy_group_reset2934+i;
  if(r->era==era&&ids[r->country])*(U*)(state+0x24+28*(ids[r->country]-1)+4)=r->country;
 }
 for(U i=0;i<DIPLOMACY_SUBJECTS2934_COUNT;i++){
  const DiplomacySubject2934*r=diplomacy_subjects2934+i;
  if(r->era!=era||!ids[r->subject]||!ids[r->overlord])continue;
  *(U*)(state+0x24+28*(ids[r->subject]-1)+4)=r->overlord;
  P pair=d34_index_pair(state,ids[r->subject]-1,ids[r->overlord]-1);
  if(pair){*(U*)(pair+20)=3;*(int*)pair=110;}
 }
 /* Early publication may have registered the previous generic alliances.
  * Reconcile only this authenticated fresh World, without blaming an actor. */
 U receipts=s->live.count;
 for(U i=0;i<receipts;i++){
  Receipt92 r=s->live.rows[i];
  if(r.key.domain!=REP_DOMAIN||r.key.field<11||r.key.field>14||!r.lo)continue;
  P pair=bilateral(state,r.key.entity,r.key.subject,b);if(!pair)continue;
  U grade=value(pair,20);
  if(grade==0||(r.key.field==14&&grade!=3)){
   RepWrite clear={r.key,0,0};if(!rep_commit(s,&clear,1))return 0;
  }
 }
 return 2;
}

int rep_treasury2934(P state,U country,P b){
 if(!rep_live(state,b))return -1;if(!country)country=rep_player(state);
 P army=d34_army(state,country,b,0);return army?((int(*)(P,U))(b+0x205a0b8))(army,0):-1;
}

void rep_history_load_begin2934(P world,P b){(void)world;rep_scope(b)->seedWorld=0;}
int rep_history_ready2934(P world,P state,P b){
 if(valid(world)&&value(world,0x1f4)==2&&d34_era_mode(value(world,0x1f8))==2)return 1;
 if(!valid(world)||state!=b+0x39ffa50||value(state,0)!=0x31445045u||
    value(state,12)!=value(world,0x1f8))return 0;
 rep_scope(b)->seedWorld=world;
 if(rep_store(b)->loading||rep_store(b)->reserved!=R92_ORIGIN_SCENARIO)return 1;
 int seeded=rep_seed_history2934(world,state,b);if(seeded==2)rep_initial_world(state,b);return seeded!=0;
}
int rep_history_load_finish2934(P world,U mode,int success,P b){
 if(!success){rep_scope(b)->seedWorld=0;return 1;}
 if(!(mode&1)||rep_scope(b)->seedWorld!=world)return 1;
 int seeded=rep_seed_history2934(world,b+0x39ffa50,b);
 if(seeded==2)rep_initial_world(b+0x39ffa50,b);return seeded!=0;
}

int rep_war_request_valid2934(P state,U human,U ally,U enemy,P b){
 if(!rep_live(state,b)||!rep_independent_party(state,human)||!rep_independent_party(state,ally)||
    !rep_independent_party(state,enemy)||human==ally||human==enemy||ally==enemy)return 0;
 P pact=bilateral(state,human,ally,b),war=bilateral(state,ally,enemy,b),target=bilateral(state,human,enemy,b);
 if(!pact||value(pact,20)!=3||!war||value(war,20)||!target||!value(target,20)||!(value(target,24)&4))return 0;
 DiplomacyFacts2934 f=d34_facts(state,human,enemy,b);return !f.truce;
}
int rep_war_request_reply2934(P state,U ally,U enemy,U accept,P b){
 U human=rep_player(state),round=value(state,32);
 if(accept>1||!rep_war_request_valid2934(state,human,ally,enemy,b))return 0;
 if(!accept)return rep_decline(rep_store(b),human,ally,round,round+1);
 U quote[14];if(rep_quote2934(state,human,enemy,D34_WAR,0,quote,0))return 0;
 int fund=0;return rep_apply_unified2934(state,quote,0,&fund,1241,b)==1;
}
static int d34_independent_index(P state,U i){
 P row=state+0x24+28*i;return value(row,0)==value(row,4)&&value(row,20)==1&&value(row,24)<=1;
}
/* The round roster/slots have already been validated. Filter direct packed
 * rows before any repeated country lookup or full strategic evaluation. */
static int d34_request_candidate(P state,U actor,U ally,U enemy,P b){
 if(actor==ally||actor==enemy||ally==enemy)return 0;
 P war=d34_index_pair(state,ally,enemy);if(!war||value(war,28)!=1||value(war,20))return 0;
 P target=d34_index_pair(state,actor,enemy);
 if(!target||value(target,28)!=1||!value(target,20)||!(value(target,24)&4))return 0;
 P pact=d34_index_pair(state,actor,ally);
 if(!pact||value(pact,28)!=1||value(pact,20)!=3||!d34_independent_index(state,actor)||
    !d34_independent_index(state,ally)||!d34_independent_index(state,enemy))return 0;
 U a=value(state+0x24+28*actor,0),c=value(state+0x24+28*enemy,0);
 const Receipt92*truce=rep_get(rep_store(b),d34_key(a<c?a:c,a<c?c:a,3));
 return !truce||!truce->lo||value(state,32)>=truce->lo;
}
static int d34_allied_request(P state,U actor,const unsigned char*adjacent,const U*slots,P b){
 U round=value(state,32),human=rep_player(state),n=value(state,24),as=slots[actor];Receipts92*s=rep_store(b);
 if(!as)return 0;U actorSlot=as-1;
 for(U scan=0;scan<n;scan++){
  U i=(scan+round)%n;if(i==actorSlot||!d34_independent_index(state,i))continue;
  P pact=d34_index_pair(state,actorSlot,i);if(!pact||value(pact,28)!=1||value(pact,20)!=3)continue;
  U ally=value(state+0x24+28*i,0);
  const Receipt92*old=rep_get(s,d34_key(actor,ally,9));if(old&&old->lo&&round<old->lo+8)continue;
  for(U step=0;step<n;step++){
   U j=(step+round)%n;
   if(!adjacent[j]||!d34_request_candidate(state,actorSlot,i,j,b))continue;
   U enemy=value(state+0x24+28*j,0);
   DiplomacyFacts2934 f=d34_facts(state,actor,enemy,b);
   RepWrite request={d34_key(actor,ally,9),round+1,enemy};if(!rep_commit(s,&request,1))return 0;
   /* An alliance creates a request, never forced participation. A government
    * already overextended or badly outmatched can refuse and lose reputation. */
   if(f.ownPower&&f.otherPower&&f.ownWars<2&&f.ownLoss<25&&
      (unsigned long)f.ownPower*100>=(unsigned long)f.otherPower*90){
    U q[14];int fund=0;if(!rep_quote2934(state,actor,enemy,D34_WAR,0,q,0)&&rep_apply_unified2934(state,q,0,&fund,1241,b)==1)return 1;
   }
   rep_decline(s,actor,ally,round,round+1);return 1;
  }
 }
 /* A pressed AI ally can ask the human. The same packed prefilter rules
  * exclude every non-war before querying army or strategic facts. */
 U hs=human<1024?slots[human]:0;P humanPact=hs?d34_index_pair(state,actorSlot,hs-1):0;
 if(humanPact&&value(humanPact,28)==1&&value(humanPact,20)==3){
  Letter2925 previous;
  if(read_letter(b,value(state,12),human,&previous)&&round<previous.round+9)return 0;
  for(U step=0;step<n;step++){
   U j=(step+round)%n;if(!d34_request_candidate(state,hs-1,actorSlot,j,b))continue;
   U enemy=value(state+0x24+28*j,0);DiplomacyFacts2934 f=d34_facts(state,actor,enemy,b);
   if(f.ownLoss<10&&f.ownWars<2&&f.ownLand>=f.otherLand&&
      (!f.ownPower||!f.otherPower||f.ownPower>=f.otherPower))continue;
   Letter2925 request={value(state,12),human,round,actor,0,AIL_PENDING,0,enemy};return publish_letter(b,&request);
  }
 }
 return 0;
}

/* The original country-turn dispatcher performs ordinary bookkeeping before
 * entering a second independent diplomacy AI. Preserve that bookkeeping and
 * all unrelated modes, but give live conquest exactly one policy owner. */
__attribute__((used)) void rep_country_diplomacy2934(P country){
 P b=ui_base50();
 if(rep_live(b+0x39ffa50,b)){
  P manager=ptr(ptr(b,0x37c3ad0),0x290),first=ptr(manager,0x28),end=ptr(manager,0x30);
  if(valid(first)&&end>=first&&(end-first)%8==0&&end-first<=256*8)
   for(P at=first;at<end;at+=8)if(ptr(at,0)==clean(country))return;
 }
 ((void(*)(P))(b+0x204fe7c))(country);
}

int rep_unified_live2934(P b){return rep_live(b+0x39ffa50,b);}

/* Read-only UI adapters: the country table and portrait use the same live
 * reputation/attitude operands as every quote and AI decision. */
int rep_display_score2934(P state,U country,P b){
 if(!rep_live(state,b))return -1;if(!country)country=rep_player(state);
 if(!d34_country(state,country))return -1;return rep_score_at(state,country,b);
}
int rep_display_attitude2934(P state,U peer,P b){
 if(!rep_live(state,b))return -1000;U human=rep_player(state);P pair=bilateral(state,human,peer,b);
 if(!human||!pair)return -1000;return *(int*)pair+rep_pair_adjustment(state,human,peer,b);
}

/* Verified wrapper-only adapter; original current+1 validation remains in
 * its stock caller. Non-live metrics failure previously wrote only round. */
__attribute__((used)) int rep_metrics_advance2934(P state,U round,U metrics){
 P b=ui_base50();
 if(rep_live(state,b))return rep_advance2934(state,round,metrics);
 if(!metrics){if(!valid(state))return -1;*(U*)(state+32)=round;return 1;}
 return rep_advance_stock2934(state,round,1);
}

/* Verified resource adapters use the engine encrypted purse accessors.
 * Neither UI paint nor a proposal mutates resources or ownership. */
int rep_resource124(P state,U country,U resource,P b){
 if(resource>1||!rep_live(state,b))return -1;if(!country)country=rep_player(state);
 P owner=d34_army(state,country,b,0);return owner?((int(*)(P,U))(b+0x205a0b8))(owner,resource):-1;
}
int rep_aid_resources124(P state,U peer,U gold,U materials,U round,U revision,P b){
 if(!rep_live(state,b)||round!=value(state,32)||rep_store(b)->live.revision!=revision||(!gold&&!materials)||gold>1000000||materials>1000000)return REP_UNAVAILABLE;
 U human=rep_player(state);if(human==peer||!rep_independent_party(state,human)||!rep_independent_party(state,peer))return REP_UNAVAILABLE;
 P pair=bilateral(state,human,peer,b),own=d34_army(state,human,b,0),other=d34_army(state,peer,b,0);
 if(!pair||!value(pair,20)||!(value(pair,24)&4)||!own||!other)return REP_UNAVAILABLE;
 int ag=rep_resource124(state,human,0,b),am=rep_resource124(state,human,1,b),cg=rep_resource124(state,peer,0,b),cm=rep_resource124(state,peer,1,b);
 if(ag<0||am<0||cg<0||cm<0||(U)ag<gold||(U)am<materials||(U)cg>0x7fffffffu-gold||(U)cm>0x7fffffffu-materials)return REP_UNAVAILABLE;
 RepWrite rows[2]={{d34_key(human,peer,8),round+1,gold},{d34_key(human,peer,18),round+1,materials}};
 if(!rep_commit(rep_store(b),rows,2))return REP_UNAVAILABLE;
 if(gold){((void(*)(P,int))(b+0x1fcee0))(own,ag-(int)gold);((void(*)(P,int))(b+0x1fcee0))(other,cg+(int)gold);}
 if(materials){((void(*)(P,int))(b+0x1fcf40))(own,am-(int)materials);((void(*)(P,int))(b+0x1fcf40))(other,cm+(int)materials);}
 U bonus=(gold+materials)*8/100;if(bonus>40)bonus=40;int opinion=*(int*)pair+(int)bonus;*(int*)pair=opinion>200?200:opinion;d34_publish(state,b);return REP_SIGNED_NOW;
}
int rep_end_passage124(P state,U peer,U round,U revision,P b){
 if(!rep_live(state,b)||round!=value(state,32)||rep_store(b)->live.revision!=revision)return REP_UNAVAILABLE;
 U human=rep_player(state);if(!rep_independent_party(state,human)||!rep_independent_party(state,peer))return REP_UNAVAILABLE;
 P pair=bilateral(state,human,peer,b);if(!pair||value(pair,20)!=2)return REP_UNAVAILABLE;
 RepWrite receipt={d34_key(human,peer,22),round+1,1};if(!rep_commit(rep_store(b),&receipt,1))return REP_UNAVAILABLE;
 *(U*)(pair+20)=1;*(U*)(pair+4)=round;d34_publish(state,b);return REP_TORN;
}
int rep_contract_consent124(P state,U sender,U receiver,U kind,P b){
 if(kind<1||kind>3)return REP_UNAVAILABLE;RepBundle2934 x={receiver,0,0,1u<<(kind-1),0,value(state,32),rep_store(b)->live.revision};RepBundleQuote2934 q;
 if(!d34_bundle_quote(state,sender,&x,&q,b))return REP_UNAVAILABLE;return q.acceptance>=50?REP_SIGNED_NOW:REP_UNWILLING;
}
int rep_contract_offer124(P state,U peer,U kind,U round,U revision,P b){
 if(kind<1||kind>3)return REP_UNAVAILABLE;RepBundle2934 x={peer,0,0,1u<<(kind-1),0,round,revision};return rep_bundle_decide2934(state,&x,b);
}
int rep_contract_ai124(P state,U sender,U receiver,U kind,U round,P b){
 if(kind<1||kind>3||round!=value(state,32))return 0;RepBundle2934 x={receiver,0,0,1u<<(kind-1),0,round,rep_store(b)->live.revision};
 U roll=mix(mix(value(state,12))^mix(round)^mix(sender*1024+receiver)^mix(x.offerBits))%100;
 int result=d34_bundle_apply(state,sender,&x,roll,b);if(result==REP_UNAVAILABLE)return 0;
 RepWrite cooldown={rep_key(sender<receiver?sender:receiver,sender<receiver?receiver:sender,5),round+1,0};rep_commit(rep_store(b),&cooldown,1);return 1;
}

#include "diplomacy_events124.inc"
