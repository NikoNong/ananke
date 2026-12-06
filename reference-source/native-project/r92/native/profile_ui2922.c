/* Original profile modals have their own close/back controls. The original
 * tmp_title is appended after those modals and its relocated btn_back overlaps
 * the avatar button. Suspend only that underlying back control while a profile
 * editor is visible; restore its own previous visibility on close.
 *
 * The hidden scene-owned Button stores its private user-data word (+0x1a0).
 * No global pointers survive scene destruction and no profile/save rule changes.
 */
#pragma clang section text=".text147" rodata=".rodata147"
#include "profile_ui2922.h"
typedef unsigned long P;
typedef unsigned U;
extern P create_menu_widget(P,P,const char*,unsigned,const char*);
static P clean(P p){return p&0x00fffffffffffffful;}
static P ptr(P p,U off){return p?*(P*)(clean(p)+off):0;}
static P child(P p,const char*s,P b){return p?((P(*)(P,const char*))(b+0x2e51c4))(p,s):0;}
static int own_visible(P p){return p&&*(unsigned char*)(clean(p)+0x154);}
static int visible(P p,P form){
 for(U i=0;p&&i<32;i++){
  if(!own_visible(p))return 0;
  if(clean(p)==clean(form))return 1;
  P next=ptr(p,0x118);if(clean(next)==clean(p))return 0;p=next;
 }
 return 0;
}
static int equals(const char*a,const char*b){
 if(!a)return 0;
 for(U i=0;i<40;i++){if(a[i]!=b[i])return 0;if(!b[i])return 1;}
 return 0;
}
static int profile_form(P f){
 const unsigned char*q=(const void*)(clean(f)+0xd0);
 const char*name=(q[0]&1)?(const char*)ptr((P)q,16):(const char*)q+1;
 return equals(name,"form_multiplayer")||equals(name,"form_selectcountry")||
        equals(name,"form_waitingplayer")||equals(name,"form_dominationMap")||
        equals(name,"form_search_pvp")||equals(name,"form_join_pvp");
}
static int show(P p,int yes,P b){
 if(own_visible(p)==yes)return 0;
 ((void(*)(P,int))(b+0x2e5740))(p,yes);return 1;
}
__attribute__((used)) int profile_modal_layout2922(P form,P b){
 if(!form||!profile_form(form))return 0;
 P editor=child(form,"ew6_profile_editor",b);
 if(!editor)return 0;
 P title=child(form,"tmp_title",b),back=child(title,"btn_back",b);
 if(!back)return 0;
 int open=visible(editor,form)||visible(child(form,"ew6_name_editor",b),form)||
          visible(child(form,"ew6_avatar_editor",b),form);
 P marker=child(form,"profile2922_back_state",b);
 if(!marker&&!open)return 0;
 if(!marker){
  static const char xml[]="<Button id='profile2922_back_state' width='0' height='0' visible='false' touch='false'/>";
  marker=create_menu_widget(form,b,xml,sizeof(xml),"Button");
  if(!marker)return 0;
 }
 P*saved=(P*)(clean(marker)+0x1a0),value=*saved;
 if(open){
  if((value&~3ul)!=back)*saved=back|(own_visible(back)?1ul:2ul);
  return show(back,0,b);
 }
 *saved=0;
 if((value&~3ul)==back&&(value&3ul))return show(back,(value&3ul)==1,b);
 return 0;
}
__attribute__((used)) void profile_ui_tick2922(P kernel,P b){
 P manager=ptr(kernel,0x180);if(!manager)return;
 P count=ptr(manager,0x38),end=clean(manager)+0x28,node=ptr(manager,0x28);
 if(!count||count>32)return;
 for(P i=0;node&&clean(node)!=end&&i<count;i++){
  P scene=ptr(node,0x10),next=ptr(node,0);
  if(scene&&clean(ptr(scene,8))==clean(kernel))
   profile_modal_layout2922(ptr(scene,0x60),b);
  if(clean(next)==clean(node))break;node=next;
 }
}
