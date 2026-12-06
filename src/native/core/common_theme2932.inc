/* AD-v3 shared modal chrome. Included in forms165.c; called after arrange.
 * No callbacks, parents, save fields, overlay state or userdata are changed.
 * Images are compared by their live texture path before being rebound.
 */
#ifndef CT_API2932
#define CT_API2932(offset,type) ((type)(b+(offset)))
#endif
static int ct_eq2932(const char*a,const char*b){if(!a)return 0;while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int ct_prefix2932(const char*a,const char*b){if(!a)return 0;while(*b&&*a==*b){a++;b++;}return !*b;}
static const char *ct_string2932(A p){p=clean(p);return *(unsigned char*)p&1?(const char*)clean(*(A*)(p+16)):(const char*)(p+1);}
/* Itanium RTTI type name is read from the widget's actual vtable. In particular,
 * never call CImage::SetTexture on a CButton (different texture-slot layout). */
static int ct_kind2932(A w,const char *name){
 if(!w)return 0;
 A v=clean(*(A*)clean(w));if(!v)return 0;
 A info=clean(*(A*)(v-8));if(!info)return 0;
 const char *kind=(const char*)clean(*(A*)(info+8));return ct_eq2932(kind,name);
}
static int ct_texture2932(A w,const char*path,A b){
 if(!ct_kind2932(w,"6CImage"))return 0;
 A tex=clean(*(A*)(clean(w)+0x1b8));
 if(tex&&ct_eq2932(ct_string2932(tex+0x28),path))return 0;
 CT_API2932(0x2ea954,void(*)(A,const char*))(w,"");
 CT_API2932(0x2ea57c,void(*)(A,const char*))(w,path);return 1;
}
static int ct_color2932(A w,unsigned color,A b){
 if(!ct_kind2932(w,"6CLabel")||*(unsigned*)(clean(w)+0x164)==color)return 0;
 CT_API2932(0x2eba34,void(*)(A,unsigned))(w,color);return 1;
}
extern A create_menu_widget(A,A,const char*,unsigned,const char*);
static int ct_close_art2935(A close,A b){
 if(!ct_kind2932(close,"7CButton"))return 0;
 int changed=0;A p=clean(close),label=find165(b,close,"modal_close_caption2935");
 if(label&&*(unsigned char*)(clean(label)+0x154)){
  ((void(*)(A,int))(b+0x2e5740))(label,0);changed=1;
 }
 A normal=clean(*(A*)(p+0x1e8)),pressed=clean(*(A*)(p+0x1f0));
 const char *path="ui/ad124/close.png";
 if(*(unsigned*)(p+0x198)!=7||!normal||!pressed||
    !ct_eq2932(ct_string2932(normal+0x28),path)||!ct_eq2932(ct_string2932(pressed+0x28),path)){
  *(unsigned*)(p+0x198)=7;
  CT_API2932(0x2e19d0,void(*)(A,const char*,const char*,const char*))(close,path,path,0);changed=1;
 }
 return changed;
}
static int ct_near2932(float a,float b){return a-b<.05f&&b-a<.05f;}
/* 12.4 CImage::Load writes the XML scale/scalex/scaley values to these
 * fields. In tile mode they determine the repeat period, not the widget's
 * bounds. Keep CImage's invalidation and real draw-mode setter in the path. */
static int ct_image_scale2937(A image,float scale,A b){
 if(!ct_kind2932(image,"6CImage")||!(scale>.01f&&scale<64.f))return 0;
 A p=clean(image);
 if(ct_near2932(*(float*)(p+0x15c),scale)&&ct_near2932(*(float*)(p+0x160),scale))return 0;
 *(float*)(p+0x15c)=scale;*(float*)(p+0x160)=scale;
 CT_API2932(0x2e4f08,void(*)(A))(image);return 1;
}
/* The reference covers the panel with one centered, proportional paper
 * sample. Repeating this wide, short sample creates visible horizontal bands.
 * Use the engine's existing sub-image API, as used by the portrait renderer.
 * CTextureFrame's source rectangle lets resize remain idempotent without
 * another cache, userdata, global allocation or per-frame texture rebind. */
static int ct_paper_cover2937(A image,A b){
 if(!ct_kind2932(image,"6CImage"))return 0;
 A p=clean(image),tex=clean(*(A*)(p+0x1b8));
 if(!tex)return 0;
 const char *source=ct_string2932(tex+0x28);
 const char *path=ct_eq2932(source,"ui/ad124/paper_large.png")?"ui/ad124/paper_large.png":
                  ct_eq2932(source,"ui/ad124/dark_paper.png")?"ui/ad124/dark_paper.png":0;
 if(!path)return 0;
 float w=*(float*)(p+0xb8),h=*(float*)(p+0xbc);
 float sw=(float)*(unsigned*)(tex+0x18),sh=(float)*(unsigned*)(tex+0x1c);
 if(!(w>0&&h>0&&w<32768&&h<32768&&sw>0&&sh>0&&sw<16384&&sh<16384))return 0;
 float cw=sw,ch=sw*h/w;
 if(ch>sh){ch=sh;cw=sh*w/h;}
 float crop[6]={(sw-cw)*.5f,(sh-ch)*.5f,cw,ch,0,0};
 /* CTexture is shared by path. A neighboring tiled image may still need
  * repeat sampling. Our crop stays inside [0,1], so retaining repeat is
  * harmless here; clearing it would clamp that other image's paper. */
 unsigned repeat=*(unsigned*)(tex+0x20);
 int changed=ct_image_scale2937(image,1.f,b);
 if(*(unsigned*)(p+0x198)!=7){CT_API2932(0x2ea92c,void(*)(A,unsigned))(image,7);changed=1;}
 if(repeat)*(unsigned*)(tex+0x20)=repeat;
 A frame=clean(*(A*)(p+0x1c0));
 if(frame&&ct_near2932(*(float*)(frame+0x28),crop[0])&&ct_near2932(*(float*)(frame+0x2c),crop[1])&&
    ct_near2932(*(float*)(frame+0x30),crop[2])&&ct_near2932(*(float*)(frame+0x34),crop[3]))return changed;
 if(CT_API2932(0x2ea7b8,int(*)(A,const char*,const float*,int))(image,path,crop,0))changed=1;
 tex=clean(*(A*)(p+0x1b8));if(tex&&repeat)*(unsigned*)(tex+0x20)=repeat;
 return changed;
}
/* Shared by the map-side city/diplomacy owners, which do not use TmpWindow. */
int ad_paper_cover2937(A image,A b){return ct_paper_cover2937(image,b);}
static int ct_frame_edges2937(A frame,A b){
 if(!frame)return 0;
 int changed=0;A node=*(A*)(clean(frame)+0x120);
 for(unsigned count=0;node&&count<16;count++){
  A p=clean(node),next=*(A*)(p+0x138);
  if(ct_kind2932(node,"6CImage")){
   A tex=clean(*(A*)(p+0x1b8));
   const char *path=tex?ct_string2932(tex+0x28):0;
   if(ct_eq2932(path,"ui/ad124/frame_top.png")||ct_eq2932(path,"ui/ad124/frame_bottom.png")||
      ct_eq2932(path,"ui/ad124/frame_left.png")||ct_eq2932(path,"ui/ad124/frame_right.png")){
    changed|=ct_image_scale2937(node,.5f,b);
    if(*(unsigned*)(p+0x198)!=8){CT_API2932(0x2ea92c,void(*)(A,unsigned))(node,8);changed=1;}
   }
  }
  if(next==node)break;node=next;
 }
 return changed;
}
static int ct_local_rect2935(A w,float x,float y,float width,float height,A b){
 if(!w)return 0;A p=clean(w);float m[4]={x,y,0,0};
 if(ct_near2932(*(float*)(p+0x3c),width)&&ct_near2932(*(float*)(p+0x40),height)&&
    ct_near2932(*(float*)(p+0x5c),x)&&ct_near2932(*(float*)(p+0x60),y)&&
    ct_near2932(*(float*)(p+0x64),0.f)&&ct_near2932(*(float*)(p+0x68),0.f)&&
    *(unsigned*)(p+0x54)==0&&*(unsigned*)(p+0x58)==2)return 0;
 CT_API2932(0x2e5c1c,void(*)(A,int))(w,0);CT_API2932(0x2e5c68,void(*)(A,int))(w,2);
 CT_API2932(0x2e4e64,void(*)(A,const float*))(w,m);CT_API2932(0x2e5ce8,void(*)(A,float,float))(w,width,height);return 1;
}
static int ct_world_rect2932(A w,float x,float y,float width,float height,A b){
 if(!w)return 0;
 A parent=clean(*(A*)(clean(w)+0x118));if(!parent)return 0;
 float pw=*(float*)(parent+0xb8),ph=*(float*)(parent+0xbc);
 float sx=pw>0?*(float*)(parent+0xc8)/pw:0,sy=ph>0?*(float*)(parent+0xcc)/ph:0;
 if(!(sx>.05f&&sx<12&&sy>.05f&&sy<12))return 0;
 float m[4]={(x-*(float*)(parent+0xc0))/sx,(y-*(float*)(parent+0xc4))/sy,0,0};width/=sx;height/=sy;
 A p=clean(w);
 if(ct_near2932(*(float*)(p+0x3c),width)&&ct_near2932(*(float*)(p+0x40),height)&&ct_near2932(*(float*)(p+0x5c),m[0])&&ct_near2932(*(float*)(p+0x60),m[1])&&
    ct_near2932(*(float*)(p+0x64),0.f)&&ct_near2932(*(float*)(p+0x68),0.f)&&
    *(unsigned*)(p+0x54)==0&&*(unsigned*)(p+0x58)==2)return 0;
 CT_API2932(0x2e5c1c,void(*)(A,int))(w,0);CT_API2932(0x2e5c68,void(*)(A,int))(w,2);
 CT_API2932(0x2e4e64,void(*)(A,const float*))(w,m);CT_API2932(0x2e5ce8,void(*)(A,float,float))(w,width,height);return 1;
}
static int common_theme2932(A form,A b){
 if(!form)return 0;
 const char *id=ct_string2932(clean(form)+0xd0);
 /* Menu/era/country use the separately approved brown/gold chrome. City is
  * a map-side panel and its owner hides the full-window chrome deliberately. */
 if(!ct_prefix2932(id,"form_")||ct_eq2932(id,"form_main")||ct_eq2932(id,"form_logo")||
    ct_eq2932(id,"form_battle")||ct_eq2932(id,"form_city")||ct_eq2932(id,"form_selectcountry")||
    ct_eq2932(id,"form_conquest")||ct_eq2932(id,"form_conquestcountry")||ct_eq2932(id,"form_selectconquest")||
    ct_prefix2932(id,"form_scenario")||ct_prefix2932(id,"form_domination")||ct_prefix2932(id,"form_history"))return 0;
 if(ct_eq2932(id,"form_generalinfo_tmpform")&&find165(b,form,"ad124_general_page")){
  A legacy=find165(b,form,"tmp_title");
  if(legacy&&*(unsigned char*)(clean(legacy)+0x154)){
   CT_API2932(0x2e5740,void(*)(A,int))(legacy,0);return 1;
  }
  return 0;
 }
 A bg=find165(b,form,"inner_background"),frame=find165(b,form,"inner_title_frame"),title=find165(b,form,"lbl_window_title");
 /* Native custom pages without TmpWindow chrome are styled by their owner. */
 if(!bg||!ct_kind2932(bg,"6CImage"))return 0;
 int changed=ct_texture2932(bg,ct_eq2932(id,"form_country_tech")?"ui/ad124/dark_paper.png":"ui/ad124/paper_large.png",b);
 changed|=ct_paper_cover2937(bg,b);
 if(ct_eq2932(id,"form_country_tech"))changed|=ct_paper_cover2937(find165(b,form,"ad2932_tree_paper"),b);
 if(!find165(b,bg,"ad124_material_frame")){
  static const char parts[]="<GroupBox id=\"ad124_material_frame\" margin=\"0\" touch=\"false\"><Image texture=\"ui/ad124/frame_tl.png\" drawmode=\"stretch\" touch=\"false\" width=\"16\" height=\"16\" halign=\"left\" valign=\"top\" /><Image texture=\"ui/ad124/frame_tr.png\" drawmode=\"stretch\" touch=\"false\" width=\"16\" height=\"16\" halign=\"right\" valign=\"top\" /><Image texture=\"ui/ad124/frame_bl.png\" drawmode=\"stretch\" touch=\"false\" width=\"16\" height=\"16\" halign=\"left\" valign=\"bottom\" /><Image texture=\"ui/ad124/frame_br.png\" drawmode=\"stretch\" touch=\"false\" width=\"16\" height=\"16\" halign=\"right\" valign=\"bottom\" /><Image texture=\"ui/ad124/frame_top.png\" drawmode=\"tile\" scale=\"0.5\" touch=\"false\" height=\"12.0\" margin=\"16,0,16,0\" valign=\"top\" /><Image texture=\"ui/ad124/frame_bottom.png\" drawmode=\"tile\" scale=\"0.5\" touch=\"false\" height=\"12.0\" margin=\"16,0,16,0\" valign=\"bottom\" /><Image texture=\"ui/ad124/frame_left.png\" drawmode=\"tile\" scale=\"0.5\" touch=\"false\" width=\"12.0\" margin=\"0,16,0,16\" halign=\"left\" /><Image texture=\"ui/ad124/frame_right.png\" drawmode=\"tile\" scale=\"0.5\" touch=\"false\" width=\"12.0\" margin=\"0,16,0,16\" halign=\"right\" /></GroupBox>";
  if(create_menu_widget(bg,b,parts,sizeof(parts),"GroupBox"))changed=1;
 }
 changed|=ct_frame_edges2937(find165(b,bg,"ad124_material_frame"),b);
 A titlebg=find165(b,form,"inner_win_title");
 changed|=ct_texture2932(titlebg,"ui/ad124/title_middle.png",b);
 if(ct_kind2932(titlebg,"6CImage")){
  changed|=ct_image_scale2937(titlebg,31.f/45.f,b);
  if(*(unsigned*)(clean(titlebg)+0x198)!=8){CT_API2932(0x2ea92c,void(*)(A,unsigned))(titlebg,8);changed=1;}
 }
 if(titlebg&&!find165(b,titlebg,"ad124_title_caps")){
  static const char caps[]="<GroupBox id='ad124_title_caps' touch='false' margin='0'><Image texture='ui/ad124/title_left.png' drawmode='stretch' width='28' halign='left' touch='false'/><Image texture='ui/ad124/title_right.png' drawmode='stretch' width='28' halign='right' touch='false'/></GroupBox>";
  if(create_menu_widget(titlebg,b,caps,sizeof(caps),"GroupBox"))changed=1;
 }
 changed|=ct_color2932(title,0xffcae8f5u,b);
 if(title&&!ct_eq2932(ct_string2932(clean(title)+0x168),"font_ad124_title")){
  CT_API2932(0x2eb980,void(*)(A,const char*))(title,"font_ad124_title");changed=1;
 }
 if(frame&&title){
  A f=clean(form);float logical=*(float*)(f+0xb8),fw=*(float*)(f+0xc8),fh=*(float*)(f+0xcc);
  float scale=logical>0?fw/logical:0;
  if(scale>.05f&&scale<12&&fw>240*scale&&fh>100*scale){
   float x=*(float*)(f+0xc0),y=*(float*)(f+0xc4);
   changed|=ct_world_rect2932(frame,x,y-12*scale,fw,52*scale,b);
   float hw=fw/scale,tw=hw*.32f;if(tw<176)tw=176;if(tw>250)tw=250;
   changed|=ct_local_rect2935(titlebg,(hw-tw)*.5f,0,tw,31,b);
   changed|=ct_local_rect2935(title,28,0,tw-56,31,b);
   A close=find165(b,form,"inner_winbtn_close");
   if(close&&ct_kind2932(close,"7CButton")){
    changed|=ct_close_art2935(close,b);
    float cx=ct_eq2932(id,"form_country_tech")?hw-44.f:10.f;
    changed|=ct_local_rect2935(close,cx,22,36,36,b);
   }
  }
 }
 return changed;
}
