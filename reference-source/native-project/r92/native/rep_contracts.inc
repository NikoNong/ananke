/* Three independent diplomatic contracts. The stock relation remains the
   actual military status. Neither passage nor a material exchange signs one. */
enum { REP_SIGN_OFFER=1, REP_TEAR=2, REP_ACCEPT=3, REP_PASS=4 };
enum { REP_UNAVAILABLE=0, REP_SIGNED_NOW=1, REP_TORN=2, REP_PASSED=3,
       REP_LOW=4, REP_UNWILLING=5, REP_OFFERED=6 };
typedef struct { U sender,kind,round; } RepLetter;
static int rep_independent_party(P state,U cid){
    if(!rep_country_id(cid))return 0;
    U n=value(state,24),found=0;
    for(U i=0;i<n;i++){
        P row=state+0x24+28*i;
        if(value(row,0)==cid){
            if(value(row,4)!=cid||value(row,20)!=1||value(row,24)>1)return 0;
            ++found;
        }
    }
    return found==1;
}
static P rep_eligible_pair(P state,U a,U c,P b){
    if(a==c||!rep_independent_party(state,a)||!rep_independent_party(state,c))return 0;
    P pair=bilateral(state,a,c,b);
    if(!pair)return 0;
    U grade=value(pair,20),flags=value(pair,24);
    return grade>0&&grade<=3&&(flags&4)&&!(flags&8)?pair:0;
}
static int rep_listed_pair(P state,U human,U peer,P b){
    if(rep_eligible_pair(state,human,peer,b))return 1;
    if(human==peer||!rep_independent_party(state,human)||!rep_independent_party(state,peer))return 0;
    P pair=bilateral(state,human,peer,b);if(!pair||value(pair,20)>3)return 0;
    return 1;
}
int rep_contract_consent124(P,U,U,U,P);
int rep_contract_offer124(P,U,U,U,U,P);
int rep_contract_ai124(P,U,U,U,U,P);
static int rep_ai_consent(P state,P pair,U sender,U receiver,U kind,P b){
 (void)pair;return rep_contract_consent124(state,sender,receiver,kind,b);
}

static int rep_inbox(P state,U human,RepLetter*out,P b){
    Receipts92*s=rep_store(b);const Receipt92*r=rep_get(s,rep_key(human,0,6));
    U round=value(state,32);
    if(!r||!r->lo||round<r->lo-1||round-(r->lo-1)>AI_LETTER_LIFETIME2925)return 0;
    *out=(RepLetter){r->hi>>4,r->hi&15,r->lo-1};
    return out->kind>=REP_TRADE&&out->kind<=REP_MARRIAGE&&
        rep_eligible_pair(state,out->sender,human,b)&&!rep_signed(s,out->sender,human,out->kind);
}
/* Invoked from ordinary conquest AI's actual adjacent-government embassy /
   human-letter opportunities. Ordinary military offers retain their priority. */
int rep_ai_contract(P state,U sender,U receiver,U round,P b){
    if(!rep_live(state,b)||round!=value(state,32)||round>R92_MAX-9)return 0;
    U human=rep_player(state);if(!human||sender==human)return 0;
    P pair=rep_eligible_pair(state,sender,receiver,b);
    if(!pair)return 0;
    Receipts92*s=rep_store(b);
    ReceiptKey92 key=rep_key(sender<receiver?sender:receiver,sender<receiver?receiver:sender,5);
    const Receipt92*prev=rep_get(s,key);
    if(prev&&prev->lo&&(prev->lo-1>round||round-(prev->lo-1)<9))return 0;
    if(receiver==human){
        const Receipt92*old=rep_get(s,rep_key(human,0,6));
        if(old&&old->lo&&(old->lo-1>round||round-(old->lo-1)<9))return 0;
    }
    for(U kind=REP_TRADE;kind<=REP_MARRIAGE;kind++){
        if(rep_signed(s,sender,receiver,kind))continue;
        if(rep_ai_consent(state,pair,receiver,sender,kind,b)!=REP_SIGNED_NOW)continue;
        RepWrite cooldown={key,round+1,0};
        if(receiver!=human){
            if(rep_ai_consent(state,pair,sender,receiver,kind,b)!=REP_SIGNED_NOW)continue;
            return rep_contract_ai124(state,sender,receiver,kind,round,b);
        }
        RepWrite rows[]={cooldown,{rep_key(human,0,6),round+1,(sender<<4)|kind}};
        return rep_commit(s,rows,2);
    }
    return 0;
}
static U rep_neighbor(P state,U human,U current,int direction,P b){
    U n=value(state,24),first=0;
    for(U i=0;i<n;i++)if(value(state+0x24+28*i,0)==current){first=i;break;}
    for(U j=current?1:0;j<=n;j++){
        U i=direction<0?(first+n-j)%n:(first+j)%n;
        U cid=value(state+0x24+28*i,0);
        if(rep_listed_pair(state,human,cid,b))return cid;
    }
    return 0;
}
/* The form always supplies its displayed bank revision. A second tap, an old
   dialog, a superseded letter or an intervening turn cannot reverse a deal. */
int rep_terms_decide(P state,U peer,U kind,U action,U shown_round,U shown_revision,P b){
    if(!rep_live(state,b)||kind<REP_TRADE||kind>REP_MARRIAGE||shown_round!=value(state,32))return REP_UNAVAILABLE;
    Receipts92*s=rep_store(b);U human=rep_player(state);
    if(!human||s->activeToken||s->loading||s->live.revision!=shown_revision)return REP_UNAVAILABLE;
    U signed_at=rep_signed(s,human,peer,kind);
    if(action==REP_TEAR)return signed_at&&rep_listed_pair(state,human,peer,b)&&rep_change(s,human,peer,shown_round,kind,0,0)?REP_TORN:REP_UNAVAILABLE;
    P pair=rep_eligible_pair(state,human,peer,b);if(!pair)return REP_UNAVAILABLE;
    if(signed_at)return REP_UNAVAILABLE;
    RepLetter mail;int have_mail=rep_inbox(state,human,&mail,b);
    int for_this=have_mail&&mail.sender==peer&&mail.kind==kind;
    if(action==REP_ACCEPT||action==REP_PASS){
        if(!for_this)return REP_UNAVAILABLE;
        RepWrite read={rep_key(human,0,6),mail.round+1,0};
        if(action==REP_PASS)return rep_commit(s,&read,1)?REP_PASSED:REP_UNAVAILABLE;
        return rep_sign_with(s,peer,human,kind,shown_round,1,&read)?REP_SIGNED_NOW:REP_UNAVAILABLE;
    }
    if(action!=REP_SIGN_OFFER||for_this)return REP_UNAVAILABLE;
    return rep_contract_offer124(state,peer,kind,shown_round,shown_revision,b);
}
