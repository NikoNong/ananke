#include "raven_asset108.h"
/* The world reader receives an ordinary, already validated stock stage. Both
 * digests in our installed index identify exact game content, including every
 * army and city. The same code never substitutes a full saved-world body. */
typedef struct {
 unsigned old_bytes,new_bytes;
 unsigned char old_sha[32],new_sha[32];
} East95Pair;
typedef struct { unsigned magic,version,count,reserved; East95Pair era[32]; } East95Index;
_Static_assert(sizeof(East95Index)==2320,"east95 route format");
static int east95_hash(C63P b,const unsigned char *p,unsigned n,const unsigned char *want){
 unsigned char got[32];
 unsigned char *(*sha)(const unsigned char*,size_t,unsigned char*)=(void*)(b+0x51d77c);
 if(!sha(p,n,got))return 0;
 for(unsigned i=0;i<32;i++)if(got[i]!=want[i])return 0;
 return 1;
}
static void east95_free(C63P b,void *data){if(data)((void(*)(void*))(b+0x1580f0))(data);}
static int east95_crop(const unsigned char *raw){
 unsigned x=word(raw+8),y=word(raw+12),width=word(raw+16),height=word(raw+20);
 return x<171&&y<100&&width&&height&&width<=171-x&&height<=100-y;
}
__attribute__((noinline,used)) static unsigned char *east95_new_stage(C63P world,const unsigned char *raw,
 unsigned size,unsigned mode,C63P b,unsigned *out_size){
 *out_size=size;
 if(!(mode&1u)||!world||!raw||size<136u||size>8u*1024u*1024u||word(raw)!=1||word(raw+4)!=5)return 0;
 C63P kernel=*(const C63P*)(world+8);
 if(!kernel)return 0;
 unsigned (*property)(C63P,const char*)=(void*)(b+0x1ddc9c);
 if(property(kernel,"BattleMode")!=2)return 0;
 unsigned era=property(kernel,"BattleIdent");
 if(!era||era>31||era==18||era==27)return 0;
 size_t bytes=0;
 East95Index *index=(void*)raven_asset108(b,"crownless/east95/stage/routes.bin",sizeof(East95Index),&bytes);
 if(!index)return 0;
 East95Pair row={0};
 if(bytes==sizeof(*index)&&index->magic==0x35395743u&&index->version==1&&index->count==29&&!index->reserved)row=index->era[era];
 east95_free(b,index);
 if(row.old_bytes!=size||row.new_bytes<136u||row.new_bytes>8u*1024u*1024u||!east95_hash(b,raw,size,row.old_sha))return 0;
 char name[sizeof("crownless/east95/stage/conquest31.btl")];
 const char prefix[]="crownless/east95/stage/conquest";
 unsigned end=sizeof(prefix)-1;
 for(unsigned i=0;i<end;i++)name[i]=prefix[i];
 if(era>=10)name[end++]=(char)('0'+era/10);
 name[end++]=(char)('0'+era%10);
 name[end++]='.';name[end++]='b';name[end++]='t';name[end++]='l';name[end]=0;
 unsigned char *expanded=(void*)raven_asset108(b,name,row.new_bytes,&bytes);
 if(!expanded)return 0;
 if(bytes!=row.new_bytes||word(expanded)!=1||word(expanded+4)!=95||!east95_crop(expanded)||
    !east95_hash(b,expanded,row.new_bytes,row.new_sha)||!raven_asset_present109(b,"world95.bin")||
    !raven_asset_present109(b,"map95.bin")||!raven_asset_present109(b,"map95_hd.bin")){
  east95_free(b,expanded);return 0;
 }
 *out_size=row.new_bytes;return expanded;
}
