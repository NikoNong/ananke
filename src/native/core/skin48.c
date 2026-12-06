/* Preserve 6-8 skill choices across the stock UI skin switch. The stock 24-byte
 * row remains valid; a separate reserved row carries the verified overflow.
 * Called only at the existing skin-switch completion, never from startup. */
#include "search48.h"
extern qs_u32 search_id48(void *p);
static qs_uptr ptr48(void *p,qs_uptr o){return *(qs_uptr *)((qs_uptr)p+o);}
static qs_u32 word48(void *p,qs_uptr o){return *(qs_u32 *)((qs_uptr)p+o);}
static int military48(qs_uptr base){
 void *(*open)(const char *,const char *)=(void *)(base+0x1757438);
 qs_uptr (*read)(void *,qs_uptr,qs_uptr,void *)=*(void **)(base+0x8efe50);
 int (*close)(void *)=*(void **)(base+0x8f2008);
 void *f=open("ttzl-junlue.id","rb");if(!f)return 0;
 unsigned char bytes[9];qs_uptr n=read(bytes,1,9,f);close(f);
 const unsigned char expected[8]={0x4a,0x4c,0x32,0x36,0x4a,0x4c,0x49,0x44};
 if(n!=8)return 0;for(unsigned i=0;i<8;i++)if(bytes[i]!=expected[i])return 0;return 1;
}
int skin_extend48(void *general,void *definition,qs_uptr base){
 if(!general||!definition||!military48(base))return 0;
 qs_u32 id=search_id48(general),sid=word48(definition,0);if(!id||!sid||sid>=0x1000000u)return 0;
 qs_u32 *(*lookup)(qs_u32,int)=(void *)(base+0x1b4319c);
 qs_u32 key=0x73000000u|sid,*primary=lookup(key,0),*extra=lookup(0x7d000000u|sid,0);
 if(!primary||!extra){key=0x72000000u|id;primary=lookup(key,0);extra=lookup(0x7c000000u|id,0);}
 if(!primary||!extra||primary[0]!=key||extra[0]!=(key+0x0a000000u))return 0;
 qs_u32 count=extra[5]&255u;if((extra[5]&0xffffff00u)!=0x48480000u||count<6||count>8||(primary[5]>>24)!=6)return 0;
 qs_u32 ids[8],h=0x811c9dc5u;
 for(unsigned i=0;i<5;i++){ids[i]=primary[1+i]&0xffffffu;for(unsigned j=0;j<4;j++)h=(h^((ids[i]>>(8*j))&255u))*16777619u;}
 if(h!=extra[4])return 0;
 for(unsigned i=5;i<count;i++)ids[i]=extra[1+i-5];
 void *(*game_fn)(void)=(void *)(base+0x1dcb3c);void *game=game_fn();if(!game)return 0;
 void *cfg=(void *)ptr48(game,0x168);if(!cfg)return 0;
 void *(*skill)(void *,qs_u32)=(void *)(base+0x19bea4);void *values[8];
 for(unsigned i=0;i<count;i++){if(!ids[i]||ids[i]>=0x1000000u)return 0;values[i]=skill(cfg,ids[i]);if(!values[i]||word48(values[i],0)!=ids[i])return 0;for(unsigned j=0;j<i;j++)if(word48(values[j],0x20)==word48(values[i],0x20))return 0;}
 qs_uptr begin=ptr48(general,0xb0),end=ptr48(general,0xb8),cap=ptr48(general,0xc0);
 if(!begin||end<begin||cap<end||(end-begin)%8||(end-begin)/8>8)return 0;
 void **dest=(void **)begin;
 if((cap-begin)/8<count){void *(*allocate)(qs_uptr)=(void *)(base+0x158ee0);dest=allocate(count*8);if(!dest)return 0;}
 for(unsigned i=0;i<count;i++)dest[i]=values[i];
 if((qs_uptr)dest!=begin){void (*release)(void *)=(void *)(base+0x159f50);*(void ***)((qs_uptr)general+0xb0)=dest;*(void ***)((qs_uptr)general+0xc0)=dest+count;release((void *)begin);}
 *(void ***)((qs_uptr)general+0xb8)=dest+count;return 1;
}
