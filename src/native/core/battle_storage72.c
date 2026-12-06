/* Versioned, pointer-free battle receipts appended to the complete old save.
 * An invalid/newer receipt rejects before the original world is changed. */
#include "battle72.h"
static const unsigned char magic72[8]={'J','L','B','7','2','S','A','V'};
static B72U word72(const unsigned char *p){return p[0]|(B72U)p[1]<<8|(B72U)p[2]<<16|(B72U)p[3]<<24;}
static void put72(unsigned char *p,B72U v){for(B72U i=0;i<4;i++)p[i]=(unsigned char)(v>>(8*i));}
static B72U hash72(const unsigned char *p,B72U n){B72U h=2166136261u;for(B72U i=0;i<n;i++)h=(h^p[i])*16777619u;return h;}
int battle_peel72(const unsigned char *raw,B72U size,B72U *old,BattleLedger72 *out){
 out->count=out->next_uid=out->reserved=0;out->revision=1;*old=size;
 for(B72U i=0;i<B72_CELLS;i++){out->cells[i].key=0;out->cells[i].value=0;out->cells[i].reserved=0;}
 if(!raw||size<32)return 1;
 const unsigned char *f=raw+size-32;int tagged=1;for(B72U i=0;i<8;i++)if(f[i]!=magic72[i])tagged=0;
 if(!tagged)return 1;
 B72U before=word72(f+12),bytes=word72(f+16);
 if(word72(f+8)!=1||word72(f+28)||before<136||before>size-32||bytes!=size-before-32||
    bytes<16||bytes>16+B72_CELLS*12||hash72(raw,136)!=word72(f+20)||hash72(raw+before,bytes)!=word72(f+24))return 0;
 const unsigned char *p=raw+before;B72U count=word72(p),uid=word72(p+4);
 if(count>B72_CELLS||bytes!=16+count*12||uid>2147483646u||word72(p+8)!=1||word72(p+12))return 0;
 for(B72U i=0;i<count;i++){
  const unsigned char *r=p+16+i*12;B72P key=word72(r)|((B72P)word72(r+4)<<32);B72U value=word72(r+8);
  if(!key||key>0x1000000000000ul||value>2147483647u)return 0;
  for(B72U j=0;j<i;j++)if(out->cells[j].key==key)return 0;
  out->cells[i].key=key;out->cells[i].value=(int)value;
 }
 out->count=count;out->next_uid=uid;*old=before;return 1;
}
#ifndef TTZL_HOST72
B72P battle_wrap_save72(B72P raw,B72U *size,B72U mode,B72P base){
 Battle72 *s=(void *)(base+B72_OFFSET);BattleLedger72 *l=&s->ledger;
 if(!raw||!size||!*size||(mode&1))return raw;
 if(!battle_idle72(base))goto fail;
 if(!l->count&&!l->next_uid)return raw;
 if(l->count>B72_CELLS||*size<136||*size>40u*1024*1024)goto fail;
 B72U old=*size,bytes=16+l->count*12;
 unsigned char *out=((void *(*)(B72P))(base+0x1770c00))((B72P)old+bytes+32);
 if(!out)goto fail;
 for(B72U i=0;i<old;i++)out[i]=((const unsigned char *)raw)[i];
 unsigned char *p=out+old;put72(p,l->count);put72(p+4,l->next_uid);put72(p+8,1);put72(p+12,0);
 for(B72U i=0;i<l->count;i++){
  unsigned char *r=p+16+i*12;put72(r,(B72U)l->cells[i].key);put72(r+4,(B72U)(l->cells[i].key>>32));put72(r+8,(B72U)l->cells[i].value);
 }
 unsigned char *f=p+bytes;for(B72U i=0;i<8;i++)f[i]=magic72[i];
 put72(f+8,1);put72(f+12,old);put72(f+16,bytes);put72(f+20,hash72(out,136));put72(f+24,hash72(p,bytes));put72(f+28,0);
 *size=old+bytes+32;((void (*)(B72P))(base+0x1580f0))(raw);return (B72P)out;
 fail:*size=0;((void (*)(B72P))(base+0x1580f0))(raw);return 0;
}
#endif
