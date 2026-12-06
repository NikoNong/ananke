/* Application-level gameplay table extension. The current game's regular file reader
 * supplies each selected edition. New rows come from project-owned Android assets.
 * The original parser and ownership rules still receive the finished table. */
#include "raven_merge108.h"
#include "raven_asset108.h"
#include <stdint.h>
typedef uintptr_t Ptr108;
extern Ptr108 ui_base50(void);
enum { ACH108, BUFF108, CAM108, MAJOR108, COVER108, EQUIP108, GENERAL108, ABILITY108,
       SKILL108, STAGE108, MAP108, DIALOG108, PORTRAIT108, MILITARY114, NOBILITY114, TABLES108 };
static const char relative108[][52]={
    "crownless/raven/AchievementSettings.rows","crownless/raven/BuffSettings.rows",
    "crownless/raven/CampaignSettings.rows","crownless/raven/CampaignMajorChapters.rows",
    "crownless/raven/CampaignChapterPresentation.rows","crownless/raven/EquipmentSettings.rows",
    "crownless/raven/GeneralSettings.rows","crownless/raven/GeneralAbilitySettings.rows",
    "crownless/raven/SkillSettings.rows","crownless/raven/StageSettings.rows",
    "crownless/raven/def_map.nodes","crownless/raven/def_dialogues.nodes",
    "crownless/raven/PortraitVisualSettings.rows",
    "crownless/raven/MilitaryRankSettings.rows","crownless/raven/NobilityRankSettings.rows"
};
static int file_table108(const char *s){
    if(!s)return -1;
    const char *file=s;
    /* Named readers may resolve json/, data/, json_e/ or the root. Ignore other
     * namespaces even when a tool happens to use an identical filename. */
    int d=0;
    for(const char *p=s;*p;p++)if(*p=='/'){file=p+1;d++;}
    if(d>1)return -1;
    if(d){
        size_t n=(size_t)(file-s-1);
        int ok=(n==4&&((s[0]=='j'&&s[1]=='s'&&s[2]=='o'&&s[3]=='n')||
                       (s[0]=='d'&&s[1]=='a'&&s[2]=='t'&&s[3]=='a')))||
               (n==6&&s[0]=='j'&&s[1]=='s'&&s[2]=='o'&&s[3]=='n'&&s[4]=='_'&&s[5]=='e');
        if(!ok)return -1;
    }
    for(unsigned i=0;i<TABLES108;i++){
        if(i==MAP108||i==DIALOG108)continue;
        const char *name=relative108[i]+sizeof("crownless/raven/")-1,*p=file;
        while(*name!='.'&&*name==*p){name++;p++;}
        if(*name=='.'&&p[0]=='.'&&p[1]=='j'&&p[2]=='s'&&p[3]=='o'&&p[4]=='n'&&!p[5])return (int)i;
    }
    return -1;
}
static Ptr108 open_asset108(Ptr108 base,const char *name){
    Ptr108 slot=*(Ptr108 *)(base+0x8f2970),manager=slot?*(Ptr108 *)slot:0;
    if(!manager)return 0;
    return ((Ptr108 (*)(Ptr108,const char *,int))(base+0x15b2a0))(manager,name,2);
}
int raven_asset_present109(Ptr108 base,const char *name){
    Ptr108 handle=open_asset108(base,name);
    if(!handle)return 0;
    ((void (*)(Ptr108))(base+0x157420))(handle);
    return 1;
}
char *raven_asset108(Ptr108 base,const char *name,size_t limit,size_t *length){
    *length=0;
    Ptr108 asset=open_asset108(base,name);
    if(!asset)return 0;
    long size=((long (*)(Ptr108))(base+0x15b5b0))(asset);
    char *plan=0;
    if(size>0&&(size_t)size<=limit)plan=((void *(*)(size_t))(base+0x161810))(size);
    if(plan){
        long done=0;
        while(done<size){
            int n=((int (*)(Ptr108,void *,size_t))(base+0x1576f0))(asset,plan+done,size-done);
            if(n<=0||n>size-done)break;
            done+=n;
        }
        if(done==size)*length=(size_t)size;
        else {((void (*)(void *))(base+0x1580f0))(plan);plan=0;}
    }
    ((void (*)(Ptr108))(base+0x157420))(asset);
    return plan;
}
/* Separate schemas are common even within one APK. Named callers select their
 * layer; unnamed gameplay loaders identify it by the complete set of identities. */
static char *fields114(Ptr108 base,const char *stock,size_t bytes,unsigned table,int layer,
                       const RavenMemory108 *mem,size_t *length){
    static const char paths[][2][62]={
        {"crownless/overhaul/json/GeneralSettings.fields","crownless/overhaul/data/GeneralSettings.fields"},
        {"crownless/overhaul/json/MilitaryRankSettings.fields","crownless/overhaul/data/MilitaryRankSettings.fields"},
        {"crownless/overhaul/json/NobilityRankSettings.fields","crownless/overhaul/data/NobilityRankSettings.fields"},
        {"crownless/overhaul/json/AchievementSettings.fields",""},
        {"crownless/overhaul/json/CampaignSettings.fields",""},
        {"crownless/overhaul/json/StageSettings.fields",""},
        {"crownless/overhaul/json/CampaignChapterPresentation.fields",""}
    };
    unsigned set;
    if(table==GENERAL108)set=0;
    else if(table==MILITARY114)set=1;
    else if(table==NOBILITY114)set=2;
    else if(table==ACH108)set=3;
    /* Tutorial presentation: guarded project-owned field plans only. */
    else if(table==CAM108)set=4;
    else if(table==STAGE108)set=5;
    else if(table==COVER108)set=6;
    else return 0;
    if(set==0&&(layer<0||layer==2)){
        int selected=-1;
        size_t size=0;
        char *markers=raven_asset108(base,"crownless/overhaul/roster-layers.json",8192,&size);
        if(markers){
            selected=raven_roster_layer117(stock,bytes,markers,size);
            mem->release(markers);
        }
        /* json_e is an independent upstream table. Use a reviewed schema only
         * when all four layer-specific identities actually occur in its data. */
        if(layer==2&&selected<0)return 0;
        layer=selected;
    }
    for(unsigned i=0;i<2;i++){
        if(!paths[set][i][0]||(layer>=0&&(unsigned)layer!=i))continue;
        size_t n=0;
        char *recipe=raven_asset108(base,paths[set][i],8*1024*1024,&n);
        if(!recipe)continue;
        char *out=0;size_t output_length=0;
        int ok=(set==0&&layer>=0)?raven_people117(stock,bytes,recipe,n,mem,&out,&output_length)
                                 :raven_fields114(stock,bytes,recipe,n,mem,&out,&output_length);
        mem->release(recipe);
        if(ok>0){*length=output_length;return out;}
        if(ok==0)break;
    }
    return 0;
}

static const char stage38894_recipe[] __attribute__((section(".rodata2913"))) =
    "crownless/overhaul/shared/Stage38894.fields";

__attribute__((section(".text2913"), noinline))
static char *stage38894_fields(Ptr108 base, const char *stock, char *reviewed,
                              size_t *bytes, const RavenMemory108 *mem) {
    size_t recipe_bytes = 0;
    char *recipe = raven_asset108(base, stage38894_recipe, 16384, &recipe_bytes);
    if (!recipe) return reviewed;
    char *updated = 0;
    size_t updated_bytes = 0;
    int changed = raven_fields114(reviewed ? reviewed : stock, *bytes, recipe, recipe_bytes,
                                  mem, &updated, &updated_bytes);
    mem->release(recipe);
    if (changed <= 0) return reviewed;
    if (reviewed) mem->release(reviewed);
    *bytes = updated_bytes;
    return updated;
}

static char *extension108(Ptr108 base,const char *stock,unsigned table,int layer){
    if(!stock||table>=TABLES108)return 0;
    RavenMemory108 mem={(void *(*)(size_t))(base+0x161810),(void (*)(void *))(base+0x1580f0)};
    size_t bytes=((size_t (*)(const char *))(base+0x15b510))(stock);
    char *reviewed=fields114(base,stock,bytes,table,layer,&mem,&bytes);
    if (table == STAGE108)
        reviewed = stage38894_fields(base, stock, reviewed, &bytes, &mem);
    if(table==MILITARY114||table==NOBILITY114)return reviewed;
    size_t size=0,result=0;
    const char *plan_path=(table==EQUIP108&&layer==0)?
        "crownless/raven/EquipmentSettingsV2.rows":relative108[table];
    char *plan=raven_asset108(base,plan_path,8*1024*1024,&size);
    if(!plan)return reviewed;
    const char *data=reviewed?reviewed:stock;
    char *out=0;
    if(table==MAP108||table==DIALOG108)raven_xml108(data,bytes,plan,size,table==DIALOG108,&mem,&out,&result);
    else raven_rows108(data,bytes,plan,size,table==COVER108?1:table==GENERAL108?2:table==SKILL108?3:0,&mem,&out,&result);
    mem.release(plan);
    if(!out)return reviewed;
    if(reviewed)mem.release(reviewed);
    return out;
}
static int parse_layer114(void *doc,char *input,int owns,unsigned table,int layer){
    Ptr108 b=ui_base50();
    char *new_input=extension108(b,input,table,layer);
    int (*parse)(void *,char *,int)=(void *)(b+0x3c2680);
    if(!new_input)return parse(doc,input,owns);
    /* The game's owning parse copies its strings and consumes a new[] buffer.
     * Its non-owning caller is still responsible for its original allocation. */
    int ok=parse(doc,new_input,1);
    if(!ok)return parse(doc,input,owns);
    if(owns)((void (*)(void *))(b+0x1580f0))(input);
    return ok;
}
int raven_json108(void *doc,char *input,int owns,unsigned table){
    /* The sole unnamed equipment call at 0x189864 reads the literal
     * json/EquipmentSettings.json at 0x6e7464 in this exact stock. */
    return parse_layer114(doc,input,owns,table,table==EQUIP108?0:-1);
}
int raven_named108(void *doc,char *input,int owns,const char *filename){
    unsigned table=(unsigned)file_table108(filename);
    int layer=-1;
    if(filename&&table<TABLES108){
        if(filename[0]=='d'&&filename[1]=='a'&&filename[2]=='t'&&filename[3]=='a'&&filename[4]=='/')layer=1;
        if(filename[0]=='j'&&filename[1]=='s'&&filename[2]=='o'&&filename[3]=='n')
            layer=filename[4]=='/'?0:filename[4]=='_'?2:-1;
    }
    return parse_layer114(doc,input,owns,table,layer);
}
int raven_cover108(void *doc,char *input,int owns,Ptr108 return_to){
    return raven_json108(doc,input,owns,return_to==ui_base50()+0x176a244?COVER108:TABLES108);
}
Ptr108 raven_xml_read108(const char *path,void *length,unsigned table){
    Ptr108 b=ui_base50();
    char *original=((char *(*)(const char *,void *))(b+0x366618))(path,length);
    if(length||!original)return (Ptr108)original;
    char *result=extension108(b,original,table,-1);
    if(!result)return (Ptr108)original;
    ((void (*)(void *))(b+0x1580f0))(original);
    return (Ptr108)result;
}
