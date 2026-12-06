/* Public progression policy; recruitment guards and sync26's two-pass gate
 * remain unchanged. No currency, ranks, equipment or inventory are written. */
#include "public_roots55.h"
extern int skill_progress59(u32,uptr,int);
static int public_identity55(uptr base){
    void *(*open)(const char *,const char *)=(void *)(base+0x1757438);
    usize (*read)(void *,usize,usize,void *)=*(void **)(base+0x8efe50);
    int (*close)(void *)=*(void **)(base+0x8f2008);
    unsigned char value[9];void *f=open("ttzl-junlue.id","rb");if(!f)return 0;
    usize n=read(value,1,9,f);close(f);
    const char expected[8]={'J','L','2','6','J','L','I','D'};
    if(n!=8)return 0;for(u32 i=0;i<8;i++)if(value[i]!=(unsigned char)expected[i])return 0;
    return 1;
}
/* Linked upgrades share an endpoint. Identical icon Types do not imply the
 * same ability: in particular a person's fixed signature has its own ID. */
static void *public_family59(void *skill){
    for(u32 i=0;i<16 && skill;i++){
        void *next=field(skill,0x68);
        if(!next || next==skill || word(next,0x20)!=word(skill,0x20)
           || word(next,0x28)<=word(skill,0x28))break;
        skill=next;
    }
    return skill;
}
static int public_skills55(void *general,const Preset *p,void *cfg,uptr base){
    if(p->base_id==10000 || !public_identity55(base))return 0;
    /* One-time migration, not a recurring reset of player-chosen skills. */
    if(skill_progress59(p->base_id,base,0))return 1;
    void **begin=field(general,0xb0),**end=field(general,0xb8),**cap=field(general,0xc0);
    if(!begin || end<begin || cap<end || end-begin>8 || !p->expanded_count || p->expanded_count>8)return 0;
    void *(*skill)(void *,u32)=(void *)(base+0x19bea4);
    void *definition=field(general,0x78);
    void **defaults=definition?field(definition,0x88):0,**defaults_end=definition?field(definition,0x90):0;
    if(!defaults || defaults_end<defaults || defaults_end-defaults>8){defaults=0;defaults_end=0;}
    void *selected[8];u32 count=p->expanded_count;
    for(u32 i=0;i<count;i++){
        u32 id=p->expanded[i];
        for(u32 k=0;k<sizeof(public_roots55)/sizeof(public_roots55[0]);k++)if(public_roots55[k][0]==id){id=public_roots55[k][1];break;}
        void *candidate=skill(cfg,id);if(!candidate || word(candidate,0)!=id)return 0;
        void *family=public_family59(candidate);
        // Use this general's public recruitment starting level. Never derive
        // free upgrades from the player's current rank or saved experience.
        if(defaults)for(void **v=defaults;v<defaults_end;v++)if(*v && public_family59(*v)==family){candidate=*v;break;}
        for(void **v=begin;v<end;v++)if(*v && public_family59(*v)==family){candidate=*v;break;}
        selected[i]=candidate;
    }
    /* Imported saves may contain paid custom choices outside the preset.
     * Replace unowned suggested additions before sacrificing any such choice. */
    for(void **v=begin;v<end;v++)if(*v){
        void *family=public_family59(*v);int present=0;
        for(u32 i=0;i<count;i++)if(public_family59(selected[i])==family)present=1;
        if(present)continue;
        int replace=-1;
        for(u32 i=0;i<count;i++){
            u32 sid=word(selected[i],0);if(sid>=700000u)continue;
            int owned=0;for(void **x=begin;x<end;x++)if(*x&&public_family59(*x)==public_family59(selected[i]))owned=1;
            if(!owned)replace=(int)i;
        }
        if(replace>=0)selected[replace]=*v;
        else if(count<8)selected[count++]=*v;
        else return 0; /* No safe room: keep the complete old kit untouched. */
    }
    int changed=(u32)(end-begin)!=count;
    if(!changed)for(u32 i=0;i<count;i++)if(begin[i]!=selected[i]){changed=1;break;}
    if(!changed){skill_progress59(p->base_id,base,1);return 1;}
    void **target=begin;
    if((uptr)(cap-begin)<count){void *(*allocate)(usize)=(void *)(base+0x158ee0);target=allocate(count*8);if(!target)return 0;}
    for(u32 i=0;i<count;i++)target[i]=selected[i];
    if(target!=begin){
        void (*release)(void *)=(void *)(base+0x159f50);
        *(void ***)((uptr)general+0xb0)=target;*(void ***)((uptr)general+0xc0)=target+count;release(begin);
    }
    *(void ***)((uptr)general+0xb8)=target+count;
    skill_progress59(p->base_id,base,1);
    return 1;
}
