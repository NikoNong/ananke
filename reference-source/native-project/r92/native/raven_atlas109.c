/* Add authored sheets at the beginning of the stock atlas-reading loop. The
 * stock loader has finished selecting HD/SD entries and setting its scale. */
#include "raven_asset108.h"
extern uintptr_t ui_base50(void);
typedef union { uintptr_t words[3]; unsigned char bytes[24]; } AtlasString109;
typedef struct {
    AtlasString109 xml,png;
    unsigned char pad,fixed,preload,rest[29];
} Sheet109;
typedef struct {Sheet109 *start,*end,*limit;} Sheets109;
_Static_assert(sizeof(Sheet109)==0x50,"11.15.4 atlas record");
static const char paths109[][2][36]={
    {"image/image_skill_hd2.xml","image/image_skill_hd2.png"},
    {"image/image_skill_hd3.xml","image/image_skill_hd3.png"},
    {"image/image_raven_rewards.xml","image/image_raven_rewards.png"},
    {"image/image_skill_hd4.xml","image/image_skill_hd4.png"}
};
static size_t len109(const char *name){size_t n=0;while(name[n])n++;return n;}
static int matches109(const AtlasString109 *current,const char *name,size_t n){
    size_t used=current->bytes[0]&1?current->words[1]:current->bytes[0]>>1;
    if(used!=n)return 0;
    const char *text=current->bytes[0]&1?(const char *)current->words[2]:(const char *)current->bytes+1;
    for(size_t i=0;i<n;i++)if(text[i]!=name[i])return 0;
    return 1;
}

void raven_register_atlases109(Sheets109 *sheets){
    uintptr_t b=ui_base50();
    if(!sheets||!sheets->start||sheets->end<sheets->start||sheets->limit<sheets->end)return;
    void (*assign)(AtlasString109 *,const char *,size_t)=(void *)(b+0x16c87c);
    for(unsigned i=0;i<sizeof(paths109)/sizeof(paths109[0]);i++){
        const char *xml=paths109[i][0],*png=paths109[i][1];
        size_t n=len109(xml);
        Sheet109 *it=sheets->start;
        while(it!=sheets->end&&!matches109(&it->xml,xml,n))it++;
        if(it!=sheets->end||!raven_asset_present109(b,xml)||!raven_asset_present109(b,png))continue;
        Sheet109 entry={0};
        assign(&entry.xml,xml,n);
        assign(&entry.png,png,len109(png));
        entry.fixed=1;
        if(sheets->end==sheets->limit){
            ((void (*)(Sheets109 *,const Sheet109 *))(b+0x3dd270))(sheets,&entry);
        }else{
            ((void (*)(Sheet109 *,const Sheet109 *))(b+0x3dd420))(sheets->end,&entry);
            sheets->end++;
        }
        if(entry.xml.bytes[0]&1)((void (*)(uintptr_t))(b+0x159f50))(entry.xml.words[2]);
        if(entry.png.bytes[0]&1)((void (*)(uintptr_t))(b+0x159f50))(entry.png.words[2]);
    }
}
