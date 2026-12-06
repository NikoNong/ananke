/* Persist actual position changes, including a return to the same tile.
 * Counters belong to the existing unit UID, never its address/template.
 * Per-country stamps retain both sides of a transfer instead of overwriting
 * an earlier owner's same-turn history. Loading never manufactures events. */
#include "history92.h"
#include "active92.h"
#include "harbor_events136.h"
#include "raven_story137.h"
#include "raven_routes139.h"
#include "raven_extract140.h"
#include "raven_flow141.h"
#include "undo178.h"
static R92P clean92(R92P p){return p&0x00fffffffffffffful;}
static R92P ptr92(R92P p,R92U o){return clean92(*(R92P *)(p+o));}
static Receipts92 *store92(R92P b){return (void *)(b+JL_RECEIPTS92);}
static R92U *fault92(R92P b){return (void *)(b+JL_HISTORY92);}
static const Receipt92 *row92(const ReceiptBank92 *bank,R92U unit,R92U owner,R92U field){
 return receipts_lookup92(bank,(ReceiptKey92){H92_DOMAIN,unit,owner,field});
}
static R92U unit92(R92P a,R92P b){
 /* Area backlinks are deliberately not required here: the original placement
  * code has already published the destination backlink before Army.area. */
 Identity92 id;const ReceiptBank92 *bank=&store92(b)->live;
 if(a<65536||(a&7)||!identity_get92(a,&id,b))return 0;
 const Receipt92 *run=receipts_lookup92(bank,(ReceiptKey92){E92_DOMAIN,0,0,1});
 const Receipt92 *unit=receipts_lookup92(bank,(ReceiptKey92){E92_UNIT_DOMAIN,id.entity,0,2});
 if(!run||run->lo!=id.runLo||run->hi!=id.runHi||!unit||unit->lo!=id.origin||unit->hi!=id.flags)return 0;
 return id.entity;
}
static int put92(Receipts92 *s,R92U unit,R92U owner,R92U field,R92U lo,R92U hi){
 return receipts_command92(s,H92_DOMAIN,162,field)==1&&receipts_command92(s,unit,163,owner)==1&&
        receipts_command92(s,lo,166,hi)==1;
}
extern void hud_unit_observed176(R92P,R92P,unsigned,R92P);
void history_clear92(R92P b){*fault92(b)=0;hud_unit_observed176(0,0,0,b);}
int history_ready92(R92P b){return !*fault92(b)&&!store92(b)->loading;}
void history_fault92(R92P b){*fault92(b)=1;}
int history_valid_bank92(const ReceiptBank92 *bank){
 if(!bank||bank->count>R92_CAPACITY)return 0;
 for(R92U i=0;i<bank->count;i++){
  const Receipt92 *r=bank->rows+i;if(r->key.domain!=H92_DOMAIN)continue;
  if(!r->key.entity||!receipts_lookup92(bank,(ReceiptKey92){E92_UNIT_DOMAIN,r->key.entity,0,2}))return 0;
  if(!r->key.subject){
   const Receipt92 *life=row92(bank,r->key.entity,0,3);
   if((r->key.field!=1&&r->key.field!=3)||r->lo>=R92_MAX||r->hi>=R92_MAX)return 0;
   if(r->key.field==1&&!r->lo&&!r->hi&&(!life||(!life->lo&&!life->hi)))return 0;
   if(r->key.field==3&&((!r->lo&&!r->hi)||!row92(bank,r->key.entity,0,1)))return 0;
  }else{
   const Receipt92 *epochs=row92(bank,r->key.entity,0,1);
   const Receipt92 *life=row92(bank,r->key.entity,0,3);
   if(r->key.subject>1048576||r->key.field!=2||!epochs||r->hi<1||r->hi>15||
      ((r->hi&1)&&!epochs->lo)||((r->hi&2)&&!epochs->hi)||
      ((r->hi&4)&&(!life||!life->lo))||((r->hi&8)&&(!life||!life->hi))||
      r->lo>turns_value92(bank,r->key.subject,181))return 0;
  }
 }
 return 1;
}
int history_save_allowed92(R92P b){return history_ready92(b)&&history_valid_bank92(&store92(b)->live);}
static int record92(R92P a,R92U kind,R92P b){
 Receipts92 *s=store92(b);if(s->loading)return 0;
 R92U unit=unit92(a,b);if(!unit)return 0;
 if(*fault92(b))return 0;
 R92P c=ptr92(a,0x28);R92U owner=c&&*(R92U *)c<1048576?*(R92U *)c+1:0;
 if(s->activeToken)goto fail;
 R92U seq=turns_value92(&s->live,owner,181);
 const Receipt92 *epoch=row92(&s->live,unit,0,1),*stamp=owner?row92(&s->live,unit,owner,2):0,*life=row92(&s->live,unit,0,3);
 R92U moves=epoch?epoch->lo:0,attacks=epoch?epoch->hi:0;
 R92U owners=life?life->lo:0,deaths=life?life->hi:0;
 if(kind==1){if(moves>=R92_MAX-1)goto fail;moves++;}
 else if(kind==2){if(attacks>=R92_MAX-1)goto fail;attacks++;}
 else if(kind==4){if(owners>=R92_MAX-1)goto fail;owners++;}
 else if(kind==8){if(deaths>=R92_MAX-1)goto fail;deaths++;}
 else goto fail;
 R92U mask=kind|(stamp&&stamp->lo==seq?stamp->hi:0);
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token)goto fail;
 int ok=put92(s,unit,0,1,moves,attacks)&&(!owner||put92(s,unit,owner,2,seq,mask))&&
        (kind<4||put92(s,unit,0,3,owners,deaths));
 if(ok&&receipts_command92(s,token,168,0)==1)return 1;
 receipts_command92(s,token,169,0);
fail:
 /* Keep the original engine operation intact. A lost history observation
  * disables dependent commits and rejects saves instead of granting a buff
  * after reload. No incomplete event is written to the bank. */
 *fault92(b)=1;return 0;
}
__attribute__((used)) void history_move92(R92P a,R92P next,R92P b){
 hud_unit_observed176(a,next,1,b);
 a=clean92(a);next=clean92(next);
 harbor_move136(a,next,b);
 /* undo178：撤回执行中不触发剧情到达、不再记一次移动（回执由撤回回滚）。 */
 int undoing=undo_in_progress178(b);
 if(!undoing)raven_story_move137(a,next,b);
 raven_routes_move139(a,next,b);
 raven_extract_move140(a,next,b);
 raven_flow_move141(a,next,b);
 undo_move178(a,next,b);
 if(undoing||store92(b)->loading||!unit92(a,b)||ptr92(a,0xd0)==next)return;
 record92(a,1,b);
}
void history_attack92(R92P a,R92P b){undo_irreversible178(b,10);harbor_source136(a,b);record92(clean92(a),2,b);}
__attribute__((used)) void history_owner92(R92P a,R92P next,R92P b){
 hud_unit_observed176(a,next,2,b);
 a=clean92(a);next=clean92(next);
 if(a>=65536&&!(a&7)&&ptr92(a,0x28)!=next)undo_irreversible178(b,11);
 harbor_owner136(a,next,b);
 raven_routes_army_owner139(a,next,b);
 raven_extract_army_owner140(a,next,b);
 raven_flow_army_owner141(a,next,b);
 if(store92(b)->loading||!unit92(a,b)||ptr92(a,0x28)==next)return;
 record92(a,4,b);
}
__attribute__((used)) void history_health92(R92P a,int next,R92P b){
 hud_unit_observed176(a,(R92P)(long)next,3,b);
 a=clean92(a);
 if(a>=65536&&!(a&7)&&*(int *)(a+0x44)!=next)undo_irreversible178(b,12); /* 任意单位掉血/回血：攻击、战法、陷阱 */
 if(a>=65536&&!(a&7)&&!store92(b)->loading)raven_routes_health139(a,next,b);
 if(a>=65536&&!(a&7)&&!store92(b)->loading)raven_extract_health140(a,next,b);
 if(a>=65536&&!(a&7)&&!store92(b)->loading)raven_flow_health141(a,next,b);
 if(a>=65536&&!(a&7)&&!store92(b)->loading)harbor_health136(a,*(R92U *)(a+0x44),(R92U)next,b);
 if(a<65536||(a&7)||store92(b)->loading||next>0||*(int *)(a+0x44)<=0)return;
 active_building_death105(a,b);
 harbor_source136(a,b);
 if(!unit92(a,b))return;
 record92(a,8,b);
}
int history_native92(R92P a,R92U op,R92U value,R92P b){
 if(value)return 0;
 if(op==254)return !a?H92_VERSION:0;
 if(!history_ready92(b))return 0;
 a=clean92(a);R92U unit=unit92(a,b);if(!unit)return 0;
 const Receipt92 *epoch=row92(&store92(b)->live,unit,0,1);
 if(op==255)return (epoch?epoch->lo:0)+1;
 if(op==256)return (epoch?epoch->hi:0)+1;
 if(op==258)return record92(a,1,b);
 const Receipt92 *life=row92(&store92(b)->live,unit,0,3);
 if(op==259)return (life?life->lo:0)+1;
 if(op==260)return (life?life->hi:0)+1;
 if(op==261)return record92(a,4,b);
 if(op==262)return record92(a,8,b);
 if(op!=257)return 0;
 R92P c=ptr92(a,0x28);R92U owner=c&&*(R92U *)c<1048576?*(R92U *)c+1:0;
 R92U seq=turns_value92(&store92(b)->live,owner,181);
 if(!owner||!seq||turns_value92(&store92(b)->live,owner,182)!=2)return 0;
 const Receipt92 *stamp=row92(&store92(b)->live,unit,owner,2);
 return stamp&&stamp->lo==seq?2:1;
}
