/* Saved per-World using the release's validated, transactional receipt bank.
   All rounds here are the world's diplomatic rounds, never wall-clock time. */
#include "receipts92.h"
#define REP_DOMAIN 127305u
#define REP_LIMIT 1024u
#define REP_TYPES 4u
enum { REP_TRADE=1, REP_PARTNER=2, REP_MARRIAGE=3, REP_ALLIANCE=4 };
typedef struct { unsigned value,at,penalty; } RepScore;
typedef struct { ReceiptKey92 k; unsigned lo,hi; } RepWrite;
static ReceiptKey92 rep_key(unsigned a,unsigned b,unsigned field){
    return (ReceiptKey92){REP_DOMAIN,a,b,field};
}
static ReceiptKey92 rep_treaty(unsigned a,unsigned b,unsigned type){
    return rep_key(a<b?a:b,a<b?b:a,10+type);
}
static const Receipt92 *rep_get(Receipts92*s,ReceiptKey92 k){
    return receipts_lookup92(&s->live,k);
}
static int rep_commit(Receipts92*s,const RepWrite*rows,unsigned n){
    if(!n)return 1;
    if(s->loading||s->activeToken)return 0;
    unsigned t=receipts_command92(s,s->live.revision,161,0);
    if(!t)return 0;
    for(unsigned i=0;i<n;i++){
        const RepWrite*r=rows+i;
        if(!receipts_command92(s,r->k.domain,162,r->k.field)||
           !receipts_command92(s,r->k.entity,163,r->k.subject)||
           !receipts_command92(s,r->lo,166,r->hi)){
            receipts_command92(s,t,169,0);return 0;
        }
    }
    return receipts_command92(s,t,168,0)==1;
}
static int rep_country_id(unsigned c){return c>0&&c<REP_LIMIT;}
static int rep_read(Receipts92*s,unsigned c,unsigned round,RepScore*out){
    if(!rep_country_id(c)||round>=R92_MAX)return 0;
    const Receipt92 *p=rep_get(s,rep_key(c,0,1)),*cool=rep_get(s,rep_key(c,0,2));
    *out=(RepScore){50,round,0};
    if(p){
        if(!p->lo||p->lo>101||p->hi>round)return 0;
        out->value=p->lo-1;out->at=p->hi;
    }
    if(cool){if(!p||cool->lo>round+1||cool->hi)return 0;out->penalty=cool->lo;}
    return 1;
}
/* The natural and treaty gains are evaluated chronologically. Both parties
   receive an anniversary and the ten rounds following a penalty yield none. */
static int rep_settle(Receipts92*s,unsigned c,unsigned round,RepScore*out){
    if(!rep_read(s,c,round,out))return 0;
    if(out->at==round||out->value==100){out->at=round;return 1;}
    unsigned phases[10]={0};unsigned active=0;
    for(unsigned i=0;i<s->live.count;i++){
        const Receipt92*r=s->live.rows+i;
        if(r->key.domain!=REP_DOMAIN||r->key.field<11||r->key.field>14||!r->lo||
           (r->key.entity!=c&&r->key.subject!=c))continue;
        unsigned sign=r->lo-1;
        /* Sign and tear settle both countries before changing the contract. */
        if(sign>out->at)return 0;
        phases[sign%10]++;active++;
    }
    unsigned first=out->at+1;
    if(out->penalty){
        unsigned penalized=out->penalty-1;
        if(round-penalized<=10){out->at=round;return 1;}
        if(first<=penalized+10)first=penalized+11;
    }
    for(unsigned t=first;t<=round&&out->value<100;t++){
        if(!active&&out->value>=50)break;
        if(out->value<50&&t%5==0)out->value++;
        unsigned gain=phases[t%10];out->value=gain>100-out->value?100:out->value+gain;
    }
    out->at=round;return 1;
}
static RepWrite rep_score_row(unsigned c,RepScore x){return (RepWrite){rep_key(c,0,1),x.value+1,x.at};}
static int rep_new_world(Receipts92*s,unsigned era,unsigned round){
    if(era!=28)return 1;
    if(rep_get(s,rep_key(273,0,1)))return 1;
    RepWrite r=rep_score_row(273,(RepScore){60,round,0});return rep_commit(s,&r,1);
}
static int rep_sign_with(Receipts92*s,unsigned a,unsigned b,unsigned kind,unsigned round,int known,const RepWrite*extra){
    if(!rep_country_id(a)||!rep_country_id(b)||a==b||!kind||kind>REP_TYPES)return 0;
    ReceiptKey92 key=rep_treaty(a,b,kind);const Receipt92*old=rep_get(s,key);
    if(old&&old->lo)return extra?rep_commit(s,extra,1):1;
    RepScore x,y;if(!rep_settle(s,a,round,&x)||!rep_settle(s,b,round,&y))return 0;
    RepWrite rows[4]={rep_score_row(a,x),rep_score_row(b,y),{key,round+1,!!known}};
    if(extra)rows[3]=*extra;
    return rep_commit(s,rows,extra?4:3);
}
static int rep_sign(Receipts92*s,unsigned a,unsigned b,unsigned kind,unsigned round,int known){
    return rep_sign_with(s,a,b,kind,round,known,0);
}
static unsigned rep_signed(Receipts92*s,unsigned a,unsigned b,unsigned kind){
    const Receipt92*r=rep_get(s,rep_treaty(a,b,kind));return r?r->lo:0;
}
static int rep_pair_bonus(Receipts92*s,unsigned a,unsigned b){
    return (rep_signed(s,a,b,REP_PARTNER)?20:0)+(rep_signed(s,a,b,REP_TRADE)?10:0);
}
static int rep_change(Receipts92*s,unsigned a,unsigned b,unsigned round,unsigned tear,int war,unsigned native_allied){
    if(!rep_country_id(a)||!rep_country_id(b)||a==b||round>=R92_MAX||(!war&&(!tear||tear>4)))return 0;
    RepWrite rows[7];unsigned n=0,count=0,heaviest=0,recent=0;
    static const unsigned char war_cost[]={0,15,25,30,35};
    for(unsigned k=1;k<=REP_TYPES;k++){
        if(!war&&k!=tear)continue;
        ReceiptKey92 key=rep_treaty(a,b,k);const Receipt92*r=rep_get(s,key);
        if(!r||!r->lo){if(r||k!=REP_ALLIANCE||!native_allied)continue;}
        else{
            if(r->lo-1>round)return 0;
            recent|=r->hi&&round-(r->lo-1)<=10;rows[n++]=(RepWrite){key,0,0};
        }
        count++;heaviest=war_cost[k];
    }
    if(!count)return 1;
    RepScore x,y;if(!rep_settle(s,a,round,&x)||!rep_settle(s,b,round,&y))return 0;
    unsigned loss=war?heaviest+5*(count-1)+15*recent:tear==REP_ALLIANCE?15:8;
    x.value=x.value>loss?x.value-loss:0;
    rows[n++]=rep_score_row(a,x);rows[n++]=rep_score_row(b,y);
    rows[n++]=(RepWrite){rep_key(a,0,2),round+1,0};return rep_commit(s,rows,n);
}
static int rep_decline(Receipts92*s,unsigned a,unsigned ally,unsigned round,unsigned request){
    if(!request||request>R92_MAX||!rep_country_id(a)||!rep_country_id(ally)||a==ally)return 0;
    ReceiptKey92 key=rep_key(a,ally,4);const Receipt92*prev=rep_get(s,key);
    if(prev&&(prev->lo>round+1||(prev->lo==round+1&&prev->hi>=request)))return 1;
    RepScore x;if(!rep_settle(s,a,round,&x))return 0;
    x.value=x.value>5?x.value-5:0;
    RepWrite rows[]={rep_score_row(a,x),{rep_key(a,0,2),round+1,0},{key,round+1,request}};
    return rep_commit(s,rows,3);
}
static int rep_bonus(unsigned score){return score<20?-20:score<40?-10:score<60?0:score<80?5:10;}
static int rep_refuses(unsigned score,unsigned kind){return score<15||(score<30&&(kind==REP_ALLIANCE||kind==REP_MARRIAGE));}
