#include "difficulty2917.h"
#include "turns92.h"
static ReceiptKey92 key2917(void){return (ReceiptKey92){DIFFICULTY2917_DOMAIN,0,0,1};}
int difficulty_valid2917(const ReceiptBank92 *bank){
 if(!bank||bank->count>R92_CAPACITY)return 0;
 R92U found=0;
 for(R92U i=0;i<bank->count;i++){
  const Receipt92 *r=bank->rows+i;
  if(r->key.domain!=DIFFICULTY2917_DOMAIN)continue;
  if(found++||r->key.entity||r->key.subject||r->key.field!=1||r->lo!=1||r->hi!=1)return 0;
  if(receipts_lookup92(bank,key2917())!=r)return 0;
 }
 return 1;
}
R92U difficulty_level2917(const ReceiptBank92 *bank){
 const Receipt92 *r=bank?receipts_lookup92(bank,key2917()):0;
 return r&&r->lo==1&&r->hi==1?1u:0u;
}
int difficulty_stage2917(Receipts92 *s,R92U token,R92U level){
 if(!s||!token||level>1||s->activeToken!=token||s->error||s->loading||
    (s->reserved!=0&&s->reserved!=R92_ORIGIN_SCENARIO)||
    s->live.nextEvent||!receipts_can_commit92(s,token)||!difficulty_valid2917(&s->live)||
    receipts_lookup92(&s->live,key2917()))return 0;
 /* A legacy loaded world is marked reserved, even without any receipt rows.
  * A started world cannot gain a difficulty setting between owner turns. */
 for(R92U i=0;i<s->live.count;i++)if(s->live.rows[i].key.domain==T92_DOMAIN)return 0;
 for(R92U i=0;i<s->stagedCount;i++)
  if(s->staged[i].key.domain==DIFFICULTY2917_DOMAIN||s->staged[i].key.domain==T92_DOMAIN)return 0;
 if(!level)return 1; /* No new record, resource change or default migration. */
 return receipts_command92(s,DIFFICULTY2917_DOMAIN,162,1)==1&&
        receipts_command92(s,0,163,0)==1&&receipts_command92(s,1,166,1)==1;
}
