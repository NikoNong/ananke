/* The original scene registry remains intact for save/engine compatibility.
 * No retired diplomacy scene is entered by an offline-conquest player. */
static int rep_route_name124(const char*a,const char*z){
 if(!a||!z)return 0;for(U i=0;i<64;i++){if(a[i]!=z[i])return 0;if(!z[i])return 1;}return 0;
}
static int rep_route_live124(P kernel,P b){
 return valid(kernel)&&rep_live(b+0x39ffa50,b)&&ptr(ptr(b,0x37c3ad0),8)==clean(kernel);
}
/* Caller PCs are native pure-data collectors / snapshot validators plus the
 * workspace's container factory. An active UI scope never enables the old
 * rule dispatcher, automatic scheduled wars, invitations or military quotes. */
__attribute__((used,noinline)) int rep_owned_mode124(P kernel){
 P b=ui_base50();if(!rep_route_live124(kernel,b))return REP_UI_API2934(0x7c40aec,int(*)(P))(kernel);
 RepUiScope124*s=rep_ui_scope124(b);P pc=(P)__builtin_return_address(0)-b;
 if(!s->depth||s->kernel!=clean(kernel)||s->world!=ptr(b,0x37c3ad0))return 0;
 return pc==0x205f9b8||pc==0x204649c||pc==0x204651c||pc==0x20466b0;
}
static P rep_battle_scene124(P kernel,P b){
 P scene=clean(REP_UI_API2934(0x1df63c,P(*)(P,const char*))(kernel,"SceneBattle"));
 return valid(scene)&&ptr(scene,8)==clean(kernel)&&valid(ptr(scene,0x60))?scene:0;
}
static U rep_route_peer124(P args,P state,P b){
 /* Native CArgs is a typed ordered vector. Type 8 is a pointer; it is not an
  * argument key. Validate the pointed corps against the current world. */
 if(!valid(args))return 0;P begin=ptr(args,8),end=ptr(args,16);
 if(!begin||end<begin||(end-begin)%8||end-begin>8*16ul)return 0;
 for(U i=0;i<(end-begin)/8;i++){
  P country=clean(REP_UI_API2934(0x36d034,P(*)(P,int))(args,(int)i));
  if(!valid(country))continue;U id=value(ptr(country,8),0);
  if(id&&rep_listed_pair(state,rep_player(state),id,b)&&d34_army(state,id,b,0)==country)return id;
 }return 0;
}
static int rep_workspace_open124(P kernel,P scene,U peer,U action,P b){
 if(!rep_route_live124(kernel,b)||!scene||rep_battle_scene124(kernel,b)!=clean(scene))return 0;
 P state=b+0x39ffa50;U human=rep_player(state);
 if(!rep_listed_pair(state,human,peer,b))peer=rep_neighbor(state,human,0,1,b);
 RepUiScope124 old;if(!rep_scope_begin124(kernel,b,&old))return 0;
 int opened=REP_UI_API2934(0x205f97c,int(*)(P,P,U))(kernel,scene,peer);rep_scope_end124(b,&old);
 if(!opened||!rep_route_live124(kernel,b)||ptr(b,0x4b32390)!=clean(scene)||ptr(b,0x4b323b0)!=clean(kernel))return 0;
 if(peer&&!rep_native_select124(kernel,peer,b))return 0;
 P form=ptr(scene,0x60);rep_terms_form(form,state,0,b);RepWindow*v=rep_windows(b);
 if(!rep_same_widget2937(v->form,form)||!rep_workspace_visible2934(v,b))return 0;
 v->peer=peer;v->open=v->pressed=v->confirm=v->attempted=0;form_show(v->panel,0,b);
 rep_reset_proposal124(v);rep_refresh124(v,b);rep_workspace_bind2934(form,b);
 if(action)rep_activate(v,action,state,b);else rep_fade_start124(v,1,b);
 return 1;
}
/* The actual map callback already receives the live SceneBattle. It never
 * falls through to the original mode's v3 UI or SceneDiplomacy fallback. */
__attribute__((used,noinline)) void rep_map_entry124(P kernel,P widget,P scene){
 P b=ui_base50();if(!rep_route_live124(kernel,b)){REP_UI_API2934(0x2069c54,void(*)(P,P,P))(kernel,widget,scene);return;}
 rep_workspace_open124(kernel,clean(scene),0,0,b);
}
int rep_muster_review124(P kernel,P target,P b){
 if(!rep_route_live124(kernel,b)||!valid(target))return 0;
 P state=b+0x39ffa50;U peer=value(ptr(target,8),0);
 if(!rep_listed_pair(state,rep_player(state),peer,b)||d34_army(state,peer,b,0)!=clean(target))return 0;
 return rep_workspace_open124(kernel,rep_battle_scene124(kernel,b),peer,REP_ENTRY,b);
}
/* Forward all eight argument registers for unrelated scene opens. The real
 * 12.4 entry branches to this existing eight-register context wrapper. */
__attribute__((used,noinline)) P rep_scene_open124(P kernel,const char*name,P args,P a3,P a4,P a5,P a6,P a7){
 P b=ui_base50();if(rep_route_live124(kernel,b)){
  U action=0;int retired=0;
  if(rep_route_name124(name,"SceneDiplomacy"))retired=1;
  else if(rep_route_name124(name,"SceneCountryAssistance")){retired=1;action=REP_AID;}
  else if(rep_route_name124(name,"SceneCountryAgreement")){retired=1;action=REP_ENTRY;}
  else if(rep_route_name124(name,"SceneCountryDeclareWar")){retired=1;action=REP_WARPEACE;}
  else if(rep_route_name124(name,"SceneCountryEnterWar"))return 0;
  if(retired){P scene=rep_battle_scene124(kernel,b);U peer=rep_route_peer124(args,b+0x39ffa50,b);rep_workspace_open124(kernel,scene,peer,action,b);return 0;}
 }
 return REP_UI_API2934(0x7280ee4,P(*)(P,const char*,P,P,P,P,P,P))(kernel,name,args,a3,a4,a5,a6,a7);
}
/* Android Back closes the owned modal first, then this workspace. It does
 * not reopen any retired auxiliary sheet or manufacture a scene transition. */
int rep_back124(P scene,P kernel,P b){
 if(rep_war_notice_back124(scene,kernel,b))return 1;
 if(!rep_route_live124(kernel,b)||ptr(b,0x4b32390)!=clean(scene)||ptr(b,0x4b323b0)!=clean(kernel))return 0;
 P form=ptr(scene,0x60);RepWindow*v=rep_windows(b);
 if(!rep_same_widget2937(v->form,form)||v->world!=ptr(b,0x37c3ad0)||!rep_workspace_visible2934(v,b)||!rep_context124(form,b))return 0;
 if(v->fadeKind124)return 1;
 if(v->open){rep_activate(v,REP_CLOSE,b+0x39ffa50,b);return 1;}
 rep_fade_start124(v,4,b);return 1;
}
