/* These three forms share tpl_operation. HD and HD2 use different natural
 * sprite sizes, so always size the five drawing/hit targets explicitly.
 * Insets in GameKernel are in design units. Work from the parent's measured
 * render rectangle: subtract space already removed by its own layout. */
typedef struct {float left,top,right,bottom,width,height;} ToolbarBounds2925;
static float tb_read2925(A p,unsigned at){return *(float*)(clean(p)+at);}
static float tb_min2925(float a,float b){return a<b?a:b;}
static float tb_max2925(float a,float b){return a>b?a:b;}
static int tb_bounds2925(A parent,A k,ToolbarBounds2925 *out){
 if(!parent)return 0;
 float x=tb_read2925(parent,0xc0),y=tb_read2925(parent,0xc4);
 float w=tb_read2925(parent,0xc8),h=tb_read2925(parent,0xcc);
 float dw=tb_read2925(parent,0xb8),dh=tb_read2925(parent,0xbc),d=tb_read2925(k,0x9c);
 if(!(w>0.f&&h>0.f&&dw>0.f&&dh>0.f&&d>0.f))return 0;
 float viewW=(float)*(int*)(k+0x58),viewH=(float)*(int*)(k+0x5c);
 float sx=dw/w,sy=dh/h;
 out->left=tb_max2925(0.f,bounded165(tb_read2925(k,0x70))*d-x)*sx;
 out->top=tb_max2925(0.f,bounded165(tb_read2925(k,0x74))*d-y)*sy;
 out->right=tb_max2925(0.f,x+w-viewW+bounded165(tb_read2925(k,0x78))*d)*sx;
 out->bottom=tb_max2925(0.f,y+h-viewH+bounded165(tb_read2925(k,0x7c))*d)*sy;
 out->width=dw-out->left-out->right;out->height=dh-out->top-out->bottom;
 return out->width>120.f&&out->height>100.f;
}
static int tb_size2925(A p,float w,float h,A b){
 if(!p||(tb_read2925(p,0x3c)==w&&tb_read2925(p,0x40)==h))return 0;
 ((void(*)(A,float,float))(b+0x2e5ce8))(p,w,h);return 1;
}
static int tb_margin2925(A p,float l,float t,float r,float bt,A b){
 if(!p||(tb_read2925(p,0x5c)==l&&tb_read2925(p,0x60)==t&&
         tb_read2925(p,0x64)==r&&tb_read2925(p,0x68)==bt))return 0;
 float m[4]={l,t,r,bt};((void(*)(A,const float*))(b+0x2e4e64))(p,m);return 1;
}
static int common_toolbar2925(A form,A b,A k){
 int multi=named165(form,"form_multiplayer");
 if(!multi&&!named165(form,"form_dominationMap")&&!named165(form,"form_scenarioMap"))return 0;
 A strip=find165(b,form,"gbox_operation");
 if(!strip)return 0;
 ToolbarBounds2925 body;
 if(!tb_bounds2925(*(A*)(clean(strip)+0x118),k,&body))return 0;
 int changed=0;
 if(*(unsigned char*)(clean(strip)+0x154)){
  static const char *const ids[]={"btn_generals","btn_princesses","btn_tech","btn_equipments","btn_luck_toolbar"};
  A join=multi?find165(b,form,"btn_join"):0;
  float usable=body.width,pad=tb_min2925(36.f,usable*.035f);
  float j=join?tb_min2925(132.f,tb_min2925(usable*.15f,body.height*.19f)):0.f;
  float left=pad+(join?j+12.f:0.f);
  float cell=tb_min2925(126.f,tb_min2925((usable-left-pad-40.f)/5.f,body.height*.18f));
  if(cell>0.f){
   /* Keep a dedicated caption band below the art at every density. */
   float height=cell*(79.f/122.f)+30.f,width=cell*5.f+40.f;
   float start=tb_max2925(left,(usable-width)*.5f);
   float foot=body.bottom+12.f;
   changed|=tb_size2925(strip,width,height+8.f,b);
   changed|=tb_margin2925(strip,body.left+start,0.f,0.f,foot,b);
   for(unsigned i=0;i<5;i++)changed|=tb_size2925(find165(b,strip,ids[i]),cell,height,b);
   if(join){
    changed|=tb_size2925(join,j,j*(2.f/3.f),b);
    changed|=tb_margin2925(join,body.left+pad,0.f,0.f,foot,b);
   }
  }
 }
 /* Inset the shortcut *group* against the body, not individual buttons
  * against their narrow VGroup (which is not a viewport). */
 if(named165(form,"form_scenarioMap")){
  A quick=find165(b,form,"chapter_shortcuts2935");
  ToolbarBounds2925 bounds;
  if(quick&&tb_bounds2925(*(A*)(clean(quick)+0x118),k,&bounds)){
   changed|=tb_margin2925(quick,bounds.left+18.f,0,0,bounds.bottom+18.f,b);
  }
 }
 A anchor=find165(b,form,"ew6_profile_back_anchor");
 if(anchor){
  A panel=find165(b,form,"ew6_profile_local"),head=find165(b,form,"tmp_title");
  A back=find165(b,head,"btn_back");ToolbarBounds2925 profile,header;
  if(panel&&tb_bounds2925(*(A*)(clean(panel)+0x118),k,&profile)){
   changed|=tb_margin2925(panel,profile.left+18.f,profile.top+14.f,0.f,0.f,b);
  }
  if(back&&tb_bounds2925(*(A*)(clean(back)+0x118),k,&header)){
   float l=header.left+18.f,t=header.top+172.f;
   /* The original profile binding copies the anchor into btn_back when
    * that scene is bound. Keep both in sync over later viewport changes. */
   changed|=tb_margin2925(anchor,l,t,0.f,0.f,b);
   changed|=tb_margin2925(back,l,t,0.f,0.f,b);
  }
 }
 return changed;
}
