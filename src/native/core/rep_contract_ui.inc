/* Original 12.4 diplomacy supplies scene lifetime and country metadata only.
 * All exposed player controls below belong to this controller and the same
 * receipt-backed negotiation policy that owns AI and historical openings. */
#include "rep_bundle2934.h"
#include "diplomacy_view124.h"
#ifndef REP_UI_API2934
#define REP_UI_API2934(offset,type) ((type)(b+(offset)))
#endif
/* Android may return different allocation tags for the same live widget.
 * Compare identities canonically; keep the actual engine-owned object pointer. */
static int rep_same_widget2937(P a,P c){return clean(a)==clean(c);}
#define D124_FRAME(PREFIX) "<Image id='" PREFIX "_paper' texture='ui/ad124/paper.png' drawmode='tile' margin='18' touch='false'/>" \
 "<Image texture='ui/ad124/frame_tl.png' drawmode='stretch' width='32' height='32' halign='left' valign='top' touch='false'/><Image texture='ui/ad124/frame_tr.png' drawmode='stretch' width='32' height='32' halign='right' valign='top' touch='false'/>" \
 "<Image texture='ui/ad124/frame_bl.png' drawmode='stretch' width='32' height='32' halign='left' valign='bottom' touch='false'/><Image texture='ui/ad124/frame_br.png' drawmode='stretch' width='32' height='32' halign='right' valign='bottom' touch='false'/>" \
 "<Image texture='ui/ad124/frame_top.png' drawmode='stretch' height='24' margin='32,0,32,0' valign='top' touch='false'/><Image texture='ui/ad124/frame_bottom.png' drawmode='stretch' height='24' margin='32,0,32,0' valign='bottom' touch='false'/>" \
 "<Image texture='ui/ad124/frame_left.png' drawmode='stretch' width='24' margin='0,32,0,32' halign='left' touch='false'/><Image texture='ui/ad124/frame_right.png' drawmode='stretch' width='24' margin='0,32,0,32' halign='right' touch='false'/>"
#define D124_TITLE(ID) "<GroupBox id='" ID "' touch='false'><Image texture='ui/ad124/title_left.png' drawmode='stretch' width='40' halign='left' touch='false'/><Image texture='ui/ad124/title_middle.png' drawmode='stretch' margin='40,0,40,0' touch='false'/><Image texture='ui/ad124/title_right.png' drawmode='stretch' width='40' halign='right' touch='false'/></GroupBox>"
#define D124_ENTRY(ID,ART,TEXT) "<Button id='" ID "' width='52' height='80' normaltexture='' darkpressed='true'><Image id='" ID "_glyph124' texture='ui/diplomacy124/" ART ".png' drawmode='stretch' height='52' width='52' halign='center' valign='top' touch='false'/><Label id='" ID "_t' string='" TEXT "' height='22' margin='0,60,0,0' valign='top' font='font_diplomacy124_small' color='#F5E8CA' adaptive='true' breakwords='true' htextalign='center' vtextalign='center' touch='false'/></Button>"
#define D124_BAR(ID) "<GroupBox id='" ID "' touch='false'><Image texture='ui/diplomacy124/toolbar_left.png' width='26' halign='left' drawmode='stretch' touch='false'/><Image texture='ui/diplomacy124/toolbar_middle.png' margin='26,0,33,0' drawmode='stretch' touch='false'/><Image texture='ui/diplomacy124/toolbar_right.png' width='33' halign='right' drawmode='stretch' touch='false'/></GroupBox>"
static const char rep_list_bar124[]=D124_BAR("rep_list_toolbar124");

#define D124_BUTTON(ID,TEXT) "<Button id='" ID "' width='120' height='44' normaltexture='' darkpressed='true'><Image id='" ID "_blue_left124' texture='ui/ad124/blue_left.png' width='10' halign='left' drawmode='stretch' touch='false'/><Image id='" ID "_blue_middle124' texture='ui/ad124/blue_middle.png' margin='10,0,10,0' drawmode='stretch' touch='false'/><Image id='" ID "_blue_right124' texture='ui/ad124/blue_right.png' width='10' halign='right' drawmode='stretch' touch='false'/><Label id='" ID "_t' string='" TEXT "' font='font_diplomacy124_small' color='#F5E8CA' adaptive='true' breakwords='true' htextalign='center' vtextalign='center' touch='false'/></Button>"
#define D124_TEXT(ID,COLOR) "<Label id='" ID "' font='font_diplomacy124_small' color='" COLOR "' adaptive='true' breakwords='true' htextalign='left' vtextalign='top' touch='false'/>"
#define D124_COLUMN(N,TEXT) "<Image id='rep_col_" N "' texture='ui/ad124/paper.png' drawmode='tile' touch='false'/><Image id='rep_col_head_" N "' texture='ui/ad124/title_middle.png' drawmode='stretch' touch='false'/><Label id='rep_col_title_" N "' string='" TEXT "' font='font_diplomacy124_small' color='#F5E8CA' adaptive='true' breakwords='true' htextalign='center' vtextalign='center' touch='false'/>"
static const char rep_terms_entry[]=D124_ENTRY("rep_terms","entry_agreement","协议");
static const char rep_entry_aid124[]=D124_ENTRY("rep_aid_entry124","entry_aid","援助");
static const char rep_entry_war124[]=D124_ENTRY("rep_war_entry124","entry_war","宣战 / 议和");
static const char rep_terms_layout[]=
 "<GroupBox id='rep_terms_panel' visible='false' z='220'><Image id='rep_modal_mask124' image='block.png' color='#0000008C' drawmode='stretch' touch='false'/><GroupBox id='rep_terms_card' width='920' height='560' clipped='false'>"
 D124_FRAME("rep_terms") D124_TITLE("rep_heading_art")
 D124_BUTTON("rep_prev","‹") D124_BUTTON("rep_next","›")
 "<Label id='rep_polity' font='font_diplomacy124_title' color='#F5E8CA' adaptive='true' breakwords='true' htextalign='center' vtextalign='center' touch='false'/>"
 D124_TEXT("rep_status","#392C23")
 D124_COLUMN("0","我方提议") D124_COLUMN("1","我方要求") D124_COLUMN("2","条约")
 "<Image id='rep_col_3' texture='ui/diplomacy124/reasons.png' drawmode='stretch' touch='false'/><Image id='rep_col_head_3' texture='ui/ad124/title_middle.png' drawmode='stretch' touch='false'/><Label id='rep_col_title_3' string='态度理由' font='font_diplomacy124_small' color='#F5E8CA' adaptive='true' htextalign='center' vtextalign='center' touch='false'/>"
 D124_TEXT("rep_gold","#392C23") D124_TEXT("rep_request_gold124","#392C23")
 D124_BUTTON("rep_gold_minus","−100") D124_BUTTON("rep_gold_plus","+100")
 D124_BUTTON("rep_request_minus124","−100") D124_BUTTON("rep_request_plus124","+100")
 D124_BUTTON("rep_trade","贸易协定") D124_BUTTON("rep_partner","外交伙伴") D124_BUTTON("rep_marriage","联姻")
 D124_BUTTON("rep_bundle_passage124","军事通行") D124_BUTTON("rep_bundle_alliance","同盟") D124_BUTTON("rep_bundle_peace124","议和")
 D124_BUTTON("rep_passage","军事通行") D124_BUTTON("rep_alliance","缔结 / 解除同盟")
 D124_TEXT("rep_demands","#392C23") D124_TEXT("rep_mail","#392C23") D124_TEXT("rep_reason","#F5E8CA")
 D124_TEXT("rep_current_label124","#392C23")
 D124_BUTTON("rep_current_trade124","贸易") D124_BUTTON("rep_current_partner124","外交伙伴") D124_BUTTON("rep_current_marriage124","联姻") D124_BUTTON("rep_current_passage124","通行") D124_BUTTON("rep_current_alliance124","同盟")
 D124_BUTTON("rep_refuse","谢绝来函")

 "</GroupBox><GroupBox id='rep_toolbar124'>" D124_BAR("rep_toolbar_art124") D124_ENTRY("rep_aid","entry_aid","援助") D124_ENTRY("rep_contracts_tab","entry_agreement","协议") D124_ENTRY("rep_warpeace","entry_war","宣战") D124_ENTRY("rep_exit","entry_cancel","取消") D124_ENTRY("rep_primary","entry_confirm","确认") "</GroupBox><GroupBox id='rep_aid_card124' visible='false' clipped='false' width='1000' height='600'>"
 D124_FRAME("rep_aid") D124_TITLE("rep_aid_title_art124")
 "<Label id='rep_aid_title124' font='font_diplomacy124_title' color='#F5E8CA' htextalign='center' vtextalign='center' touch='false'/>" D124_TEXT("rep_aid_country_left124","#392C23") D124_TEXT("rep_aid_country_right124","#392C23")
 "<Image id='rep_aid_circle_left124' image='block.png' color='#46382B' drawmode='stretch' touch='false'/><Image id='rep_aid_circle_right124' image='block.png' color='#46382B' drawmode='stretch' touch='false'/>"
 "<Image id='rep_aid_portrait_left124' drawmode='stretch' touch='false'/><Image id='rep_aid_portrait_right124' drawmode='stretch' touch='false'/>"
 "<Image id='rep_aid_frame_left124' texture='ui/diplomacy124/portrait_mask.png' drawmode='stretch' touch='false'/><Image id='rep_aid_frame_right124' texture='ui/diplomacy124/portrait_mask.png' drawmode='stretch' touch='false'/>"
 "<Image id='rep_aid_flag_left124' drawmode='stretch' touch='false'/><Image id='rep_aid_flag_right124' drawmode='stretch' touch='false'/>"
 D124_TITLE("rep_aid_leader_left_art124") D124_TITLE("rep_aid_leader_right_art124")
 "<Label id='rep_aid_leader_left124' font='font_diplomacy124_title' color='#F5E8CA' htextalign='center' vtextalign='center' touch='false'/><Label id='rep_aid_leader_right124' font='font_diplomacy124_title' color='#F5E8CA' htextalign='center' vtextalign='center' touch='false'/>"
 "<Image id='rep_aid_amount_art124' texture='ui/ad124/paper.png' drawmode='tile' touch='false'/><Image id='rep_aid_description_art124' texture='ui/ad124/paper.png' drawmode='tile' touch='false'/>"
 D124_TITLE("rep_aid_amount_head124") D124_TITLE("rep_aid_description_head124")
 "<Label id='rep_aid_amount_title124' string='援助' color='#F5E8CA' font='font_diplomacy124_small' htextalign='center' vtextalign='center' touch='false'/><Label id='rep_aid_description_title124' string='描述' color='#F5E8CA' font='font_diplomacy124_small' htextalign='center' vtextalign='center' touch='false'/>"
 "<Image id='rep_aid_gold_art124' texture='ui/diplomacy124/aid_value_field.png' drawmode='stretch' touch='false'/><Image id='rep_aid_materials_art124' texture='ui/diplomacy124/aid_value_field.png' drawmode='stretch' touch='false'/><Image id='rep_aid_gold_icon124' texture='ui/diplomacy124/aid_gold_icon.png' drawmode='stretch' touch='false'/><Image id='rep_aid_materials_icon124' texture='ui/diplomacy124/aid_materials_icon.png' drawmode='stretch' touch='false'/>"
 "<Label id='rep_aid_gold124' font='font_diplomacy124_title' color='#F5E8CA' htextalign='center' vtextalign='center' touch='false'/><Label id='rep_aid_materials124' font='font_diplomacy124_title' color='#F5E8CA' htextalign='center' vtextalign='center' touch='false'/>" D124_TEXT("rep_aid_description124","#392C23")
 "<Button id='rep_aid_gold_plus124' normaltexture='ui/diplomacy124/aid_up.png' drawmode='stretch' darkpressed='true'/><Button id='rep_aid_gold_minus124' normaltexture='ui/diplomacy124/aid_down.png' drawmode='stretch' darkpressed='true'/><Button id='rep_aid_materials_plus124' normaltexture='ui/diplomacy124/aid_up.png' drawmode='stretch' darkpressed='true'/><Button id='rep_aid_materials_minus124' normaltexture='ui/diplomacy124/aid_down.png' drawmode='stretch' darkpressed='true'/>"
 D124_BUTTON("rep_aid_confirm124","确认") "<Button id='rep_aid_close124' normaltexture='ui/ad124/close.png' drawmode='stretch' darkpressed='true'/>"
 "</GroupBox></GroupBox>";
static const char rep_workspace_close_xml2937[]=D124_BUTTON("rep_workspace_close2937","返回战场");
static const char rep_war_notice_layout124[]=
 "<GroupBox id='rep_war_notice124' visible='false' z='400'><Image image='block.png' color='#00000099' drawmode='stretch' touch='false'/><GroupBox id='rep_war_notice_card124' clipped='false'>"
 D124_FRAME("rep_war_notice") D124_TITLE("rep_war_notice_title_art124")
 "<Label id='rep_war_notice_title124' font='font_diplomacy124_title' color='#F5E8CA' htextalign='center' vtextalign='center' touch='false'/>"
 "<Label id='rep_war_notice_body124' font='font_diplomacy124_title' color='#392C23' adaptive='true' breakwords='true' htextalign='center' vtextalign='center' touch='false'/>"
 "<Image id='rep_war_notice_flag124' drawmode='stretch' touch='false'/>"
 D124_BUTTON("rep_war_notice_confirm124","确认")
 "</GroupBox></GroupBox>";
extern int rep_war_notice_input124(P,P,P);
#undef D124_BUTTON
#undef D124_TEXT
#undef D124_COLUMN
#undef D124_FRAME
#undef D124_TITLE
#undef D124_ENTRY
#undef D124_BAR
typedef struct {
 P form,world,entry,panel;U human,era,peer,kind,round,revision,open;
 U relations,epoch,bundle,aid,aidGold;RepBundle2934 proposal;
 U confirm,notice,pressed,finger,language;float x,y;
 U aidMaterials,attempted,portraitPeer124;
 P fadeStart124;U fadeKind124,listPage124;
 U listCountry124,listMoved124,listThumb124;float listStartOffset124;
} RepWindow;
_Static_assert(0x180+sizeof(RepScope)<=0x300&&0x300+sizeof(RepWindow)<=0xe00,"diplomacy window reservation");
/* Only pure native UI data/metadata operations may enter the retired stock
 * diplomacy mode, and only for the duration of an owned synchronous call. */
typedef struct {P kernel,world;U depth,reserved;} RepUiScope124;
static RepUiScope124 *rep_ui_scope124(P b){return (RepUiScope124*)(b+JL_OPPONENT2922+0xe00);}
_Static_assert(0xe00+sizeof(RepUiScope124)<=0x1000,"owned diplomacy scope");
static int rep_scope_begin124(P kernel,P b,RepUiScope124*old){
 P world=ptr(b,0x37c3ad0);if(!rep_live(b+0x39ffa50,b)||!valid(kernel)||ptr(world,8)!=clean(kernel))return 0;
 RepUiScope124*s=rep_ui_scope124(b);*old=*s;if(s->depth&&(s->kernel!=clean(kernel)||s->world!=world||s->depth>=8))return 0;
 *s=(RepUiScope124){.kernel=clean(kernel),.world=world,.depth=old->depth+1};return 1;
}
static void rep_scope_end124(P b,const RepUiScope124*old){*rep_ui_scope124(b)=*old;}
static int rep_native_context124(P kernel,P b){
 RepUiScope124 old;if(!rep_scope_begin124(kernel,b,&old))return 0;int result=REP_UI_API2934(0x205ddf0,int(*)(P))(kernel);rep_scope_end124(b,&old);return result;
}
static int rep_native_select124(P kernel,U peer,P b){
 P state=b+0x39ffa50,scene=ptr(b,0x4b32390);
 if(ptr(b,0x4b323b0)!=clean(kernel)||!valid(scene)||ptr(scene,8)!=clean(kernel)||!rep_listed_pair(state,rep_player(state),peer,b))return 0;
 RepUiScope124 old;if(!rep_scope_begin124(kernel,b,&old))return 0;
 /* The old selector also filters by the stock diplomacy candidate table.
  * Our policy has already validated the party. Commit only UI selection;
  * the native call below is a metadata painter, never a decision owner. */
 if(value(b,0x4b324a8)!=peer){*(U*)(b+0x4b324a8)=peer;*(U*)(b+0x4b32398)=value(b,0x4b32398)+1;}
 *(unsigned char*)(b+0x4b324ac)=*(unsigned char*)(b+0x4b324b0)=0;
 /* 205eae0 also picks a stock candidate. Use only its lower-level card data
  * painter: explicit (side,country), no selected-global writes or quotes. */
 REP_UI_API2934(0x20616e4,void(*)(P,U,U))(kernel,0,rep_player(state));
 REP_UI_API2934(0x20616e4,void(*)(P,U,U))(kernel,1,peer);rep_scope_end124(b,&old);
 return 1;
}
static RepWindow*rep_windows(P b){return (RepWindow*)(b+JL_OPPONENT2922+0x300);}
static void rep_fade_start124(RepWindow*,U,P);
extern void rep_list_page124(P,P,P);
extern int rep_military_available2934(P,U,U,P);
extern int rep_military_quote2934(P,U,U,U*,P);
extern int rep_military_decide2934(P,U,U,U,U,P);
extern int rep_resource124(P,U,U,P);
extern int rep_aid_resources124(P,U,U,U,U,U,P);
extern int rep_end_passage124(P,U,U,U,P);
extern int rep_explain124(P,const RepBundle2934*,RepBundleQuote2934*,P);
static const char*rep_kind_title(U kind,U en,P b){
 (void)b;static const char zh[9][28]={"外交谈判","贸易协定","外交伙伴","联姻","宣战","议和","军事通行","缔结同盟","解除同盟"};
 static const char english[9][28]={"Negotiation","Trade","Partnership","Marriage","Declare war","Negotiate peace","Military passage","Form alliance","End alliance"};
 return en?english[kind<9?kind:0]:zh[kind<9?kind:0];
}
static int rep_box2932(P widget,float x,float y,float w,float h,P b){
 if(!widget)return 0;widget=clean(widget);
 float dx=*(float*)(widget+0x5c)-x,dy=*(float*)(widget+0x60)-y;
 if(dx>=-.02f&&dx<=.02f&&dy>=-.02f&&dy<=.02f&&*(float*)(widget+0x64)==0&&*(float*)(widget+0x68)==0&&*(float*)(widget+0x3c)==w&&*(float*)(widget+0x40)==h&&value(widget,0x54)==0&&value(widget,0x58)==2)return 0;
 float margin[4]={x,y,0,0};
 ((void(*)(P,float,float))(b+0x2e5ce8))(widget,w,h);
 ((void(*)(P,int))(b+0x2e5c1c))(widget,0);((void(*)(P,int))(b+0x2e5c68))(widget,2);
 ((void(*)(P,const float*))(b+0x2e4e64))(widget,margin);return 1;
}
static int rep_named2932(P panel,const char*id,float x,float y,float w,float h,P b){
 P widget=form_child(panel,id,b);int changed=rep_box2932(widget,x,y,w,h,b);if(!widget)return changed;
 char label[64];U n=append92(label,0,sizeof(label),id);append92(label,n,sizeof(label),"_t");P text=form_child(widget,label,b);if(text)changed|=rep_box2932(text,0,0,w,h,b);
 const char pieces[3][16]={"_blue_left124","_blue_middle124","_blue_right124"};float cap=h*10.f/52.f;for(U i=0;i<3;i++){n=append92(label,0,sizeof(label),id);append92(label,n,sizeof(label),pieces[i]);P art=form_child(widget,label,b);if(art)changed|=rep_box2932(art,i==0?0:i==1?cap:w-cap,0,i==1?w-2*cap:cap,h,b);}return changed;
}
static U rep_signed_number2932(char*buf,U n,U capacity,long number){n=append92(buf,n,capacity,number<0?"−":"+");return number92(buf,n,capacity,(U)(number<0?-number:number));}
static int rep_workspace_visible2934(RepWindow*v,P b){P page=form_child(v->form,"dip_ws_page",b);return page&&*(unsigned char*)(clean(page)+0x154);}
static int rep_context124(P form,P b){
 P s=ptr(b,0x4b32390),k=ptr(b,0x4b323b0);
 return valid(s)&&valid(k)&&ptr(s,0x60)==clean(form)&&rep_native_context124(k,b);
}
static U rep_workspace_peer2934(P form,P state,P b){U peer=value(b,0x4b324a8);return rep_context124(form,b)&&rep_listed_pair(state,rep_player(state),peer,b)?peer:0;}
static RepBundle2934 rep_bundle_view2934(RepWindow*v){RepBundle2934 x=v->proposal;x.peer=v->peer;x.round=v->round;x.revision=v->revision;return x;}
static void rep_refresh124(RepWindow*v,P b){P stamp=form_child(v->form,"dip_ad_stamp",b);if(stamp)*(P*)(clean(stamp)+0x1a0)=0;}
static int rep_terms_children2932(RepWindow*v,float w,float h,P b){
 P p=v->panel;int changed=0;float k=h/490.f,pad=28.f*k,gap=12.f*k,reason_w=230.f*k;
 float colw=(w-56.f*k-reason_w-24.f*k)/3.f,x[4]={pad,pad+colw+gap,pad+2*(colw+gap),w-258.f*k},cw[4]={colw,colw,colw,reason_w};
 float cy=92.f*k,ch=h-204.f*k,iy=cy+42.f*k,rh=(ch-54.f*k)/6.f;
 changed|=rep_named2932(p,"rep_heading_art",(w-340*k)*.5f,-18*k,340*k,44*k,b);changed|=rep_named2932(p,"rep_prev",16*k,-14*k,40*k,36*k,b);changed|=rep_named2932(p,"rep_next",w-56*k,-14*k,40*k,36*k,b);
 changed|=rep_named2932(p,"rep_polity",(w-300*k)*.5f,-14*k,300*k,36*k,b);changed|=rep_named2932(p,"rep_status",34*k,32*k,w-68*k,38*k,b);
 for(U i=0;i<4;i++){char id[32];U n=append92(id,0,sizeof(id),"rep_col_");number92(id,n,sizeof(id),i);changed|=rep_named2932(p,id,x[i],cy,cw[i],ch,b);n=append92(id,0,sizeof(id),"rep_col_head_");number92(id,n,sizeof(id),i);changed|=rep_named2932(p,id,x[i],cy,cw[i],30*k,b);n=append92(id,0,sizeof(id),"rep_col_title_");number92(id,n,sizeof(id),i);changed|=rep_named2932(p,id,x[i]+2*k,cy,cw[i]-4*k,30*k,b);}
 const char labels[2][20]={"rep_gold","rep_request_gold124"};const char minus[2][21]={"rep_gold_minus","rep_request_minus124"};const char plus[2][20]={"rep_gold_plus","rep_request_plus124"};
 for(U i=0;i<2;i++){changed|=rep_named2932(p,labels[i],x[i]+8*k,iy,cw[i]-16*k,58*k,b);changed|=rep_named2932(p,minus[i],x[i]+8*k,iy+66*k,(cw[i]-20*k)*.5f,38*k,b);changed|=rep_named2932(p,plus[i],x[i]+12*k+(cw[i]-20*k)*.5f,iy+66*k,(cw[i]-20*k)*.5f,38*k,b);}
 const char clauses[6][22]={"rep_trade","rep_partner","rep_marriage","rep_bundle_passage124","rep_bundle_alliance","rep_bundle_peace124"};for(U i=0;i<6;i++)changed|=rep_named2932(p,clauses[i],x[2]+6*k,iy+i*(rh+2*k),cw[2]-12*k,rh,b);
 const char military[2][13]={"rep_passage","rep_alliance"};for(U i=0;i<2;i++)changed|=rep_named2932(p,military[i],x[0]+6*k,iy+i*50*k,cw[0]-12*k,42*k,b);
 changed|=rep_named2932(p,"rep_demands",x[1]+8*k,iy,cw[1]-16*k,ch-50*k,b);changed|=rep_named2932(p,"rep_mail",x[2]+8*k,iy,cw[2]-16*k,ch-50*k,b);changed|=rep_named2932(p,"rep_reason",x[3]+12*k,iy,cw[3]-24*k,ch-50*k,b);
 changed|=rep_named2932(p,"rep_current_label124",46*k,h-96*k,w-92*k,24*k,b);const char active[5][24]={"rep_current_trade124","rep_current_partner124","rep_current_marriage124","rep_current_passage124","rep_current_alliance124"};float aw=(w-92*k-24*k)/5;
 for(U i=0;i<5;i++)changed|=rep_named2932(p,active[i],46*k+i*(aw+6*k),h-68*k,aw,34*k,b);
 changed|=rep_named2932(p,"rep_refuse",x[2]+6*k,iy+3*(rh+2*k),cw[2]-12*k,rh,b);
 return changed;
}

static const char* rep_name124(P string){return *(unsigned char*)string&1?(const char*)ptr(string,16):(const char*)(string+1);}
static void rep_copy_picture124(P destination,P source,P b){
 if(!destination||!source)return;
 P texture=ptr(source,0x1b8);if(texture){const char*path=rep_name124(texture+0x28);if(path&&*path){REP_UI_API2934(0x2ea92c,void(*)(P,int))(destination,7);REP_UI_API2934(0x2ea57c,void(*)(P,const char*))(destination,path);return;}}
 P sprite=ptr(source,0x1c0);if(!sprite)return;
 U bytes=*(unsigned char*)sprite&1?(U)raw(sprite,8):*(unsigned char*)sprite>>1;
 const char* key=rep_name124(sprite);if(!bytes||bytes>512||!key)return;
 /* SetImage/SetTexture retain their own resource references. Sprite/texture
  * pointers are never stolen or shared by raw assignment between controls. */
 REP_UI_API2934(0x2ea92c,void(*)(P,int))(destination,7);
 REP_UI_API2934(0x2ea954,int(*)(P,const char*))(destination,key);
 if(!ptr(destination,0x1c0))REP_UI_API2934(0x2ea57c,void(*)(P,const char*))(destination,key);
}
static int rep_aid_fit124(RepWindow*v,float screen_w,float screen_h,P b){
 if(!v->panel)return 0;P panel=v->panel,card=form_child(panel,"rep_aid_card124",b);if(!card)return 0;
 float k=screen_h/1080.f,w=1594.f*k;if(w>screen_w-44.f*k)w=screen_w-44.f*k;float h=848.f*k,x=(screen_w-w)*.5f,y=(screen_h-h)*.5f;
 float portrait=400.f*k,py=232.f*k,px[2]={48.f*k,w-448.f*k};int changed=rep_box2932(card,x,y,w,h,b);
 changed|=rep_named2932(panel,"rep_aid_title_art124",(w-298*k)*.5f,-15*k,298*k,45*k,b);changed|=rep_named2932(panel,"rep_aid_title124",(w-298*k)*.5f,-15*k,298*k,45*k,b);
 changed|=rep_named2932(panel,"rep_aid_close124",13*k,13*k,52*k,52*k,b);
 const char sides[2][6]={"left","right"};for(U i=0;i<2;i++){
  char id[48];U n=append92(id,0,sizeof(id),"rep_aid_portrait_");n=append92(id,n,sizeof(id),sides[i]);append92(id,n,sizeof(id),"124");changed|=rep_named2932(panel,id,px[i],py,portrait,portrait,b);
  changed|=rep_named2932(panel,i?"rep_aid_circle_right124":"rep_aid_circle_left124",px[i],py,portrait,portrait,b);
  n=append92(id,0,sizeof(id),"rep_aid_frame_");n=append92(id,n,sizeof(id),sides[i]);append92(id,n,sizeof(id),"124");changed|=rep_named2932(panel,id,px[i],py,portrait,portrait,b);
  n=append92(id,0,sizeof(id),"rep_aid_country_");n=append92(id,n,sizeof(id),sides[i]);append92(id,n,sizeof(id),"124");changed|=rep_named2932(panel,id,px[i]+70*k,46*k,320*k,36*k,b);
  n=append92(id,0,sizeof(id),"rep_aid_flag_");n=append92(id,n,sizeof(id),sides[i]);append92(id,n,sizeof(id),"124");changed|=rep_named2932(panel,id,px[i]+34*k,46*k,36*k,36*k,b);
  n=append92(id,0,sizeof(id),"rep_aid_leader_");n=append92(id,n,sizeof(id),sides[i]);append92(id,n,sizeof(id),"124");changed|=rep_named2932(panel,id,px[i],615*k,400*k,44*k,b);
 }
 float aw=520*k;if(aw>w-944*k)aw=w-944*k;float ax=(w-aw)*.5f,ay=126*k;
 changed|=rep_named2932(panel,"rep_aid_amount_art124",ax,ay,aw,280*k,b);changed|=rep_named2932(panel,"rep_aid_amount_head124",ax,ay,aw,36*k,b);changed|=rep_named2932(panel,"rep_aid_amount_title124",ax,ay,aw,36*k,b);
 const char plus[2][26]={"rep_aid_gold_plus124","rep_aid_materials_plus124"};const char minus[2][27]={"rep_aid_gold_minus124","rep_aid_materials_minus124"};const char values[2][21]={"rep_aid_gold124","rep_aid_materials124"};
 for(U i=0;i<2;i++){float cx=ax+aw*(i?.825f:.175f);changed|=rep_named2932(panel,plus[i],cx-55*k,ay+47*k,110*k,54*k,b);changed|=rep_named2932(panel,i?"rep_aid_materials_art124":"rep_aid_gold_art124",cx-85*k,ay+120*k,170*k,42*k,b);changed|=rep_named2932(panel,i?"rep_aid_materials_icon124":"rep_aid_gold_icon124",cx-81*k,ay+123*k,36*k,36*k,b);changed|=rep_named2932(panel,values[i],cx-41*k,ay+120*k,124*k,42*k,b);changed|=rep_named2932(panel,minus[i],cx-55*k,ay+192*k,110*k,54*k,b);}
 changed|=rep_named2932(panel,"rep_aid_description_art124",ax,431*k,aw,166*k,b);changed|=rep_named2932(panel,"rep_aid_description_head124",ax,431*k,aw,36*k,b);changed|=rep_named2932(panel,"rep_aid_description_title124",ax,431*k,aw,36*k,b);changed|=rep_named2932(panel,"rep_aid_description124",ax+24*k,477*k,aw-48*k,104*k,b);
 changed|=rep_named2932(panel,"rep_aid_leader_left_art124",48*k,615*k,400*k,44*k,b);changed|=rep_named2932(panel,"rep_aid_leader_right_art124",w-448*k,615*k,400*k,44*k,b);
 changed|=rep_named2932(panel,"rep_aid_confirm124",(w-220*k)*.5f,742*k,220*k,52*k,b);return changed;
}
static void rep_aid_paint124(RepWindow*v,P state,int en,P b){
 P p=v->panel;char buf[320],key[40];letter_label(p,"rep_aid_title124",en?"Aid":"援助",b);letter_label(p,"rep_aid_confirm124_t",en?"Confirm":"确认",b);
 U n=number92(buf,0,sizeof(buf),v->aidGold);letter_label(p,"rep_aid_gold124",buf,b);
 n=number92(buf,0,sizeof(buf),v->aidMaterials);letter_label(p,"rep_aid_materials124",buf,b);
 int ag=rep_resource124(state,0,0,b),am=rep_resource124(state,0,1,b);
 letter_label(p,"rep_aid_amount_title124",en?"Aid":"援助",b);letter_label(p,"rep_aid_description_title124",en?"Description":"描述",b);
 const char* text=en?"Thank you for your assistance. The shown gold and materials transfer after confirmation.":"感谢您的援助。确认后，对方将获得显示的金币与物资。";
 if(ag<0||am<0||(U)ag<v->aidGold||(U)am<v->aidMaterials)text=en?"Your treasury cannot cover these amounts.":"当前国库不足以支付所选资源。";
 if(v->attempted&&v->notice==REP_UNAVAILABLE)text=en?"Aid cannot be sent. Review contact, peace and both treasuries.":"无法援助：请核对接触状态、和平关系与双方国库。";
 letter_label(p,"rep_aid_description124",text,b);
 for(U i=0;i<2;i++){
  U id=i?v->peer:v->human;n=append92(key,0,sizeof(key),"country_");number92(key,n,sizeof(key),id);letter_label(p,i?"rep_aid_country_right124":"rep_aid_country_left124",rep_word(b,key,"—"),b);
  P leader=form_child(v->form,i?"dip_ws_right_leader":"dip_ws_left_leader",b);if(leader)letter_label(p,i?"rep_aid_leader_right124":"rep_aid_leader_left124",rep_name124(clean(leader)+0x180),b);
  if(v->portraitPeer124!=v->peer){
   P dest=form_child(p,i?"rep_aid_portrait_right124":"rep_aid_portrait_left124",b),source=form_child(v->form,i?"dip_ws_right_portrait":"dip_ws_left_portrait",b);rep_copy_picture124(dest,source,b);
   n=append92(key,0,sizeof(key),"flag_");n=number92(key,n,sizeof(key),id);append92(key,n,sizeof(key),".png");P flag=form_child(p,i?"rep_aid_flag_right124":"rep_aid_flag_left124",b);if(flag)REP_UI_API2934(0x2ea954,int(*)(P,const char*))(flag,key);
  }
 }
 if(ptr(form_child(p,"rep_aid_portrait_left124",b),0x1c0)&&ptr(form_child(p,"rep_aid_portrait_right124",b),0x1c0))v->portraitPeer124=v->peer;
}
static void rep_terms_paint(RepWindow*v,P state,P b){
 int en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;v->round=value(state,32);v->revision=rep_store(b)->live.revision;v->language=en;
 letter_label(v->entry,"rep_terms_t",en?"Agreement":"协议",b);
 letter_label(v->form,"rep_aid_entry124_t",en?"Aid":"援助",b);
 P entry_pair=bilateral(state,v->human,value(b,0x4b324a8),b);letter_label(v->form,"rep_war_entry124_t",entry_pair&&!value(entry_pair,20)?(en?"Peace":"议和"):(en?"War":"宣战"),b);
 if(!v->open)return;P p=v->panel;form_show(form_child(p,"rep_terms_card",b),!v->aid,b);form_show(form_child(p,"rep_aid_card124",b),v->aid,b);form_show(form_child(p,"rep_modal_mask124",b),v->aid,b);form_show(form_child(p,"rep_toolbar124",b),!v->aid,b);if(v->aid){rep_aid_paint124(v,state,en,b);return;}P card=form_child(p,"rep_terms_card",b);
 if(card)rep_terms_children2932(v,*(float*)(clean(card)+0x3c),*(float*)(clean(card)+0x40),b);
 if(!rep_listed_pair(state,v->human,v->peer,b)){v->peer=rep_neighbor(state,v->human,0,1,b);v->confirm=0;}
 P pair=bilateral(state,v->human,v->peer,b);U grade=pair?value(pair,20):99;
 char buf[640],key[40];U n=append92(key,0,sizeof(key),"country_");number92(key,n,sizeof(key),v->peer);
 n=append92(buf,0,sizeof(buf),v->aid?(en?"Aid · ":"援助 · "):(en?"Diplomacy · ":"外交 · "));append92(buf,n,sizeof(buf),rep_word(b,key,en?"No eligible country":"没有可交涉国家"));letter_label(p,"rep_polity",buf,b);
 const char* status=en?"Choose offers, requests and treaty clauses":"选择提议、要求与条约条款";
 if(v->aid)status=en?"Review both resources, then confirm aid":"核对金币和物资后确认援助";
 if(v->relations)status=rep_kind_title(v->kind,en,b);
 if(v->confirm)status=en?"Confirm: this ends the selected treaty / military agreement":"再次确认：解除所选条约或军事协定";
 if(v->attempted){status=v->notice==REP_SIGNED_NOW?(en?"Agreement applied":"协议已生效"):v->notice==REP_TORN?(en?"Treaty terminated":"条约已解除"):v->notice==REP_PASSED?(en?"Offer declined":"已谢绝来函"):v->notice==REP_UNWILLING?(en?"The other government declined":"对方拒绝了提议"):v->notice==REP_LOW?(en?"Reputation is insufficient":"信誉不足，无法签署此条约"):(en?"Unavailable: review resources, contact and current treaties":"无法执行：请核对资源、接触状态与现行条约");}
 letter_label(p,"rep_status",status,b);
 const char* titles[4]={en?"Our offer":"我方提议",en?"Our requests":"我方要求",en?"Treaties":"条约",en?"Opinion reasons":"态度理由"};
 for(U i=0;i<4;i++){char id[]="rep_col_title_0";id[14]='0'+i;letter_label(p,id,titles[i],b);}
 const char goldids[6][21]={"rep_gold","rep_gold_minus","rep_gold_plus","rep_request_gold124","rep_request_minus124","rep_request_plus124"};
 for(U i=0;i<6;i++)form_show(form_child(p,goldids[i],b),!v->relations,b);
 const char clauses[6][22]={"rep_trade","rep_partner","rep_marriage","rep_bundle_passage124","rep_bundle_alliance","rep_bundle_peace124"};
 const U bits[6]={REP_BUNDLE_TRADE2934,REP_BUNDLE_PARTNER2934,REP_BUNDLE_MARRIAGE2934,REP_BUNDLE_PASSAGE2934,REP_BUNDLE_ALLIANCE2934,REP_BUNDLE_PEACE2934};
 const U kinds[6]={1,2,3,6,7,5};RepBundle2934 proposal=rep_bundle_view2934(v);
 for(U i=0;i<6;i++){
  form_show(form_child(p,clauses[i],b),v->bundle,b);char id[40];n=append92(id,0,sizeof(id),clauses[i]);append92(id,n,sizeof(id),"_t");
  n=append92(buf,0,sizeof(buf),((proposal.offerBits|proposal.requestBits)&bits[i])?"● ":"○ ");append92(buf,n,sizeof(buf),rep_kind_title(kinds[i],en,b));letter_label(p,id,buf,b);
 }
 form_show(form_child(p,"rep_passage",b),v->relations,b);form_show(form_child(p,"rep_alliance",b),v->relations,b);
 form_show(form_child(p,"rep_demands",b),v->relations,b);form_show(form_child(p,"rep_mail",b),!v->bundle,b);
 letter_label(p,"rep_warpeace_t",grade==0?(en?"Peace":"议和"):(en?"War":"宣战"),b);
 letter_label(p,"rep_alliance_t",grade==3?(en?"End alliance":"解除同盟"):(en?"Form alliance":"缔结同盟"),b);
 letter_label(p,"rep_passage_t",en?"Military passage":"军事通行",b);
 letter_label(p,"rep_aid_t",en?"Aid":"援助",b);letter_label(p,"rep_contracts_tab_t",en?"Agreement":"协议",b);
 letter_label(p,"rep_exit_t",en?"Cancel":"取消",b);letter_label(p,"rep_primary_t",v->confirm?(en?"Confirm end":"确认解除"):(en?"Confirm":"确认"),b);
 RepLetter mail;int targeted=rep_inbox(state,v->human,&mail,b)&&mail.sender==v->peer;
 form_show(form_child(p,"rep_refuse",b),targeted&&!v->bundle&&!v->aid,b);letter_label(p,"rep_refuse_t",en?"Decline offer":"谢绝来函",b);
 const char active[5][24]={"rep_current_trade124","rep_current_partner124","rep_current_marriage124","rep_current_passage124","rep_current_alliance124"};
 const U ak[5]={1,2,3,6,7};
 for(U i=0;i<5;i++){
  int exists=i<3?rep_signed(rep_store(b),v->human,v->peer,i+1)!=0:i==3?grade==2:grade==3;
  n=append92(buf,0,sizeof(buf),exists?"● ":"○ ");append92(buf,n,sizeof(buf),rep_kind_title(ak[i],en,b));char id[40];n=append92(id,0,sizeof(id),active[i]);append92(id,n,sizeof(id),"_t");letter_label(p,id,buf,b);
 }
 letter_label(p,"rep_current_label124",en?"Current treaties · select an active treaty to manage":"现行条约 · 点击已生效条约可管理",b);
 if(v->aid){
  U amounts[2]={v->aidGold,v->aidMaterials};const char ids[2][20]={"rep_gold","rep_request_gold124"};
  for(U i=0;i<2;i++){int funds=rep_resource124(state,0,i,b);n=append92(buf,0,sizeof(buf),i?(en?"Materials: ":"物资："):(en?"Gold: ":"金币："));n=number92(buf,n,sizeof(buf),amounts[i]);n=append92(buf,n,sizeof(buf),"\n");if(funds>=0){n=number92(buf,n,sizeof(buf),(U)funds);n=append92(buf,n,sizeof(buf)," → ");number92(buf,n,sizeof(buf),(U)funds>=amounts[i]?(U)funds-amounts[i]:0);}letter_label(p,ids[i],buf,b);}
  letter_label(p,"rep_col_title_0",en?"Gold aid":"金币援助",b);letter_label(p,"rep_col_title_1",en?"Material aid":"物资援助",b);
  letter_label(p,"rep_request_minus124_t","−50",b);letter_label(p,"rep_request_plus124_t","+50",b);
  letter_label(p,"rep_mail",en?"The recipient receives both displayed amounts. No treaty is added and no extra fee is charged.":"对方获得显示的金币与物资。不附加条约，不另收费。",b);
  letter_label(p,"rep_reason",en?"Aid improves bilateral opinion. The transfer is committed only after confirmation.":"援助改善双边态度。确认后才会转移资源。",b);return;
 }
 letter_label(p,"rep_request_minus124_t","−100",b);letter_label(p,"rep_request_plus124_t","+100",b);
 if(v->bundle){
  RepBundleQuote2934 q={0};int validQuote=rep_bundle_quote2934(state,&proposal,&q,b);if(!validQuote)rep_explain124(state,&proposal,&q,b);
  U amounts[2]={proposal.giveGold,proposal.takeGold};const char ids[2][20]={"rep_gold","rep_request_gold124"};
  for(U i=0;i<2;i++){n=append92(buf,0,sizeof(buf),en?"Gold ":"金币 ");n=number92(buf,n,sizeof(buf),amounts[i]);int treasury=rep_resource124(state,i?v->peer:0,0,b);if(treasury>=0){n=append92(buf,n,sizeof(buf),en?"\nTreasury ":"\n国库 ");number92(buf,n,sizeof(buf),(U)treasury);}letter_label(p,ids[i],buf,b);}
  const int reasons[6]={q.attitude,q.trust,q.interests,q.balance,q.warPressure,50};const char zh[6][17]={"基础态度 ","信誉与条约 ","共同利益 ","提议价值 ","战争压力 ","基础概率 "};const char eng[6][18]={"Opinion ","Trust / treaties ","Interests ","Offer value ","War pressure ","Base chance "};
  n=0;for(U i=0;i<6;i++){n=append92(buf,n,sizeof(buf),en?eng[i]:zh[i]);n=rep_signed_number2932(buf,n,sizeof(buf),reasons[i]);n=append92(buf,n,sizeof(buf),"\n");}
  n=append92(buf,n,sizeof(buf),en?"Acceptance ":"接受概率 ");n=number92(buf,n,sizeof(buf),q.acceptance);n=append92(buf,n,sizeof(buf),"%");
  if(!validQuote)append92(buf,n,sizeof(buf),en?"\nChoose valid new clauses or review funds.":"\n请选择可签条款，或核对双方国库。");letter_label(p,"rep_reason",buf,b);return;
 }
 n=append92(buf,0,sizeof(buf),en?"Current opinion ":"当前态度 ");n=rep_signed_number2932(buf,n,sizeof(buf),rep_display_attitude2934(state,v->peer,b));
 n=append92(buf,n,sizeof(buf),en?"\nReputation ":"\n信誉 ");int score=rep_display_score2934(state,v->human,b);number92(buf,n,sizeof(buf),score<0?0:(U)score);letter_label(p,"rep_reason",buf,b);
 if(v->relations){
  U quote[14];n=append92(buf,0,sizeof(buf),rep_kind_title(v->kind,en,b));
  if(rep_military_quote2934(state,v->peer,v->kind-4,quote,b)){n=append92(buf,n,sizeof(buf),en?"\nAcceptance ":"\n接受概率 ");n=number92(buf,n,sizeof(buf),quote[8]);n=append92(buf,n,sizeof(buf),"%");n=append92(buf,n,sizeof(buf),en?"\nCost ":"\n费用 ");number92(buf,n,sizeof(buf),quote[7]);}
  else append92(buf,n,sizeof(buf),en?"\nUnavailable in the current relationship":"\n当前关系不允许此行动");letter_label(p,"rep_demands",buf,b);
  letter_label(p,"rep_mail",v->kind==4?(en?"War ends treaties and can reduce reputation. Confirm twice.":"宣战会终止条约并可能降低信誉，需再次确认。"):(en?"All governments use the same current-state policy.":"所有政府使用同一套当前局势评估规则。"),b);
 }else{
  n=append92(buf,0,sizeof(buf),rep_kind_title(v->kind,en,b));append92(buf,n,sizeof(buf),targeted?(en?"\nIncoming offer":"\n对方来函"):(en?"\nActive treaty":"\n条约已生效"));letter_label(p,"rep_mail",buf,b);
 }
}
static void rep_terms_form(P form,P state,U slot,P b){
 (void)slot;if(!form_child(form,"dip_ws_page",b)||!rep_context124(form,b))return;
 rep_child(form,b,"rep_workspace_close2937",rep_workspace_close_xml2937,sizeof(rep_workspace_close_xml2937),"Button");
 rep_child(form,b,"rep_list_toolbar124",rep_list_bar124,sizeof(rep_list_bar124),"GroupBox");
 P entry=rep_child(form,b,"rep_terms",rep_terms_entry,sizeof(rep_terms_entry),"Button");
 rep_child(form,b,"rep_aid_entry124",rep_entry_aid124,sizeof(rep_entry_aid124),"Button");rep_child(form,b,"rep_war_entry124",rep_entry_war124,sizeof(rep_entry_war124),"Button");if(!entry)return;
 RepWindow*v=rep_windows(b);P world=ptr(b,0x37c3ad0);U human=rep_player(state);
 if(!rep_same_widget2937(v->form,form)||v->world!=world||v->human!=human||v->era!=value(state,12)||!rep_same_widget2937(v->entry,entry)||(v->panel&&!rep_same_widget2937(form_child(form,"rep_terms_panel",b),v->panel))){
  *v=(RepWindow){.form=form,.world=world,.entry=entry,.human=human,.era=value(state,12),.kind=1};form_show(form_child(form,"rep_terms_panel",b),0,b);
 }
 if(v->revision!=rep_store(b)->live.revision||v->round!=value(state,32)||v->language!=(*(unsigned char*)(b+JL_PLATE_LANG110)==2)){v->confirm=v->attempted=0;rep_terms_paint(v,state,b);}
}
enum {REP_WORKSPACE_CLOSE2937=400};
enum {REP_ENTRY=1,REP_PREV,REP_NEXT,REP_TRADE_TAB,REP_PARTNER_TAB,REP_MARRIAGE_TAB,REP_MAIN,REP_REFUSE,REP_CLOSE,REP_CONTRACTS_TAB,REP_MILITARY_TAB,REP_WARPEACE,REP_PASSAGE,REP_ALLIANCE_ACTION,REP_GOLD_MINUS,REP_GOLD_PLUS,REP_AID,REP_BUNDLE_ALLIANCE,REP_MANAGE,REP_REQUEST_MINUS124,REP_REQUEST_PLUS124,REP_BUNDLE_PASSAGE124,REP_BUNDLE_PEACE124,REP_CURRENT_TRADE124,REP_CURRENT_PARTNER124,REP_CURRENT_MARRIAGE124,REP_CURRENT_PASSAGE124,REP_CURRENT_ALLIANCE124,REP_BACKGROUND};
static const char rep_button_id[26][32]={"rep_prev","rep_next","rep_trade","rep_partner","rep_marriage","rep_primary","rep_refuse","rep_exit","rep_contracts_tab","", "rep_warpeace","rep_passage","rep_alliance","rep_gold_minus","rep_gold_plus","rep_aid","rep_bundle_alliance","", "rep_request_minus124","rep_request_plus124","rep_bundle_passage124","rep_bundle_peace124","rep_current_trade124","rep_current_partner124","rep_current_marriage124","rep_current_passage124"};
static int rep_hit(P widget,float x,float y){if(!widget||!*(unsigned char*)(clean(widget)+0x154))return 0;P parent=ptr(widget,0x118);for(U depth=0;parent&&depth<48;depth++){if(!valid(parent)||!*(unsigned char*)(parent+0x154))return 0;P next=ptr(parent,0x118);if(next==parent)return 0;parent=next;}if(parent)return 0;const float*r=(const float*)(clean(widget)+0xc0);return r[2]>0&&r[3]>0&&x>=r[0]&&x<r[0]+r[2]&&y>=r[1]&&y<r[1]+r[3];}
/* Both finger drags and Lunaria's mouse wheel become the same touch sequence.
 * The native ScrollViewer still owns clipping/measure/offset; the controller
 * owns capture so a recycled row cannot turn a drag into another country's click. */
void rep_select_country124(P,P,P);
static P rep_list_row124(P form,float x,float y,P b){
 P viewer=form_child(form,"dip_ad_scroll124",b);if(!rep_hit(viewer,x,y))return 0;
 for(U i=0;i<DIP_AD_ROWS;i++){char id[40];U n=append92(id,0,sizeof(id),"dip_ad_country_");number92(id,n,sizeof(id),i);P row=form_child(form,id,b);if(rep_hit(row,x,y))return row;}return 0;
}
static void rep_list_offset124(P form,P viewer,float desired,P b){
 P content=form_child(form,"dip_ad_content124",b);if(!viewer||!content)return;
 float viewport=*(float*)(clean(viewer)+0x40),height=*(float*)(clean(content)+0x40);
 float next=dip_scroll_offset124(desired,height,viewport),old=*(float*)(clean(viewer)+0x23c);
 float delta[2]={0.f,old+next};
 REP_UI_API2934(0x2ee1e0,void(*)(P,const float*,int))(viewer,delta,1);
 P stamp=form_child(form,"dip_ad_stamp",b);if(stamp)*(P*)(clean(stamp)+0x1a0)=0;
 REP_UI_API2934(0x2e4f08,void(*)(P))(form);
}
static int rep_list_input124(RepWindow*v,P event,P b){
 if(v->open)return 0;
 U phase=value(event,8),finger=value(event,20);if(phase>3)return 0;
 float x=*(float*)(clean(event)+12),y=*(float*)(clean(event)+16);
 P viewer=form_child(v->form,"dip_ad_scroll124",b),content=form_child(v->form,"dip_ad_content124",b);
 P track=form_child(v->form,"dip_ad_track124",b),thumb=form_child(v->form,"dip_ad_thumb124",b);
 if(!viewer||!content)return 0;
 if(phase==0){
  int on_thumb=rep_hit(thumb,x,y),on_track=rep_hit(track,x,y);
  if(!rep_hit(viewer,x,y)&&!on_track&&!on_thumb)return 0;
  if(v->pressed)return 1;
  v->pressed=REP_LIST_GESTURE124;v->finger=finger;v->x=x;v->y=y;
  P row=rep_list_row124(v->form,x,y,b);v->listCountry124=row?value(row,0x1a0):0;
  v->listMoved124=0;v->listThumb124=on_thumb||on_track;
  v->listStartOffset124=-*(float*)(clean(viewer)+0x23c);
  if(on_track&&!on_thumb){
   float viewport=*(float*)(clean(viewer)+0x40),height=*(float*)(clean(content)+0x40),th=*(float*)(clean(thumb)+0xcc),span=*(float*)(clean(track)+0xcc)-th;
   float fraction=span>0.f?(y-*(float*)(clean(track)+0xc4)-th*.5f)/span:0.f;
   if(!(fraction>=0.f))fraction=0.f;if(fraction>1.f)fraction=1.f;
   v->listStartOffset124=fraction*dip_scroll_limit124(height,viewport);v->listMoved124=1;rep_list_offset124(v->form,viewer,v->listStartOffset124,b);
  }
  return 1;
 }
 if(v->pressed!=REP_LIST_GESTURE124)return 0;
 if(v->finger!=finger)return 1;
 if(phase==3){v->pressed=0;v->listCountry124=0;return 1;}
 float dx=x-v->x,dy=y-v->y;
 if(dx*dx+dy*dy>64.f)v->listMoved124=1;
 if(v->listMoved124){
  /* Hit boxes are already transformed by the owning form density. ScrollTo
   * takes local widget units, so convert only the finger travel exactly once. */
  float viewport=*(float*)(clean(viewer)+0x40),pixels=*(float*)(clean(viewer)+0xcc);
  float desired=v->listStartOffset124-dy*(pixels>0.f?viewport/pixels:1.f);
  if(v->listThumb124){float height=*(float*)(clean(content)+0x40),span=*(float*)(clean(track)+0xcc)-*(float*)(clean(thumb)+0xcc);desired=v->listStartOffset124+(span>0.f?dy*dip_scroll_limit124(height,viewport)/span:0.f);}
  rep_list_offset124(v->form,viewer,desired,b);
 }
 if(phase==2){
  U country=v->listCountry124;int moved=v->listMoved124;v->pressed=0;v->listCountry124=0;
  P row=rep_list_row124(v->form,x,y,b);
  if(!moved&&!v->listThumb124&&country&&row&&value(row,0x1a0)==country)
   rep_select_country124(ptr(b,0x4b323b0),row,ptr(b,0x4b32390));
 }
 return 1;
}
static U rep_button(RepWindow*v,float x,float y,P b){
 if(!v->open){
  if(rep_hit(form_child(v->form,"rep_workspace_close2937",b),x,y))return REP_WORKSPACE_CLOSE2937;
  if(rep_hit(v->entry,x,y))return REP_ENTRY;if(rep_hit(form_child(v->form,"rep_aid_entry124",b),x,y))return REP_AID;if(rep_hit(form_child(v->form,"rep_war_entry124",b),x,y))return REP_WARPEACE;
  return REP_BACKGROUND;
 }
 if(v->aid){const char ids[6][27]={"rep_aid_gold_minus124","rep_aid_gold_plus124","rep_aid_materials_minus124","rep_aid_materials_plus124","rep_aid_confirm124","rep_aid_close124"};const U buttons[6]={REP_GOLD_MINUS,REP_GOLD_PLUS,REP_REQUEST_MINUS124,REP_REQUEST_PLUS124,REP_MAIN,REP_CLOSE};for(U i=0;i<6;i++)if(rep_hit(form_child(v->panel,ids[i],b),x,y))return buttons[i];return REP_BACKGROUND;}
 for(U i=0;i<26;i++)if(*rep_button_id[i]&&rep_hit(form_child(v->panel,rep_button_id[i],b),x,y))return REP_PREV+i;
 if(rep_hit(form_child(v->panel,"rep_current_alliance124",b),x,y))return REP_CURRENT_ALLIANCE124;return REP_BACKGROUND;
}
void rep_select_country124(P,P,P);
static void rep_reset_proposal124(RepWindow*v){v->proposal=(RepBundle2934){0};v->confirm=v->attempted=0;v->aidGold=100;v->aidMaterials=0;v->portraitPeer124=0;}
static void rep_activate(RepWindow*v,U button,P state,P b){
 /* Same owned close transition as Android Back; never enter a legacy scene. */
 if(button==REP_WORKSPACE_CLOSE2937){if(!v->open)rep_fade_start124(v,4,b);return;}
 if(!v->open&&(button==REP_AID||button==REP_WARPEACE)){U wanted=button;rep_activate(v,REP_ENTRY,state,b);if(v->open)rep_activate(v,wanted,state,b);return;}
 if(button==REP_ENTRY){
  P p=rep_child(v->form,b,"rep_terms_panel",rep_terms_layout,sizeof(rep_terms_layout),"GroupBox");if(!p)return;v->panel=p;v->open=1;v->relations=0;v->kind=1;v->bundle=1;v->aid=0;rep_reset_proposal124(v);v->peer=rep_workspace_peer2934(v->form,state,b);if(!v->peer)v->peer=rep_neighbor(state,v->human,0,1,b);
  RepLetter mail;if(rep_inbox(state,v->human,&mail,b)&&mail.sender==v->peer){v->kind=mail.kind;v->bundle=0;}form_show(p,1,b);rep_fade_start124(v,2,b);
 }else if(button==REP_CLOSE){v->pressed=0;rep_fade_start124(v,3,b);rep_refresh124(v,b);}
 else if(button==REP_PREV||button==REP_NEXT){v->peer=rep_neighbor(state,v->human,v->peer,button==REP_PREV?-1:1,b);rep_reset_proposal124(v);v->relations=v->aid=0;v->bundle=1;P k=ptr(b,0x4b323b0);if(v->peer&&valid(k))rep_native_select124(k,v->peer,b);}
 else if(button==REP_AID){v->aid=1;v->bundle=v->relations=0;v->kind=1;rep_reset_proposal124(v);rep_fade_start124(v,2,b);}
 else if(button==REP_CONTRACTS_TAB){v->aid=v->relations=0;v->bundle=1;v->kind=1;rep_reset_proposal124(v);}
 else if((button==REP_GOLD_MINUS||button==REP_GOLD_PLUS||button==REP_REQUEST_MINUS124||button==REP_REQUEST_PLUS124)&&(v->bundle||v->aid)){
  int request=button==REP_REQUEST_MINUS124||button==REP_REQUEST_PLUS124,plus=button==REP_GOLD_PLUS||button==REP_REQUEST_PLUS124;
  U*amount=v->aid?(request?&v->aidMaterials:&v->aidGold):(request?&v->proposal.takeGold:&v->proposal.giveGold);U step=v->aid&&request?50:100;
  int funds=rep_resource124(state,(!v->aid&&request)?v->peer:0,v->aid&&request?1:0,b);
  if(plus&&funds>=0){U next=*amount>1000000-step?1000000:*amount+step;*amount=next>(U)funds?(U)funds:next;}else if(!plus)*amount=*amount>=step?*amount-step:0;
 }else if(v->bundle&&((button>=REP_TRADE_TAB&&button<=REP_MARRIAGE_TAB)||button==REP_BUNDLE_ALLIANCE||button==REP_BUNDLE_PASSAGE124||button==REP_BUNDLE_PEACE124)){
  U bit=button==REP_BUNDLE_ALLIANCE?REP_BUNDLE_ALLIANCE2934:button==REP_BUNDLE_PASSAGE124?REP_BUNDLE_PASSAGE2934:button==REP_BUNDLE_PEACE124?REP_BUNDLE_PEACE2934:1u<<(button-REP_TRADE_TAB);
  if(bit==REP_BUNDLE_ALLIANCE2934)v->proposal.offerBits&=~REP_BUNDLE_PASSAGE2934;if(bit==REP_BUNDLE_PASSAGE2934)v->proposal.offerBits&=~REP_BUNDLE_ALLIANCE2934;
  if(bit==REP_BUNDLE_TRADE2934)v->proposal.requestBits^=bit;else v->proposal.offerBits^=bit;
 }else if(button==REP_WARPEACE||button==REP_PASSAGE||button==REP_ALLIANCE_ACTION){P pair=bilateral(state,v->human,v->peer,b);U grade=pair?value(pair,20):99;v->aid=v->bundle=0;v->relations=1;v->kind=button==REP_PASSAGE?6:button==REP_ALLIANCE_ACTION?(grade==3?8:7):(grade==0?5:4);}
 else if(button>=REP_CURRENT_TRADE124&&button<=REP_CURRENT_ALLIANCE124){
  U k=button-REP_CURRENT_TRADE124;P pair=bilateral(state,v->human,v->peer,b);U grade=pair?value(pair,20):99;
  if(k<3&&!rep_signed(rep_store(b),v->human,v->peer,k+1))return;if(k==3&&grade!=2)return;if(k==4&&grade!=3)return;
  v->aid=v->bundle=0;v->relations=k==4;v->kind=k<3?k+1:k==3?9:8;
 }else if(button==REP_MAIN||button==REP_REFUSE){
  if(button==REP_REFUSE){RepLetter mail;if(rep_inbox(state,v->human,&mail,b)&&mail.sender==v->peer)v->notice=rep_terms_decide(state,v->peer,mail.kind,REP_PASS,v->round,v->revision,b);else return;}
  else if(v->aid){v->notice=rep_aid_resources124(state,v->peer,v->aidGold,v->aidMaterials,v->round,v->revision,b);if(v->notice==REP_SIGNED_NOW)rep_fade_start124(v,3,b);}
  else if(v->bundle){RepBundle2934 x=rep_bundle_view2934(v);v->notice=rep_bundle_decide2934(state,&x,b);if(v->notice==REP_SIGNED_NOW)v->proposal=(RepBundle2934){0};}
  else if(v->kind==9){if(!v->confirm){v->confirm=1;v->attempted=0;rep_terms_paint(v,state,b);return;}v->notice=rep_end_passage124(state,v->peer,v->round,v->revision,b);}
  else if(v->relations){if((v->kind==4||v->kind==8)&&!v->confirm){v->confirm=1;v->attempted=0;rep_terms_paint(v,state,b);return;}v->notice=rep_military_decide2934(state,v->peer,v->kind-4,v->round,v->revision,b);}
  else{RepLetter mail;int target=rep_inbox(state,v->human,&mail,b)&&mail.sender==v->peer&&mail.kind==v->kind;int tear=rep_signed(rep_store(b),v->human,v->peer,v->kind)!=0;if(tear&&!v->confirm){v->confirm=1;v->attempted=0;rep_terms_paint(v,state,b);return;}v->notice=rep_terms_decide(state,v->peer,v->kind,tear?REP_TEAR:target?REP_ACCEPT:REP_SIGN_OFFER,v->round,v->revision,b);}
  v->confirm=0;v->attempted=1;rep_refresh124(v,b);rep_terms_paint(v,state,b);return;
 }else return;
 v->confirm=v->attempted=0;rep_terms_paint(v,state,b);
}
int rep_terms_input(P form,P event,P b){
 if(!form||!event||value(event,0)!=1)return 0;if(rep_war_notice_input124(form,event,b))return 1;RepWindow*v=rep_windows(b);if(!rep_same_widget2937(v->form,form))return 0;P state=b+0x39ffa50;
 if(!rep_workspace_visible2934(v,b)||!rep_live(state,b)||!rep_context124(form,b)||v->world!=ptr(b,0x37c3ad0)||v->human!=rep_player(state)||v->era!=value(state,12)||!rep_same_widget2937(form_child(form,"rep_terms",b),v->entry)){v->pressed=v->confirm=0;return 0;}
 if(v->fadeKind124){v->pressed=0;return 1;}
 if(rep_list_input124(v,event,b))return 1;
 U phase=value(event,8),finger=value(event,20);if(phase>3)return 1;float x=*(float*)(clean(event)+12),y=*(float*)(clean(event)+16);U target=rep_button(v,x,y,b);
 if(phase==0){if(v->pressed){v->pressed=REP_BACKGROUND;return 1;}if(!target)return 0;v->pressed=target;v->finger=finger;v->x=x;v->y=y;return 1;}
 if(!v->pressed)return v->open;if(v->finger!=finger)return 1;if(phase==3){v->pressed=0;return 1;}float dx=x-v->x,dy=y-v->y;if(dx*dx+dy*dy>24.f*24.f)v->pressed=REP_BACKGROUND;
 if(phase==2){U old=v->pressed;v->pressed=0;if(old==target&&old!=REP_BACKGROUND){
  P kernel=ptr(b,0x4b323b0),scene=ptr(b,0x4b32390);
  if(old==100||old==101)rep_list_page124(kernel,form_child(form,old==101?"dip_ad_next":"dip_ad_prev",b),scene);
  else if(old>=200&&old<200+DIP_AD_ROWS){char id[40];U n=append92(id,0,sizeof(id),"dip_ad_country_");number92(id,n,sizeof(id),old-200);rep_select_country124(kernel,form_child(form,id,b),scene);}
  else rep_activate(v,old,state,b);
 }}return 1;
}
void rep_select_country124(P kernel,P widget,P scene){
 P b=ui_base50(),form=ptr(scene,0x60),state=b+0x39ffa50;RepWindow*v=rep_windows(b);U peer=value(widget,0x1a0);
 if(!rep_same_widget2937(v->form,form)||v->open||ptr(b,0x4b32390)!=clean(scene)||ptr(b,0x4b323b0)!=clean(kernel)||!rep_context124(form,b)||!rep_live(state,b)||!rep_workspace_visible2934(v,b)||!rep_listed_pair(state,v->human,peer,b))return;
 if(rep_native_select124(kernel,peer,b)){v->peer=peer;rep_reset_proposal124(v);rep_refresh124(v,b);}
}
/* Defense against already queued old command events: they enter our review
 * controller; no original quote, gift, muster or More callback is invoked. */
static void rep_workspace_command2934(P kernel,P widget,P scene){
 P b=ui_base50(),form=ptr(scene,0x60),state=b+0x39ffa50;RepWindow*v=rep_windows(b);
 if(!rep_same_widget2937(v->form,form)||ptr(b,0x4b32390)!=clean(scene)||ptr(b,0x4b323b0)!=clean(kernel)||!rep_live(state,b)||!rep_context124(form,b)||!rep_workspace_visible2934(v,b))return;
 U action=6;for(U i=0;i<6;i++){char id[]="dip_ws_action_0";id[14]='0'+i;if(form_child(form,id,b)==widget){action=i;break;}}
 if(action>=6)return;rep_activate(v,REP_ENTRY,state,b);if(!v->open)return;if(action==5){rep_activate(v,REP_AID,state,b);return;}v->aid=v->bundle=0;v->relations=1;v->kind=action+4;rep_terms_paint(v,state,b);
}
void rep_workspace_bind2934(P form,P b){
 P scene=ptr(b,0x4b32390);if(!rep_context124(form,b))return;RepWindow*v=rep_windows(b);if(!rep_same_widget2937(v->form,form))return;U epoch=value(b,0x4b32398);if(v->epoch==epoch&&v->epoch)return;
 for(U i=0;i<6;i++){char id[]="dip_ws_action_0";id[14]='0'+i;REP_UI_API2934(0x1e5ba0,void(*)(P,U,const char*,P))(scene,0,id,(P)rep_workspace_command2934);}v->epoch=epoch;
}

void rep_copy_side_picture124(P destination,P source,P b){rep_copy_picture124(destination,source,b);}

int rep_list_country124(P state,U human,U peer,P b){return rep_listed_pair(state,human,peer,b);}
