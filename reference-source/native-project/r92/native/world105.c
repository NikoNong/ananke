/* Initial city and diplomacy facts belong to this particular battle.
 * Old unmodified battle saves have no opening snapshot. Only a fresh
 * world's first normal slot can publish one. */
#include "world105.h"
#include "active92.h"
#include "history92.h"
#include "battle72.h"
#define OPEN105 92039u
#define COUNTRY105 92038u
static R92P ptr105(R92P p,R92U offset){return *(R92P *)(p+offset)&0x00fffffffffffffful;}
static Receipts92 *store105(R92P base){return (void *)(base+JL_RECEIPTS92);}
static R92U key105(R92P country){return country&&*(R92U *)country<1048576?*(R92U *)country+1:0;}
static const Receipt92 *row105(const ReceiptBank92 *bank,R92U domain,R92U id,R92U field){
 return receipts_lookup92(bank,(ReceiptKey92){domain,id,0,field});
}
typedef struct {Receipts92 *store;R92U token;} Writer105;
static int flush105(Writer105 *writer){
 if(!writer->token)return 1;
 if(receipts_command92(writer->store,writer->token,168,0)!=1)return 0;
 writer->token=0;return 1;
}
static int write105(Writer105 *w,R92U domain,R92U id,R92U field,R92U lo,R92U hi){
 Receipts92 *s=w->store;
 if(s->stagedCount==R92_STAGED&&!flush105(w))return 0;
 if(!w->token){w->token=receipts_command92(s,s->live.revision,161,0);if(!w->token)return 0;}
 return receipts_command92(s,domain,162,field)==1&&receipts_command92(s,id,163,0)==1&&receipts_command92(s,lo,166,hi)==1;
}
static int cities105(Writer105 *w,R92P c){
 R92P end=c+0x50,prior=end,node=ptr105(c,0x58),expected=*(R92P *)(c+0x60);
 if(expected>1048576)return 0;
 for(R92P count=0;count<expected;count++){
  if(!node||node==end||ptr105(node,0)!=prior)return 0;
  R92P area=ptr105(node,0x10);if(!area)return 0;
  R92P building=ptr105(area,0xe8),cfg=building?ptr105(building,8):0;
  R92U tile=*(R92U *)(area+8)+1;
  if(cfg&&*(R92U *)(cfg+4)==9&&ptr105(area,0x120)==c){
   if(!tile||tile>R92_MAX||!write105(w,OPEN105,tile,2,key105(c),0))return 0;
   if(!row105(&w->store->live,AC92_AREA,tile,1)&&!write105(w,AC92_AREA,tile,1,0,0))return 0;
  }
  prior=node;node=ptr105(node,8);
 }
 return node==end&&ptr105(end,0)==prior;
}
void world_open105(R92P world,R92P base){
 Receipts92 *s=store105(base);
 if(s->reserved||s->loading||s->activeToken||!world||row105(&s->live,OPEN105,0,1)||
    row105(&s->live,T92_DOMAIN,0,2))return;
 s->reserved=1; /* A failed opening cannot be reconstructed mid-battle. */
 R92P manager=ptr105(world,0x290);
 if(!manager)return;
 R92P first=ptr105(manager,0x28),last=ptr105(manager,0x30);
 if(!first||last<=first||(last-first)%8||last-first>8192)return;
 R92U count=(last-first)/8;Writer105 writer={s,0};
 for(R92U i=0;i<count;i++){
  R92P c=ptr105(first,i*8);if(!c)continue;
  R92U owner=key105(c);if(!owner||!write105(&writer,COUNTRY105,owner,1,i+1,0))goto failed;
  for(R92U start=0;start<count;start+=30){
   R92U size=count-start<30?count-start:30;
   R92P args[]={c,first+start*8,size};int ok=0;
   long mask=battle_lua92("EW6_CrownlessOpeningEnemies105",args,3,&ok,base);
   if(!ok||mask<1||mask>(1l<<size))goto failed;
   if(mask>1&&!write105(&writer,COUNTRY105,owner,2+start/30,(R92U)mask-1,0))goto failed;
  }
  if(!cities105(&writer,c))goto failed;
 }
 if(write105(&writer,OPEN105,0,1,1,count)&&flush105(&writer))return;
failed:
 if(writer.token)receipts_command92(s,writer.token,169,0);
}
int world_enemies105(R92U first,R92U second,R92P base){
 const ReceiptBank92 *bank=&store105(base)->live;
 if(!first||!second||first==second||!row105(bank,OPEN105,0,1))return 0;
 const Receipt92 *slot=row105(bank,COUNTRY105,second,1);if(!slot||!slot->lo)return 0;
 R92U n=slot->lo-1;const Receipt92 *mask=row105(bank,COUNTRY105,first,2+n/30);
 return mask&&((mask->lo>>(n%30))&1u);
}
int world_city105(R92P area,R92P c,int captured,R92P base){
 R92U tile=*(R92U *)(area+8)+1,owner=key105(c);
 const ReceiptBank92 *bank=&store105(base)->live;
 const Receipt92 *city=row105(bank,OPEN105,tile,2),*changed=row105(bank,OPEN105,tile,3);
 return city&&world_enemies105(owner,city->lo,base)&&(!changed||!changed->hi)&&
        (!captured||(changed&&changed->lo==owner))&&ptr105(area,0x120)==c;
}
static void change105(Receipts92 *s,R92U tile,R92U owner,R92U ruin,R92P base){
 Writer105 w={s,0};
 if(!s->activeToken&&write105(&w,OPEN105,tile,3,owner,ruin)&&flush105(&w))return;
 if(w.token)receipts_command92(s,w.token,169,0);
 history_fault92(base);
}
void world_owner105(R92P area,R92P old,R92P next,R92P base){
 Receipts92 *s=store105(base);R92U tile=*(R92U *)(area+8)+1;
 const Receipt92 *city=row105(&s->live,OPEN105,tile,2),*changed=row105(&s->live,OPEN105,tile,3);
 if(!city||!row105(&s->live,OPEN105,0,1)||(changed&&changed->hi))return;
 R92U capture=0;
 if(old&&next&&old!=next&&world_enemies105(key105(next),city->lo,base)){
  R92P args[]={old,next};int ok=0;
  if(battle_readonly105("EW6_CountryRelation61",args,2,&ok,base)==2&&ok)capture=key105(next);
 }
 if((changed?changed->lo:0)!=capture)change105(s,tile,capture,0,base);
}
void world_ruin105(R92P area,R92P base){
 Receipts92 *s=store105(base);R92U tile=*(R92U *)(area+8)+1;
 if(!row105(&s->live,OPEN105,tile,2))return;
 const Receipt92 *r=row105(&s->live,OPEN105,tile,3);
 if(!r||!r->hi)change105(s,tile,0,1,base);
}
int world_valid105(const ReceiptBank92 *bank){
 const Receipt92 *open=row105(bank,OPEN105,0,1);
 if(open&&(open->lo!=1||!open->hi||open->hi>1024))return 0;
 for(R92U i=0;i<bank->count;i++){
  const Receipt92 *r=bank->rows+i;R92U id=r->key.entity,field=r->key.field;
  if(r->key.domain==COUNTRY105){
   if(r->key.subject||!id||id>1048576||!field||r->hi)return 0;
   if(field==1){if(!r->lo||r->lo>(open?open->hi:1024))return 0;}
   else if(field>36||r->lo>0x3fffffffu||!row105(bank,COUNTRY105,id,1))return 0;
  }else if(r->key.domain==OPEN105){
   if(r->key.subject)return 0;
   if(!id){if(field!=1)return 0;continue;}
   if(field==2){if(!r->lo||r->hi||!row105(bank,COUNTRY105,r->lo,1))return 0;}
   else if(field!=3||r->hi>1||(r->hi&&r->lo)||(r->lo&&!row105(bank,COUNTRY105,r->lo,1))||!row105(bank,OPEN105,id,2))return 0;
  }
 }
 return 1;
}
