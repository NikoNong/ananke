/* These two publications are emitted only after the normal World transaction
 * has committed. A staged AI proposal, a preview and a scripted change of
 * teams never visit these call sites. Keep the stock diplomatic history. */
__attribute__((used)) void rep_record_invitation(const U *event){
    P b=ui_base50();
    ((void(*)(const U*))(b+0x202c0e4))(event);
    RepPaid *p=rep_scope(b)->paid;
    if(!p||!event||event[0]!=9||event[5]||!event[6]||event[6]>0x7fffffffu||
       event[7]||!rep_country_id(event[1])||!rep_country_id(event[2])||!rep_country_id(event[8])||
       event[1]==event[2]||event[1]==event[8]||event[2]==event[8])return;
    if(++p->seen==1){p->issuer=event[1];p->recipient=event[2];p->enemy=event[8];}
}

__attribute__((used)) int rep_confirm_invitation(P kernel,U request){
    P b=ui_base50(),state=b+0x39ffa50,world=ptr(b,0x37c3ad0);
    RepScope *scope=rep_scope(b);RepPaid pending={0};RepPaid *prior=scope->paid;
    scope->paid=&pending;
    int result=((int(*)(P,U))(b+0x2025f54))(kernel,request);
    scope->paid=prior;
    if(result!=0||!request||pending.seen!=1||!rep_live(state,b)||
       ptr(b,0x37c3ad0)!=world||ptr(world,8)!=clean(kernel))return result;
    P ally=bilateral(state,pending.issuer,pending.recipient,b);
    P attacker=bilateral(state,pending.issuer,pending.enemy,b);
    P invited=bilateral(state,pending.recipient,pending.enemy,b);
    if(!ally||value(ally,20)!=3||!attacker||value(attacker,20)!=0||!invited||!value(invited,20))return result;
    Receipts92 *s=rep_store(b);U round=value(state,32);
    const Receipt92 *old=rep_get(s,rep_key(pending.recipient,pending.issuer,4));
    /* An accepted one-use stock request is never replayed by displaying or
     * reloading its history. Number the actual paid refusals in this World:
     * the engine's temporary confirmation token can restart in a new process. */
    U serial=old&&old->lo==round+1?old->hi:0;
    if(serial<R92_MAX)rep_decline(s,pending.recipient,pending.issuer,round,serial+1);
    return result;
}

__attribute__((used)) void rep_record_ai_relation(const U *event){
    P b=ui_base50(),state=b+0x39ffa50;
    ((void(*)(const U*))(b+0x202c1fc))(event);
    if(!rep_scope(b)->aiBatch||!event||event[0]!=2||event[3]||
       !event[4]||event[4]>3||event[5]||!rep_country_id(event[1])||!rep_country_id(event[2])||
       event[1]==event[2]||!rep_live(state,b))return;
    /* AI history identifies the declarer and the affected polity in that
     * order. The batch has admitted active non-player countries and already
     * published both before reaching this reporter. */
    P pair=bilateral(state,event[1],event[2],b);
    if(pair&&value(pair,20)==0)
        rep_change(rep_store(b),event[1],event[2],value(state,32),0,1,event[4]==3);
}

/* The former bulk writer applies camp-era policy. A live conquest now has
 * exactly one AI decision owner: rep_dynamic_turn2934 at the committed turn.
 * Other game modes retain their original unrelated world update. */
__attribute__((used)) P rep_update_ai_relations(P kernel,U round){
    P b=ui_base50(),state=b+0x39ffa50,world=ptr(b,0x37c3ad0);
    if(rep_live(state,b)&&value(state,32)==round&&ptr(world,8)==clean(kernel))return 0;
    return ((P(*)(P,U))(b+0x20558d0))(kernel,round);
}
