/* Ordinary HQ gear. Preview uses live instance levels; confirmation delegates
 * the three-slot UID plan and persistence to the original game's transaction. */
#include "equipment107.h"
#include "equipment_instances2937.h"
#include "recommend_widgets106.h"
#include "native_layout72.h"
extern RP92 ui_base50(void);
extern RU92 search_id48(void *);
extern const char *crownless_text92(const char *,RP92);
extern unsigned equipment_lock_get107(RP92,unsigned,RP92);
extern int equipment_lock_set107(RP92,unsigned,unsigned,RP92);
extern int equipment_backup107(RP92);
extern int equipment_checkpoint107(RP92,RP92);
typedef struct {
    GearCatalog107 catalog;
    GearView107 preview,current;
    GearProposal107 plan;
    RP92 scene,form,open_button,person,inventory,preview_person,preview_inventory;
    unsigned open,goal,loaded;
} GearScene107;
_Static_assert(sizeof(GearScene107)<=0xf000,"gear view reservation");
static GearScene107 *state107(RP92 b){return (void *)(b+JL_GEAR_VIEW107);}
static RP92 clean157(RP92 p){return p&0x00fffffffffffffful;}
static RP92 ptr107(RP92 p,unsigned n){return *(RP92 *)(p+n)&0x00fffffffffffffful;}
static unsigned word107(RP92 p,unsigned n){return *(unsigned *)(p+n);}
static unsigned item107(RP92 g,unsigned slot){RP92 p=((RP92(*)(RP92,unsigned))(ui_base50()+0x206ef0))(g,slot);return p?word107(p,0):0;}

static void load107(GearScene107 *s,RP92 b){
    if(s->loaded)return;
    RP92 ptr=*(RP92 *)(b+0x8f2970),manager=ptr?*(RP92 *)ptr:0;
    if(!manager)return;
    RP92 asset=((RP92 (*)(RP92,const char *,int))(b+0x15b2a0))(manager,"crownless/basic-gear.bin",2);
    if(!asset){s->loaded=1;return;}
    long length=((long (*)(RP92))(b+0x15b5b0))(asset);
    uint8_t *data=length>=24&&length<=256*1024?((void *(*)(size_t))(b+0x158ee0))(length):0;
    if(data){
        long done=0;
        while(done<length){
            int read=((int (*)(RP92,void *,size_t))(b+0x1576f0))(asset,data+done,length-done);
            if(read<=0||read>length-done)break;
            done+=read;
        }
        if(done==length&&gear_catalog107(&s->catalog,data,length)){s->loaded=2;data=0;}
        if(data)((void (*)(void *))(b+0x159f50))(data);
    }
    ((void (*)(RP92))(b+0x157420))(asset);
    if(!s->loaded)s->loaded=1;
}

static int live107(GearScene107 *s,RP92 k,RP92 scene,GearView107 *v,RP92 b){
    v->slots=0;
    k=clean157(k);scene=clean157(scene);
    if(s->loaded!=2||!scene||scene!=s->scene||!k||ptr107(scene,8)!=k||
       ptr107(scene,0x60)!=s->form)return 0;
    RP92 g=ptr107(scene,0x288),world=ptr107(k,0x2f8),hq=world?ptr107(world,0x70):0;
    RP92 mgr=hq?ptr107(hq,0x80):0,cfg=ptr107(k,0x168);
    if(!mgr||!cfg||!g||!ptr107(g,0x78)||!ptr107(g,0x80))return 0;
    unsigned gid=search_id48((void *)g);
    if(!gid||clean157(((RP92 (*)(RP92,unsigned))(b+0x1c8d58))(mgr,gid))!=g)return 0;
    RP92 first=ptr107(mgr,0x10),end=ptr107(mgr,0x18),cap=ptr107(mgr,0x20);
    if(!first||((first|end|cap)&7)||end<first||cap<end||end-first>8192*8)return 0;
    RP92 item_store=((RP92 (*)(RP92))(b+0x1e03c8))(k),inventory=item_store?ptr107(item_store,0x18):0;
    if(!inventory)return 0;
    s->person=g;s->inventory=inventory;
    v->extra_item=item107(g,3);v->general=gid;v->slots=word107(ptr107(g,0x80),0x5c);v->locks[0]=0;
    if(v->slots>3)return 0;
    for(unsigned i=0;i<3;i++){
        v->items[i]=item107(g,i);
        if(i){unsigned lock=equipment_lock_get107(g,i,b);v->locks[i]=(lock==v->items[i]||lock==0xffffffffu)?lock:0;}
    }
    RP92 begin=ptr107(g,0xb0),last=ptr107(g,0xb8),capacity=ptr107(g,0xc0);
    if((begin|last|capacity)&7||last<begin||capacity<last||last-begin>8*GEAR_SKILLS107||(!begin&&last))return 0;
    v->skill_count=0;
    for(RP92 p=begin;p<last;p+=8){
        RP92 skill=ptr107(p,0);if(skill)v->skills[v->skill_count++]=word107(skill,0x20);
    }
    for(unsigned i=0;i<s->catalog.count;i++){
        unsigned id=s->catalog.rows[i].id;
        int quantity=((int (*)(RP92,unsigned))(b+0x228104))(inventory,id);
        RP92 actual=quantity>0?((RP92 (*)(RP92,unsigned))(b+0x19ac50))(cfg,id):0;
        v->loose[i]=actual&&word107(actual,0)==id&&word107(actual,0x20)==0?(unsigned)quantity:0;
        v->worn[i]=0;
    }
    for(RP92 p=first;p<end;p+=8){
        RP92 officer=ptr107(p,0);if(!officer)continue;
        for(unsigned j=0;j<4;j++){
            int i=gear_index107(&s->catalog,item107(officer,j));if(i>=0)v->worn[i]++;
        }
    }
    return gear_instances_view2937(k,g,v,b);
}
static const char goals107[][32]={"通用攻击","防御","恢复","匹配的技能等级"};
static const char *name107(GearScene107 *s,unsigned id){
    int index=gear_index107(&s->catalog,id);
    if(!id)return "空位";if(index<0)return "其他装备";
    const char *name=s->catalog.names+s->catalog.rows[index].name_offset;
    return name[0]=='0'&&!name[1]?"未命名装备":name;
}
static unsigned signed107(char *out,unsigned at,unsigned cap,int value){
    if(value<0){at=append92(out,at,cap,"−");value=-value;}
    return number92(out,at,cap,(unsigned)value);
}
static const char metric_names163[][24]={"通用攻击","防御","每回合恢复","兵力上限"};
static const char metric_controls163[][28]={"gear_attack163","gear_defense163","gear_recovery163","gear_hp163"};
static void comparison163(GearScene107*s,const GearProposal107*p,RP92 b){
    const int32_t *before=p->before_metrics,*after=p->after_metrics;
    for(unsigned i=0;i<4;i++){
        char line[160];unsigned n=0;line[0]=0;
        if(p->after){
            n=append92(line,n,sizeof(line),metric_names163[i]);n=append92(line,n,sizeof(line),"　");
            n=signed107(line,n,sizeof(line),before[i]);if(i!=2)n=append92(line,n,sizeof(line),"%");
            n=append92(line,n,sizeof(line)," → ");n=signed107(line,n,sizeof(line),after[i]);
            if(i!=2)n=append92(line,n,sizeof(line),"%");
            append92(line,n,sizeof(line),after[i]<before[i]?"（降低）":after[i]>before[i]?"（提高）":"");
        }
        text92(s->form,metric_controls163[i],line,b);
    }
}
static int losses163(GearScene107*s){
    for(unsigned i=0;i<4;i++)if(s->plan.after_metrics[i]<s->plan.before_metrics[i])return 1;
    return 0;
}
static const char *empty163(GearScene107*s){
    GearView107*v=&s->preview;
    if(v->slots<2)return "当前军衔尚未开放普通装备位";
    unsigned locked=0,editable=0;
    for(unsigned slot=1;slot<v->slots;slot++){
        if(v->locks[slot])locked++;
        else if(!v->items[slot]||gear_index107(&s->catalog,v->items[slot])>=0)editable++;
    }
    if(locked==v->slots-1)return "普通装备位均已锁定，请先解除一个锁定";
    if(!editable)return "当前装备不在普通装备建议范围，请使用原装备界面";
    unsigned available=0;
    for(unsigned i=0;i<s->catalog.count;i++){
        const GearRow107*r=s->catalog.rows+i;
        if(v->loose[i]&&!(r->only==1&&v->worn[i])&&
           r->id!=v->items[0]&&r->id!=v->items[1]&&r->id!=v->items[2]&&r->id!=v->extra_item)available++;
    }
    if(!available)return "背包中没有可用于建议的空闲普通装备";
    return "按当前目标，没有收益更高的可用装备";
}
static void render107(GearScene107 *s,RP92 k,RP92 scene,RP92 b,const char *status){
    s->plan=(GearProposal107){0};
    int valid=live107(s,k,scene,&s->preview,b);
    s->preview_person=valid?s->person:0;s->preview_inventory=valid?s->inventory:0;
    int offered=valid&&gear_instances_choose2937(&s->catalog,&s->preview,s->goal,&s->plan,b);
    char line[384];unsigned len=0;line[0]=0;
    if(valid){
        len=append92(line,len,sizeof(line),crownless_text92(string92(ptr107(s->person,0x78)+8),b));
        append92(line,len,sizeof(line),"　·　普通装备（按当前强化等级）");
    }
    text92(s->form,"gear_person107",line,b);
    for(unsigned slot=1;slot<=2;slot++){
        int unlocked=valid&&slot<s->preview.slots;
        const char *control=slot==1?"gear_lock1_107":"gear_lock2_107";
        show92(s->form,control,unlocked,b);if(!unlocked)continue;
        line[0]=0;len=append92(line,0,sizeof(line),s->preview.locks[slot]?"已锁　":s->preview.items[slot]?"锁定　":"无需锁定　");
        append92(line,len,sizeof(line),name107(s,s->preview.items[slot]));
        text92(s->form,slot==1?"gear_locklabel1_107":"gear_locklabel2_107",line,b);
    }
    line[0]=0;
    if(offered){
        len=append92(line,0,sizeof(line),"背包　");len=append92(line,len,sizeof(line),name107(s,s->plan.after));
        len=append92(line,len,sizeof(line)," Lv.");len=number92(line,len,sizeof(line),s->plan.after_level);
        len=append92(line,len,sizeof(line),"　替换　");len=append92(line,len,sizeof(line),name107(s,s->plan.before));
        if(s->plan.before){len=append92(line,len,sizeof(line)," Lv.");number92(line,len,sizeof(line),s->plan.before_level);}
    }
    text92(s->form,"gear_item107",line,b);line[0]=0;
    len=append92(line,0,sizeof(line),goals107[s->goal]);
    if(offered){
        len=append92(line,len,sizeof(line),"　");len=signed107(line,len,sizeof(line),s->plan.from_value);
        len=append92(line,len,sizeof(line),s->goal<=GEAR_DEFENSE107?"% → ":" → ");
        len=signed107(line,len,sizeof(line),s->plan.to_value);
        if(s->goal<=GEAR_DEFENSE107)append92(line,len,sizeof(line),"%");
    }
    text92(s->form,"gear_delta107",line,b);
    comparison163(s,&s->plan,b);
    text92(s->form,"gear_status107",status?status:!valid?
        (s->preview.slots>3?"当前装备位暂不支持建议，请使用原装备界面":"将领或装备数据已变化，请关闭后重试"):
        !offered?empty163(s):losses163(s)?"部分属性会降低，请核对上方对比后确认":"按所选目标比较，请同时核对其他装备效果",b);
    show92(s->form,"gear_apply107",offered,b);
}
static void close107(RP92 k,RP92 e,RP92 scene){
    k=clean157(k);scene=clean157(scene);
    (void)e;RP92 b=ui_base50();GearScene107 *s=state107(b);
    if(scene==s->scene&&scene&&ptr107(scene,8)==k&&ptr107(scene,0x60)==s->form){
        show92(s->form,"gear_overlay107",0,b);s->open=0;s->plan.after=0;
    }
}
static void open107(RP92 k,RP92 e,RP92 scene){
    k=clean157(k);scene=clean157(scene);
    (void)e;RP92 b=ui_base50();GearScene107 *s=state107(b);
    if(scene!=s->scene||!scene||ptr107(scene,8)!=k||ptr107(scene,0x60)!=s->form)return;
    s->open=1;s->goal=GEAR_ATTACK107;show92(s->form,"gear_overlay107",1,b);render107(s,k,scene,b,0);
}
static int current107(GearScene107 *s,RP92 k,RP92 scene,RP92 b){
    k=clean157(k);scene=clean157(scene);
    return s->open&&live107(s,k,scene,&s->current,b)&&s->preview_person==s->person&&
           s->preview_inventory==s->inventory&&gear_same107(&s->catalog,&s->preview,&s->current);
}
#define GOAL107(i) static void goal##i(RP92 k,RP92 e,RP92 scene){(void)e;k=clean157(k);scene=clean157(scene);RP92 b=ui_base50();GearScene107 *s=state107(b);if(s->open&&s->scene==scene){s->goal=i;render107(s,k,scene,b,0);}}
GOAL107(0) GOAL107(1) GOAL107(2) GOAL107(3)
static int backup107(RP92 k,RP92 b){
    return equipment_backup107(b)&&equipment_checkpoint107(k,b)&&equipment_backup107(b);
}
static void lock107(unsigned slot,RP92 k,RP92 scene){
    k=clean157(k);scene=clean157(scene);
    RP92 b=ui_base50();GearScene107 *s=state107(b);
    if(!s->open||s->scene!=scene)return;
    if(!current107(s,k,scene,b)){render107(s,k,scene,b,"装备已变动，请重新确认");return;}
    if(slot>=s->current.slots||!s->current.items[slot]){render107(s,k,scene,b,"空位无需锁定");return;}
    unsigned old=s->current.locks[slot],item=old?0:s->current.items[slot];
    if(!backup107(k,b)){render107(s,k,scene,b,"未能备份，装备未改动");return;}
    if(!equipment_lock_set107(s->person,slot,item,b)){render107(s,k,scene,b,"无法更改装备锁");return;}
    if(!equipment_checkpoint107(k,b)){
        equipment_lock_set107(s->person,slot,old,b);equipment_checkpoint107(k,b);
        render107(s,k,scene,b,"保存失败，已保留整备前备份");return;
    }
    render107(s,k,scene,b,item?"装备已锁定":"已解除锁定");
}
static void lock1(RP92 k,RP92 e,RP92 scene){(void)e;lock107(1,k,scene);}
static void lock2(RP92 k,RP92 e,RP92 scene){(void)e;lock107(2,k,scene);}
static void apply107(RP92 k,RP92 e,RP92 scene){
    k=clean157(k);scene=clean157(scene);
    (void)e;RP92 b=ui_base50();GearScene107 *s=state107(b);
    if(!s->open||scene!=s->scene||!s->plan.after)return;
    GearProposal107 p=s->plan;s->plan.after=0;
    if(!current107(s,k,scene,b)){render107(s,k,scene,b,"装备或库存已变动，请重新确认");return;}
    if(!backup107(k,b)){render107(s,k,scene,b,"未能备份，装备未改动");return;}
    if(!current107(s,k,scene,b)){render107(s,k,scene,b,"装备或库存已变动，请重新确认");return;}
    int result=gear_instances_apply2937(k,s->person,&s->current,&p,b);
    if(result==1){
        render107(s,k,scene,b,"已装备");
        char itemline[192];unsigned il=append92(itemline,0,sizeof(itemline),name107(s,p.after));
        il=append92(itemline,il,sizeof(itemline)," Lv.");number92(itemline,il,sizeof(itemline),p.after_level);
        text92(s->form,"gear_item107",itemline,b);
        char line[96];unsigned at=append92(line,0,sizeof(line),goals107[s->goal]);
        at=append92(line,at,sizeof(line),"　");at=signed107(line,at,sizeof(line),p.from_value);
        at=append92(line,at,sizeof(line),s->goal<=GEAR_DEFENSE107?"% → ":" → ");
        at=signed107(line,at,sizeof(line),p.to_value);if(s->goal<=GEAR_DEFENSE107)append92(line,at,sizeof(line),"%");
        text92(s->form,"gear_delta107",line,b);comparison163(s,&p,b);
    }else render107(s,k,scene,b,result==-7?"装备实例已变化，请重新选择":
        result==-5?"保存失败，装备变更未应用":"未能应用此装备，请重新选择");
    s->plan.after=0;show92(s->form,"gear_apply107",0,b);
}
void equipment_bind107(RP92 scene,RP92 b){
    scene=clean157(scene);
    if(!scene)return;
    GearScene107 *s=state107(b);RP92 form=ptr107(scene,0x60);
    if(!form)return;
    RP92 button=child92(form,"gear_open107",b);if(!button)return;
    if(s->scene==scene&&s->form==form&&s->open_button==button)return;
    s->scene=scene;s->form=form;s->open_button=button;s->open=0;s->plan.after=0;
    load107(s,b);show92(form,"gear_overlay107",0,b);show92(form,"gear_open107",s->loaded==2,b);
    if(s->loaded!=2){if(!s->loaded)s->open_button=0;return;}
    void (*bind)(RP92,int,const char *,void (*)(RP92,RP92,RP92))=(void *)(b+0x1e5ba0);
    bind(scene,0,"gear_open107",open107);bind(scene,0,"gear_close107",close107);bind(scene,0,"gear_mask107",close107);
    bind(scene,0,"gear_goal0_107",goal0);bind(scene,0,"gear_goal1_107",goal1);
    bind(scene,0,"gear_goal2_107",goal2);bind(scene,0,"gear_goal3_107",goal3);
    bind(scene,0,"gear_lock1_107",lock1);bind(scene,0,"gear_lock2_107",lock2);bind(scene,0,"gear_apply107",apply107);
}
int equipment_back107(RP92 scene,RP92 kernel,RP92 b){
    scene=clean157(scene);kernel=clean157(kernel);
    GearScene107 *s=state107(b);
    if(!s->open||s->scene!=scene||ptr107(scene,8)!=kernel||ptr107(scene,0x60)!=s->form)return 0;
    close107(kernel,0,scene);return 1;
}
