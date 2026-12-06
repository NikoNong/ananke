/* Selected v2 composition + real-time carousel. Included after KB data helpers.
 * Texture rebinding happens only when a recycled slot changes era. Geometry
 * and alpha change during animation; no per-frame world/config loading. */
extern const char *nameplate_resolved_name110(const char *text,A b);
static unsigned long era_now(A b){
 long ts[2]={0,0};
 if(((int(*)(int,long*))(b+0x159520))(1,ts))return 0;
 return (unsigned long)ts[0]*1000ul+(unsigned long)ts[1]/1000000ul;
}
static float era_progress(unsigned long start,unsigned ms,unsigned long now){
 if(!start||now<start||now-start>=ms)return 1.f;
 return (float)(now-start)/(float)ms;
}
static float era_abs(float v){return v<0.f?-v:v;}
static float era_min(float a,float b){return a<b?a:b;}
static float era_ease(float t){
 if(t<=0.f)return 0.f;if(t>=1.f)return 1.f;
 if(t<.5f)return 4.f*t*t*t;
 float q=-2.f*t+2.f;return 1.f-q*q*q*.5f;
}
static A era_node(A form,const char *id,int old,A b){
 if(!old)return child(form,id,b);
 char key[80];U n=append(key,0,sizeof(key),id);append(key,n,sizeof(key),"_old");
 return child(form,key,b);
}
static void era_box(A widget,float x,float y,float w,float h,float sc,A b){
 if(!widget)return;
 set_margin4(widget,x*sc,y*sc,0.f,0.f,b);set_size(widget,w*sc,h*sc,b);
}
static A era_indexed(A form,const char *prefix,U i,A b){
 char key[64];U n=append(key,0,sizeof(key),prefix);number(key,n,sizeof(key),i);return child(form,key,b);
}
static void era_cache(Kb2912 *s,A form,A b){
 for(U i=0;i<7;i++){
  s->era_cards[i][0]=era_indexed(form,"kb2912_era_card_",i,b);
  s->era_cards[i][1]=era_indexed(form,"kb2912_era_card_clip_",i,b);
  s->era_cards[i][2]=era_indexed(form,"kb2912_era_card_img_",i,b);
  s->era_cards[i][3]=era_indexed(form,"kb2912_era_card_frame_",i,b);
  s->era_cards[i][4]=era_indexed(form,"kb2912_era_card_selected_",i,b);
  s->era_cards[i][5]=era_indexed(form,"kb2912_era_card_glow_",i,b);
  s->era_cards[i][6]=era_indexed(form,"kb2912_era_card_year_",i,b);
  s->era_card_bound[i]=0;s->era_card_slot[i]=~0u;
  char path[96];ui_path(path,sizeof(path),"kb_era_card_frame.webp");set_tex(s->era_cards[i][3],path,b);
  ui_path(path,sizeof(path),"kb_era_card_frame_sel.webp");set_tex(s->era_cards[i][4],path,b);
  if(s->era_cards[i][5])((void(*)(A,const char*))(b+0x2ea954))(s->era_cards[i][5],"general_select.png");
 }
}
static void era_font(A label,const char*font,A b){
 if(!label)return;
 A at=label+0x168;
 const char*current=*(unsigned char*)at&1?(const char*)ptr(at,16):(const char*)(at+1);
 if(!same_str(current,font))((void(*)(A,const char*))(b+0x2eb980))(label,font);
}
static void era_pair(A name,A leader,A group,const char*nm,const char*ln,A b){
 float room=group?*(float*)(group+0x3c):0.f;
 for(U i=0;i<3;i++){
  const char*font=i==0?"font_kb_era_14":i==1?"font_kb_era_13":"font_kb_era_11";
  era_font(name,font,b);era_font(leader,font,b);
  text_raw(name,nm?nm:"",b);text_raw(leader,ln?ln:"",b);
  float width=name?((float(*)(A))(b+0x2ebb40))(name):0.f;
  if(leader&&ln&&*ln)width+=4.f+((float(*)(A))(b+0x2ebb40))(leader);
  if(!(room>0.f)||width<=room||i==2)break;
 }
}
static int era_raw_name_code(const char*name){
 if(!name||!((name[0]>='a'&&name[0]<='z')||(name[0]>='A'&&name[0]<='Z')))return 0;
 if(name[1]<'0'||name[1]>'9')return 0;
 for(U i=2;name[i];i++)if(name[i]<'0'||name[i]>'9')return 0;
 return 1;
}
static void era_details(A scene,U id,int old,A b){
 Kb2912*s=st(b);A f=ptr(scene,0x60);const KbEra*e=era_by_id(s,id);if(!f||!e)return;
 char key[64],nid[64],path[64];
 keynum(key,sizeof(key),"kb_era_desc_",id);
 text_key(era_node(f,"kb2912_era_desc",old,b),key,b);
 U cn=0;const KbCountry*cs=countries(s,e,&cn);
 for(U p=0;p<5;p++){
  const KbCountry*row=0;for(U k=0;k<cn;k++)if(((cs[k].flags>>10)&7u)==p+1){row=cs+k;break;}
  U at=append(nid,0,sizeof(nid),"kb2912_era_pick_");number(nid,at,sizeof(nid),p);A box=era_node(f,nid,old,b);
  at=append(nid,0,sizeof(nid),"kb2912_era_pick_flag_");number(nid,at,sizeof(nid),p);A flag=era_node(f,nid,old,b);
  at=append(nid,0,sizeof(nid),"kb2912_era_pick_name_");number(nid,at,sizeof(nid),p);A name=era_node(f,nid,old,b);
  at=append(nid,0,sizeof(nid),"kb2912_era_pick_leader_");number(nid,at,sizeof(nid),p);A leader=era_node(f,nid,old,b);
  at=append(nid,0,sizeof(nid),"kb2912_era_pick_names_");number(nid,at,sizeof(nid),p);A names=era_node(f,nid,old,b);
  at=append(nid,0,sizeof(nid),"kb2912_era_pick_line_");number(nid,at,sizeof(nid),p);A line=era_node(f,nid,old,b);
  visible(box,row!=0,b);
  if(!row){text_raw(name,"",b);text_raw(leader,"",b);text_raw(line,"",b);continue;}
  if(flag){
   if(row->flags&FLAG_MISSING)append(path,0,sizeof(path),"bg_flag.png");
   else path_id(path,sizeof(path),"flag_",row->country_id,".png",0);
   ((void(*)(A,const char*))(b+0x2ea954))(flag,path);
  }
  keynum(key,sizeof(key),"country_",row->country_id);const char*nm=dict_ok(b,key);
  U mi=(U)(((A)row-(s->manifest+s->country_off))/40u);
  const KbMeta*meta=meta_at(s,mi);const char*leader_name=meta?meta_str(s,meta->leader_off):0;
  if(meta&&meta->leader_id){
   keynum(key,sizeof(key),"rg_general_name_",meta->leader_id);
   const char*localized=nameplate_resolved_name110(key,b);
   /* A source code such as z88 is not a display-name improvement over the
    * existing metadata. Keep that real name; leave the shared catalogue intact. */
   if(localized&&*localized&&!(era_raw_name_code(localized)&&leader_name&&*leader_name&&!era_raw_name_code(leader_name)))leader_name=localized;
  }
  char leader_text[128];leader_text[0]=0;
  if(leader_name&&*leader_name){U la=append(leader_text,0,sizeof(leader_text),"· ");append(leader_text,la,sizeof(leader_text),leader_name);}
  era_pair(name,leader,names,nm,leader_text,b);visible(leader,leader_name&&*leader_name,b);
  keynum(key,sizeof(key),"kb_recommend_",row->row_id);const char*ln=dict_ok(b,key);
  if(!ln){keynum(key,sizeof(key),"kb_interesting_",row->row_id);ln=dict_ok(b,key);}
  text_raw(line,ln?ln:"",b);
 }
}
static void era_panel(A scene,U id,int animate,unsigned long now,A b){
 Kb2912*s=st(b);A f=ptr(scene,0x60);if(s->era_panel_id==id)return;
 if(animate&&s->era_panel_id)era_details(scene,s->era_panel_id,1,b);
 era_details(scene,id,0,b);
 char title[96];compose_title(title,sizeof(title),id,b);text_raw(child(f,"kb2912_era_head_lbl",b),title,b);
 s->era_panel_ms=animate&&s->era_panel_id?now:0;s->era_panel_id=id;
 visible(child(f,"kb2912_era_content_old",b),s->era_panel_ms!=0,b);
 set_alpha(child(f,"kb2912_era_content",b),s->era_panel_ms?0.f:1.f);
 set_alpha(child(f,"kb2912_era_content_old",b),s->era_panel_ms?1.f:0.f);
}
static void era_slots(Kb2912*s,int near,U count){
 /* Keep each visible era attached to its existing widget/texture. Recycling
  * relative slots at the midpoint used to bind five images again and could
  * drop a texture's last reference before reusing it on a reverse swipe. */
 int any=0;for(U i=0;i<7;i++)if(s->era_card_slot[i]!=~0u){any=1;break;}
 if(!any){
  for(U i=0;i<7;i++){
   int off=i<5?(int)i-2:(i==5?-3:3),slot=near+off;
   s->era_card_slot[i]=slot>=0&&slot<(int)count?(U)slot:~0u;
  }
  return;
 }
 for(U i=0;i<7;i++){
  int slot=(int)s->era_card_slot[i];
  if(slot<near-3||slot>near+3||slot<0||slot>=(int)count)s->era_card_slot[i]=~0u;
 }
 for(int slot=near-3;slot<=near+3;slot++){
  if(slot<0||slot>=(int)count)continue;
  int found=0;for(U i=0;i<7;i++)if(s->era_card_slot[i]==(U)slot){found=1;break;}
  if(found)continue;
  for(U i=0;i<7;i++)if(s->era_card_slot[i]==~0u){s->era_card_slot[i]=(U)slot;break;}
 }
}
static void era_paint(A scene,unsigned long now,A b){
 Kb2912*s=st(b);A f=ptr(scene,0x60),block=child(f,"kb2912_era_block",b);
 if(!block||!s->ready)return;
 U ids[32];U count=playable_ids(s,ids,32);if(!count)return;
 float sc=*(float*)(block+0x3c)/1600.f;if(!(sc>.05f&&sc<8.f))return;
 int near=(int)(s->era_position+.5f);if(near<0)near=0;if(near>=(int)count)near=(int)count-1;
 era_slots(s,near,count);
 era_panel(scene,ids[near],s->era_animating,now,b);
 for(U i=0;i<7;i++){
  int slot=(int)s->era_card_slot[i];
  float dist=(float)slot-s->era_position,a=era_abs(dist);
  A*c=s->era_cards[i];
  int on=slot>=0&&slot<(int)count&&a<2.4f;visible(c[0],on,b);if(!on)continue;
  float fade=a<=2.f?1.f:(2.4f-a)/.4f,weight=1.f-era_min(a,1.f);
  float w=211.f-47.f*era_min(a,1.f)-20.f*(a>1.f?a-1.f:0.f);
  float h=281.f-61.f*era_min(a,1.f)-24.f*(a>1.f?a-1.f:0.f),ps=era_min(w/448.f,h/615.f);
  float x=800.f+dist*262.f-w*.5f,y=25.f+23.f*era_min(a,1.f);
  era_box(c[0],x,y,w,h+34.f,sc,b);era_box(c[1],0,0,w,h,sc,b);
  era_box(c[2],(w-448.f*ps)*.5f-142.f*ps,(h-615.f*ps)*.5f,774.f*ps,801.f*ps,sc,b);
  era_box(c[3],0,0,w,h,sc,b);era_box(c[4],0,0,w,h,sc,b);
  era_box(c[5],-15.f,-15.f,w+30.f,h+30.f,sc,b);era_box(c[6],-8.f,h+3.f,w+16.f,30.f,sc,b);
  if(s->era_card_bound[i]!=ids[slot]){
   char path[64],key[48];path_id(path,sizeof(path),"image/conquest_",ids[slot],".webp",0);set_tex(c[2],path,b);
   keynum(key,sizeof(key),"conquest_",ids[slot]);const char*lab=dict_ok(b,key);text_raw(c[6],lab?lab:"",b);
   s->era_card_bound[i]=ids[slot];
  }
  /* CWidget::SetAlpha copies a final alpha into descendants, so write the
   * enclosing edge fade first and each visual layer's product afterward. */
  set_alpha(c[0],fade);
  if(c[2]){U gray=(U)(184.f+71.f*weight),alpha=(U)(fade*255.f);
   U color=(alpha<<24)|(gray<<16)|(gray<<8)|gray;
   ((void(*)(A,const U*))(b+0x2eac10))(c[2],&color);}
  set_alpha(c[3],fade*(1.f-weight));set_alpha(c[4],fade*weight);set_alpha(c[5],fade*weight*.72f);
 }
}
static void era_finish(A scene,A b){
 Kb2912*s=st(b);s->era_animating=0;s->era_position=s->era_to=(float)s->selected_slot;
 era_paint(scene,era_now(b),b);s->era_panel_ms=0;
 A f=ptr(scene,0x60);set_alpha(child(f,"kb2912_era_content",b),1.f);
 set_alpha(child(f,"kb2912_era_content_old",b),0.f);visible(child(f,"kb2912_era_content_old",b),0,b);
}
__attribute__((used)) void kb2912_era_tick(unsigned long scene,float dt,unsigned long b){
 (void)dt;Kb2912*s=st(b);
 if(!scene||s->era_scene!=scene||ptr(scene,0x60)!=s->era_form)return;
 unsigned long now=era_now(b);
 if(s->era_animating){
  float p=era_progress(s->era_start_ms,500,now);
  s->era_position=s->era_from+(s->era_to-s->era_from)*era_ease(p);
  era_paint(scene,now,b);if(p>=1.f)s->era_animating=0;
 }
 if(s->era_panel_ms){
  float p=era_progress(s->era_panel_ms,200,now);A f=s->era_form;
  set_alpha(child(f,"kb2912_era_content",b),p);set_alpha(child(f,"kb2912_era_content_old",b),1.f-p);
  if(p>=1.f){s->era_panel_ms=0;visible(child(f,"kb2912_era_content_old",b),0,b);}
 }
}
__attribute__((used)) void kb2912_era_close(unsigned long scene,unsigned long b){
 Kb2912*s=st(b);if(s->era_scene!=scene)return;
 if(s->countryReturn08.keepOnClose)s->countryReturn08.keepOnClose=0;
 else new_country_flow08(s);
 s->era_animating=0;s->era_panel_ms=0;s->era_scene=0;s->era_form=0;
}
static void fill_era_page(A scene,A b){
 Kb2912*s=st(b);A f=ptr(scene,0x60);if(!f||!s->ready)return;
 U ids[32];U n=playable_ids(s,ids,32);if(!n){hide_kb_era(f,b);return;}
 if(s->selected_slot>=n)s->selected_slot=0;
 const KbEra*e=era_by_id(s,ids[s->selected_slot]);if(!e||era_fallback(e)){hide_kb_era(f,b);return;}
 s->era_scene=scene;s->era_form=f;s->era_panel_id=0;s->era_panel_ms=0;s->era_animating=0;
 s->selected_era=ids[s->selected_slot];*(U*)(scene+0x280)=s->selected_era;
 show_kb_era(f,b);text_key(child(f,"kb2912_era_title",b),"main_conquest",b);era_cache(s,f,b);
 s->era_position=s->era_from=s->era_to=(float)s->selected_slot;
 era_paint(scene,era_now(b),b);fill_all_label(f,n,b);fill_quick_grid(f,s,b);
}
static void era_go(A scene,U slot,A b){
 Kb2912*s=st(b);U ids[32];U n=playable_ids(s,ids,32);if(slot>=n||slot==s->selected_slot)return;
 unsigned long now=era_now(b);
 int sound=!s->era_animating||!s->era_start_ms||now<s->era_start_ms||now-s->era_start_ms>=120ul;
 kb2912_era_tick(scene,0.f,b);s->era_from=s->era_position;s->era_to=(float)slot;
 s->selected_slot=slot;s->selected_era=ids[slot];*(U*)(scene+0x280)=ids[slot];
 s->era_start_ms=now;s->era_animating=1;
 /* Same original effects API as the stock page controls: it prefixes audio/
  * and uses the existing effects volume/mute. Never play from era_paint/tick,
  * or for an unchanged/boundary selection. Rapid repeated input is coalesced. */
 A kernel=ptr(scene,8);
 if(sound&&kernel)((void(*)(A,const char*))(b+0x1df430))(kernel,"sfx_era_turn2918.wav");
 /* A distant quick-grid jump does not decode all intervening posters. */
 if(era_abs(s->era_to-s->era_from)>2.1f){s->era_position=s->era_to;era_paint(scene,s->era_start_ms,b);s->era_animating=0;}
 else era_paint(scene,s->era_start_ms,b);
}
__attribute__((used)) void kb2912_era_swipe(unsigned long scene,int direction,unsigned long b){
 Kb2912*s=st(b);if(s->era_scene!=scene||s->quick_open)return;
 U slot=s->selected_slot;if(direction<0){if(slot)era_go(scene,slot-1,b);}else if(direction>0)era_go(scene,slot+1,b);
}
static void era_prev(A k,A e,A scene){(void)k;(void)e;kb2912_era_swipe(scene,-1,ui_base50());}
static void era_next(A k,A e,A scene){(void)k;(void)e;kb2912_era_swipe(scene,1,ui_base50());}
static void era_card(A scene,U i){A b=ui_base50();Kb2912*s=st(b);if(i<7)era_go(scene,s->era_card_slot[i],b);}
#define ERACARD(I) static void era_card##I(A k,A e,A scene){(void)k;(void)e;era_card(scene,I);}
ERACARD(0) ERACARD(1) ERACARD(2) ERACARD(3) ERACARD(4) ERACARD(5) ERACARD(6)
#undef ERACARD
