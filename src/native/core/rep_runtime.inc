#include "rep_rules.inc"
static Receipts92 *rep_store(P b){return (Receipts92*)(b+JL_RECEIPTS92);}
/* Synchronous quote applications can publish the stock relation table before
   returning. The owned apply callback supplies the actor after that return. */
typedef struct { P state,quote; } RepPending;
typedef struct { U seen,issuer,recipient,enemy; } RepPaid;
typedef struct { U count,aiBatch,metricsValid; RepPending active[8]; RepPaid *paid; P restoring,seedWorld; } RepScope;
_Static_assert(64+sizeof(LetterView2925)<=0x180,"overlap with diplomacy inbox");
_Static_assert(0x180+sizeof(RepScope)<=0x1000,"diplomacy scope reservation");
static RepScope *rep_scope(P b){return (RepScope*)(b+JL_OPPONENT2922+0x180);}

static int rep_live(P state,P b){
    if(state!=b+0x39ffa50||value(state,0)!=0x31445045||value(state,8)!=1||
       !value(state,24)||value(state,24)>256)return 0;
    P w=ptr(b,0x37c3ad0);return valid(w)&&value(w,0x1f4)==2&&!*(unsigned char*)(clean(w)+0x254)&&value(w,0x1f8)==value(state,12);
}
static U rep_player(P state){
    U n=value(state,24),player=0;
    for(U i=0;i<n;i++){P row=state+0x24+28*i;U cid=value(row,0);
        if(value(row,24)!=1||value(row,20)!=1||!rep_country_id(cid))continue;
        if(player&&player!=cid)return 0;player=cid;}
    return player;
}
static int rep_score_at(P state,U cid,P b){RepScore x;
    return rep_live(state,b)&&rep_settle(rep_store(b),cid,value(state,32),&x)?(int)x.value:50;
}
int rep_opinion_delta(P state,U cid,P b){return rep_bonus(rep_score_at(state,cid,b));}
int rep_can_propose(P state,U proposer,U kind,P b){
    return !rep_refuses(rep_score_at(state,proposer,b),kind);
}
int rep_can_offer(P state,U sender,U recipient,U kind,P b){
    return recipient==rep_player(state)||rep_can_propose(state,sender,kind,b);
}
int rep_pair_adjustment(P state,U sender,U receiver,P b){
    if(!rep_live(state,b))return 0;
    return rep_opinion_delta(state,sender,b)+rep_pair_bonus(rep_store(b),sender,receiver);
}
static void rep_migrate_pairs(P state,P b);
int rep_detach_legacy2934(P state,P b);
static void rep_adopt_loaded(P state,P b){
    Receipts92*s=rep_store(b);
    if(value(b,0x37c3af0)==3&&s->reserved==R92_ORIGIN_RESTORED&&!s->loading&&
       !s->activeToken&&!rep_scope(b)->restoring&&!rep_get(s,rep_key(0,0,3)))
        rep_migrate_pairs(state,b);
}
void rep_initial_world(P state,P b){
    /* This entry is called only by the authored new-scenario initializer.
       Its World may still be waiting to become the globally selected World. */
    if(state!=b+0x39ffa50||value(state,0)!=0x31445045||value(state,8)!=1)return;
    Receipts92*s=rep_store(b);if(s->loading)return;
    if(!receipts_command92(s,R92_VERSION,160,0))return;
    rep_new_world(s,value(state,12),value(state,32));rep_migrate_pairs(state,b);
}
/* The bulk AI publisher reports the final pair state but not its actor.
   Stop crediting a treaty the instant that real alliance ceases to exist.
   Never charge either government on an un-attributable publication. */
void rep_published(P state,P b){
    if(!rep_live(state,b)||rep_scope(b)->restoring||rep_scope(b)->count||rep_scope(b)->aiBatch)return;
    rep_adopt_loaded(state,b);
    if(!rep_detach_legacy2934(state,b))return;
    Receipts92*s=rep_store(b);if(s->loading||s->activeToken||!rep_get(s,rep_key(0,0,3)))return;
    U round=value(state,32),count=s->live.count;
    for(U i=0;i<count;i++){
        const Receipt92*r=s->live.rows+i;
        if(r->key.domain!=REP_DOMAIN||r->key.field<11||r->key.field>14||!r->lo)continue;
        unsigned a=r->key.entity,c=r->key.subject,k=r->key.field-10;
        P pair=bilateral(state,a,c,b);if(!pair)continue;
        unsigned grade=value(pair,20);
        if(grade>3||grade==(unsigned)3||(grade>0&&k!=REP_ALLIANCE))continue;
        RepScore x,y;if(!rep_settle(s,a,round,&x)||!rep_settle(s,c,round,&y))continue;
        RepWrite cleared[]={rep_score_row(a,x),rep_score_row(c,y),{rep_treaty(a,c,k),0,0}};
        rep_commit(s,cleared,3);
    }
}
void rep_round_world(P state,U round,U old,P b){
    if(round<=old||!rep_live(state,b)||round!=value(state,32))return;
    Receipts92*s=rep_store(b);if(s->loading||s->activeToken)return;
    /* NewGame/LoadGame can publish in either order. Only the existing
       scenario-origin witness permits reseeding a refreshed fresh world. */
    if(s->reserved==R92_ORIGIN_SCENARIO&&!rep_get(s,rep_key(0,0,3)))
        rep_new_world(s,value(state,12),round);
    rep_migrate_pairs(state,b);
    if(!rep_detach_legacy2934(state,b))return;
    U n=value(state,24);
    for(U i=0;i<n;i++){
        U id=value(state+0x24+28*i,0);const Receipt92*p=rep_get(s,rep_key(id,0,1));
        if(!p||p->hi>=round)continue;
        RepScore x;if(rep_settle(s,id,round,&x)&&x.value+1!=p->lo){
            RepWrite row=rep_score_row(id,x);rep_commit(s,&row,1);
        }
    }
}
static const char *rep_word(P b,const char*key,const char*fallback){
    P k=ptr(ptr(b,0x37c3ad0),8);if(!valid(k))return fallback;
    const char *v=((const char*(*)(P,const char*))(b+0x1de71c))(k,key);
    if(!v||!*v)return fallback;
    U n=0;while(key[n]&&v[n]==key[n])n++;
    return v[n]==key[n]?fallback:v;
}
/* A continuing save can have allies from before reputation existed. Record
   their age from migration; an unknown signing date is never a backstab. */
static void rep_migrate_pairs(P state,P b){
    Receipts92*s=rep_store(b);if(s->loading||s->activeToken)return;
    U n=value(state,24),round=value(state,32);
    const Receipt92*last=rep_get(s,rep_key(0,0,3));if(last&&last->hi>=round)return;
    if(!n||n>256)return;
    /* The stock pair table packs (0,1),(0,2),(1,2),... . Verify the
       live first and last addresses once; never run repeated country
       lookups for every neutral pair in a 256-country era. */
    if(n>=2){U first=value(state+0x24,0),second=value(state+0x24+28,0);
        U last=value(state+0x24+28*(n-1),0),prev=value(state+0x24+28*(n-2),0);
        P start=state+0x1c24,end=start+32*(n*(n-1)/2-1);
        P (*lookup)(P,U,U)=(void*)(b+0x2030a5c);
        if(clean(lookup(state,first,second))!=start||clean(lookup(state,prev,last))!=end)return;
    }
    for(U i=0;i<n;i++){
        U a=value(state+0x24+28*i,0);if(!rep_country_id(a))return;
        for(U j=0;j<i;j++){
            P pair=state+0x1c24+32*(i*(i-1)/2+j);
            if(value(pair,28)!=1||value(pair,20)!=3)continue;
            U c=value(state+0x24+28*j,0);if(!rep_country_id(c)||a==c)continue;
            const Receipt92*previous=rep_get(s,rep_treaty(a,c,REP_ALLIANCE));
            /* Native diplomacy can establish a new alliance without a quote.
               Only a transition observed in a previously tracked World gets
               a known date; opening an old save does not invent that date. */
            if((!previous||!previous->lo)&&!rep_sign(s,a,c,REP_ALLIANCE,round,last!=0))return;
        }
    }
    RepWrite m={rep_key(0,0,3),1,round};rep_commit(s,&m,1);
}
