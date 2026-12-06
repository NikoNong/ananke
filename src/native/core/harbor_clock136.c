/* The two upstream skip branches at 0x1774800/0x1774900 both finish their
 * original map cleanup before continuing the same country iteration. They
 * are NOT unit refreshes or bonus actions. Keep a frozen-owner harbor lock
 * from surviving the owner's next skipped/eliminated normal slot. */
#include "harbor_clock136.h"
#include "actions92.h"
#include "harbor_events136.h"
static R92P ptr136(R92P p,R92U off){return *(R92P *)(p+off)&0x00fffffffffffffful;}
int harbor_virtual_slot136(R92P world,R92P base){
 Receipts92 *s=(void *)(base+JL_RECEIPTS92);
 world&=0x00fffffffffffffful;
 if(s->loading)return 0;
 if(!world||s->activeToken){harbor_gap136(4,base);return 0;}
 R92P manager=ptr136(world,0x290);if(!manager)return 0;
 R92P country=((R92P (*)(R92P))(base+0x1b74dc))(manager);
 if(!country||(!*(unsigned char *)(country+0x18a)&&!*(unsigned char *)(country+0x139)))return 0;
 R92U number=*(R92U *)country;if(number>=1048576u)return 0;
 ReceiptKey92 key={H113_CLOCK,number+1,0,1};
 const Receipt92 *r=receipts_lookup92(&s->live,key);
 /* No observation/lock has ever been allocated for an absent clock. Do not
  * invent historical slots for an imported old battle. The live host opens
  * its first observed slot explicitly. */
 if(!r)return 1;
 R92U serial=r->lo;
 if(!serial||serial>=R92_MAX||r->hi>1){harbor_gap136(4,base);return 0;}
 R92U token=receipts_command92(s,s->live.revision,161,0);if(!token){harbor_gap136(4,base);return 0;}
 int ok=receipts_command92(s,key.domain,162,key.field)==1&&
        receipts_command92(s,key.entity,163,key.subject)==1&&
        receipts_command92(s,serial+1,166,1)==1;
 if(ok&&receipts_command92(s,token,168,0)==1)return 1;
 receipts_command92(s,token,169,0);harbor_gap136(4,base);return 0;
}
