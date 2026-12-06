/* A saved notice witnesses a successful original-policy war transaction.
 * No opening snapshot, scheduled date or camp flag manufactures an event. */
static void d34_war_event124(P state,U actor,U peer,U kind,P b){
 if(!rep_live(state,b)||!rep_country_id(actor)||!rep_country_id(peer)||actor==peer||kind<1||kind>2)return;
 P war=bilateral(state,actor,peer,b);if(!war||value(war,20))return;
 U human=rep_player(state);int relevant=actor==human||peer==human;
 if(!relevant&&kind==2){P pact=bilateral(state,human,actor,b),enemy=bilateral(state,human,peer,b);relevant=pact&&enemy&&value(pact,20)==3&&!value(enemy,20);}
 if(!relevant)return;
 RepWrite event={d34_key(actor,peer,23),value(state,32)+1,kind};rep_commit(rep_store(b),&event,1);
}
int rep_war_event_pending124(P state,U out[4],P b){
 if(!out||!rep_live(state,b))return 0;Receipts92*s=rep_store(b);if(s->loading||s->activeToken)return 0;
 const Receipt92*best=0;
 for(U i=0;i<s->live.count;i++){
  const Receipt92*r=s->live.rows+i;if(r->key.domain!=D34_DOMAIN||r->key.field!=23||!r->lo||r->lo-1>value(state,32)||r->hi<1||r->hi>2||!rep_country_id(r->key.entity)||!rep_country_id(r->key.subject)||r->key.entity==r->key.subject)continue;
  const Receipt92*ack=rep_get(s,d34_key(r->key.entity,r->key.subject,24));if(ack&&ack->lo==r->lo&&ack->hi==r->hi)continue;
  if(!d34_country(state,r->key.entity)||!d34_country(state,r->key.subject))continue;
  if(!best||r->lo<best->lo)best=r;
 }
 if(!best)return 0;out[0]=best->key.entity;out[1]=best->key.subject;out[2]=best->lo-1;out[3]=best->hi;return 1;
}
int rep_war_event_ack124(P state,const U event[4],P b){
 if(!event||!rep_live(state,b))return 0;const Receipt92*r=rep_get(rep_store(b),d34_key(event[0],event[1],23));
 if(!r||r->lo!=event[2]+1||r->hi!=event[3])return 0;
 const Receipt92*old=rep_get(rep_store(b),d34_key(event[0],event[1],24));if(old&&old->lo==r->lo&&old->hi==r->hi)return 1;
 RepWrite ack={d34_key(event[0],event[1],24),r->lo,r->hi};return rep_commit(rep_store(b),&ack,1);
}
