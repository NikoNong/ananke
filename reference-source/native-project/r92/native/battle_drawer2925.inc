#include "native_layout72.h"
typedef unsigned DUInt;
typedef struct {char source[32],zh[40],en[32],icon[48];} DrawerCommand;
static const DrawerCommand drawerCommands[]={
#define ACTION(i,z,e,s) {i,z,e,s},
#include "drawer_actions2925.def"
#undef ACTION
};
#define DCOUNT (sizeof(drawerCommands)/sizeof(drawerCommands[0]))
#define OPEN_D 1u
#define EDIT_D 2u
#define SLOT2_D 4u
#define LOADED_D 8u
#define PAGE_D 256u
static A *du(A w){return (A*)(clean(w)+0x1a0);}
static A dchild(A w,DUInt off){return w?*(A*)(clean(w)+off):0;}
static int dmatch(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int dprefix(const char*a,const char*b){while(*b&&*a==*b){a++;b++;}return !*b;}
static DUInt dhash(const char*s){DUInt h=2166136261u;while(*s)h=(h^(unsigned char)*s++)*16777619u;return h;}
static int indexOfPin(DUInt h){for(unsigned i=0;i<DCOUNT;i++)if(dhash(drawerCommands[i].source)==h)return (int)i;return -1;}
static int den(A b){return *(unsigned char*)(b+JL_PLATE_LANG110)==2;}
static void dkey(char *out,unsigned i){const char *p="drawer2925_action";while(*p)*out++=*p++;if(i>=10)*out++='0'+i/10;*out++='0'+i%10;*out=0;}
static void dtext(A b,A widget,const char *value){
 if(!widget)return;DUInt h=dhash(value);if(*du(widget)==h)return;
 ((void(*)(A,const char*))(b+0x2eb5b4))(widget,value);*du(widget)=h;
}
static int dpath(A b,char path[294],int temp){
 const char *r=(const char*)(b+0x9600e0);if(*r!='/')return 0;unsigned n=0;
 for(;r[n]&&n<252;n++){if((unsigned char)r[n]<32)return 0;path[n]=r[n];}
 if(r[n])return 0;if(path[n-1]!='/')path[n++]='/';
 const char *f=temp?"crownless_hud_pins.cfg.tmp":"crownless_hud_pins.cfg";
 while((* (path+n++)=*f++)){}return 1;
}
static int dfile(A b,A *pins,int save){
 char path[294],temp[294];if(!dpath(b,path,0)||!dpath(b,temp,1))return 0;
 int(*openf)(const char*,int,int)=*(void**)(b+0x8eb6b8);
 int(*closef)(int)=*(void**)(b+0x8ec018);
 int(*renamef)(const char*,const char*)=*(void**)(b+0x8ebf18);
 long(*io)(int,void*,A)=*(void**)(b+(save?0x8eb3c8:0x8f1558));
 int fd=openf(save?temp:path,save?0x80241:0x80000,0600);if(fd<0)return !save;
 DUInt data[4]={0x31445548u,(DUInt)*pins,(DUInt)(*pins>>32),0};
 data[3]=data[0]^data[1]^data[2];A n=0;unsigned retry=0;
 while(n<sizeof(data)){long got=io(fd,((char*)data)+n,sizeof(data)-n);
  if(got<0&&retry++<8&&*(((int*(*)(void))(*(A*)(b+0x8f0ea8)))())==4)continue;
  if(got<=0||(A)got>sizeof(data)-n)break;n+=(A)got;
 }
 int ok=closef(fd)==0&&n==sizeof(data);
 if(save)return ok&&renamef(temp,path)==0;
 if(ok&&data[0]==0x31445548u&&(data[0]^data[1]^data[2])==data[3]){
  DUInt a=indexOfPin(data[1])>=0?data[1]:0,c=indexOfPin(data[2])>=0?data[2]:0;
  *pins=(A)a|((A)(c==a?0:c)<<32);
 }return 1;
}
extern int victory_panel_fit2928(A,A,A,float,float,float,float,int);
extern int victory_panel_close2928(A,A,A);
extern void victory_panel_bind2928(A,A);
static int dmodal(A b,A root){
 static const char barriers[][32]={"gbox_country_replace_v1","gbox_city_sidebar","rg_panel","ew6_arena_players","gbox_mp_sidebar","gbox_intrinsic92","gbox_orders138","dispatch162_overlay","faction2922_panel","faction2922_overlay","faction2922_mask","arena_deploy","ew6_arena_deploy","arena_unit_accept","arena_unit_cancel","img_fit_army_confirm","victory2928_panel","cr2930_panel","dip_ws_page","dip_panel"};
 for(unsigned i=0;i<sizeof(barriers)/sizeof(*barriers);i++)if(shown(find(b,root,barriers[i])))return 1;
 return 0;
}
/* Retain stock action objects and their eligibility flags, but expose one
 * drawer. The hidden r31list is only a presentation container, not a rule. */
int battle_drawer_chrome2937(A root,A b){
 if(!root||!dmatch(name(clean(root)+0xd0),"form_battle"))return 0;
 int changed=0;const char ids[][12]={"r31toggle","r31list"};
 for(unsigned i=0;i<2;i++){A w=find(b,root,ids[i]);changed|=visible(b,w,0);}
 A toggle=find(b,root,"r31toggle");if(toggle)changed|=rect(b,toggle,0,0,0,0);
 return changed;
}
static int eligibleD(A source,A root){
 /* CButton::OnEvent at 0x2e2020 requires the original input-enabled flag
  * even when the native controller keeps its disabled button visible. */
 if(!source||!*(unsigned char*)(clean(source)+0x155))return 0;
 for(unsigned depth=0;source&&depth<20;depth++){
  if(clean(source)==clean(root))return shown(root);
  if(!shown(source)&&!dprefix(name(clean(source)+0xd0),"drawer2925_src_")&&!dmatch(name(clean(source)+0xd0),"r31list"))return 0;
  source=dchild(source,0x118);
 }return 0;
}
static A maskD(A b,A root){
 A mask=0;for(unsigned i=0;i<DCOUNT;i++)if(eligibleD(find(b,root,drawerCommands[i].source),root))mask|=(A)1<<i;return mask;
}
static A dform(A scene){return dchild(scene,0x60);}
#include "city_recruitment_ui2930.inc"
static int denabled(A b,A root,unsigned i){return i<DCOUNT&&eligibleD(find(b,root,drawerCommands[i].source),root);}
static void dnumber(char*out,unsigned v){if(v>9)*out++='0'+v/10;*out++='0'+v%10;*out=0;}
static unsigned perD(float height){unsigned n=height>178.f?(unsigned)((height-126.f)/52.f):1;if(n<1)n=1;if(n>5)n=5;return n*2;}
static void dicon(A b,A w,unsigned key){
 if(!w||*du(w)==key+1)return;
 const char*s=key<DCOUNT?drawerCommands[key].icon:"act_general.png";
 if(dprefix(s,"ui/"))((void(*)(A,const char*))(b+0x2ea57c))(w,s);
 else ((void(*)(A,const char*))(b+0x2ea954))(w,s);
 *du(w)=key+1;
}
static int drawer_fit2925(A root,A b,A k,float left,float top,float right,float bottom){
 int chromeChanged=battle_drawer_chrome2937(root,b);
 A toggle=find(b,root,"drawer2925_toggle");if(!toggle)return chromeChanged;
 A state=find(b,root,"drawer2925_state"),pins=find(b,root,"drawer2925_pins");
 A world=find(b,root,"drawer2925_world"),reply=find(b,root,"drawer2925_feedback");
 if(!state||!pins||!world||!reply)return 0;
 unsigned flags=(unsigned)*du(state);int en=den(b),modal=dmodal(b,root);
 int changed=chromeChanged|victory_panel_fit2928(root,k,b,left,top,right,bottom,modal||(flags&OPEN_D));
 if(changed)modal=dmodal(b,root);
 if(!(flags&LOADED_D)){
  A stored=(A)dhash("btn_diplomacy")|((A)dhash("btn_build")<<32);
  if(dfile(b,&stored,0))flags|=LOADED_D;*du(pins)=stored;
 }
 A scope=((A(*)(A,const char*))(b+0x1dd674))(k,"Battle");
 if(*du(world)!=scope||modal){flags&=LOADED_D;*du(world)=scope;*du(reply)=0;}
 A panel=find(b,root,"drawer2925_panel");
 changed|=visible(b,toggle,!modal);
 float toggleWidth=minf(102.f,(right-left-14.f)*.30f);
 float pinWidth=minf(112.f,(right-left-toggleWidth-14.f)*.5f);
 /* The final battlefield reference keeps diplomacy / technology as round
  * controls beside the two persistent intelligence / tactics rows. The drawer
  * remains available above them; pinned preferences retain their old hashes. */
 int expanded=!!(flags&OPEN_D);
 float hudScale=(bottom-top+28.f)/1080.f;
 changed|=rect(b,toggle,left,bottom-(expanded?54.f:286.f*hudScale),toggleWidth,54.f);
 static const char restored[][40]={"drawer2925_src_btn_diplomacy","drawer2925_src_btn_countrytech",
   "drawer2925_src_dispatch162_open","drawer2925_src_btn_intrinsic_open92",
   "drawer2925_src_btn_policy_open2917","drawer2925_src_rg_open",
   "drawer2925_src_btn_country_replace","drawer2925_src_faction2922_open"};
 for(unsigned i=0;i<sizeof(restored)/sizeof(*restored);i++)
  changed|=visible(b,find(b,root,restored[i]),!modal&&(i==6||(!expanded&&i<4)));
 changed|=visible(b,find(b,root,"hud2932_quick_back"),!modal&&!expanded);
 changed|=visible(b,find(b,root,"hud124_build"),!modal&&!expanded);
 dtext(b,find(b,toggle,"drawer2925_toggle_text"),(flags&OPEN_D)?(en?"Close":"收起"):(en?"Actions":"功能"));
 changed|=put(b,toggle,"drawer2925_toggle_text",32,0,toggleWidth-34.f,54);
 changed|=put(b,toggle,"drawer2925_toggle_icon",4,11,30,30);
 for(unsigned slot=0;slot<2;slot++){
  A pin=find(b,root,slot?"drawer2925_pin2":"drawer2925_pin1");
  int i=indexOfPin((DUInt)(*du(pins)>>(slot*32)));
  int active=i>=0&&denabled(b,root,(unsigned)i);
  changed|=visible(b,pin,!modal&&expanded);changed|=rect(b,pin,left+toggleWidth+6.f+(float)slot*(pinWidth+4.f),bottom-54.f,pinWidth,54);
  A img=find(b,pin,slot?"drawer2925_pin2_icon":"drawer2925_pin1_icon"),label=find(b,pin,slot?"drawer2925_pin2_text":"drawer2925_pin1_text");
  changed|=rect(b,img,4,10,30,30);changed|=rect(b,label,33,1,pinWidth-35.f,52);
  dicon(b,img,i<0?(unsigned)DCOUNT:(unsigned)i);
  dtext(b,label,i<0?(en?"Pin":"空位"):(en?drawerCommands[i].en:drawerCommands[i].zh));
  A dim=find(b,pin,slot?"drawer2925_dim2":"drawer2925_dim1");changed|=rect(b,dim,0,0,pinWidth,54);changed|=visible(b,dim,!active);
 }
 A tip=find(b,root,"drawer2925_tip");changed|=visible(b,tip,*du(reply)!=0&&!modal&&!(flags&OPEN_D));
 changed|=rect(b,tip,left,bottom-98.f,minf(right-left,560.f),40);
 if(*du(reply)){
  unsigned r=(unsigned)*du(reply);
  const char*t=r==2?(en?"Select a buildable tile.":"请先选择可建设的地块。"):r==1?(en?"Diplomacy is unavailable here.":"当前局势无法使用外交。"):r==100?(en?"Choose an action to pin.":"在功能栏中选择要固定的功能。"):r==101?(en?"Could not save the shortcut.":"快捷位保存失败，请重试。"):(r-1<DCOUNT&&dmatch(drawerCommands[r-1].source,"btn_undo"))?(en?"No reversible action is available this turn.":"本回合没有可撤回的行动。"):(en?"Unavailable in this mode or selection.":"当前模式或所选目标无法使用此功能。");
  dtext(b,tip,t);
 }
 changed|=visible(b,panel,(flags&OPEN_D)&&!modal);
 if(!(flags&OPEN_D)){*du(state)=flags;return changed;}
 float width=minf(right-left,574.f),height=minf(bottom-top-68.f,402.f);
 changed|=rect(b,panel,left,bottom-62.f-height,width,height);
 changed|=put(b,panel,"drawer2925_background",0,0,width,height);
 changed|=put(b,panel,"drawer2925_body",0,0,width,height);
 A title=find(b,panel,"drawer2925_title");
 changed|=rect(b,title,14,4,width-188,44);
 dtext(b,title,(flags&EDIT_D)?(en?"Pin to shortcut":"选择快捷功能"):(en?"Battle actions":"战场功能"));
 A edit=find(b,panel,"drawer2925_edit");
 changed|=rect(b,edit,width-144,8,132,40);
 dtext(b,find(b,edit,"drawer2925_edit_text"),(flags&EDIT_D)?(en?"Done":"完成"):(en?"Edit pins":"固定快捷位"));
 A old=find(b,root,"drawer2925_available");A mask=maskD(b,root);if(old)*du(old)=mask;
 int narrow=width<530.f;float footerExtra=narrow&&(flags&EDIT_D)?40.f:0.f;
 unsigned limit=perD(height-footerExtra),count=0;for(unsigned i=0;i<DCOUNT;i++)if(mask&((A)1<<i))count++;
 unsigned pages=count?(count+limit-1)/limit:1,page=flags/PAGE_D;
 if(page>=pages)page=pages-1;flags=(flags%PAGE_D)+page*PAGE_D;*du(state)=flags;
 float tile=(width-36.f)/2.f;
 /* Country policy keeps the same first tile when the selection enables
  * building or the scene exposes additional contextual unit commands. */
 unsigned ordinal=0;for(unsigned order=0;order<DCOUNT;order++){
  /* Pin hashes and card indices remain stable. Offer the route beside national policy. */
  unsigned i=order<42?(order==0?4u:order==1?41u:order<=5?order-2:order-1):order;
  char key[32];dkey(key,i);A row=find(b,panel,key);int available=(mask&((A)1<<i))!=0;
  unsigned at=ordinal;if(available)ordinal++;int show=available&&at/limit==page;
  changed|=visible(b,row,show);if(!show)continue;
  unsigned j=at%limit;changed|=rect(b,row,12.f+(float)(j%2)*(tile+12.f),53.f+(float)(j/2)*52.f,tile,48.f);
  A label=dchild(row,0x120);/* Label is the last authored child, hence first native link. */
  if(label){dtext(b,label,en?drawerCommands[i].en:drawerCommands[i].zh);changed|=rect(b,label,42,1,tile-46.f,46);}
 }
 A prev=find(b,panel,"drawer2925_prev"),next=find(b,panel,"drawer2925_next"),num=find(b,panel,"drawer2925_page");
 float fy=height-47.f-footerExtra;changed|=rect(b,prev,10,fy,76,38);changed|=rect(b,next,148,fy,76,38);
 changed|=rect(b,num,86,fy,62,38);changed|=visible(b,prev,page>0);changed|=visible(b,next,page+1<pages);
 char buf[12],tmp[4];dnumber(buf,page+1);unsigned pos=0;while(buf[pos])pos++;buf[pos++]='/';dnumber(tmp,pages);for(unsigned q=0;(buf[pos++]=tmp[q++]);){}
 dtext(b,num,buf);
 static const char editids[][32]={"drawer2925_slot1","drawer2925_slot2","drawer2925_clear"};
 for(unsigned i=0;i<3;i++){A el=find(b,panel,editids[i]);changed|=visible(b,el,!!(flags&EDIT_D));changed|=rect(b,el,(narrow?12.f:width-295.f)+i*(narrow?(width-36.f)/3.f:94.f),fy+footerExtra,narrow?(width-44.f)/3.f:91.f,38);}
 dtext(b,find(b,panel,"drawer2925_slot1_text"),flags&SLOT2_D?(en?"Slot 1":"位置一"):(en?"[Slot 1]":"【位一】"));
 dtext(b,find(b,panel,"drawer2925_slot2_text"),flags&SLOT2_D?(en?"[Slot 2]":"【位二】"):(en?"Slot 2":"位置二"));
 dtext(b,find(b,panel,"drawer2925_clear_text"),en?"Unpin":"取消固定");
 dtext(b,find(b,panel,"drawer2925_prev_text"),en?"Previous":"上一页");dtext(b,find(b,panel,"drawer2925_next_text"),en?"Next":"下一页");
 return changed;
}
static void dismissD(A b,A root){
 A s=find(b,root,"drawer2925_state");if(s)*du(s)&=LOADED_D;
 visible(b,find(b,root,"drawer2925_panel"),0);
}
static void eventD(A kernel,A source,A scene){
 A b=ui_base50(),root=dform(scene);if(!root||!source||dmodal(b,root))return;
 A st=find(b,root,"drawer2925_state"),pins=find(b,root,"drawer2925_pins"),reply=find(b,root,"drawer2925_feedback");
 if(!st||!pins||!reply)return;
 unsigned flags=(unsigned)*du(st);const char*s=name(clean(source)+0xd0);int target=-1,slot=-1;*du(reply)=0;
 if(dmatch(s,"hud124_build")){target=indexOfPin(dhash("btn_build"));slot=2;}
 else if(dmatch(s,"drawer2925_toggle"))*du(st)=(flags&LOADED_D)|((flags&OPEN_D)?0:OPEN_D);
 else if(dmatch(s,"drawer2925_pin1")||dmatch(s,"drawer2925_pin2")){slot=dmatch(s,"drawer2925_pin2");target=indexOfPin((DUInt)(*du(pins)>>(32*slot)));
  if(target<0){*du(st)=(flags&LOADED_D)|OPEN_D|EDIT_D|(slot?SLOT2_D:0);*du(reply)=100;}}
 else if(!(flags&OPEN_D))return;
 else if(dmatch(s,"drawer2925_edit"))*du(st)=(flags&(LOADED_D|OPEN_D))|((flags&EDIT_D)?0:EDIT_D);
 else if(dmatch(s,"drawer2925_slot1"))*du(st)=flags&~SLOT2_D;
 else if(dmatch(s,"drawer2925_slot2"))*du(st)=flags|SLOT2_D;
 else if(dmatch(s,"drawer2925_next"))*du(st)=flags+PAGE_D;
 else if(dmatch(s,"drawer2925_prev")&&flags>=PAGE_D)*du(st)=flags-PAGE_D;
 else if(dprefix(s,"drawer2925_action")){s+=17;unsigned n=0;while(*s>='0'&&*s<='9')n=n*10+(*s++-'0');if(!*s&&n<DCOUNT)target=(int)n;}
 int clear=dmatch(name(clean(source)+0xd0),"drawer2925_clear");
 if(slot<0&&(flags&EDIT_D)&&(clear||(target>=0&&denabled(b,root,(unsigned)target)))){
  unsigned sh=flags&SLOT2_D?32:0;DUInt id=clear?0:dhash(drawerCommands[target].source);
  A prefs=*du(pins);if((DUInt)(prefs>>(32-sh))==id)prefs&=~((A)0xffffffffu<<(32-sh));
  prefs=(prefs&~((A)0xffffffffu<<sh))|((A)id<<sh);
  if(dfile(b,&prefs,1)){*du(pins)=prefs;*du(st)=(flags&(LOADED_D|OPEN_D));}else *du(reply)=101;
 }else if(target>=0){
  if(denabled(b,root,(unsigned)target)){
   A original=find(b,root,drawerCommands[target].source);
   /* Emit the exact CButton::OnEvent click sent after a matched down/up.
    * x1+16 is the stock widget, retaining its scene, userdata, and handler. */
   A event[4]={0,0,original,0};dismissD(b,root);
   ((A(*)(A,A*))(b+0x2e596c))(original,event);
   return; /* The original action is allowed to destroy or replace its scene. */
  }else *du(reply)=(unsigned)target+1;
 }
 /* SetVisible marks the form for layout; immediately reconcile geometry
  * for consecutive input on the same frame as the toggle. */
 extern int battle_hud_fit176(A,A);battle_hud_fit176(root,b);
 (void)kernel;
}
void drawer_bind2925(A scene,A b){
 cr_bind(scene,b);
 victory_panel_bind2928(scene,b);
 void(*bind)(A,unsigned,const char*,void(*)(A,A,A))=(void*)(b+0x1e5ba0);
 static const char ids[][32]={"drawer2925_toggle","drawer2925_pin1","drawer2925_pin2","drawer2925_edit","drawer2925_prev","drawer2925_next","drawer2925_slot1","drawer2925_slot2","drawer2925_clear","hud124_build"};
 for(unsigned i=0;i<sizeof(ids)/sizeof(*ids);i++)bind(scene,0,ids[i],eventD);
 for(unsigned i=0;i<DCOUNT;i++){char key[32];dkey(key,i);bind(scene,0,key,eventD);}
 A root=dform(scene);if(root)dismissD(b,root);
}
int drawer_back2925(A scene,A b){A root=dform(scene);if(cr_back(root,b))return 1;if(victory_panel_close2928(root,scene,b))return 1;A st=find(b,root,"drawer2925_state");if(!st||!(*du(st)&OPEN_D))return 0;dismissD(b,root);return 1;}

/* Stock controls that also remain on the battlefield (pause, end turn,
 * city actions) are entered through this same native CButton click site. */
void drawer_close_controls2925(A widget,A b){
 if(!widget||dprefix(name(clean(widget)+0xd0),"drawer2925_"))return;
 for(unsigned depth=0;widget&&depth<30;depth++,widget=dchild(widget,0x118)){
  if(dmatch(name(clean(widget)+0xd0),"form_battle")){
   A st=find(b,widget,"drawer2925_state");
   if(st&&(*du(st)&OPEN_D))dismissD(b,widget);return;
  }
 }
}
