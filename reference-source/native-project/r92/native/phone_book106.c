/* Keep the equipment and skill columns of the 1280-wide general book inside the
 * visible screen. Other books have different parent layouts and stay stock. */
typedef unsigned long Address106;
extern void equipment_bind107(Address106,Address106);
static float max106(float a,float b){return a>b?a:b;}
static float min106(float a,float b){return a<b?a:b;}

static void fit_book106(Address106 skill,Address106 scene,Address106 base,int bind){
    if(!skill||!scene)return;
    Address106 (*find_ad)(Address106,const char *)=(void *)(base+0x2e51c4);
    Address106 ad_form=*(Address106 *)(scene+0x60);
    if(ad_form&&find_ad(ad_form,"ad124_general_page")){
        /* Keep real UID-aware equipment advice binding. Layout now belongs
         * to the AD body, not the retired 1280x720 horizontal book. */
        if(bind)equipment_bind107(scene,base);
        return;
    }
    if(*(float *)(skill+0x3c)!=130.f||*(float *)(skill+0x40)!=600.f)return;
    Address106 kernel=*(Address106 *)(scene+8),form=*(Address106 *)(scene+0x60);
    Address106 parent=*(Address106 *)(skill+0x118);
    if(!kernel||!form||!parent||*(float *)(parent+0x3c)!=1280.f||*(float *)(parent+0x40)!=720.f)return;
    const int *view=((const int *(*)(Address106))(base+0x1dd9ec))(kernel);
    float width=view[0],height=view[1];
    if(width<height||height<1)return;
    Address106 (*find)(Address106,const char *)=(void *)(base+0x2e51c4);
    void (*set)(Address106,const float *)=(void *)(base+0x2e4e64);
    Address106 equipment=find(parent,"detail_equipment_column");
    Address106 stats=find(parent,"ability41_panel");
    Address106 modal=stats?find(stats,"ability46_modal"):0;
    if(!equipment||!stats||!modal)return;
    /* Margins actually used by the engine when inflating widgets with
     * unsafemargin, in virtual UI units. A phone also needs room for a side
     * system bar when the surface runs edge to edge in landscape. */
    const float *safe=(const float *)(base+0x94f888);
    float edge=(width/height>=1.7f)?height*.09f:8.f;
    float left=max106(edge,safe[0]),right=max106(edge,safe[2]);
    float origin=(width-1280.f)*.5f;
    float x=min106(1140.f,width-right-origin-130.f);
    float info=min106(654.f,x-16.f-450.f);
    const float rail[4]={x,90,0,0},equip[4]={max106(122.f,left-origin+8.f),568,0,0};
    const float panel[4]={info,132,0,0},overlay[4]={-info,-132,0,0};
    set(skill,rail);set(equipment,equip);set(stats,panel);set(modal,overlay);
    Address106 border=find(parent,"dossier_border145"),paper=find(parent,"dossier_paper145");
    if(border){const float m[4]={info-12.f,118,0,0};set(border,m);}
    if(paper){const float m[4]={info-10.f,120,0,0};set(paper,m);}
    Address106 back=find(form,"btn_detail_back");
    if(bind)equipment_bind107(scene,base);
    Address106 advice=find(form,"gear_open107");
    if(advice){
        /* Same click binding; the advice now lives beside the horizontal
         * equipment row inside the left page. */
        const float margin[4]={origin+equip[0]+348.f,(height-720.f)*.5f+590.f,0,0};
        set(advice,margin);
    }
    if(back){const float margin[4]={max106(16.f,left),12,0,0};set(back,margin);}
}

void fit_book_edges106(Address106 s,Address106 scene,Address106 b){fit_book106(s,scene,b,1);}
void fit_book_positions146(Address106 s,Address106 scene,Address106 b){fit_book106(s,scene,b,0);}
