#pragma clang section text=".text147" rodata=".rodata147"
/* Keep the two campaign entrances visibly distinct after the real chapter
 * repeater has rebuilt, including difficulty changes and a reused scene. */
#include "native_layout72.h"
#include "chapter_cover_data2925.h"
#include "campaign_density2926.h"
typedef unsigned long Addr;
extern Addr ui_base50(void);
extern void raven_stars_sync148(Addr,Addr);
extern const char *string92(Addr);
static Addr clean166(Addr p){return p&0x00fffffffffffffful;}
static int same166(const char*a,const char*b){if(!a)return 0;while(*a&&*a==*b){a++;b++;}return *a==*b;}
#include "campaign_modal2926.inc"
static int width166(Addr w,float width,Addr b){
 if(!w)return 0;float d=width-*(float*)(w+0x3c);
 if(d>-.01f&&d<.01f)return 0;
 ((void(*)(Addr,float,float))(b+0x2e5ce8))(w,width,*(float*)(w+0x40));return 1;
}
#if CHAPTER_ART_COUNT2925
extern Addr create_menu_widget(Addr,Addr,const char*,unsigned,const char*);
extern unsigned append92(char*,unsigned,unsigned,const char*);
extern unsigned number92(char*,unsigned,unsigned,unsigned);
static unsigned art_chapter2925(unsigned stage){
 unsigned lo=0,hi=sizeof(chapter_stage2925)/sizeof(*chapter_stage2925);
 while(lo<hi){unsigned at=(lo+hi)/2,id=chapter_stage2925[at][0];
  if(id==stage)return chapter_stage2925[at][1]+1u;
  if(stage<id)hi=at;else lo=at+1;
 }return 0;
}
static float chapter_axis2925(float viewport,float image,float focus){
 float offset=viewport*.5f-image*focus;
 if(offset>0.f)return 0.f;
 return offset<viewport-image?viewport-image:offset;
}
static Addr chapter_art2925(Addr form,Addr crop,Addr b,float focus[2]){
 Addr (*find)(Addr,const char*)=(void*)(b+0x2e51c4);
 Addr rep=clean166(find(form,"rpt_stages"));if(!rep||!crop)return 0;
 Addr start=clean166(*(Addr*)(rep+0x1d0)),end=clean166(*(Addr*)(rep+0x1d8)),cap=clean166(*(Addr*)(rep+0x1e0));
 if((start|end|cap)&7u||end<start||end>cap||end-start>256*8)return 0;
 unsigned chapter=0;
 for(Addr at=start;at<end;at+=8){
  Addr cell=clean166(*(Addr*)at);if(!cell)continue;
  Addr record=clean166(*(Addr*)(cell+0x1a0));if(!record)continue;
  unsigned candidate=art_chapter2925(*(unsigned*)record);
  if(candidate){if(chapter&&chapter!=candidate){chapter=0;break;}chapter=candidate;}
 }
 Addr layer=find(crop,"chapter2925_layer");
 if(!chapter&&!layer)return 0;
 if(!layer){
  static const char xml[]="<GroupBox id=\"chapter2925_layer\" margin=\"0\" touch=\"false\"><Image id=\"chapter2925_image\" halign=\"left\" valign=\"top\" drawmode=\"stretch\" touch=\"false\"/><Label id=\"chapter2925_file\" string=\"\" visible=\"false\" touch=\"false\"/></GroupBox>";
  layer=create_menu_widget(crop,b,xml,sizeof(xml),"GroupBox");
 }
 if(!layer)return 0;
 Addr im=find(layer,"chapter2925_image"),key=find(layer,"chapter2925_file");
 if(!im||!key)return 0;
 char path[72]={0};
 if(chapter){unsigned n=append92(path,0,sizeof(path),"image/campaign2925/chapter_");
  n=number92(path,n,sizeof(path),chapter-1);
#if CAMPAIGN_RETURNED_MEDIA2926
  append92(path,n,sizeof(path),campaign_high_density2926(b)?"@2x.webp":".webp");
#else
  append92(path,n,sizeof(path),".png");
#endif
 }
 if(!same166(string92(clean166(key)+0x180),path)){
  ((void(*)(Addr,const char*))(b+0x2ea57c))(im,path);
  ((void(*)(Addr,const char*))(b+0x2eb5b4))(key,path);
 }
 int show=chapter&&*(Addr*)(clean166(im)+0x1b8);
 if((*(unsigned char*)(clean166(layer)+0x154)!=0)!=show)((void(*)(Addr,int))(b+0x2e5740))(layer,show);
 if(show){
  for(unsigned i=0;i<sizeof(chapter_focus2925)/sizeof(*chapter_focus2925);i++){
   const unsigned short *row=chapter_focus2925[i];
   if(row[0]+1u==chapter){focus[0]=row[1]*.0001f;focus[1]=row[2]*.0001f;break;}
  }
 }
 return show?im:0;
}
#endif
/* Only geometry changes.  The author's stage-photo binding, visibility and
 * map-controller selection stay intact, including non-CG stock chapters.
 * One idempotent size update joins the existing bounded second layout pass. */
int campaign_fit166(Addr form,Addr b){
 if(!form)return 0;
 if(!same166(string92(clean166(form)+0xd0),"form_scenarioArea"))return cp_forms2926(form,b);
 Addr (*find)(Addr,const char*)=(void*)(b+0x2e51c4);
 int changed=0;Addr footer=clean166(find(form,"gbox_stageInfo"));
 if(footer){float fw=*(float*)(footer+0xb8),left=fw-506.f;
  if(left>500.f)left=500.f;
  if(left>=160.f){
   Addr lore=clean166(find(footer,"stage_lore148"));
   changed|=width166(clean166(find(footer,"lbl_name")),left,b);
   changed|=width166(lore,left,b);
   if(lore){changed|=width166(clean166(find(lore,"stage166_lore_content")),left-16.f,b);
    changed|=width166(clean166(find(lore,"lbl_desc")),left-16.f,b);}
  }
 }
 Addr crop=find(form,"chapter166_crop"),im=find(form,"img_stage_photo");
#if CHAPTER_ART_COUNT2925
 float focus[2]={.5f,.5f};
 Addr dedicated=chapter_art2925(form,crop,b,focus);if(dedicated)im=dedicated;
#endif
 Addr imageObject=im;crop=clean166(crop);im=clean166(im);
 if(!crop||!im||!*(unsigned char*)(im+0x154))return changed;
 Addr tex=clean166(*(Addr*)(im+0x1b8));if(!tex)return changed;
 unsigned tw=*(unsigned*)(tex+0x18),th=*(unsigned*)(tex+0x1c);
 float cw=*(float*)(crop+0xb8),ch=*(float*)(crop+0xbc);
 if(!tw||!th||tw>16384||th>16384||!(cw>0.f&&ch>0.f&&cw<32768.f&&ch<32768.f))return changed;
 float scale=cw/(float)tw,other=ch/(float)th;if(other>scale)scale=other;
 float width=(float)tw*scale,height=(float)th*scale;
#if CHAPTER_ART_COUNT2925
 if(dedicated){
  float x=chapter_axis2925(cw,width,focus[0]);
  float y=chapter_axis2925(ch,height,focus[1]);
  float dx=x-*(float*)(im+0x5c),dy=y-*(float*)(im+0x60);
  if(dx<-.01f||dx>.01f||dy<-.01f||dy>.01f){
   float margin[4]={x,y,0.f,0.f};((void(*)(Addr,const float*))(b+0x2e4e64))(imageObject,margin);changed=1;
  }
 }
#endif
 float dw=width-*(float*)(im+0x3c),dh=height-*(float*)(im+0x40);
 if(dw>-.01f&&dw<.01f&&dh>-.01f&&dh<.01f)return changed;
 ((void(*)(Addr,float,float))(b+0x2e5ce8))(imageObject,width,height);
 return 1;
}
static void label144(Addr form,const char *id,const char *value,Addr b){
    Addr p=((Addr (*)(Addr,const char *))(b+0x2e51c4))(form,id);
    if(p && *(Addr *)p==b+0x8d1f28)
        ((void (*)(Addr,const char *))(b+0x2eb5b8))(p,value);
}
void campaign_view144(Addr scene){
    if(!scene)return;
    Addr form=*(Addr *)(scene+0x60),game=*(Addr *)(scene+8),b=ui_base50();
    if(!form||!game)return;
    raven_stars_sync148(game,b);
    unsigned (*get)(Addr,const char *)=(void *)(b+0x1ddc9c);
    int original=!get(game,"CrownlessCampaignNew");
    int en=*(unsigned char *)(b+JL_PLATE_LANG110)==2;
    label144(form,"lbl_title",original?(en?"Chronicles":"编年史"):(en?"Ember Chronicle":"薪火史"),b);
    label144(form,"lbl_campaign_heading144",original?(en?"Campaign Chapters":"战役章节"):
             (en?"Return of the Raven":"渡鸦归来"),b);
    /* This is the saved chapter route, independent of the immutable world
     * difficulty. Keep stock IDs, unlock rules and star/reward lookup intact. */
    label144(form,"campaign_difficulty_text",get(game,"CampaignViewHard")==1?
             (en?"Fantasy Timeline  ⇄":"幻想时空   ⇄"):
             (en?"Parallel Timeline  ⇄":"平行时空   ⇄"),b);
}

extern unsigned append92(char*,unsigned,unsigned,const char*);
extern unsigned number92(char*,unsigned,unsigned,unsigned);
extern void stage_locked_preview173(Addr,Addr,Addr);
static Addr raw173(Addr p,unsigned off){return p?*(Addr*)(clean166(p)+off):0;}
static unsigned value173(Addr p,unsigned off){return *(unsigned*)(clean166(p)+off);}
static unsigned chapter173(unsigned id){
 if(id>=27401&&id<=27404)return 52;
 if(id>=27411&&id<=27414)return 53;
 if(id>=27421&&id<=27424)return 54;
 if(id>=27931&&id<=27934)return 56;
 if(id>=27951&&id<=27954)return 57;
 if(id>=27961&&id<=27964)return 58;
 return 0;
}
static void stage_text173(Addr footer,const char*widget,const char*prefix,unsigned id,Addr b){
 Addr label=((Addr(*)(Addr,const char*))(b+0x2e51c4))(footer,widget);
 if(!label)return;
 char key[48];unsigned n=append92(key,0,sizeof(key),prefix);number92(key,n,sizeof(key),id);
 Addr vtable=raw173(label,0);
 /* Same localized-label virtual used by the original selected-stage path. */
 Addr fn=raw173(vtable,0x78);
 if(fn)((void(*)(Addr,const char*))fn)(label,key);
}
void stage_catalog_preview173(Addr scene){
 if(!scene)return;
 Addr b=ui_base50(),form=raw173(scene,0x60);if(!form)return;
 Addr (*find)(Addr,const char*)=(void*)(b+0x2e51c4);
 Addr rep=find(form,"rpt_stages");if(!rep)return;
 Addr first=clean166(raw173(rep,0x1d0)),last=clean166(raw173(rep,0x1d8)),cap=clean166(raw173(rep,0x1e0));
 if(!first||((first|last|cap)&7)||last<=first||cap<last||last-first>64*8)return;
 Addr preview=0;unsigned chapter=0;
 for(Addr at=first;at<last;at+=8){
  Addr cell=raw173(at,0),record=raw173(cell,0x1a0),cfg=raw173(record,0x10);
  if(!record||!cfg)return;
  unsigned id=value173(record,0),current=chapter173(id);
  if(!current||value173(cfg,0)!=id||value173(record,8))return;
  if(chapter&&current!=chapter)return;
  if(!preview){preview=record;chapter=current;}
 }
 /* Reused cells can still contain a prior enter button/highlight. Preserve
  * the original lock and disabled-select state, explicitly hide every enter
  * button, and clear only transient scene selection/cache fields. */
 *(Addr*)(clean166(scene)+0x2d0)=0;
 *(unsigned*)(clean166(scene)+0x284)=0;
 *(unsigned*)(clean166(scene)+0x288)=0;
 for(Addr at=first;at<last;at+=8){
  Addr cell=raw173(at,0),enter=find(cell,"btn_enterStage"),frame=find(cell,"stage_frame");
  if(enter)((void(*)(Addr,int))(b+0x2e5740))(enter,0);
  if(frame)((void(*)(Addr,int))(b+0x2e5740))(frame,0);
 }
 unsigned id=value173(preview,0);Addr footer=find(form,"gbox_stageInfo");
 if(footer){stage_text173(footer,"lbl_name","stage_name_",id,b);
  stage_text173(footer,"lbl_desc","stage_intro_",id,b);}
 Addr cfg=raw173(preview,0x10),image=find(form,"img_stage_photo");
 unsigned photo=value173(cfg,0x1cc);
 if(image&&(photo>>24)==1&&(photo&0xffffffu)==900000+chapter){
  char path[64];unsigned n=append92(path,0,sizeof(path),"image/cg/");
  n=number92(path,n,sizeof(path),photo&0xffffffu);append92(path,n,sizeof(path),".png");
  ((void(*)(Addr,const char*))(b+0x2ea57c))(image,path);
  ((void(*)(Addr,int))(b+0x2e5740))(image,1);
  Addr world=clean166(raw173(scene,0x2c0));if(world)*(unsigned char*)(world+0xbd)=1;
 }
 stage_locked_preview173(scene,preview,b);
}
