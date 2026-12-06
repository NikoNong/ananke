#ifndef HUD_DIPLOMACY_GEOMETRY2932_H
#define HUD_DIPLOMACY_GEOMETRY2932_H
/* Shared by the live fitter and the five-aspect bounds regression. */
typedef struct {
 float width,height,tree_x,tree_y,tree_w,tree_h,detail_x,detail_w,info_h,cost_y,cost_h;
} TechGeometry2932;
static float ui_min2932(float a,float b){return a<b?a:b;}
static float ui_max2932(float a,float b){return a>b?a:b;}
static TechGeometry2932 tech_geometry2932(float available_w,float available_h){
 TechGeometry2932 g;
 g.width=ui_max2932(700.f,available_w);g.height=ui_max2932(540.f,available_h);
 float all=g.width-48.f;
 g.detail_w=ui_min2932(360.f,ui_max2932(218.f,all*.26f));
 g.tree_x=24.f;g.tree_y=90.f;g.tree_w=all-g.detail_w-20.f;g.tree_h=g.height-142.f;
 g.detail_x=g.tree_x+g.tree_w+20.f;
 g.info_h=ui_max2932(185.f,g.tree_h*.50f);g.cost_y=g.tree_y+g.info_h+8.f;
 g.cost_h=g.height-g.cost_y-24.f;
 return g;
}
typedef struct {
 float x[4],w[4],column_y,column_h,heading_h,item_y,item_h,item_step,footer_y,footer_w;
} RepGeometry2932;
typedef struct {float diameter,x,title_y,state_y;} TechNodeGeometry2932;
static TechNodeGeometry2932 tech_node_geometry2932(float width,float height){
 TechNodeGeometry2932 g;
 g.diameter=ui_min2932(68.f,ui_max2932(28.f,height-40.f));g.x=(width-g.diameter)*.5f;
 g.title_y=g.diameter+1.f;g.state_y=height-17.f;return g;
}
static RepGeometry2932 rep_geometry2932(float width,float height){
 RepGeometry2932 g;
 float inner=width-32.f-24.f,cursor=16.f;
 const float share[4]={.23f,.23f,.23f,.31f};
 for(unsigned i=0;i<4;i++){g.x[i]=cursor;g.w[i]=inner*share[i];cursor+=g.w[i]+8.f;}
 g.column_y=98.f;g.column_h=height-166.f;g.heading_h=32.f;
 g.item_y=g.column_y+40.f;g.item_h=ui_min2932(46.f,(g.column_h-56.f)/3.f);
 g.item_step=g.item_h+6.f;g.footer_y=height-60.f;g.footer_w=(width-48.f)/3.f;
 if(height<376.f){g.column_y=90.f;g.column_h=height-150.f;g.heading_h=28.f;g.item_y=g.column_y+34.f;
  g.item_h=ui_min2932(46.f,(g.column_h-46.f)/3.f);g.item_step=g.item_h+4.f;g.footer_y=height-56.f;}
 return g;
}
#endif
