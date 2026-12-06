typedef struct {P scene,form,world,panel;U event[4],pressed,finger;float x,y;} RepWarNotice124;
static RepWarNotice124*rep_notice_view124(P b){return (RepWarNotice124*)(b+JL_OPPONENT2922+0xe80);}
_Static_assert(0xe80+sizeof(RepWarNotice124)<=0x1000,"war notice reservation");
static int rep_notice_current124(RepWarNotice124*v,P b){
 return valid(v->scene)&&ptr(v->scene,0x60)==v->form&&v->world==ptr(b,0x37c3ad0)&&rep_live(b+0x39ffa50,b)&&v->panel&&form_child(v->form,"rep_war_notice124",b)==v->panel&&*(unsigned char*)(clean(v->panel)+0x154);
}
static void rep_notice_fit124(RepWarNotice124*v,P kernel,P b){
 float width=(float)value(kernel,0x68),height=(float)value(kernel,0x6c),k=height/1080.f;
 int join=v->event[3]==2,en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 float w=(join?610.f:754.f)*k,h=(join?390.f:338.f)*k,x=(width-w)*.5f,y=(height-h)*.5f-(join?0.f:20.f*k);
 rep_named2932(v->panel,"rep_war_notice_card124",x,y,w,h,b);
 rep_named2932(v->panel,"rep_war_notice_title_art124",(w-260*k)*.5f,-12*k,260*k,38*k,b);
 rep_named2932(v->panel,"rep_war_notice_title124",join?20*k:(w-260*k)*.5f,join?38*k:-12*k,join?w-40*k:260*k,38*k,b);
 form_show(form_child(v->panel,"rep_war_notice_title_art124",b),!join,b);
 P title=form_child(v->panel,"rep_war_notice_title124",b);if(title)REP_UI_API2934(0x2eba34,void(*)(P,U))(title,join?0xff232c39u:0xffcae8f5u);
 letter_label(v->panel,"rep_war_notice_title124",join?(en?"Joined the war":"参战"):(en?"Notice":"提示"),b);
 rep_named2932(v->panel,"rep_war_notice_body124",40*k,join?143*k:76*k,w-80*k,join?54*k:110*k,b);
 rep_named2932(v->panel,"rep_war_notice_flag124",(w-42*k)*.5f-110*k,143*k,42*k,42*k,b);
 form_show(form_child(v->panel,"rep_war_notice_flag124",b),join,b);
 rep_named2932(v->panel,"rep_war_notice_confirm124",(w-220*k)*.5f,h-92*k,220*k,52*k,b);
 letter_label(v->panel,"rep_war_notice_confirm124_t",en?"Confirm":"确认",b);
}
int rep_war_notice_open124(P kernel,P scene,P b){
 P world=ptr(b,0x37c3ad0),state=b+0x39ffa50;
 if(!rep_live(state,b)||ptr(world,8)!=clean(kernel)||!valid(scene)||ptr(scene,8)!=clean(kernel))return 0;
 P form=ptr(scene,0x60);if(!valid(form))return 0;RepWarNotice124*v=rep_notice_view124(b);
 if(rep_notice_current124(v,b)){rep_notice_fit124(v,kernel,b);return 1;}
 P workspace=form_child(form,"dip_ws_page",b);if(workspace&&*(unsigned char*)(clean(workspace)+0x154))return 0;
 U event[4];if(!rep_war_event_pending124(state,event,b))return 0;
 P panel=rep_child(form,b,"rep_war_notice124",rep_war_notice_layout124,sizeof(rep_war_notice_layout124),"GroupBox");if(!panel)return 0;
 *v=(RepWarNotice124){.scene=clean(scene),.form=form,.world=world,.panel=panel};for(U i=0;i<4;i++)v->event[i]=event[i];
 int en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;char body[512],key[48];U n=append92(key,0,sizeof(key),"country_");number92(key,n,sizeof(key),event[0]);
 n=append92(body,0,sizeof(body),rep_word(b,key,en?"Unknown polity":"未知国家"));
 if(event[3]==1){n=append92(body,n,sizeof(body),en?" declared war on ":"向");U at=append92(key,0,sizeof(key),"country_");number92(key,at,sizeof(key),event[1]);n=append92(body,n,sizeof(body),rep_word(b,key,en?"Unknown polity":"未知国家"));append92(body,n,sizeof(body),en?".":"宣战");}
 letter_label(panel,"rep_war_notice_body124",body,b);
 n=append92(key,0,sizeof(key),"flag_");n=number92(key,n,sizeof(key),event[0]);append92(key,n,sizeof(key),".png");P flag=form_child(panel,"rep_war_notice_flag124",b);if(flag)REP_UI_API2934(0x2ea954,int(*)(P,const char*))(flag,key);
 rep_notice_fit124(v,kernel,b);form_show(panel,1,b);return 1;
}
static int rep_notice_close124(RepWarNotice124*v,P b){
 if(!rep_notice_current124(v,b))return 0;
 if(!rep_war_event_ack124(b+0x39ffa50,v->event,b))return 1;
 form_show(v->panel,0,b);v->pressed=0;v->scene=0;return 1;
}
int rep_war_notice_back124(P scene,P kernel,P b){
 RepWarNotice124*v=rep_notice_view124(b);return v->scene==clean(scene)&&ptr(scene,8)==clean(kernel)?rep_notice_close124(v,b):0;
}
int rep_war_notice_input124(P form,P event,P b){
 RepWarNotice124*v=rep_notice_view124(b);if(v->form!=clean(form)||!rep_notice_current124(v,b))return 0;
 U phase=value(event,8),finger=value(event,20);if(phase>3)return 1;float x=*(float*)(event+12),y=*(float*)(event+16);
 int hit=rep_hit(form_child(v->panel,"rep_war_notice_confirm124",b),x,y);
 if(!phase){v->pressed=hit;v->finger=finger;v->x=x;v->y=y;return 1;}
 if(finger!=v->finger)return 1;if(phase==3){v->pressed=0;return 1;}
 float dx=x-v->x,dy=y-v->y;if(dx*dx+dy*dy>24.f*24.f)v->pressed=0;
 if(phase==2){int activate=hit&&v->pressed;v->pressed=0;if(activate)rep_notice_close124(v,b);}return 1;
}
