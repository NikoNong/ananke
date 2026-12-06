/* Populate the same localization dictionary that the game just loaded.
 * Stock translations have priority and every menu retains its normal lookup. */
#include "raven_asset108.h"
extern uintptr_t ui_base50(void);
extern void plate_language110(const char *,uintptr_t);
typedef unsigned char Byte109;
typedef union { uintptr_t word[3]; Byte109 byte[24]; } GameString109;

static int same109(const char *a,const char *b){
    while(*a&&*a==*b){a++;b++;}
    return *a==*b;
}
static const char *catalog109(const char *path){
    if(!path)return 0;
    if(same109(path,"stringtable_tw.ini")||same109(path,"data/stringtable_tw.ini")||
       same109(path,"language/stringtable_tw.ini"))return "crownless/raven/text-zh.bin";
    if(same109(path,"stringtable_en.ini")||same109(path,"stringtable_ja.ini")||
       same109(path,"stringtable_ko.ini")||same109(path,"stringtable_tr.ini"))return "crownless/raven/text-en.bin";
    return 0;
}
static unsigned u16_109(const Byte109 *p){return p[0]|((unsigned)p[1]<<8);}
static int ordered109(const Byte109 *old,unsigned n,const Byte109 *key,unsigned k){
    unsigned common=n<k?n:k;
    for(unsigned i=0;i<common;i++)if(old[i]!=key[i])return old[i]<key[i];
    return n<k;
}
static unsigned validated109(const Byte109 *p,size_t length){
    if(length<12)return 0;
    for(unsigned i=0;i<8;i++)if(p[i]!="CLTEXT01"[i])return 0;
    unsigned count=u16_109(p+8);
    if(!count||count>16384||u16_109(p+10))return 0;
    const Byte109 *end=p+length,*old=0;
    unsigned previous=0;
    p+=12;
    for(unsigned i=0;i<count;i++){
        if((size_t)(end-p)<4)return 0;
        unsigned k=u16_109(p),v=u16_109(p+2);
        p+=4;
        if(!k||k>255||!v||v>8192||(size_t)(end-p)<k+v)return 0;
        if(old&&!ordered109(old,previous,p,k))return 0;
        for(unsigned j=0;j<k+v;j++)if(!p[j])return 0;
        old=p;previous=k;p+=k+v;
    }
    return p==end?count:0;
}

/* Apply only reviewed values to the dictionary loaded by this particular language
 * file. A translation changed in the current upstream edition keeps its wording. */
static void titles114(uintptr_t base,void *table,const char *path){
    const char *file=0;
    if(same109(path,"stringtable_tw.ini"))file="crownless/overhaul/root/text-zh.bin";
    else if(same109(path,"data/stringtable_tw.ini"))file="crownless/overhaul/data/text-zh.bin";
    else if(same109(path,"language/stringtable_tw.ini"))file="crownless/overhaul/language/text-zh.bin";
    else if(same109(path,"stringtable_en.ini"))file="crownless/overhaul/root/text-en.bin";
    else return;
    size_t bytes=0;
    Byte109 *blob=(Byte109 *)raven_asset108(base,file,4*1024*1024,&bytes);
    if(!blob)return;
    if(bytes<12)goto finish;
    for(unsigned i=0;i<8;i++)if(blob[i]!="CLTX114A"[i])goto finish;
    unsigned count=u16_109(blob+8);
    /* Full per-grade names now include both UI key spellings. Keep the
     * 4 MiB byte bound, strict ordering and complete-file validation. */
    if(!count||count>32768||u16_109(blob+10))goto finish;
    const Byte109 *end=blob+bytes,*p=blob+12,*previous=0;
    unsigned previous_len=0;
    for(unsigned i=0;i<count;i++){
        if(end-p<6)goto finish;
        unsigned k=u16_109(p),old=u16_109(p+2),v=u16_109(p+4);
        p+=6;
        unsigned b=old==65535?0:old;
        if(!k||k>255||b>8192||v>8192||(size_t)(end-p)<k+b+v||
           (previous&&!ordered109(previous,previous_len,p,k)))goto finish;
        for(unsigned j=0;j<k+b+v;j++)if(!p[j])goto finish;
        previous=p;previous_len=k;p+=k+b+v;
    }
    if(p!=end)goto finish;
    p=blob+12;
    GameString109 key={0};
    void (*assign)(GameString109 *,const Byte109 *,size_t)=(void *)(base+0x16c87c);
    GameString109 *(*entry)(void *,const GameString109 *)=(void *)(base+0x3d5a00);
    for(unsigned i=0;i<count;i++){
        unsigned k=u16_109(p),old=u16_109(p+2),v=u16_109(p+4),b=old==65535?0:old;
        p+=6;assign(&key,p,k);
        GameString109 *value=entry(table,&key);
        size_t used=(value->byte[0]&1)?value->word[1]:value->byte[0]>>1;
        const Byte109 *current=(value->byte[0]&1)?(const Byte109 *)value->word[2]:value->byte+1;
        const Byte109 *before=p+k,*after=before+b;
        int matches=used==b;
        for(size_t j=0;matches&&j<used;j++)if(current[j]!=before[j])matches=0;
        if(matches&&(v||used))assign(value,after,v);
        p=after+v;
    }
    if(key.byte[0]&1)((void (*)(uintptr_t))(base+0x159f50))(key.word[2]);
finish:
    ((void (*)(void *))(base+0x1580f0))(blob);
}

static void load_missing_words109(uintptr_t base,void *table,const char *name){
    size_t length=0;
    Byte109 *data=(Byte109 *)raven_asset108(base,name,2*1024*1024,&length);
    if(!data)return;
    unsigned count=validated109(data,length);
    if(count){
        const Byte109 *record=data+12;
        GameString109 key={0};
        void (*assign)(GameString109 *,const Byte109 *,size_t)=(void *)(base+0x16c87c);
        GameString109 *(*entry)(void *,const GameString109 *)=(void *)(base+0x3d5a00);
        for(unsigned i=0;i<count;i++){
            unsigned k=u16_109(record),v=u16_109(record+2);
            record+=4;
            assign(&key,record,k);
            GameString109 *value=entry(table,&key);
            size_t used=(value->byte[0]&1)?value->word[1]:value->byte[0]>>1;
            if(!used)assign(value,record+k,v);
            record+=k+v;
        }
        if(key.byte[0]&1)((void (*)(uintptr_t))(base+0x159f50))(key.word[2]);
    }
    ((void (*)(void *))(base+0x1580f0))(data);
}

static const char frontier_catalogue_path_zh[] __attribute__((section(".rodata147"))) = "crownless/frontier2926/words-zh.bin";
static const char frontier_catalogue_path_en[] __attribute__((section(".rodata147"))) = "crownless/frontier2926/words-en.bin";
static const char frontier_catalogue_path_ja[] __attribute__((section(".rodata147"))) = "crownless/frontier2926/words-ja.bin";
static const char frontier_catalogue_path_ko[] __attribute__((section(".rodata147"))) = "crownless/frontier2926/words-ko.bin";
static const char frontier_catalogue_path_tr[] __attribute__((section(".rodata147"))) = "crownless/frontier2926/words-tr.bin";
static const char *frontier_catalogue2926(const char *path){
    if(same109(path,"stringtable_tw.ini")||same109(path,"data/stringtable_tw.ini")||
       same109(path,"language/stringtable_tw.ini"))return frontier_catalogue_path_zh;
    if(same109(path,"stringtable_en.ini"))return frontier_catalogue_path_en;
    if(same109(path,"stringtable_ja.ini"))return frontier_catalogue_path_ja;
    if(same109(path,"stringtable_ko.ini"))return frontier_catalogue_path_ko;
    if(same109(path,"stringtable_tr.ini"))return frontier_catalogue_path_tr;
    return 0;
}
int raven_language109(void *table,const char *path,int mode){
    uintptr_t base=ui_base50();
    int loaded=((int (*)(void *,const char *,int))(base+0x3d5374))(table,path,mode);
    const char *name=catalog109(path);
    if(!loaded||!name||!table||!((uintptr_t *)table)[3])return loaded;
    plate_language110(path,base);
    titles114(base,table,path);
    const char *regional=frontier_catalogue2926(path);
    if(regional)load_missing_words109(base,table,regional);
    load_missing_words109(base,table,name);
    return loaded;
}
