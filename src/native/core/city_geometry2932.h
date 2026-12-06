#ifndef CITY_GEOMETRY2932_H
#define CITY_GEOMETRY2932_H
/* Shared by the real layout callbacks and the host bounds tests. Coordinates
 * are GUI canvas units after safe-area removal, never screenshot pixels. */
typedef struct {float x,y,w,h;} CRCBox2932;
typedef struct {
 CRCBox2932 sidebar,tray,city_art,city_name,city_close,city_hp,city_tech,city_action,capacity[2];
 CRCBox2932 title,card[6],art[6],name[6],action[6],remove[6];
 CRCBox2932 city_heading,city_row[6],level[6],tray_heading,tray_summary,city_note;
} CRCityGeometry2932;
typedef struct {
 CRCBox2932 board,title,close,scan,rows[6],prev,page,next,summary,cancel,confirm;
 float row_height;
 unsigned row_count;
} CRRecruitGeometry2932;
static float cr_geo_min2932(float a,float b){return a<b?a:b;}
static float cr_geo_limit2932(float a,float lo,float hi){return a<lo?lo:a>hi?hi:a;}
static CRCBox2932 cr_contain_geometry2932(CRCBox2932 slot,float sw,float sh){
 if(!(sw>0&&sh>0&&sw<32768&&sh<32768))return slot;
 float scale=cr_geo_min2932(slot.w/sw,slot.h/sh);
 return (CRCBox2932){slot.x+(slot.w-sw*scale)*.5f,slot.y+(slot.h-sh*scale)*.5f,sw*scale,sh*scale};
}
static int cr_city_geometry2932(float w,float h,CRCityGeometry2932*g){
 if(!(w>=600.f&&h>=360.f&&w<32768.f&&h<32768.f))return 0;
 /* Reference 14 / v3: one height-normalized coordinate system for parents,
  * children and hit areas. Previously fixed 34/46/214-unit children remained
  * large after their parent scaled, and the generic TmpWindow fit shrank the
  * whole scene a second time. form_city now occupies the actual safe canvas. */
 float ui=h/1080.f;
 float side=360.f*ui,top=104.f*ui,sh=640.f*ui;
 float trayw=cr_geo_min2932(1180.f*ui,w-860.f*ui);
 if(trayw<432.f*ui)trayw=432.f*ui;
 float cw=cr_geo_min2932(140.f*ui,(trayw-132.f*ui)/6.f),artH=cw*.78f;
 float trayh=120.f*ui+artH,trayx=(w-trayw)*.5f,trayy=h-trayh-30.f*ui;
 *g=(CRCityGeometry2932){0};
 g->sidebar=(CRCBox2932){16.f*ui,top,side,sh};
 g->tray=(CRCBox2932){trayx,trayy,trayw,trayh};
 g->title=(CRCBox2932){trayx+36.f*ui,trayy+24.f*ui,trayw-72.f*ui,32.f*ui};
 g->tray_heading=(CRCBox2932){trayx+(trayw-300.f*ui)*.5f,trayy-18.f*ui,300.f*ui,42.f*ui};
 g->tray_summary=(CRCBox2932){trayx+36.f*ui,trayy+26.f*ui,trayw-72.f*ui,28.f*ui};
 g->city_heading=(CRCBox2932){40.f*ui,-14.f*ui,280.f*ui,40.f*ui};
 g->city_name=(CRCBox2932){22.f*ui,246.f*ui,316.f*ui,30.f*ui};
 g->city_close=(CRCBox2932){side-34.f*ui,7.f*ui,26.f*ui,26.f*ui};
 g->city_art=(CRCBox2932){22.f*ui,36.f*ui,316.f*ui,196.f*ui};
 /* The stock HP node remains bound but is not painted twice; the measured
  * numeric rows below show current HP and maximum HP separately. */
 g->city_hp=(CRCBox2932){66.f*ui,294.f*ui,264.f*ui,30.f*ui};
 for(unsigned i=0;i<6;i++)g->city_row[i]=(CRCBox2932){26.f*ui,(294.f+38.f*i)*ui,308.f*ui,32.f*ui};
 g->capacity[0]=(CRCBox2932){26.f*ui,526.f*ui,308.f*ui,28.f*ui};
 g->capacity[1]=(CRCBox2932){26.f*ui,556.f*ui,308.f*ui,28.f*ui};
 g->city_note=(CRCBox2932){26.f*ui,502.f*ui,308.f*ui,22.f*ui};
 g->city_tech=(CRCBox2932){24.f*ui,586.f*ui,40.f*ui,40.f*ui};
 g->city_action=(CRCBox2932){side-64.f*ui,586.f*ui,40.f*ui,40.f*ui};
 float start=trayx+(trayw-(6.f*cw+60.f*ui))*.5f;
 for(unsigned i=0;i<6;i++){
  g->card[i]=(CRCBox2932){start+i*(cw+12.f*ui),trayy+70.f*ui,cw,artH+34.f*ui};
  g->art[i]=(CRCBox2932){3.f*ui,3.f*ui,cw-6.f*ui,artH-6.f*ui};
  g->name[i]=(CRCBox2932){0,artH+6.f*ui,cw,26.f*ui};
  g->action[i]=(CRCBox2932){cw-34.f*ui,4.f*ui,30.f*ui,30.f*ui};
  g->remove[i]=(CRCBox2932){4.f*ui,4.f*ui,24.f*ui,24.f*ui};
  g->level[i]=(CRCBox2932){5.f*ui,artH-28.f*ui,36.f*ui,24.f*ui};
 }
 return 1;
}
static int cr_recruit_geometry2932(float left,float top,float right,float bottom,CRRecruitGeometry2932*g){
 float aw=right-left,ah=bottom-top;
 if(!(aw>=300.f&&ah>=360.f&&aw<32768.f&&ah<32768.f))return 0;
 /* 14/UI v3 at 45.75 s: 760x548, right inset 14, bottom inset152
  * on a 1080-high canvas. Normalize all anchors together, keeping the HUD
  * end-turn circle below the recruitment board and the same six rows. */
 float s=ah/1052.f,w=cr_geo_min2932(760.f*s,aw-8.f);
 float h=548.f*s,x=right-w+2.f*s,y=bottom-136.f*s-h;
 unsigned rows=6u;float row=37.f*s;
 *g=(CRRecruitGeometry2932){0};g->row_height=row;g->row_count=rows;
 g->board=(CRCBox2932){x,y,w,h};g->title=(CRCBox2932){w*.25f,-18*s,w*.5f,40*s};
 g->close=(CRCBox2932){w-56*s,12*s,32*s,32*s};g->scan=(CRCBox2932){24*s,48*s,w-88*s,32*s};
 for(unsigned i=0;i<rows;i++)g->rows[i]=(CRCBox2932){22*s,98*s+i*row,w-44*s,row};
 g->prev=(CRCBox2932){w-168*s,66*s,32*s,24*s};g->page=(CRCBox2932){w-136*s,66*s,80*s,24*s};
 g->next=(CRCBox2932){w-56*s,66*s,32*s,24*s};
 g->summary=(CRCBox2932){26*s,450*s,w-52*s,84*s};
 g->cancel=(CRCBox2932){w-278*s,h-48*s,116*s,40*s};g->confirm=(CRCBox2932){w-150*s,h-48*s,116*s,40*s};
 return 1;
}
#endif
