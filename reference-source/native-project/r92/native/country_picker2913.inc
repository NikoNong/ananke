/* Reuse the live stock conquest map when explicitly opened from the opaque
 * country page. Native map-input guards isolate all other country UI states.
 * Selection never arms country_request52 or calls the battle-start entry. */
#define PICKER_MAP2913 1u
#define PICKER_LIST2913 2u
#define PICKER_FACTION2913 3u
#define PICKER_VTABLE2913 0x8cdae8ul

static int picker_english(A b){return *(const unsigned char*)(b+JL_PLATE_LANG110)==2;}
static void picker_labels(A form,A b){
 int en=picker_english(b);
#define PICKER_TEXT2913(id,zh,english) text_raw(child(form,id,b),en?english:zh,b)
 PICKER_TEXT2913("kb2912_cty_map_open_lbl","地图选国","Map");
 PICKER_TEXT2913("kb2912_cty_list_open_lbl","国家列表","Countries");
 PICKER_TEXT2913("kb2912_picker_cancel_lbl","返回国家","Back");
 PICKER_TEXT2913("kb2912_picker_hint","点击地图选择国家","Select a country on the map");
 PICKER_TEXT2913("kb2912_picker_list_title","国家列表","Countries");
 PICKER_TEXT2913("kb2912_picker_list_cancel_lbl","关闭","Close");
 PICKER_TEXT2913("kb2912_picker_list_hint","上下滑动查看全部国家","Scroll to view all countries");
 PICKER_TEXT2913("kb2912_picker_list_star_hint","★ 推荐","Recommended");
 PICKER_TEXT2913("kb2912_faction_title","派系详情","Faction details");
 PICKER_TEXT2913("kb2912_faction_close_lbl","关闭","Close");
 PICKER_TEXT2913("kb2912_faction_hint","上下滑动查看完整说明","Scroll for full rules");
#undef PICKER_TEXT2913
}
static void picker_forget(Kb2912 *s){
 unsigned char *p=(void*)&s->picker;
 for(U i=0;i<offsetof(KbCountryPicker2913,vt);i++)p[i]=0;
}
static int picker_context(Kb2912*s,A scene,A kernel,A b){
 KbCountryPicker2913*p=&s->picker;Ui50*u=(void*)(b+UI50_OFFSET);
 /* Check the epoch/owner before following any previously stored scene node. */
 if(!scene||scene!=p->scene||!kernel||kernel!=p->kernel||!p->form||
    u->country_owner52!=scene||u->country_epoch52!=p->epoch||
    s->selected_era!=p->era||u->country_mode52!=p->era||
    s->cty_form!=p->form||s->cty_anim.scene!=scene)return 0;
 return ptr(scene,8)==kernel&&ptr(scene,0x60)==p->form&&word(scene,0x294)==p->era;
}
/* Guard the actual scene handlers, including the secondary mouse-wheel
 * implementation. These handlers only manipulate the world map; GUI input
 * remains in the normal form dispatcher and its ScrollViewers. */
static int picker_blocks_map2915(A scene,A kernel,A b){
 Kb2912*s=st(b);KbCountryPicker2913*p=&s->picker;
 if(scene==p->scene+0x28)scene=p->scene;
 if(!picker_context(s,scene,kernel,b))return 0;
 return p->mode!=PICKER_MAP2913;
}
extern void country_down_stock2915(A,A,U,float,float);
extern void country_move_stock2915(A,A,U,float,float);
extern void country_up_stock2915(A,A,U,float,float);
extern void country_wheel_stock2915(A,A,U,float,float);
extern void country_wheel_secondary_stock2915(A,A,U,float,float);
#define MAP_HANDLER2915(name) \
 __attribute__((used)) void kb2915_country_##name(A scene,A kernel,U finger,float x,float y){ \
  if(picker_blocks_map2915(scene,kernel,ui_base50()))return; \
  country_##name##_stock2915(scene,kernel,finger,x,y); \
 }
MAP_HANDLER2915(down) MAP_HANDLER2915(move) MAP_HANDLER2915(up)
MAP_HANDLER2915(wheel) MAP_HANDLER2915(wheel_secondary)
#undef MAP_HANDLER2915

static void picker_reset_map_gesture(A scene,A b){
 if(ptr(scene,0x2e0))((void(*)(A))(b+0x2bdc9c))(scene);
 else{*(unsigned short*)(scene+0x274)=0;*(A*)(scene+0x288)=0;}
}
/* The source list is virtualized. Persist its logical row, not a pointer
 * to one of its ten recycled widgets or a pixel offset from the old density. */
__attribute__((noinline,section(".textpresentation2928"))) static float list_anchor08(Kb2912*s,int capture){
 KbCountryPicker2913 *p=&s->picker;
 if(!p->era||p->era!=s->countryReturn08.era||p->kernel!=s->countryReturn08.kernel)return 0;
 U n=0;const KbCountry *rows=countries(s,era_by_id(s,p->era),&n);
 if(!rows||!n)return 0;
 if(capture){
  if(!p->scroll||!(p->row_height>0.f)||p->scroll_reset)return 0;
  float y=*(float*)(p->scroll+0x23c),logical=-y/p->row_height;
  if(!(logical>=0.f&&logical<(float)n))return 0;
  U index=(U)logical;s->countryReturn08.listRow=rows[index].row_id;
  s->countryReturn08.fraction=logical-(float)index;
 }else if(s->countryReturn08.listRow){
  for(U i=0;i<n;i++)if(rows[i].row_id==s->countryReturn08.listRow)
   return (float)i+s->countryReturn08.fraction;
 }
 return 0;
}
static void picker_show(Kb2912*s,U mode,A b){
 KbCountryPicker2913*p=&s->picker;A f=p->form;
 if(p->mode==PICKER_LIST2913&&p->mode!=mode)list_anchor08(s,1);
 if(p->mode!=mode)picker_reset_map_gesture(p->scene,b);
 p->mode=mode;
 int country_visible=mode!=PICKER_MAP2913&&!(mode==PICKER_LIST2913&&p->return_mode==PICKER_MAP2913);
 visible(child(f,"kb2915_country_surface",b),country_visible,b);
 visible(child(f,"tmp_body",b),0,b);visible(child(f,"tmp_title",b),0,b);
 visible(child(f,"country147_overlay",b),0,b);
 visible(child(f,"kb2912_cty_page",b),country_visible,b);
 visible(p->map_root,mode==PICKER_MAP2913||(mode==PICKER_LIST2913&&p->return_mode==PICKER_MAP2913),b);
 visible(p->list_root,mode==PICKER_LIST2913,b);
 visible(p->faction_root,mode==PICKER_FACTION2913,b);
}
static void picker_snapshot(Kb2912*s){
 KbCountryPicker2913*p=&s->picker;
 p->saved_page=s->page;p->saved_cell=s->selected_cell;
 p->saved_country=ptr(p->scene,0x2a0);
}
static void picker_rows(Kb2912*s,A b,int force){
 KbCountryPicker2913*p=&s->picker;
 if(p->mode!=PICKER_LIST2913||!p->scroll||!p->list||!(p->row_height>0.f))return;
 const KbEra*era=era_by_id(s,p->era);U count=0;const KbCountry*cs=countries(s,era,&count);
 if(!cs)return;p->count=count;
 if(p->scroll_reset){
  float cur=*(float*)(p->scroll+0x23c),target=-p->top_row*p->row_height;
  float delta[2]={0.f,cur-target};
  ((void(*)(A,float*,int))(b+0x2ee1e0))(p->scroll,delta,1);
  p->scroll_reset=0;force=1;
 }
 float y=*(float*)(p->scroll+0x23c);if(!(y<=0.f&&y>-1000000.f))y=0.f;
 U first=(U)(-y/p->row_height);if(first)first--;if(first>=count)first=count?count-1:0;
 p->first=first;
 for(U i=0;i<COUNTRY_PICKER_ROWS2913;i++){
  U index=first+i;A button=p->rows[i][0];
  if(!force&&p->bound[i]==index+1u)continue;
  p->bound[i]=index+1u;visible(button,index<count,b);
  if(index>=count){text_raw(p->rows[i][2],"",b);continue;}
  const KbCountry*row=cs+index;char path[96],key[64];
  set_margin4(button,0.f,(float)index*p->row_height,0.f,0.f,b);
  set_size(button,p->row_width,p->row_height,b);
  flag_path(path,sizeof(path),row);cty_sprite(p->rows[i][1],path,b);
  keynum(key,sizeof(key),"country_",row->country_id);const char*name=frontier_menu_name2926(row->conquest_id,row->country_id,key,b);
  text_raw(p->rows[i][2],name&&*name?name:picker_english(b)?"Unnamed country":"未命名国家",b);
  visible(p->rows[i][3],((row->flags>>10)&7u)!=0,b);
  set_alpha(button,(row->flags&START_BLOCKED)?0.45f:1.f);
 }
}
static void picker_layout(Kb2912*s,A b,int preserve_scroll){
 KbCountryPicker2913*p=&s->picker;
 if(!picker_context(s,p->scene,p->kernel,b))return;
 if(preserve_scroll&&p->mode==PICKER_LIST2913&&p->row_height>0.f){
  float y=*(float*)(p->scroll+0x23c);p->top_row=y<0.f?-y/p->row_height:0.f;
 }
 apply_contain(p->map_block,1176.f,662.f,b);
 apply_contain(p->list_block,1176.f,662.f,b);
 apply_contain(p->faction_block,1176.f,662.f,b);
 p->row_height=p->rows[0][0]?*(float*)(p->rows[0][0]+0x40):0.f;
 p->row_width=p->scroll?*(float*)(p->scroll+0x3c):0.f;
 if(p->row_height>0.f&&p->row_width>0.f){
  U n=0;countries(s,era_by_id(s,p->era),&n);p->count=n;
  set_size(p->list,p->row_width,(float)(n?n:1)*p->row_height,b);
  char count_text[48];int en=picker_english(b);U at=append(count_text,0,sizeof(count_text),en?"":"共");
  at=number(count_text,at,sizeof(count_text),n);append(count_text,at,sizeof(count_text),en?" countries":"个国家");
  text_raw(child(p->form,"kb2912_picker_list_count",b),count_text,b);
  p->scroll_reset=1;
 }
 if(p->mode==PICKER_FACTION2913)p->fit_dirty=1;
 if(preserve_scroll&&p->mode)picker_reset_map_gesture(p->scene,b);
 for(U i=0;i<COUNTRY_PICKER_ROWS2913;i++)p->bound[i]=~0u;
}
static int picker_choose_index(Kb2912*s,U index,A b,U map_actor_plus){
 KbCountryPicker2913*p=&s->picker;
 if(!picker_context(s,p->scene,p->kernel,b)||!p->mode)return 0;
 U n=0;const KbCountry*cs=countries(s,era_by_id(s,p->era),&n);
 if(!cs||index>=n)return 0;
 p->victory_row2928=map_actor_plus?cs[index].row_id:0;
 p->victory_actor_plus2928=map_actor_plus;
 /* Unavailable rows may be inspected; fill_country keeps Start disabled.
  * The native setting/live-Country validation still runs on actual Start. */
 U slot=cty_grid_slot(s,index);s->page=slot/PER_PAGE;s->selected_cell=slot%PER_PAGE;
 picker_show(s,0,b);picker_reset_map_gesture(p->scene,b);
 fill_country(p->scene,b);return 1;
}
static void picker_cancel(A kernel,A event,A scene){
 (void)event;A b=ui_base50();Kb2912*s=st(b);KbCountryPicker2913*p=&s->picker;
 if(!picker_context(s,scene,kernel,b)||!p->mode)return;
 if(p->mode==PICKER_LIST2913&&p->return_mode==PICKER_MAP2913){picker_show(s,PICKER_MAP2913,b);return;}
 s->page=p->saved_page;s->selected_cell=p->saved_cell;
 *(A*)(scene+0x2a0)=p->saved_country;
 picker_show(s,0,b);picker_reset_map_gesture(scene,b);cty_finish_transition(scene,b);
}
__attribute__((used)) int kb2913_country_picker_back(A scene,A kernel,A b){
 Kb2912*s=st(b);if(!picker_context(s,scene,kernel,b)||!s->picker.mode)return 0;
 picker_cancel(kernel,0,scene);return 1;
}
static void picker_map_open(A kernel,A event,A scene){
 (void)event;A b=ui_base50();Kb2912*s=st(b);KbCountryPicker2913*p=&s->picker;
 if(!picker_context(s,scene,kernel,b)||p->mode)return;
 cty_finish_transition(scene,b);picker_snapshot(s);p->return_mode=0;
 text_raw(child(p->form,"kb2912_picker_hint",b),
          picker_english(b)?"Select a country on the map":"点击地图选择国家",b);
 picker_reset_map_gesture(scene,b);picker_show(s,PICKER_MAP2913,b);picker_layout(s,b,0);
}
static void picker_list_open(A kernel,A event,A scene){
 (void)event;A b=ui_base50();Kb2912*s=st(b);KbCountryPicker2913*p=&s->picker;
 if(!picker_context(s,scene,kernel,b)||(p->mode&&p->mode!=PICKER_MAP2913))return;
 cty_finish_transition(scene,b);if(!p->mode)picker_snapshot(s);
 p->return_mode=p->mode;p->top_row=list_anchor08(s,0);picker_show(s,PICKER_LIST2913,b);picker_layout(s,b,0);
 ((void(*)(A))(b+0x2e7e00))(p->form);picker_rows(s,b,1);
}
static void picker_faction_open(A kernel,A event,A scene){
 (void)event;A b=ui_base50();Kb2912*s=st(b);KbCountryPicker2913*p=&s->picker;
 if(!picker_context(s,scene,kernel,b)||p->mode)return;
 const KbCountry*row=current_row(s,0);if(!row)return;
 char rule_title[128],body[8192];const char *heading=0;
 const char *title=picker_details2928(s,row,picker_english(b),&heading,rule_title,sizeof(rule_title),body,sizeof(body));
 if(!title)return;
 cty_finish_transition(scene,b);picker_snapshot(s);p->return_mode=0;
 text_raw(child(p->form,"kb2912_faction_title",b),heading,b);
 text_raw(child(p->form,"kb2912_faction_name",b),title,b);text_raw(p->faction_text,body,b);
 picker_show(s,PICKER_FACTION2913,b);picker_layout(s,b,0);p->fit_dirty=1;
 ((void(*)(A))(b+0x2e7e00))(p->form);
 float delta[2]={0.f,*(float*)(p->faction_scroll+0x23c)};
 ((void(*)(A,float*,int))(b+0x2ee1e0))(p->faction_scroll,delta,1);
}
static void picker_row(A kernel,A scene,U visible_index){
 A b=ui_base50();Kb2912*s=st(b);KbCountryPicker2913*p=&s->picker;
 if(!picker_context(s,scene,kernel,b)||p->mode!=PICKER_LIST2913||visible_index>=COUNTRY_PICKER_ROWS2913)return;
 U value=p->bound[visible_index];if(!value||value==~0u)return;
 picker_choose_index(s,value-1,b,0);
}
#define PICKER_ROW_CB2913(I) static void picker_row##I(A k,A e,A scene){(void)e;picker_row(k,scene,I);}
PICKER_ROW_CB2913(0) PICKER_ROW_CB2913(1) PICKER_ROW_CB2913(2) PICKER_ROW_CB2913(3) PICKER_ROW_CB2913(4)
PICKER_ROW_CB2913(5) PICKER_ROW_CB2913(6) PICKER_ROW_CB2913(7) PICKER_ROW_CB2913(8) PICKER_ROW_CB2913(9)
#undef PICKER_ROW_CB2913
static void picker_release_scene(A scene,A b){
 Kb2912*s=st(b);KbCountryPicker2913*p=&s->picker;
 if(ptr(scene,0)==(A)(p->vt+2))*(A*)scene=b+PICKER_VTABLE2913;
 if(p->scene==scene){if(p->mode==PICKER_LIST2913&&ptr(scene,0x60)==p->form)list_anchor08(s,1);picker_forget(s);}
 if(s->cty_anim.scene==scene)cty_cancel(s);
 country_close52((void*)scene,b);
}
static void picker_close_scene(A scene){A b=ui_base50();picker_release_scene(scene,b);((void(*)(A))(b+0x2bdf68))(scene);}
static void picker_destroy_scene(A scene){A b=ui_base50();picker_release_scene(scene,b);((void(*)(A))(b+0x2bcda4))(scene);}
static void picker_delete_scene(A scene){A b=ui_base50();picker_release_scene(scene,b);((void(*)(A))(b+0x2bce00))(scene);}
static void picker_bind(A scene,A b){
 Kb2912*s=st(b);KbCountryPicker2913*p=&s->picker;A form=ptr(scene,0x60),old=ptr(scene,0);
 if(!form||!child(form,"kb2912_country_picker",b)||!child(form,"kb2912_country_list",b))return;
 if(old!=b+PICKER_VTABLE2913&&old!=(A)(p->vt+2))return;
 picker_forget(s);p->scene=scene;p->kernel=ptr(scene,8);p->form=form;p->era=word(scene,0x294);
 p->epoch=((Ui50*)(b+UI50_OFFSET))->country_epoch52;
 if(p->era==s->countryReturn08.era&&p->kernel==s->countryReturn08.kernel){
  p->victory_row2928=s->countryReturn08.selectedRow;p->victory_actor_plus2928=s->countryReturn08.actorPlus;
 }
 const A*source=(const A*)(b+PICKER_VTABLE2913);
 for(U i=0;i<27;i++)p->vt[i]=source[(int)i-2];
 p->vt[2]=(A)picker_destroy_scene;p->vt[3]=(A)picker_delete_scene;p->vt[10]=(A)picker_close_scene;
 *(A*)scene=(A)(p->vt+2);
 p->map_root=child(form,"kb2912_country_picker",b);p->map_block=child(form,"kb2912_picker_map_block",b);
 p->list_root=child(form,"kb2912_country_list",b);p->list_block=child(form,"kb2912_picker_list_block",b);
 p->scroll=child(form,"kb2912_picker_list_scroll",b);p->list=child(form,"kb2912_picker_list",b);
 p->faction_root=child(form,"kb2912_faction_detail",b);p->faction_block=child(form,"kb2912_faction_block",b);
 p->faction_scroll=child(form,"kb2912_faction_scroll",b);p->faction_text=child(form,"kb2912_faction_text",b);
 for(U i=0;i<COUNTRY_PICKER_ROWS2913;i++){
  char key[64];keynum(key,sizeof(key),"kb2912_picker_row_",i);p->rows[i][0]=child(form,key,b);
  keynum(key,sizeof(key),"kb2912_picker_flag_",i);p->rows[i][1]=child(form,key,b);
  keynum(key,sizeof(key),"kb2912_picker_name_",i);p->rows[i][2]=child(form,key,b);
  keynum(key,sizeof(key),"kb2912_picker_star_",i);p->rows[i][3]=child(form,key,b);p->bound[i]=~0u;
 }
 bind(scene,"kb2912_cty_map_open",picker_map_open,b);bind(scene,"kb2912_cty_list_open",picker_list_open,b);
 bind(scene,"kb2912_picker_cancel",picker_cancel,b);bind(scene,"kb2912_picker_list_cancel",picker_cancel,b);
 bind(scene,"kb2912_picker_list_mask",picker_cancel,b);bind(scene,"kb2912_cty_ops",picker_faction_open,b);
 bind(scene,"kb2912_faction_close",picker_cancel,b);bind(scene,"kb2912_faction_mask",picker_cancel,b);
#define PICKER_BIND_ROW2913(I) bind(scene,"kb2912_picker_row_" #I,picker_row##I,b)
 PICKER_BIND_ROW2913(0);PICKER_BIND_ROW2913(1);PICKER_BIND_ROW2913(2);PICKER_BIND_ROW2913(3);PICKER_BIND_ROW2913(4);
 PICKER_BIND_ROW2913(5);PICKER_BIND_ROW2913(6);PICKER_BIND_ROW2913(7);PICKER_BIND_ROW2913(8);PICKER_BIND_ROW2913(9);
#undef PICKER_BIND_ROW2913
 picker_labels(form,b);picker_show(s,0,b);picker_layout(s,b,0);
}
static int picker_fit(A form,A b){
 Kb2912*s=st(b);KbCountryPicker2913*p=&s->picker;
 if(p->form!=form||!p->fit_dirty||p->mode!=PICKER_FACTION2913||!picker_context(s,p->scene,p->kernel,b))return 0;
 p->fit_dirty=0;if(!p->faction_scroll||!p->faction_text)return 0;
 float w=*(float*)(p->faction_scroll+0x3c),h=*(float*)(p->faction_scroll+0x40);
 float measured=((float(*)(A))(b+0x2ebbb8))(p->faction_text);
 if(!(w>0.f&&h>0.f&&measured>0.f&&measured<32768.f))return 0;
 measured+=6.f*w/648.f;if(measured<h)measured=h;
 if(cty_abs(*(float*)(p->faction_text+0x40)-measured)<0.05f&&*(float*)(p->faction_text+0x3c)==w)return 0;
 set_size(p->faction_text,w,measured,b);return 1;
}
static void picker_tick(A scene,A b){
 Kb2912*s=st(b);KbCountryPicker2913*p=&s->picker;
 if(p->scene!=scene)return;
 if(!picker_context(s,scene,ptr(scene,8),b)){picker_forget(s);return;}
 if(p->mode==PICKER_LIST2913)picker_rows(s,b,0);
}
__attribute__((used)) void kb2913_country_map_dispatch(A kernel,const char*name,A params){
 A b=ui_base50();Kb2912*s=st(b);KbCountryPicker2913*p=&s->picker;
 if(p->mode==PICKER_MAP2913&&picker_context(s,p->scene,kernel,b)){
  A country=ptr(p->scene,0x2a0),definition=ptr(country,8);U id=word(definition,0),n=0;
  const KbCountry*cs=countries(s,era_by_id(s,p->era),&n);
  U first=n,play=n,matching=n,corps=word(country,0);
  int actor=corps>0&&corps<=255?(int)corps-1:-1;
  for(U i=0;cs&&i<n;i++)if(cs[i].country_id==id){
   if(first==n)first=i;
   if(cs[i].flags&START_BLOCKED)continue;
   if(play==n)play=i;
   if(actor>=0&&kb2928_menu_actor(p->era,cs[i].row_id)==actor){matching=i;break;}
  }
  if(matching<n||play<n){
   U index=matching<n?matching:play;
   /* One card may represent two actual corps. Retain the explicitly hit
    * map actor only if it has a matching playable route in this era. */
   VictoryProgress2928 hit;
   U explicit_actor=actor>=0&&victory_lookup2928(p->era,actor,id,&hit)?corps:0u;
   picker_choose_index(s,index,b,explicit_actor);return;
  }
  if(first<n){picker_choose_index(s,first,b,0);return;}
  char line[384],key[48];keynum(key,sizeof(key),"country_",id);
  const char*label=id?frontier_menu_name2926(p->era,id,key,b):0;int english=picker_english(b);
  unsigned at=0;line[0]=0;
  if(label&&*label){at=append(line,at,sizeof(line),label);at=append(line,at,sizeof(line),english?" — ":"：");}
  const char*why;
  if(!label||id==534)why=english?"This map feature has no diplomatic government.":"此处为地图标记，没有可交涉的独立政权。";
  else why=english?"This corps has no starting town. If it enters the war as a surviving country, check Diplomacy.":"这支军团没有开局城镇。待其作为存活国家入场，可在外交名册查看。";
  append(line,at,sizeof(line),why);text_raw(child(p->form,"kb2912_picker_hint",b),line,b);
  /* Keep the previous selection instead of opening an unrelated country. */
  *(A*)(p->scene+0x2a0)=p->saved_country;return;
 }
 ((void(*)(A,const char*,A))(b+0x1df654))(kernel,name,params);
}
