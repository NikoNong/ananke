/* Optional conquest research uses the two real current-tier branches and
 * original prerequisite, duration, completion and save machinery. Upstream
 * exempts AI from research fees; this opt-in pays the actual player prices.
 * No AI flag changes, invented technology, new save fields or random draws. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "ai_technology2922.h"
#include "opponent2922.h"
#include "entities92.h"
#include "history92.h"
#include "undo178.h"
#include "turns92.h"
typedef R92P P;typedef R92U U;
typedef struct {U total,wounded,kind[16];} Forces;
typedef struct {P row;U id,fee[3],time;int score;} Choice;
extern int tech_can_J(P,int);
extern void crownless_trace161(unsigned,unsigned,unsigned);
static P clean(P p){return p&0x00fffffffffffffful;}
static P raw(P p,U n){return p?*(P*)(clean(p)+n):0;}
static P ptr(P p,U n){return clean(raw(p,n));}
static U val(P p,U n){return p?*(U*)(clean(p)+n):0;}
static int valid(P p){p=clean(p);return p>=65536ul&&!(p&7ul);}
static U min(U a,U b){return a<b?a:b;}
static P cell(P tree,U column,U level){
 P first=ptr(tree,column*24),last=ptr(tree,column*24+8),end=ptr(tree,column*24+16);
 if(!valid(first)||last<first||end<last||(last-first)%8||last-first>0x8000||level>=(last-first)/8)return 0;
 return ptr(first,level*8);
}
static int candidate(P technology,P row,Choice*out,const U balance[3]){
 if(!valid(row))return 0;
 U id=val(row,0),time=val(row,0x60);if(!id||id>R92_MAX||!time||time>1000)return 0;
 Choice c={.row=row,.id=id,.time=time};
 for(U i=0;i<3;i++){c.fee[i]=val(row,0x6c+i*4);if(c.fee[i]>R92_MAX||balance[i]<c.fee[i])return 0;}
 if(!tech_can_J(technology,(int)id))return 0;
 *out=c;return 1;
}
static Forces forces(P country,P b,int existenceOnly){
 Forces f={0};Receipts92*s=(void*)(b+JL_RECEIPTS92);
 if(s->live.count>R92_CAPACITY)return f;
 const Receipt92 *unitRun=entities_unit_scan_run92(b);
 /* Territory lists omit expeditionary armies. Read the registered unit
  * population once per turn's research decision, never every frame. */
 for(U i=0;i<s->live.count;i++){
  const Receipt92*r=s->live.rows+i;
  if(r->key.domain!=E92_UNIT_DOMAIN||r->key.subject||r->key.field!=2||r->hi!=1)continue;
  P a=clean(entities_resolve_live_unit_row92(unitRun,r,b));if(!valid(a)||ptr(a,0x28)!=country)continue;
  P cfg=ptr(a,8);if(!valid(cfg))continue;
  U hp=val(a,0x44),cap=val(a,0x48),kind=val(cfg,0x60);
  if(!hp||hp>cap||cap>65535||kind>=16)continue;
  f.total++;
  if(existenceOnly)break;
  f.kind[kind]++;if(hp*100/cap<70)f.wounded++;
 }
 return f;
}
static int requires_reserve(const Choice *choice,const U balance[3]){
 return (choice->fee[0]&&balance[0]-choice->fee[0]<40)||
        (choice->fee[1]&&balance[1]-choice->fee[1]<15);
}
static int utility(const Choice*c,const Forces*f,const U balance[3],U preferred){
 int score=100+(c->id==preferred);U kind=val(c->row,0x58);
 if(kind==0)score+=45;
 else if(kind<16&&f->total)score+=(int)(120*f->kind[kind]/f->total);
 P first=ptr(c->row,0x38),last=ptr(c->row,0x40),end=ptr(c->row,0x48);
 if(valid(first)&&last>=first&&end>=last&&!((last-first)&7)&&last-first<=256){
  for(P at=first;at<last;at+=8){
   P buff=ptr(at,0);if(!valid(buff))continue;
   U type=val(buff,8),amount=min(val(buff,0x1c),30);
   /* These two types are the existing flat attack / defence technology
    * effects. Unknown author effects retain neutral value, not guessed rules. */
   if(type==1750)score+=(int)(amount*(f->wounded*2<=f->total?2:1));
   if(type==1751)score+=(int)(amount*(f->wounded*2>f->total?3:1));
  }
 }
 score-=(int)min(c->time,40)*2;
 for(U i=0;i<3;i++)if(c->fee[i]&&balance[i])score-=(int)((unsigned long)c->fee[i]*20/balance[i]);
 return score;
}
__attribute__((used)) int ai_technology2922_research(P technology,int originalId,P b){
 int(*research)(P,int)=(void*)(b+0x21ab44);
 if(!opponent2922_active(b))return research(technology,originalId);
 P t=clean(technology);if(!valid(t))return 0;
 P countryRaw=raw(t,0),country=clean(countryRaw);
 if(!valid(country)||!*(unsigned char*)(country+0x138))return research(technology,originalId);
 Receipts92*s=(void*)(b+JL_RECEIPTS92);
 if(s->loading||s->activeToken||!history_ready92(b)||undo_in_progress178(b))return 0;
 U level=val(t,0x4c);P tree=ptr(t,8);
 if(level>=5||val(t,0x54)||!valid(tree)||ptr(country,0x18)!=t)return 0;
 U balance[3];for(U i=0;i<3;i++){balance[i]=val(country,0x70+i*4)^0x7ead3u;if(balance[i]>R92_MAX)return 0;}
 Choice choices[2]={0};U count=0;
 for(U col=0;col<2;col++)if(candidate(technology,cell(tree,col,level),choices+count,balance))count++;
 if(!count)return 0;
 Choice *best=choices;
 if(count==1){
  /* With one affordable project, the original force composition can only
   * affect the reserve check. Most decisions require no ledger walk. */
  if(requires_reserve(best,balance)&&forces(country,b,1).total)return 0;
 }else{
  int reserve0=requires_reserve(choices,balance),reserve1=requires_reserve(choices+1,balance);
  /* If either project crosses the reserve floor, the presence of one live
   * owned force already fixes the legal choice (or rejects both). Read full
   * composition only when it can affect utility. An empty army still scores
   * both projects exactly as before, including preferred-ID/tie rules. */
  Forces f=forces(country,b,reserve0||reserve1);
  if(f.total&&(reserve0||reserve1)){
   if(reserve0&&reserve1)return 0;
   best=choices+(reserve0?1:0);
  }else{
   best=0;
   for(U i=0;i<count;i++){
    Choice*c=choices+i;
    c->score=utility(c,&f,balance,(U)originalId);
    if(!best||c->score>best->score||(c->score==best->score&&c->id<best->id))best=c;
   }
   if(!best)return 0;
  }
 }
 undo_irreversible178(b,32);
 if(!research(technology,(int)best->id))return 0;
 /* Original AI research synchronously reserves the exact native project,
  * while its three zero-cost resource writes leave balances unchanged. */
 if(best->fee[0])((void(*)(P,int))(b+0x1feef8))(countryRaw,-(int)best->fee[0]);
 if(best->fee[1])((void(*)(P,int))(b+0x1fef70))(countryRaw,-(int)best->fee[1]);
 if(best->fee[2])((void(*)(P,int))(b+0x200108))(countryRaw,-(int)best->fee[2]);
 crownless_trace161(23,4,best->id);
 return 1;
}
__attribute__((used)) int ai_technology2922_scheduled(P technology,int originalId,P b){
 P t=clean(technology);
 if(opponent2922_active(b)&&valid(t)){
  P c=ptr(t,0);
  if(valid(c)&&*(unsigned char*)(c+0x138))return 0;
 }
 return ((int(*)(P,int))(b+0x21ab44))(technology,originalId);
}
__attribute__((used)) void ai_technology2922_country_begin(P country,P b){
 P c=clean(country);
 if(!valid(c)||!*(unsigned char*)(c+0x138)||!opponent2922_active(b)||!turns_begin_settling92(c,b))return;
 P tech=raw(c,0x18);if(!valid(tech))return;
 U level=val(tech,0x4c);
 if(level>=5||val(tech,0x54))return;
 P prior=ptr(tech,0x10+8*level);
 ai_technology2922_research(tech,valid(prior)?(int)val(prior,0):0,b);
}
