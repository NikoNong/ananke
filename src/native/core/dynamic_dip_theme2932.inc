/* Exact native-embedded diplomacy sheets, bound to the extracted XML receipt.
 * No geometry, IDs, parents, alpha blocker, portraits, flags, values or events
 * are changed. Anonymous chrome is accepted only when it is the sole direct
 * anonymous CImage of the known owner's actual widget. Runtime markers are
 * hidden, untouchable children and hold no gameplay state or userdata.
 */
#ifndef DD_API2932
#define DD_API2932(offset,type) ((type)(b+(offset)))
#endif
static int dd_eq2932(const char*a,const char*z){if(!a)return 0;while(*a&&*a==*z){a++;z++;}return *a==*z;}
static int dd_kind2932(A w,const char *type){
 if(!w)return 0;A v=hud_ptr(w,0);if(!v)return 0;
 A info=hud_ptr(v-8,0);return info&&dd_eq2932((const char*)hud_ptr(info,8),type);
}
static A dd_anon2932(A owner){
 A found=0;unsigned seen=0;if(!owner)return 0;
 for(A c=dchild(owner,0x120);c&&seen++<128;c=dchild(c,0x138)){
  if(dd_kind2932(c,"6CImage")&&!*name(clean(c)+0xd0)){
   if(found)return 0;found=c;
  }
 }
 return seen<128?found:0;
}
static void dd_image2932(A image,const char *path,A b){
 DD_API2932(0x2ea954,void(*)(A,const char*))(image,"");
 DD_API2932(0x2ea57c,void(*)(A,const char*))(image,path);
}
/* Relocatable data: inline strings and row indexes, no absolute pointers. */
typedef struct{char button[32],frame[40];unsigned kind,red;} DDButton2932;
typedef struct{char root[32],anchor[32],paper[32];unsigned first,count;} DDSheet2932;
static const DDButton2932 dd_buttons2932[]={
 {"dip_order_card_0","",1,0},
 {"dip_order_card_1","",1,0},
 {"dip_order_card_2","",1,0},
 {"dip_order_confirm","",1,0},
 {"dip_order_close","",1,1},
 {"dip_order_previous","",1,0},
 {"dip_order_next","",1,0},
 {"dip_goal_prev","",1,0},
 {"dip_goal_next","",1,0},
 {"dip_goal_close","",1,1},
 {"dip_goal_retry","",1,0},
 {"dip_goal_end","",1,1},
 {"dip_diag_previous","",1,0},
 {"dip_diag_next","",1,0},
 {"dip_diag_close","",1,1},
 {"dip_gift_card_0","",2,0},
 {"dip_gift_card_1","",2,0},
 {"dip_gift_card_2","",2,0},
 {"dip_gift_card_3","",2,0},
 {"dip_gift_confirm","",2,0},
 {"dip_gift_close","",2,1},
 {"dip_dilemma_first","dip_dilemma_first_background",1,0},
 {"dip_dilemma_second","dip_dilemma_second_background",1,0},
 {"dip_dilemma_close","",1,1},
 {"dip_inbox_accept","",1,0},
 {"dip_inbox_refuse","",1,1},
 {"dip_inbox_later","",1,0},
 {"dip_inbox_prev","",1,0},
 {"dip_inbox_next","",1,0},
 {"dip_confirm","",2,0},
 {"dip_close","",2,1},
 {"dip_coalition_previous","",1,0},
 {"dip_coalition_next","",1,0},
 {"dip_coalition_card_0","",1,0},
 {"dip_coalition_card_1","",1,0},
 {"dip_coalition_card_2","",1,0},
 {"dip_coalition_confirm","",1,0},
 {"dip_coalition_close","",1,1},
 {"dip_reply_close","",1,1},
};
static const DDSheet2932 dd_sheets2932[]={
 {"dip_order_panel","dip_order_title","",0,7},
 {"dip_goal_panel","dip_goal_title","",7,5},
 {"dip_diag_panel","dip_diag_title","",12,3},
 {"dip_gift_panel","dip_gift_leader","",15,6},
 {"dip_dilemma_panel","dip_dilemma_title","",21,3},
 {"dip_inbox_panel","dip_inbox_title","",24,5},
 {"dip_panel","dip_leader","",29,2},
 {"dip_coalition_panel","dip_coalition_title","",31,7},
 {"dip_reply_panel","dip_reply_title","dip_reply_background",38,1},
};
static A dd_frame2932(A panel,const DDButton2932*item,A b){
 A button=find(b,panel,item->button);
 if(!dd_kind2932(button,"7CButton"))return 0;
 if(item->kind==2)return button;
 A frame=*item->frame?find(b,button,item->frame):dd_anon2932(button);
 return dd_kind2932(frame,"6CImage")?frame:0;
}
static int dynamic_dip_theme2932(A form,A b){
 static const char marker[]="<Label id='dd_ad_skin2932' width='1' height='1' visible='false' touch='false'/>";
 int changed=0;
 for(unsigned i=0;i<sizeof(dd_sheets2932)/sizeof(*dd_sheets2932);i++){
  const DDSheet2932*s=dd_sheets2932+i;A panel=find(b,form,s->root);
  if(!panel||find(b,panel,"dd_ad_skin2932"))continue;
  A anchor=find(b,panel,s->anchor),body=dchild(anchor,0x118);
  A paper=*s->paper?find(b,body,s->paper):dd_anon2932(body);
  if(!dd_kind2932(paper,"6CImage"))continue;
  unsigned valid=1;
  for(unsigned k=0;k<s->count;k++)if(!dd_frame2932(panel,dd_buttons2932+s->first+k,b)){valid=0;break;}
  if(!valid)continue; /* Unknown runtime structure: leave this sheet untouched. */
  dd_image2932(paper,"ui/ad2932/paper_panel.png",b);
  for(unsigned k=0;k<s->count;k++){
   const DDButton2932*x=dd_buttons2932+s->first+k;A frame=dd_frame2932(panel,x,b);
   const char*path=x->red?"ui/ad2932/button_red.png":"ui/ad2932/button_blue.png";
   if(x->kind==1)dd_image2932(frame,path,b);
   else DD_API2932(0x2e19d0,void(*)(A,const char*,const char*,const char*))(frame,path,path,0);
  }
  create_menu_widget(panel,b,marker,sizeof(marker),"Label");changed=1;
 }
 return changed;
}
