/* Adapt the embedded dip_ws_page. Shared diplomacy getters own live attitude
 * and reputation; the native controller retains country selection. */
extern A create_menu_widget(A,A,const char*,unsigned,const char*);
static void dip_key2932(char out[64],const char *side,const char *suffix){
 unsigned n=0;const char *p="dip_ws_";while(*p)out[n++]=*p++;
 while(*side)out[n++]=*side++;out[n++]='_';while(*suffix)out[n++]=*suffix++;out[n]=0;
}
static int dip_put2932(A b,A root,const char *side,const char *suffix,float x,float y,float w,float h){
 char id[64];dip_key2932(id,side,suffix);return put(b,root,id,x,y,w,h);
}
static int dip_art2932(A b,A image,float x,float y,float maxw,float maxh){
 if(!image)return 0;
 A atlas=hud_ptr(image,0x1c0),texture=hud_ptr(image,0x1b8);float out[2]={maxw,maxh};
 if(atlas)hud_contained_size(number(atlas,0x30),number(atlas,0x34),maxw,maxh,out);
 else if(texture)hud_contained_size((float)hud_num(texture,0x18),(float)hud_num(texture,0x1c),maxw,maxh,out);
 return rect(b,image,x+(maxw-out[0])*.5f,y+(maxh-out[1])*.5f,out[0],out[1]);
}
/* Used only for verified embedded groups whose first authored direct Image
 * is their window background. The engine stores direct children reversed. */
static void dip_paper2932(A group,A b){
 A background=0;unsigned visited=0;
 for(A c=dchild(group,0x120);c&&visited++<96;c=dchild(c,0x138))
  if(hud_ptr(c,0)==b+0x8d1e28&&!*name(clean(c)+0xd0))background=c;
 if(background)((void(*)(A,const char*))(b+0x2ea57c))(background,"ui/ad2932/paper_panel.png");
}
static void dip_skin2932(A page,A b){
 if(find(b,page,"dip_ad_skin_state"))return;
 /* The native child chain is reverse XML order. The last anonymous direct
  * card child is its authored win_background Image, not the button blocker. */
 void(*texture)(A,const char*)=(void*)(b+0x2ea57c);
 for(unsigned side=0;side<2;side++){
  A card=find(b,page,side?"dip_ws_right":"dip_ws_left");
  dip_paper2932(card,b);
  A title=find(b,page,side?"dip_ws_title_right_art":"dip_ws_title_left_art");
  if(title)texture(title,"ui/ad2932/title_red.png");
  const char rows[][32]={"power_background","credit_background","idea_background",
   "rel_0_background","rel_1_background","rel_2_background","rel_3_background"};
  for(unsigned i=0;i<7;i++){
   char id[64];dip_key2932(id,side?"right":"left",rows[i]);A frame=find(b,card,id);
   if(frame)texture(frame,"ui/ad2932/button_blue.png");
  }
 }
 static const char panels[][32]={"dip_ws_summary_box","dip_ws_tools","dip_ws_tooltip"};
 for(unsigned i=0;i<3;i++)dip_paper2932(find(b,page,panels[i]),b);
 static const char buttons[][40]={"dip_ws_exit_background","dip_ws_pick_previous_background",
  "dip_ws_pick_next_background","dip_ws_exhort_background","dip_ws_invite_background",
  "dip_ws_more_background","dip_ws_inbox_background","dip_ws_activity_background",
  "dip_ws_order_background","dip_ws_map_help_background","dip_ws_diagnostic_background",
  "dip_ws_tools_close_background","dip_ws_tooltip_close_background"};
 for(unsigned i=0;i<sizeof(buttons)/sizeof(*buttons);i++){
  A frame=find(b,page,buttons[i]);if(frame)texture(frame,"ui/ad2932/button_blue.png");
 }
 /* Goals is the sole authored tools button without a named frame. */
 A goals=find(b,page,"dip_ws_goals");unsigned visited=0;
 for(A c=dchild(goals,0x120);c&&visited++<16;c=dchild(c,0x138))
  if(hud_ptr(c,0)==b+0x8d1e28&&!*name(clean(c)+0xd0))texture(c,"ui/ad2932/button_blue.png");
 for(unsigned i=0;i<7;i++){
  char id[]="dip_ws_action_0_background";id[14]=(char)('0'+i);
  A frame=find(b,page,i==6?"dip_ws_master_background":id);if(frame)texture(frame,"ui/ad2932/button_blue.png");
 }
 static const char marker[]="<Label id='dip_ad_skin_state' width='1' height='1' visible='false' touch='false'/>";
 create_menu_widget(page,b,marker,sizeof(marker),"Label");
}
#include "diplomacy_cards124.inc"
#include "diplomacy_table2932.inc"
#include "dynamic_dip_theme2932.inc"
extern int rep_workspace_fit2932(A,A,float,float,float,float,int);
extern int rep_workspace_panel_fit2932(A,A,float,float,float,float);
__attribute__((used)) int diplomacy_hud_fit2932(A form,A b){
 int changed=0; /* Original auxiliary diplomatic sheets are retired below. */
 A page=find(b,form,"dip_ws_page");
 /* The one workspace owns negotiation; unrelated forms have no entry. */
 if(!page)return changed;
 if(!shown(page)){rep_workspace_fit2932(form,b,0,0,0,0,0);return changed;}
 A k=((A(*)(void))(b+0x1dcb3c))();if(!k)return changed;
 float width=(float)*(int*)(clean(k)+0x68),height=(float)*(int*)(clean(k)+0x6c);
 if(width<640.f||height<400.f||width>16384.f||height>8192.f)return changed;
 float ui=height/1080.f;
 float left=safe(number(k,0x70))+22.f*ui,right=width-safe(number(k,0x78))-22.f*ui;
 float top=safe(number(k,0x74))+150.f*ui,bottom=height-safe(number(k,0x7c))-40.f*ui;
 float span=right-left,sw=300.f*ui,sh=bottom-top;
 float cw=minf(800.f*ui,span-2.f*sw-40.f*ui),cx=(left+right-cw)*.5f;
 if(cw<250.f||sh<310.f)return changed;
 changed|=rect(b,page,0,0,width,height);
 dip_skin2932(page,b);
 for(unsigned s=0;s<2;s++){
  const char *side=s?"right":"left";char id[64];
  A card=find(b,page,s?"dip_ws_right":"dip_ws_left");
  changed|=rect(b,card,s?right-sw:left,top,sw,sh);
  int compact=sh<450.f;
  float pad=12.f,inner=sw-24.f,portrait_h=compact?maxf(54.f,sh*.16f):minf(180.f,maxf(92.f,sh*.235f));
  float portrait_w=portrait_h*.88f,py=compact?64.f:76.f,leader_y=py+portrait_h+8.f;
  changed|=put(b,page,s?"dip_ws_title_right_art":"dip_ws_title_left_art",6,12,sw-12,48);
  changed|=dip_put2932(b,card,side,"name",pad,14,inner,44);
  changed|=dip_put2932(b,card,side,"title_tip",pad,14,inner,44);
  dip_key2932(id,side,"portrait");changed|=dip_art2932(b,find(b,card,id),(sw-portrait_w)*.5f,py,portrait_w,portrait_h);
  changed|=dip_put2932(b,card,side,"crown",(sw-portrait_w)*.5f,py,portrait_w,portrait_h);
  dip_key2932(id,side,"flag");changed|=dip_art2932(b,find(b,card,id),pad,py,42,38);
  changed|=dip_put2932(b,card,side,"leader_back",pad,leader_y,inner,34);
  changed|=dip_put2932(b,card,side,"leader",pad,leader_y,inner,34);
  const char rows[][32]={"power","credit","idea"};float row_y=leader_y+40.f;
  float row_h=compact?22.f:32.f,key_w=minf(82.f,inner*.38f);
  for(unsigned i=0;i<3;i++){
   changed|=dip_put2932(b,card,side,rows[i],pad,row_y+i*(row_h+4.f),key_w,row_h);
   char suffix[32];unsigned n=0;const char*p=rows[i];while(*p)suffix[n++]=*p++;
   p="_value";while(*p)suffix[n++]=*p++;suffix[n]=0;
   changed|=dip_put2932(b,card,side,suffix,pad+key_w+4,row_y+i*(row_h+4.f),inner-key_w-4,row_h);
  }
  float rel_y=row_y+3.f*(row_h+4.f)+4.f,rel_h=maxf(48.f,sh-rel_y-66.f);
  changed|=dip_put2932(b,card,side,"relations",pad,rel_y,inner,rel_h);
  for(unsigned i=0;i<4;i++){
   char suffix[]="strip_0";suffix[6]=(char)('0'+i);
   changed|=dip_put2932(b,card,side,suffix,64.f,i*64.f,maxf(30.f,inner-64.f),54.f);
  }
  /* The embedded layout's unnamed frame has fixed 144 x 162 bounds. Hide
   * only that exact decorative child, then fit a named frame around the real
   * portrait. No existing control is reparented or replaced. */
  unsigned visited=0;for(A child=dchild(card,0x120);child&&visited++<96;child=dchild(child,0x138)){
   if(hud_ptr(child,0)==b+0x8d1e28&&!*name(clean(child)+0xd0)&&same(number(child,0x3c),144.f)&&same(number(child,0x40),162.f))
    changed|=visible(b,child,0);
  }
  A frame=find(b,card,"dip_ad_portrait_frame");
  if(!frame){
   static const char xml[]="<Image id='dip_ad_portrait_frame' texture='image/frame_general_photo.png' drawmode='extend' touch='false' width='144' height='162' halign='left' valign='top'/>";
   frame=create_menu_widget(card,b,xml,sizeof(xml),"Image");changed|=frame!=0;
  }
  changed|=rect(b,frame,(sw-portrait_w)*.5f-6.f,py-6.f,portrait_w+12.f,portrait_h+12.f);

  if(s){
   A prev=find(b,card,"dip_ws_pick_previous"),next=find(b,card,"dip_ws_pick_next");
   changed|=rect(b,prev,0,10,(inner-8.f)*.5f,48);
   changed|=rect(b,next,(inner+8.f)*.5f,10,(inner-8.f)*.5f,48);
  }else changed|=put(b,card,"dip_ws_exit",0,10,inner,48);
 }
 /* The reference workspace has three owned entry controls. No original
  * More / invitation / gift / scheduled-entry action remains reachable. */
 static const char retired[][32]={"dip_ws_actions_scroll","dip_ws_summary_box","dip_ws_tools","dip_ws_tooltip","dip_ws_exhort","dip_ws_invite","dip_ws_more","dip_ws_inbox","dip_ws_activity","dip_ws_order","dip_ws_map_help","dip_ws_diagnostic","dip_ws_goals","dip_order_panel","dip_goal_panel","dip_diag_panel","dip_gift_panel","dip_dilemma_panel","dip_inbox_panel","dip_panel","dip_coalition_panel","dip_reply_panel"};
 for(unsigned i=0;i<sizeof(retired)/sizeof(*retired);i++)changed|=visible(b,find(b,form,retired[i]),0);
 changed|=dip_cards_fit124(page,b,left,right,top,sw,sh,ui);
 float action_h=80.f*ui,table_h=430.f*ui,table_y=520.f*ui;
 changed|=dip_table2932(form,page,b,cx,table_y,cw,table_h);
 A state=b+0x39ffa50;changed|=dip_metrics2934(page,state,b,dip_human2932(state),hud_num(b,0x4b324a8));
 float button_w=52.f*ui;
 changed|=rep_workspace_fit2932(form,b,cx+(cw-button_w)*.5f,956.f*ui,button_w,80.f*ui,1);
 float terms_h=490.f*ui;
 changed|=rep_workspace_panel_fit2932(form,b,cx,460.f*ui,cw,terms_h);
 /* The auxiliary scroll has no ID; locate it by the existing child/parent
  * links so its native input target and all handlers stay unchanged. */
 A extra=find(b,page,"dip_ws_more"),group=dchild(extra,0x118),scroll=dchild(group,0x118);
 if(scroll&&dchild(scroll,0x118)==page)
  changed|=visible(b,scroll,0);
 return changed;
}
