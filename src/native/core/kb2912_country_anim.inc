/* Country-only runtime images and transitions. All mutable values are in the
 * existing Kb2912 RW reservation; no frame loads assets or scans the manifest. */
static A cty_node(A f,const char *id,int previous,A b){
 if(!previous)return child(f,id,b);
 char key[96];U n=append(key,0,sizeof(key),"kb2912_prev_");
 append(key,n,sizeof(key),id+11); /* all content ids start kb2912_cty_ */
 return child(f,key,b);
}
static int cty_sprite(A image,const char *name,A b){
 if(!image)return 0;
 if(name&&name[0]=='i'&&name[1]=='m'&&name[2]=='a'&&name[3]=='g'&&name[4]=='e'&&name[5]=='/'){
  set_tex(image,name,b);return ptr(image,0x1b8)!=0;
 }
 int (*set)(A,const char*)=(void*)(b+0x2ea954);
 set(image,name&&*name?name:0);
 int ok=ptr(image,0x1c0)||ptr(image,0x1b8);
 /* Five manifest rows use tacticalmap/flag_658.png, while the stock atlas
  * registers that same country's art as flag_658.png. Resolve the namespace
  * alias through the real atlas, without retaining the last country's flag. */
 const char prefix[]="tacticalmap/";U i=0;
 if(!ok&&name){while(prefix[i]&&name[i]==prefix[i])i++;if(!prefix[i]){
  set(image,name+i);ok=ptr(image,0x1c0)||ptr(image,0x1b8);
 }}
 return ok;
}
/* KBXM accepts both portrait stems and paths. Resolve that contract before
 * calling the engine: its extension parser throws on extensionless paths.
 * Keep existing explicit paths and extensions; stems name generalphoto PNGs. */
__attribute__((noinline)) int kb_portrait_path2935(char *out,U cap,const char *photo){
 if(!out||!cap)return 0;
 out[0]=0;if(!photo||!*photo)return 0;
 U n=0,slash=0,dot=0;
 for(;photo[n];n++){
  if(n>=cap-1)return 0;
  if(photo[n]=='/'){slash=n+1;dot=0;}
  else if(photo[n]=='.')dot=n+1;
 }
 if(slash==n)return 0;
 const char *prefix="image/generalphoto/";
 if(slash)prefix="image/";
 if(n>=6&&photo[0]=='i'&&photo[1]=='m'&&photo[2]=='a'&&photo[3]=='g'&&photo[4]=='e'&&photo[5]=='/')prefix="";
 U p=0;while(prefix[p])p++;
 if(dot==n)return 0;
 U extra=dot?0:4;if(p+n+extra>=cap)return 0;
 U at=append(out,0,cap,prefix);at=append(out,at,cap,photo);
 if(extra)append(out,at,cap,".png");
 return 1;
}
static void cty_photo(A image,const char *photo,const char *flag,A b){
 if(!image)return;
 if(photo&&*photo){
  char path[256];
  if(kb_portrait_path2935(path,sizeof(path),photo)){
   set_tex(image,path,b);
   if(ptr(image,0x1b8))return;
  }
 }
 /* Missing historical art gets the stock anonymous commander, not a blank
  * panel or an unrelated named ruler. Known leader names remain intact. */
 set_tex(image,"image/generalphoto/大众脸6.png",b);
 if(!ptr(image,0x1b8))cty_sprite(image,flag,b);
}
static void cty_fit_photo(A image,A b){
 if(!image)return;
 A parent=ptr(image,0x118),texture=ptr(image,0x1b8);
 if(!parent)return;
 float pw=*(float*)(parent+0x3c),ph=*(float*)(parent+0x40),w=1.f,h=1.f;
 if(texture){w=(float)word(texture,0x18);h=(float)word(texture,0x1c);}
 if(!(pw>0.f&&ph>0.f&&w>0.f&&h>0.f))return;
 float sc=pw/w;if(ph/h<sc)sc=ph/h;
 /* A country without a portrait uses its own flag, not the previous ruler. */
 if(!texture)sc*=0.6f;
 set_size(image,w*sc,h*sc,b);
 set_margin(image,(pw-w*sc)*0.5f,(ph-h*sc)*0.5f,b);
}
static A cty_now_ms(A b){
 long ts[2]={0,0};
 if(((int(*)(int,long*))(b+0x159520))(1,ts)!=0||ts[0]<0)return 0;
 return (A)ts[0]*1000ul+(A)ts[1]/1000000ul;
}
static float cty_clamp(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}
static float cty_abs(float x){return x<0.f?-x:x;}
static float cty_progress(A now,A start,float duration){
 if(!now||now<start)return 1.f;
 return cty_clamp((float)(now-start)/duration,0.f,1.f);
}
static float cty_ease(float p){return p*p*(3.f-2.f*p);}
static float cty_ease_io(float p){
 if(p<0.5f)return 4.f*p*p*p;
 float q=-2.f*p+2.f;return 1.f-q*q*q*0.5f;
}
static void cty_layers(KbCountryAnim2912 *a,float current,A b){
 a->fade_alpha=current;
 U i;for(i=0;i<3;i++){
  /* Stock SetAlpha assigns recursively, it does not multiply ancestry. */
  set_alpha(a->current[i],a->page_alpha*current);
  set_alpha(a->previous[i],a->page_alpha*(1.f-current));
  visible(a->previous[i],current<1.f,b);
 }
}
static void cty_page_alpha(KbCountryAnim2912 *a,float page,A b){
 a->page_alpha=page;set_alpha(a->page,page);
 cty_layers(a,a->fade_alpha,b);
 /* Preserve unavailable-country dimming after the recursive page fade. */
 U i;for(i=0;i<66;i++)if(a->flag_cells[i])
  set_alpha(a->flag_cells[i],page*a->flag_factors[i]);
 set_alpha(a->start,page*a->start_factor);
}
static void cty_cancel(Kb2912 *s){
 s->cty_anim.animating=0;s->cty_anim.entering=0;s->cty_anim.initialized=0;
 s->cty_anim.scene=0;s->cty_anim.form=0;s->cty_form=0;
}
static void cty_cache(Kb2912 *s,A scene,A form,A b){
 KbCountryAnim2912 *a=&s->cty_anim;U i;
 if(a->scene==scene&&a->form==form)return;
 for(i=0;i<sizeof(*a);i++)((unsigned char*)a)[i]=0;
 a->scene=scene;a->form=form;a->page=child(form,"kb2912_cty_page",b);
 a->start=child(form,"kb2912_cty_start",b);a->start_factor=1.f;
 a->current[0]=child(form,"kb2912_cty_left_content",b);
 a->current[1]=child(form,"kb2912_cty_middle_content",b);
 a->current[2]=child(form,"kb2912_cty_traits_content",b);
 a->previous[0]=child(form,"kb2912_prev_left_content",b);
 a->previous[1]=child(form,"kb2912_prev_middle_content",b);
 a->previous[2]=child(form,"kb2912_prev_traits_content",b);
 a->map=child(form,"kb2912_map_base",b);a->clip=child(form,"kb2912_map_clip",b);
 a->marker=child(form,"kb2912_map_marker",b);
 a->capname=child(form,"kb2912_map_capname",b);
 a->capname_bg=child(form,"kb2912_map_capname_bg",b);
 a->portrait=child(form,"kb2912_cty_portrait",b);
 a->previous_portrait=child(form,"kb2912_prev_portrait",b);
 a->desc[0]=child(form,"kb2912_cty_desc",b);a->desc[1]=child(form,"kb2912_prev_desc",b);
 a->desc_scroll[0]=child(form,"kb2912_cty_desc_scroll",b);
 a->desc_scroll[1]=child(form,"kb2912_prev_desc_scroll",b);
 a->zoom=a->from_zoom=1.f;a->page_alpha=a->fade_alpha=1.f;
 cty_layers(a,1.f,b);
}
static void cty_map_layout(KbCountryAnim2912 *a,A b){
 if(!a->map||!a->clip||!a->initialized)return;
 float cw=*(float*)(a->clip+0x3c),ch=*(float*)(a->clip+0x40);
 if(!(cw>0.f&&ch>0.f&&a->map_w>0.f&&a->map_h>0.f&&a->view_w>0.f&&a->view_h>0.f))return;
 float sc=cw/a->view_w;if(ch/a->view_h<sc)sc=ch/a->view_h;
 float cover=cw/a->map_w;if(ch/a->map_h>cover)cover=ch/a->map_h;
 sc*=a->zoom;if(sc<cover)sc=cover;
 float halfw=cw/(2.f*sc),halfh=ch/(2.f*sc);
 float x=cty_clamp(a->x,halfw,a->map_w-halfw);
 float y=cty_clamp(a->y,halfh,a->map_h-halfh);
 set_size(a->map,a->map_w*sc,a->map_h*sc,b);
 set_margin(a->map,cw*0.5f-x*sc,ch*0.5f-y*sc,b);
 visible(a->marker,!a->marker_hidden,b);
 visible(a->capname,!a->marker_hidden&&a->has_capname,b);
 visible(a->capname_bg,!a->marker_hidden&&a->has_capname,b);
 if(a->marker&&!a->marker_hidden){
  float mw=*(float*)(a->marker+0x3c),mh=*(float*)(a->marker+0x40);
  set_margin(a->marker,cw*0.5f+(a->capital_x-x)*sc-mw*0.5f,
             ch*0.5f+(a->capital_y-y)*sc-mh*0.5f,b);
  if(a->capname&&a->has_capname){
   float pad=cw/372.f*4.f;
   float nh=*(float*)(a->capname+0x40),nw=a->capname_width;
   float bh=nh+pad,bw=nw+pad*2.f;
   if(bw>cw)bw=cw;
   float nx=cw*0.5f+(a->capital_x-x)*sc+mw*0.75f;
   float ny=ch*0.5f+(a->capital_y-y)*sc-bh*0.5f;
   nx=cty_clamp(nx,0.f,cw-bw);ny=cty_clamp(ny,0.f,ch-bh);
   set_margin(a->capname_bg,nx,ny,b);set_size(a->capname_bg,bw,bh,b);
   set_margin(a->capname,nx+pad,ny+pad*0.5f,b);set_size(a->capname,bw-pad*2.f,nh,b);
  }
 }
}
static void cty_reset_name2932(A form,A b){
 era_font(cty_node(form,"kb2912_cty_name",0,b),"font_text_3",b);
 era_font(cty_node(form,"kb2912_cty_name",1,b),"font_text_3",b);
}
static void cty_dynamic_layout(Kb2912 *s,A b){
 KbCountryAnim2912 *a=&s->cty_anim;
 cty_fit_photo(a->portrait,b);cty_fit_photo(a->previous_portrait,b);
 /* Selection and viewport changes start from the approved heading face,
  * including when a wide tablet follows a narrow phone window. */
 cty_reset_name2932(a->form,b);
 /* Text is measured after Arrange, once per changed selection/viewport. */
 a->fit_dirty=1;
 if(a->capname&&!a->capname_width)a->capname_width=*(float*)(a->capname+0x3c);
 cty_map_layout(a,b);
}
static void cty_step(Kb2912 *s,A now,A b){
 KbCountryAnim2912 *a=&s->cty_anim;
 if(!a->initialized)return;
 if(a->entering){
  float q=cty_progress(now,a->enter_ms,300.f);cty_page_alpha(a,cty_ease(q),b);
  if(q>=1.f)a->entering=0;
 }
 if(a->animating){
  float q=cty_progress(now,a->start_ms,1800.f),p=cty_ease_io(q);
  a->x=a->from_x+(a->to_x-a->from_x)*p;
  a->y=a->from_y+(a->to_y-a->from_y)*p;
  /* Bounded sine-shaped hump: exact endpoints and midpoint, no libm import. */
  float k=p*(1.f-p),hump=16.f*k/(5.f-4.f*k);
  a->zoom=a->from_zoom+(1.f-a->from_zoom)*p-(1.f-a->zoom_min)*hump;
  if(a->zoom<0.26f)a->zoom=0.26f;
  cty_layers(a,cty_ease(cty_progress(now,a->start_ms,500.f)),b);
  cty_map_layout(a,b);
  if(q>=1.f){a->animating=0;a->zoom=1.f;}
 }
}
static void cty_finish_transition(A scene,A b){
 Kb2912 *s=st(b);KbCountryAnim2912 *a=&s->cty_anim;
 if(!scene||a->scene!=scene||a->form!=ptr(scene,0x60))return;
 a->animating=a->entering=0;a->x=a->to_x;a->y=a->to_y;a->zoom=1.f;
 cty_page_alpha(a,1.f,b);cty_layers(a,1.f,b);cty_map_layout(a,b);
}

#include "ad_country_sheet_geometry.h"

/* The label and its paper belong to the existing full-map button. Both express margins in the
 * button's local coordinates. Bounds come from Arrange after safe-area and aspect fitting. */
static int cw_fit_map_tag(A form,A b){
 A link=child(form,"kb2912_cty_map_open",b);
 A tag=child(link,"kb2912_cty_map_open_tag",b),label=child(link,"kb2912_cty_map_open_lbl",b);
 if(!link||!tag||!label)return 0;
 float w=*(float*)(link+0x3c),h=*(float*)(link+0x40),scale=w/396.f;
 float tw=*(float*)(tag+0x3c),th=*(float*)(tag+0x40);
 if(!(scale>0.f&&h>=th&&w>=tw))return 0;
 float left=cw_inside_edge(w,tw,12.f*scale),top=cw_inside_edge(h,th,9.f*scale);
 int changed=0;A nodes[2]={tag,label};
 for(unsigned i=0;i<2;i++){
  A p=nodes[i];if(cty_abs(*(float*)(p+0x5c)-left)>.05f||cty_abs(*(float*)(p+0x60)-top)>.05f){
   set_margin4(p,left,top,0.f,0.f,b);changed=1;
  }
 }
 return changed;
}

#include "picker_footer2928.inc"

/* Keep a long country name in its own title box, above the ruler/stat rows.
 * CLabel::SetFont only dirties its glyph cache; Measure must run before the
 * height getter is meaningful. The first face that fits is retained, so
 * ordinary short names keep the approved typography and long names can wrap
 * into two lines instead of painting over the following metadata. */
static int cty_name_fit2932(A form,int previous,A b){
 A name=cty_node(form,"kb2912_cty_name",previous,b);if(!name)return 0;
 float room[2]={*(float*)(name+0x3c),*(float*)(name+0x40)};
 if(!(room[0]>0.f&&room[1]>0.f))return 0;
 float high=((float(*)(A))(b+0x2ebbb8))(name);
 if(!(high>room[1]+.1f&&high<32768.f))return 0;
 int changed=0;
 /* Contiguous text avoids LTO synthesizing absolute string-pointer tables
  * in the injected image, whose addresses must stay position-independent. */
 static const char fonts[][15]={"font_kb_cty_21","font_kb_cty_18",
     "font_kb_cty_15","font_kb_cty_13","font_kb_cty_11"};
 for(U i=0;i<sizeof(fonts)/sizeof(*fonts);i++){
  era_font(name,fonts[i],b);changed=1;
  ((void(*)(A,const float*))(b+0x2e5f0c))(name,room);
  ((void(*)(A,const float*,int))(b+0x2e6168))(name,room,0);
  high=((float(*)(A))(b+0x2ebbb8))(name);
  if(high>0.f&&high<=room[1]+.1f)break;
 }
 return changed;
}

/* Runs in forms165's existing post-Arrange fit chain. Label glyph layouts are
 * now wrapped at their actual width and density; idle frames take the guard. */
__attribute__((used)) int country_fit2912(A form,A b){
 Kb2912 *s=st(b);KbCountryAnim2912 *a=&s->cty_anim;
 int changed=picker_fit(form,b);
 /* CWidget::Load folds PHONE_X unsafe margins into each widget's stored
  * margin. Two nested full-window layers therefore clipped 62 canvas units
  * (91px at1280x573). Only the backdrop/hit surface ignores those margins;
  * apply_contain still places every interactive control inside read_insets.
  * Do this at native Arrange as well as in XML, including reused forms. */
 if(form&&child(form,"kb2915_country_surface",b)){
  static const char ids[][32]={"kb2915_country_surface","kb2912_cty_page",
   "kb2912_cty_bg_crop","kb2912_cty_dim","kb2912_cty_bg","kb2912_cty_mask"};
  for(U j=0;j<sizeof(ids)/sizeof(*ids);j++){
   A p=child(form,ids[j],b);if(!p)continue;
   if(*(float*)(p+0x5c)!=0.f||*(float*)(p+0x60)!=0.f||
      *(float*)(p+0x64)!=0.f||*(float*)(p+0x68)!=0.f){
    set_margin4(p,0.f,0.f,0.f,0.f,b);changed=1;
   }
  }
 }
 if(!form||s->cty_form!=form||a->form!=form||!a->initialized||!a->fit_dirty||!is_on(a->page))return changed;
 a->fit_dirty=0;U i;
 changed|=cty_name_fit2932(form,0,b);
 changed|=cty_name_fit2932(form,1,b);
 for(i=0;i<2;i++){
  A desc=a->desc[i],scroll=a->desc_scroll[i];if(!desc||!scroll)continue;

  float width=*(float*)(scroll+0x3c),sc=width/316.f;
  float height=((float(*)(A))(b+0x2ebbb8))(desc);
  if(!(height>0.f&&height<32768.f&&sc>0.f))continue;
  /* A single-line label in the released form uses the exact same font as the wrapped copy.
   * Measure its real line height for the active language and density. */
  A sample=child(form,i?"kb2912_prev_leader_key":"kb2912_cty_leader_key",b);
  A heading=child(form,i?"kb2912_prev_pick_head":"kb2912_cty_pick_head",b);
  float line=sample?((float(*)(A))(b+0x2ebbb8))(sample):0.f,room=94.f*sc;
  if(heading){float free=*(float*)(heading+0x60)-*(float*)(scroll+0x60)-4.f*sc;
   if(free<room)room=free;}
  float shown=cw_complete_lines(room,line,height);
  if(shown>0.f&&cty_abs(*(float*)(scroll+0x40)-shown)>.05f){set_size(scroll,width,shown,b);changed=1;}
  if(shown<=0.f)shown=*(float*)(scroll+0x40);
  if(height<shown)height=shown;
  if(cty_abs(*(float*)(desc+0x3c)-width)>.05f||cty_abs(*(float*)(desc+0x40)-height)>.05f){
   set_size(desc,width,height,b);changed=1;
  }

 }
 if(a->capname&&a->has_capname){
  float width=((float(*)(A))(b+0x2ebb40))(a->capname);
  if(width>0.f&&cty_abs(width-a->capname_width)>0.05f){
   a->capname_width=width;cty_map_layout(a,b);changed=1;
  }
 }
 changed|=cw_fit_map_tag(form,b);
 changed|=picker_footer_fit2928(form,b);
 changed|=cty_traits_fit(s,b,0);
 return changed;
}
