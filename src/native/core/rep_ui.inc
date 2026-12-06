static P rep_child(P parent,P b,const char*id,const char*xml,U size,const char*type){
 if(!parent)return 0;P w=form_child(parent,id,b);
 /* The factory already attaches to parent. Never add or reparent it again. */
 if(!w){w=create_menu_widget(parent,b,xml,size,type);if(w&&type[0]=='L')*(U*)(clean(w)+0x1a0)=0;}return w;
}
#include "rep_contract_ui.inc"
static P rep_clock124(P b){
 long ts[2]={0,0};if(REP_UI_API2934(0x159520,int(*)(int,long*))(1,ts)||ts[0]<0||ts[1]<0||ts[1]>=1000000000l)return 0;
 return (P)ts[0]*1000ul+(P)ts[1]/1000000ul+1;
}
static void rep_fade_alpha124(P widget,float alpha){if(widget)*(float*)(clean(widget)+0x158)=alpha;}
static void rep_list_alpha124(RepWindow*v,float alpha,P b){
 const char ids[][28]={"rep_workspace_close2937","dip_ws_page","rep_list_toolbar124","rep_aid_entry124","rep_terms","rep_war_entry124"};
 for(U i=0;i<sizeof(ids)/sizeof(*ids);i++)rep_fade_alpha124(form_child(v->form,ids[i],b),alpha);
}
static void rep_fade_start124(RepWindow*v,U kind,P b){
 v->fadeStart124=rep_clock124(b);v->fadeKind124=kind;v->pressed=0;
 if(kind==1)rep_list_alpha124(v,0.f,b);else if(kind==2)rep_fade_alpha124(v->panel,0.f);
}
void rep_ui_tick124(P form,P b){
 RepWindow*v=rep_windows(b);if(!rep_same_widget2937(v->form,form)||!v->fadeKind124)return;
 if(v->world!=ptr(b,0x37c3ad0)||!rep_live(b+0x39ffa50,b)||!rep_same_widget2937(form_child(form,"rep_terms",b),v->entry)){v->fadeKind124=v->pressed=0;return;}
 P now=rep_clock124(b);U kind=v->fadeKind124,duration=kind==2?220:kind==4?350:300;
 float t=!now||!v->fadeStart124||now<v->fadeStart124?1.f:(float)(now-v->fadeStart124)/(float)duration;
 if(t>1.f)t=1.f;t=t*t*(3.f-2.f*t);float alpha=kind>=3?1.f-t:t;
 if(kind==1||kind==4)rep_list_alpha124(v,alpha,b);else rep_fade_alpha124(v->panel,alpha);
 if(t<1.f)return;v->fadeKind124=0;
 if(kind==3){v->open=v->aid=v->pressed=0;form_show(v->panel,0,b);rep_fade_alpha124(v->panel,1.f);rep_refresh124(v,b);}
 else if(kind==4){
  const char ids[][28]={"rep_workspace_close2937","dip_ws_page","rep_list_toolbar124","rep_aid_entry124","rep_terms","rep_war_entry124","rep_terms_panel"};
  for(U i=0;i<sizeof(ids)/sizeof(*ids);i++){P p=form_child(form,ids[i],b);form_show(p,0,b);rep_fade_alpha124(p,1.f);}
  v->open=v->pressed=v->confirm=v->peer=v->epoch=0;REP_UI_API2934(0x205e474,void(*)(void))();
 }
}
int rep_workspace_fit2932(P form,P b,float x,float y,float w,float h,int active){
 RepWindow*v=rep_windows(b);P state=b+0x39ffa50;
 if(!active||!rep_live(state,b)||!rep_context124(form,b)){
  form_show(form_child(form,"rep_workspace_close2937",b),0,b);
  if(rep_same_widget2937(v->form,form)){form_show(v->entry,0,b);form_show(form_child(form,"rep_list_toolbar124",b),0,b);form_show(form_child(form,"rep_aid_entry124",b),0,b);form_show(form_child(form,"rep_war_entry124",b),0,b);if(v->open){v->open=0;v->pressed=0;form_show(v->panel,0,b);}}return 0;
 }
 rep_terms_form(form,state,0,b);if(!rep_same_widget2937(v->form,form)||!v->entry)return 0;rep_workspace_bind2934(form,b);
 P close=form_child(form,"rep_workspace_close2937",b);
 P kernel=ptr(b,0x4b323b0);float sk=h/80.f;
 float left=valid(kernel)?*(float*)(kernel+0x70):0.f,top=valid(kernel)?*(float*)(kernel+0x74):0.f;
 if(!(left>=0.f&&left<2048.f))left=0.f;if(!(top>=0.f&&top<2048.f))top=0.f;
 int closeChanged=rep_named2932(form,"rep_workspace_close2937",left+22.f*sk,top+28.f*sk,144.f*sk,64.f*sk,b);
 if(close&&!!*(unsigned char*)(clean(close)+0x154)!=!v->open){form_show(close,!v->open,b);closeChanged=1;}
 letter_label(form,"rep_workspace_close2937_t",*(unsigned char*)(b+JL_PLATE_LANG110)==2?"Back to battle":"返回战场",b);
 int changed=closeChanged|rep_box2932(form_child(form,"rep_list_toolbar124",b),x+(w-292.f*h/80.f)*.5f,y,292.f*h/80.f,56.f*h/80.f,b);form_show(form_child(form,"rep_list_toolbar124",b),1,b);const char ids[3][17]={"rep_aid_entry124","rep_terms","rep_war_entry124"};
 for(U i=0;i<3;i++){P control=form_child(form,ids[i],b);if(!control)continue;if(!*(unsigned char*)(clean(control)+0x154)){form_show(control,1,b);changed=1;}changed|=rep_box2932(control,x+((float)i-1.f)*(w+34.f*(h/80.f)),y,w,h,b);
  char id[64];U n=append92(id,0,sizeof(id),ids[i]);append92(id,n,sizeof(id),"_glyph124");changed|=rep_box2932(form_child(control,id,b),0,0,w,w,b);
  n=append92(id,0,sizeof(id),ids[i]);append92(id,n,sizeof(id),"_t");changed|=rep_box2932(form_child(control,id,b),-w*.3f,h*.72f,w*1.6f,h*.28f,b);}
 return changed;
}
int rep_workspace_panel_fit2932(P form,P b,float x,float y,float w,float h){
 RepWindow*v=rep_windows(b);if(!rep_same_widget2937(v->form,form)||!v->open||!v->panel)return 0;P card=form_child(v->panel,"rep_terms_card",b);if(!card)return 0;
 P kernel=ptr(b,0x4b323b0);if(v->aid&&valid(kernel)){rep_aid_paint124(v,b+0x39ffa50,*(unsigned char*)(b+JL_PLATE_LANG110)==2,b);return rep_aid_fit124(v,(float)value(kernel,0x68),(float)value(kernel,0x6c),b);}
 int changed=rep_box2932(card,x,y,w,h,b);float k=h/490.f,tw=492*k;P toolbar=form_child(v->panel,"rep_toolbar124",b);changed|=rep_box2932(toolbar,x+(w-tw)*.5f,y+h+6*k,tw,80*k,b);changed|=rep_box2932(form_child(toolbar,"rep_toolbar_art124",b),0,0,tw,56*k,b);
 const char ids[5][18]={"rep_aid","rep_contracts_tab","rep_warpeace","rep_exit","rep_primary"};const float centers[5]={60,146,232,344,430};
 for(U i=0;i<5;i++){P button=form_child(toolbar,ids[i],b);changed|=rep_box2932(button,(centers[i]-26)*k,0,52*k,80*k,b);char id[64];U n=append92(id,0,sizeof(id),ids[i]);append92(id,n,sizeof(id),"_glyph124");changed|=rep_box2932(form_child(button,id,b),0,0,52*k,52*k,b);n=append92(id,0,sizeof(id),ids[i]);append92(id,n,sizeof(id),"_t");changed|=rep_box2932(form_child(button,id,b),-18*k,58*k,88*k,22*k,b);}
 return changed|rep_terms_children2932(v,w,h,b);
}

#include "diplomacy_notice_ui124.inc"
#include "diplomacy_routes124.inc"
