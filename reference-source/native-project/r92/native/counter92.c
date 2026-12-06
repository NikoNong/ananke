/* The paid preparation and its first eligible counter packet are distinct
 * commits. Activation reserves every result row so a full bank can consume
 * an existing opportunity. The packet result and consumption publish only
 * after Lua/C candidate validation, and share one saved receipt transaction. */
#include "counter92.h"
#include "active92.h"
#include "history92.h"
#include "world105.h"
extern unsigned active_source2927(unsigned long,unsigned long);
static R92P ptr92(R92P p,R92U o){return *(R92P *)(p+o)&0x00fffffffffffffful;}
static Receipts92 *store92(R92P b){return (void *)(b+JL_RECEIPTS92);}
static const Receipt92 *row92(const ReceiptBank92 *bank,R92U actor,R92U field){
 return receipts_lookup92(bank,(ReceiptKey92){CT92_DOMAIN,actor,7,field});
}
static int put92(Receipts92 *s,R92U actor,R92U field,R92U lo,R92U hi){
 return receipts_command92(s,CT92_DOMAIN,162,field)==1&&receipts_command92(s,actor,163,7)==1&&
        receipts_command92(s,lo,166,hi)==1;
}
static int kind92(R92P a,R92P b){R92P info=ptr92(a,8);return info?((int (*)(R92P))(b+0x6f006a4))(info):0;}
static int live92(R92P a,int allowSea){
 if(a<65536||(a&7)||*(int *)(a+0x44)<=0||!ptr92(a,0x28))return 0;
 R92P area=ptr92(a,0xd0);return area&&ptr92(area,0x128)==a&&ptr92(area,0x1d0)&&(allowSea||*(unsigned char *)(area+0x6c)!=1);
}
static int ready92(R92P a,R92U serial,R92P b){
 a&=0x00fffffffffffffful;
 if(!history_ready92(b)||!live92(a,0)||active_family92(a,b)!=7||!active_counter_place104(a,b)||entities_native92(a,214,0,b)!=1)return 0;
 R92U actor=entities_native92(a,186,0,b),unit=entities_native92(a,210,0,b);
 if(!actor||!unit)return 0;
 const ReceiptBank92 *bank=&store92(b)->live;
 const Receipt92 *owner=row92(bank,actor,1),*place=row92(bank,actor,2),*state=row92(bank,actor,3),*life=row92(bank,actor,7);
 if(!owner||!place||!state||!life||state->hi!=(serial?2u:1u)||place->lo!=unit)return 0;
 if(serial){const Receipt92 *packet=row92(bank,actor,6);if(!packet||packet->hi!=serial)return 0;}
 R92P c=ptr92(a,0x28),g=ptr92(a,0x30);
 if(!g||ptr92(g,0xd0)!=a||active_source2927(ptr92(g,0x78),b)!=place->hi||
    turns_native92(c,184,0,b)!=(int)owner->lo||turns_native92(c,181,0,b)!=(int)owner->hi||
    history_native92(a,259,0,b)!=(int)life->lo||history_native92(a,260,0,b)!=(int)life->hi)return 0;
 if(active_counter_rule104(a,0,b)){
  const Receipt92 *move=row92(bank,actor,8),*form=row92(bank,actor,9);
  R92P area=ptr92(a,0xd0);
  if(active_counter_rule104(a,8,b)&&!active_counter_anchors105(a,actor,0,b))return 0;
  if(!move||!form||move->lo!=(R92U)history_native92(a,255,0,b)||move->hi!=*(R92U *)(area+8)+1||
     form->lo!=(R92U)kind92(a,b)||(form->hi&&form->hi!=(R92U)active_area_native92(area,264,0,b)))return 0;
 }
 return 1;
}
int counter_ready92(R92P a,R92P b){return ready92(a,0,b);}
static int pair92(R92P a,R92P target,R92U serial,R92P b){
 int any=active_counter_rule104(a,6,b);
 if(a==target||!ready92(a,serial,b)||!live92(target,any)||ptr92(a,0x28)==ptr92(target,0x28))return 0;
 int kind=kind92(target,b);if(kind<1||kind>8||(!any&&kind!=1&&kind!=2&&kind!=3&&kind!=7))return 0;
 if(!(active_counter_rule104(a,2,b)&(1u<<kind)))return 0;
 if(active_counter_rule104(a,8,b)&&
    (entities_native92(target,214,0,b)!=1||!world_enemies105(*(R92U *)ptr92(a,0x28)+1,*(R92U *)ptr92(target,0x28)+1,b)))return 0;
 R92P area=ptr92(a,0xd0),other=ptr92(target,0xd0);
 if(ptr92(area,0x1d0)!=ptr92(other,0x1d0))return 0;
 if(active_counter_rule104(a,0,b))return 1; /* Original accepted counter owns range legality. */
 for(R92U i=0;i<6;i++)if(ptr92(area,0x20+8*i)==other)return 1;
 return 0;
}
int counter_arm92(R92P a,R92U token,R92U contract,R92P b){
 Receipts92 *s=store92(b);if(!token||s->activeToken!=token||!history_ready92(b)||history_native92(a,257,0,b)!=1)return 0;
 R92U actor=actions_native92(token,234,0,b),unit=actions_native92(token,235,0,b),
       owner=actions_native92(token,237,0,b),seq=actions_native92(token,238,0,b),event=actions_native92(token,239,0,b);
 R92U ownerChanges=history_native92(a,259,0,b),deaths=history_native92(a,260,0,b);
 if(!actor||!unit||!owner||!seq||!event||!ownerChanges||!deaths)return 0;
 const Receipt92 *previous=row92(&s->live,actor,1);
 if(previous&&(!active_counter_rule104(a,0,b)||previous->hi==seq))return 0;
 int ok=put92(s,actor,1,owner,seq)&&put92(s,actor,2,unit,contract)&&put92(s,actor,3,event,1)&&
        put92(s,actor,4,0,0)&&put92(s,actor,5,0,0)&&put92(s,actor,6,0,0)&&put92(s,actor,7,ownerChanges,deaths);
 if(active_counter_rule104(a,0,b)){
  R92P area=ptr92(a,0xd0);
  ok=ok&&put92(s,actor,8,history_native92(a,255,0,b),*(R92U *)(area+8)+1)&&
      put92(s,actor,9,kind92(a,b),active_counter_rule104(a,7,b)?active_area_native92(area,264,0,b):0)&&put92(s,actor,10,0,0);
  if(active_counter_rule104(a,8,b))ok=ok&&active_counter_anchors105(a,actor,1,b)&&put92(s,actor,17,0,0);
 }
 return ok;
}
int counter_bound104(R92P a,R92P target,R92U serial,R92P b){
 if(!serial||!active_counter_rule104(a,0,b)||!pair92(a,target,serial,b))return 0;
 R92U actor=entities_native92(a,186,0,b);const Receipt92 *enemy=row92(&store92(b)->live,actor,10);
 if(active_counter_rule104(a,8,b)){
  const Receipt92 *owner=row92(&store92(b)->live,actor,17);
  if(!owner||owner->lo!=*(R92U *)ptr92(target,0x28)+1||owner->hi!=(R92U)history_native92(target,259,0,b))return 0;
 }
 return enemy&&enemy->lo==(R92U)entities_native92(target,210,0,b)&&enemy->lo;
}
int counter_accept104(R92P a,R92P target,R92U serial,R92P b){
 Receipts92 *s=store92(b);
 if(s->loading||s->activeToken||!serial||!active_counter_rule104(a,0,b)||!pair92(a,target,0,b))return 0;
 R92U actor=entities_native92(a,186,0,b),enemy=entities_native92(target,210,active_counter_rule104(a,6,b),b);
 if(!enemy)return 0;
 const Receipt92 *state=row92(&s->live,actor,3);R92U prior=state->lo;
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 R92U event=receipts_command92(s,token,171,0);
 int ok=event&&put92(s,actor,3,prior,2)&&put92(s,actor,6,event,serial)&&put92(s,actor,10,enemy,0);
 if(active_counter_rule104(a,8,b))ok=ok&&put92(s,actor,17,*(R92U *)ptr92(target,0x28)+1,history_native92(target,259,0,b));
 if(ok&&receipts_command92(s,token,168,0)==1)return 1;
 receipts_command92(s,token,169,0);return 0;
}
R92U counter_prepare92(R92P a,R92P target,R92U serial,R92P b){
 Receipts92 *s=store92(b);int extra=active_counter_rule104(a,0,b);
 if(s->loading||s->activeToken||!(extra?counter_bound104(a,target,serial,b):pair92(a,target,0,b)))return 0;
 R92U actor=entities_native92(a,186,0,b);const Receipt92 *state=row92(&s->live,actor,3);
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)return 0;
 if(!put92(s,actor,3,state->lo,2)){receipts_command92(s,token,169,0);return 0;}
 return token;
}
int counter_seal92(R92P a,R92U token,R92U damage,R92U result,R92U serial,R92P b){
 Receipts92 *s=store92(b);R92U actor=entities_native92(a,186,0,b);
 if(!token||s->activeToken!=token||!actor||!serial||serial>R92_MAX||damage>2147483647u||result>2147483647u)return 0;
 R92U event=receipts_command92(s,token,171,0);
 return event&&put92(s,actor,4,result&65535u,result>>16)&&put92(s,actor,5,damage&65535u,damage>>16)&&put92(s,actor,6,event,serial);
}
int counter_commit92(R92P a,R92P target,R92U token,R92U serial,R92P b){
 Receipts92 *s=store92(b);
 int extra=active_counter_rule104(a,0,b);
 if(!token||s->activeToken!=token||!(extra?counter_bound104(a,target,serial,b):pair92(a,target,0,b))||!receipts_can_commit92(s,token))return 0;
 return receipts_command92(s,token,168,0)==1;
}
void counter_abort92(R92U token,R92P b){Receipts92 *s=store92(b);if(token&&s->activeToken==token)receipts_command92(s,token,169,0);}
int counter_valid_bank92(const ReceiptBank92 *bank){
 for(R92U i=0;i<bank->count;i++){
  const Receipt92 *r=bank->rows+i;if(r->key.domain!=CT92_DOMAIN)continue;
  if(!r->key.entity||r->key.subject!=7||r->key.field<1||r->key.field>17)return 0;
  R92U actor=r->key.entity;
  const Receipt92 *owner=row92(bank,actor,1),*place=row92(bank,actor,2),*state=row92(bank,actor,3),
     *result=row92(bank,actor,4),*damage=row92(bank,actor,5),*packet=row92(bank,actor,6),*life=row92(bank,actor,7);
  if(!owner||!place||!state||!result||!damage||!packet||!life||!owner->lo||owner->lo>1048576||!owner->hi||
     !place->lo||active_contract_family92(place->hi)!=7||state->hi<1||state->hi>2||!state->lo||!life->lo||!life->hi)return 0;
  const Receipt92 *usage=receipts_lookup92(bank,(ReceiptKey92){AC92_USAGE,actor,7,1});
  const Receipt92 *unit=receipts_lookup92(bank,(ReceiptKey92){E92_UNIT_DOMAIN,place->lo,0,2});
  const Receipt92 *turn=receipts_lookup92(bank,(ReceiptKey92){T92_DOMAIN,owner->lo,0,1});
  const Receipt92 *past=receipts_lookup92(bank,(ReceiptKey92){H92_DOMAIN,place->lo,0,3});
  if(!usage||!usage->lo||usage->hi!=state->lo||!unit||unit->hi!=1||!turn||owner->hi>turn->lo||
     state->lo<owner->hi||state->lo>turn->hi||(owner->hi==turn->lo&&state->lo!=turn->hi)||
     life->lo>(past?past->lo:0)+1||life->hi>(past?past->hi:0)+1)return 0;
  if(r->key.field>=11&&place->hi!=10226)return 0;
  if(place->hi==10226){
   int any=0;
   for(R92U j=11;j<=16;j++){
    const Receipt92 *anchor=row92(bank,actor,j);if(!anchor||!!anchor->lo!=!!anchor->hi)return 0;
    if(anchor->lo){
     const Receipt92 *epoch=receipts_lookup92(bank,(ReceiptKey92){AC92_AREA,anchor->lo,0,1});
     if(!epoch||anchor->hi>epoch->lo+1)return 0;
     any=1;
    }
   }
   const Receipt92 *foe=row92(bank,actor,17);
   if(!any||!foe||foe->lo>1048576u||(state->hi==1&&(foe->lo||foe->hi))||
      (state->hi==2&&(!foe->lo||!foe->hi)))return 0;
  }
  if(result->lo>65535||result->hi>32767||damage->lo>65535||damage->hi>32767)return 0;
  const Receipt92 *move=row92(bank,actor,8),*form=row92(bank,actor,9),*enemy=row92(bank,actor,10);
  if(move||form||enemy){
   if(!move||!form||!enemy||!move->lo||!move->hi||!form->lo||form->lo>7||enemy->hi)return 0;
   if(state->hi==1&&enemy->lo)return 0;
   if(state->hi==2&&(!enemy->lo||!receipts_lookup92(bank,(ReceiptKey92){E92_UNIT_DOMAIN,enemy->lo,0,2})))return 0;
  }
  if(state->hi==1){if(result->lo||result->hi||damage->lo||damage->hi||packet->lo||packet->hi)return 0;}
  else if(packet->lo<=state->lo||packet->lo>bank->nextEvent||!packet->hi||packet->hi>R92_MAX)return 0;
 }
 return 1;
}
