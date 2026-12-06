/* Shared campaign/conquest HUD. Only widget layout changes; no turn, army,
 * action eligibility, currencies or saved game data are modified here. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "ui50.h"
typedef unsigned long A;
extern int rep_display_score2934(A,unsigned,A);
static A clean(A p){return p&0x00fffffffffffffful;}
static const char *name(A p){p=clean(p);return *(unsigned char*)p&1?(const char*)clean(*(A*)(p+16)):(const char*)(p+1);}
static A find(A b,A p,const char*s){return p?((A(*)(A,const char*))(b+0x2e51c4))(p,s):0;}
static float number(A p,unsigned off){return *(float*)(clean(p)+off);}
static int shown(A p){return p&&*(unsigned char*)(clean(p)+0x154);}
static float minf(float a,float b){return a<b?a:b;}
static float maxf(float a,float b){return a>b?a:b;}
static int same(float a,float b){float d=a-b;return (a!=a&&b!=b)||(d>-.02f&&d<.02f);}
static float safe(float v){return v>=0.f&&v<2048.f?v:0.f;}
static int rect(A b,A p,float x,float y,float w,float h){
 if(!p)return 0;
 if(same(number(p,0x3c),w)&&same(number(p,0x40),h)&&
    same(number(p,0x5c),x)&&same(number(p,0x60),y)&&
    same(number(p,0x64),0.f)&&same(number(p,0x68),0.f)&&
    *(unsigned*)(clean(p)+0x54)==0&&*(unsigned*)(clean(p)+0x58)==2)return 0;
 float m[4]={x,y,0,0};
 ((void(*)(A,float,float))(b+0x2e5ce8))(p,w,h);
 ((void(*)(A,int))(b+0x2e5c1c))(p,0);
 ((void(*)(A,int))(b+0x2e5c68))(p,2);
 ((void(*)(A,const float*))(b+0x2e4e64))(p,m);
 return 1;
}
static int put(A b,A root,const char*id,float x,float y,float w,float h){return rect(b,find(b,root,id),x,y,w,h);}
static int visible(A b,A p,int value){if(!p||shown(p)==!!value)return 0;((void(*)(A,int))(b+0x2e5740))(p,value);return 1;}
/* HGroup/VGroup's real gap is +1c0 (also read by menu104). Keep the stock
 * linear layout algorithm; only resize its spacing with its actual children. */
static int hud_gap2937(A b,A group,float gap){
 if(!group||same(number(group,0x1c0),gap))return 0;
 *(float*)(clean(group)+0x1c0)=gap;((void(*)(A))(b+0x2e4f08))(group);return 1;
}

#include "battle_drawer2925.inc"

/* Read the current player's deployed units. Ownership of the land below a
 * unit, its HP value and population cost do not contribute to the count. */
#pragma clang section text=".textpresentation2928" rodata=".ropresentation2928"
static A hud_ptr(A p,unsigned offset){return p?clean(*(A*)(clean(p)+offset)):0;}
static unsigned hud_num(A p,unsigned offset){return *(unsigned*)(clean(p)+offset);}
static int hud_str_eq(const char *a,const char *b){
 if(!a||!b)return a==b;
 while(*a&&*a==*b){a++;b++;}return *a==*b;
}
static unsigned hud_digits(char *out,A value){
 char digits[24];unsigned n=0;
 do{digits[n++]=(char)('0'+value%10);value/=10;}while(value);
 for(unsigned i=0;i<n;i++)out[i]=digits[n-i-1];
 out[n]=0;return n;
}
static unsigned hud_append(char *out,const char *text){
 unsigned n=0;while(text[n]){out[n]=text[n];n++;}out[n]=0;return n;
}
static int hud_text(A b,A label,const char *s){
 if(!label||hud_ptr(label,0)!=b+0x8d1f28||hud_str_eq(name(clean(label)+0x180),s))return 0;
 ((void(*)(A,const char*))(b+0x2eb5b4))(label,s);return 1;
}
static A hud_player(A world){
 A manager=hud_ptr(world,0x290),first=hud_ptr(manager,0x28),last=hud_ptr(manager,0x30),human=0;
 if(!first||last<=first||(last-first)%8||last-first>255*8ul)return 0;
 for(A p=first;p<last;p+=8){
  A c=hud_ptr(p,0);if(!c||!hud_ptr(c,8)||*(unsigned char*)(c+0x138))continue;
  if(human)return 0;
  human=c;
 }
 if(!human)return 0;
 unsigned seq=hud_num(human,0);
 return seq&&seq<=(last-first)/8&&hud_ptr(first,8*(seq-1))==human?human:0;
}
static int hud_army_total(A map,A player,A (*area_at)(A,unsigned)){
 if(!map||!player||!hud_ptr(map,0x1e0))return -1;
 unsigned cells=hud_num(map,0x150),count=0;
 if(!cells||cells>49152)return -1;
 for(unsigned i=0;i<cells;i++){
  A area=clean(area_at(map,i));
  A army=hud_ptr(area,0x128);
  if(army&&hud_ptr(army,0x28)==player&&hud_ptr(army,0xd0)==area&&hud_ptr(area,0x1d0)==map&&
     hud_ptr(army,8)&&(int)hud_num(army,0x44)>0)count++;
 }
 return (int)count;
}
/* Only the original gameplay callbacks mark a possible change. Count the
 * committed map on the next HUD draw; a pre-change event is not itself a
 * successful movement, recruitment, casualty or transfer. */
__attribute__((used,noinline)) void hud_unit_observed176(A army,A value,unsigned event,A b){
 HudArmy176 *s=&((Ui50*)(b+UI50_OFFSET))->hudArmy176;
 if(event==0){s->valid=0;s->player=0;return;}
 A player=s->player;if(!player||!army||clean(army)<65536||(clean(army)&7))return;
 A owner=hud_ptr(army,0x28);
 if(event==2){
  if(owner==clean(value)||(owner!=player&&clean(value)!=player))return;
 }else if(owner!=player)return;
 else if(event==1){
  A old=hud_ptr(army,0xd0),next=clean(value);
  if((old&&(old<65536||(old&7)))||(next&&(next<65536||(next&7)))){s->dirty=1;return;}
  if(old==next||(hud_ptr(old,0x1d0)==s->map)==(hud_ptr(next,0x1d0)==s->map))return;
 }else if(event==3){
  if(((int)hud_num(army,0x44)>0)==((int)value>0))return;
 }else return;
 s->dirty=1;
}
__attribute__((noinline)) static int hud_count_now(HudArmy176 *s,A form,A world,A map,A player,
        unsigned stage,unsigned round,int timed,A now,A(*area_at)(A,unsigned)){
 int new_view=!s->valid||s->form!=form||s->world!=world||s->map!=map||s->player!=player||s->stage!=stage;
 int audit;
 if(timed){
  s->clockless=0;
  audit=now<s->sampledMs||now-s->sampledMs>=8000ul;
 }else{
  /* A transient platform clock failure never turns a paint into a full scan every frame. */
  if(s->clockless<480)++s->clockless;
  audit=s->clockless>=480;
 }
 int dirty_ready=s->dirty&&(timed?(now<s->sampledMs||now-s->sampledMs>=250ul):s->clockless>=15);
 if(!new_view&&s->round==round&&!dirty_ready&&!audit)return s->count;
 int count=hud_army_total(map,player,area_at);
 if(count<0){s->valid=0;s->player=0;return -1;}
 s->world=world;s->map=map;s->player=player;s->form=form;
 s->stage=stage;s->round=round;s->sampledMs=now;s->clockless=0;s->dirty=0;s->count=count;s->valid=1;
 return count;
}
static int hud_contained_size(float w,float h,float max_w,float max_h,float out[2]){
 if(!(w>0.f&&h>0.f&&w<32768.f&&h<32768.f&&max_w>0.f&&max_h>0.f))return 0;
 float scale=minf(max_w/w,max_h/h);out[0]=w*scale;out[1]=h*scale;return 1;
}
static int hud_contain(A b,A image,float max_w,float max_h){
 A atlas=hud_ptr(image,0x1c0),texture=hud_ptr(image,0x1b8);
 float w,h;
 if(atlas){w=number(atlas,0x30);h=number(atlas,0x34);}
 else if(texture){w=(float)hud_num(texture,0x18);h=(float)hud_num(texture,0x1c);}
 else return 0;
 float out[2];if(!hud_contained_size(w,h,max_w,max_h,out))return 0;
 w=out[0];h=out[1];
 if(same(number(image,0x3c),w)&&same(number(image,0x40),h))return 0;
 ((void(*)(A,float,float))(b+0x2e5ce8))(image,w,h);return 1;
}
static int hud_area_name124(A b,A form,A kernel){
 A label=find(b,form,"hud124_area_name");if(!label)return 0;
 A scene=clean(((A(*)(A,const char*))(b+0x1df63c))(kernel,"SceneBattle"));
 A map=hud_ptr(scene,0x2b8),area=hud_ptr(map,0x60),army=hud_ptr(area,0x128);
 A row=army?hud_ptr(army,8):hud_ptr(hud_ptr(area,0xe8),8);
 char key[64];const char*printed=!army&&area?cr_city_name124(b,kernel,area):0;
 if(!printed&&row){unsigned n=hud_append(key,army?"unit_name_":"building_name_");hud_digits(key+n,hud_num(row,0));
  printed=((const char*(*)(A,const char*))(b+0x1de71c))(kernel,key);
  if(printed&&hud_str_eq(printed,key))printed=0;
 }
 if(!printed)printed=*(unsigned char*)(b+JL_PLATE_LANG110)==2?"Terrain information":"地形信息";
 return hud_text(b,label,printed);
}
__attribute__((noinline)) static int hud_round_crest(A b,A form){
 /* Both round sheets use the original condition placeholder. Its normal
  * scene handler supplies img_country_flag, lbl_round and lbl_generals. */
 A condition=find(b,form,"group_condition_conquest");
 if(!shown(condition))return 0;
 A slot=find(b,condition,"bg_flag"),flag=find(b,slot,"img_country_flag");
 return slot&&flag?hud_contain(b,flag,number(slot,0x3c)-4.f,number(slot,0x40)-4.f):0;
}
__attribute__((noinline)) static int hud_stock(A b,A f,int active){
 if(!active){
  HudArmy176 *s=&((Ui50*)(b+UI50_OFFSET))->hudArmy176;
  if(s->form==f){s->valid=0;s->player=0;}
 }
 int changed=visible(b,find(b,f,"hud_troops_live"),0);
 changed|=visible(b,find(b,f,"hud_nation"),active);
 changed|=visible(b,find(b,f,"lbl_population"),1);
 changed|=visible(b,find(b,f,"hud_original_population_icon"),1);
 changed|=visible(b,find(b,f,"btn_population"),1);
 return changed;
}
__attribute__((noinline)) static int hud_live(A f,A k,A b,float top,float right,float resource_right){
 A stamp=find(b,f,"hud_sample_stamp"),units=find(b,f,"hud_troops_live"),nation=find(b,f,"hud_nation");
 if(!stamp||!units||!nation)return 0;
 A world=clean(((A(*)(A,const char*))(b+0x1dd674))(k,"Battle"));
 if(!world||hud_ptr(world,8)!=clean(k)||*(unsigned char*)(world+0x219)||*(unsigned char*)(world+0x21a)||
    *(unsigned char*)(world+0x254)||*(unsigned char*)(world+0x255))return hud_stock(b,f,0);
 unsigned mode=hud_num(world,0x1f4);
 if(mode!=1&&mode!=2)return hud_stock(b,f,0);
 A map=hud_ptr(world,0x288),player=hud_player(world),definition=hud_ptr(player,8);
 if(!definition||!map||hud_ptr(player,0x3e0)!=map)return hud_stock(b,f,0);
 unsigned cid=hud_num(definition,0);
 if(!cid||cid>65535)return hud_stock(b,f,0);
 float scale=(float)(int)hud_num(k,0x6c)/1080.f;
 float center=(float)(int)hud_num(k,0x68)*.5f;
 float room=center-40*scale-resource_right-12*scale,slot_w=minf(232*scale,maxf(0,room));
 float x=center-40*scale-slot_w;
 int changed=rect(b,nation,x,top-8*scale,slot_w+108*scale,80*scale);
 A flagSlot=find(b,nation,"hud_flag_frame"),flag=find(b,flagSlot,"hud_country_flag"),title=find(b,nation,"hud_country_name");
 A nameBack=find(b,nation,"hud124_name_back");
 changed|=visible(b,title,slot_w>=60*scale);changed|=visible(b,nameBack,slot_w>=60*scale);
 changed|=rect(b,title,0,10*scale,slot_w,38*scale);
 changed|=rect(b,nameBack,0,10*scale,slot_w,38*scale);
 changed|=rect(b,flagSlot,slot_w+6*scale,0,68*scale,80*scale);
 unsigned round=((unsigned(*)(A,const char*))(b+0x1ddc9c))(k,"GameRound");
 long ts[2]={0,0};int timed=((int(*)(int,long*))(b+0x159520))(1,ts)==0&&ts[0]>=0;
 A now=timed?(A)ts[0]*1000ul+(A)ts[1]/1000000ul:0;
 char key[96];unsigned stage=((unsigned(*)(A,const char*))(b+0x1ddc9c))(k,"BattleIdent");
 HudArmy176 *view=&((Ui50*)(b+UI50_OFFSET))->hudArmy176;
 int count=hud_count_now(view,f,world,map,player,stage,round,timed,now,
                         (A(*)(A,unsigned))(b+0x1b9948));
 if(count<0)return changed|hud_stock(b,f,0);
 unsigned pos=hud_digits(key,stage);key[pos++]='/';pos+=hud_digits(key+pos,cid);
 key[pos++]='/';pos+=hud_digits(key+pos,(unsigned)count);key[pos++]='/';
 pos+=hud_digits(key+pos,*(unsigned char*)(b+JL_PLATE_LANG110));key[pos++]='/';
 hud_digits(key+pos,view->sampledMs/8000ul);
 A last=find(b,f,"hud_crest_stamp");
 if(shown(nation)&&hud_str_eq(name(clean(stamp)+0x180),key))return changed;
 char label[40];pos=hud_append(label,*(unsigned char*)(b+JL_PLATE_LANG110)==2?"Units  ":"部队数  ");
 hud_digits(label+pos,(unsigned)count);changed|=hud_text(b,units,label);
 char cidKey[40];pos=hud_append(cidKey,"country_");hud_digits(cidKey+pos,cid);
 const char *country=((const char*(*)(A,const char*))(b+0x1de71c))(k,cidKey);
 changed|=hud_text(b,title,country&&!hud_str_eq(country,cidKey)?country:"");
 if(last&&!hud_str_eq(name(clean(last)+0x180),cidKey)){
  char sprite[40];pos=hud_append(sprite,"flag_");pos+=hud_digits(sprite+pos,cid);hud_append(sprite+pos,".png");
  if(flag){
   int (*set_image)(A,const char*)=(void*)(b+0x2ea954);
   set_image(flag,0);set_image(flag,sprite);
  }
  int exists=hud_ptr(flag,0x1c0)||hud_ptr(flag,0x1b8);
  changed|=visible(b,flag,exists);
  if(exists)changed|=hud_contain(b,flag,62*scale,70*scale);
  if(exists)hud_text(b,last,cidKey);
 }
 hud_text(b,stamp,key);
 changed|=hud_stock(b,f,1);
 return changed;
}

#pragma clang section text=".text147" rodata=".rodata147"

static int hud_diplomacy124(A form,A b,int*active){
 A page=find(b,form,"dip_ws_page"),ledger=find(b,form,"hud124_diplomacy_state");
 *active=page&&shown(page);if(!ledger)return 0;
 static const char ids[][32]={"gbox_resource","hud_nation","gbox_areainfo","group_round","group_population",
  "gbox_battle","btn_countrytech","btn_country_replace","gbox_aiaction","hud2932_quick_back","btn_diplomacy",
  "hud124_build","dispatch162_open","btn_intrinsic_open92","hud176_actions_scroll","hud176_actions_hint",
  "ew6_room_clock","lbl_reset31","drawer2925_pins","drawer2925_panel","drawer2925_open","cr2930_panel"};
 A saved=*du(ledger);int changed=0;
 if(*active){
  if(!(saved&1u)){saved=1;for(unsigned i=0;i<sizeof(ids)/sizeof(*ids);i++)if(shown(find(b,form,ids[i])))saved|=1ul<<(i+1);*du(ledger)=saved;}
  for(unsigned i=0;i<sizeof(ids)/sizeof(*ids);i++)changed|=visible(b,find(b,form,ids[i]),0);
 }else if(saved&1u){
  for(unsigned i=0;i<sizeof(ids)/sizeof(*ids);i++)changed|=visible(b,find(b,form,ids[i]),(saved>>(i+1))&1u);
  *du(ledger)=0;
 }
 return changed;
}
__attribute__((used)) int battle_hud_fit176(A form,A b){
 /* Marker guards other forms and old source layouts. */
 if(!form)return 0;
 const char *identity=name(clean(form)+0xd0),*expected="form_battle";
 if(hud_str_eq(identity,"form_round_conquest")||hud_str_eq(identity,"form_round"))return hud_round_crest(b,form);
 while(*expected&&*identity==*expected){identity++;expected++;}
 if(*expected||*identity||!find(b,form,"hud176_marker"))return 0;
 int diplomatic=0,diplomacyChanged=hud_diplomacy124(form,b,&diplomatic);
 if(diplomatic)return diplomacyChanged;
 A k=((A(*)(void))(b+0x1dcb3c))();if(!k)return 0;
 float width=(float)*(int*)(clean(k)+0x68),height=(float)*(int*)(clean(k)+0x6c);
 if(width<300.f||height<230.f||width>16384.f||height>8192.f)return 0;
 float ui=height/1080.f;
 float left=safe(number(k,0x70))+16.f*ui,top=safe(number(k,0x74))+12.f*ui;
 float right=width-safe(number(k,0x78))-16.f*ui,bottom=height-safe(number(k,0x7c))-16.f*ui;
 float available=right-left;
 if(available<268.f||bottom-top<204.f)return 0;
 int district_changed=cr_fit(form,k,b,left,top,right,bottom);
 if(width<640.f||height<400.f||available<600.f||bottom-top<340.f)
 {
  if(find(b,form,"hud_troops_live"))hud_stock(b,form,0);
  int changed=visible(b,find(b,form,"btn_policy_open2917"),
       ((unsigned(*)(A,const char*))(b+0x1ddc9c))(k,"BattleMode")==2);
  return drawer_fit2925(form,b,k,left,top,right,bottom)|changed|district_changed;
 }
 int changed=district_changed|diplomacyChanged;
 /* SceneBattle::Init registers handlers at0x1e84a4 before Begin creates
  * form_battle at0x1e8c60. active_bind92's early Show has no widget then.
  * Reconcile the real form here after creation and after mode/load changes;
  * SetVisible only runs on a transition, so idle Arrange still settles. */
 changed|=visible(b,find(b,form,"btn_policy_open2917"),
   ((unsigned(*)(A,const char*))(b+0x1ddc9c))(k,"BattleMode")==2);
 A resource=find(b,form,"gbox_resource"),dip=find(b,resource,"gbox_diplomacy_point");
 A reputation=find(b,resource,"hud124_reputation");
 int rep=rep_display_score2934(b+0x39ffa50,0,b);
 int hasRep=rep>=0;changed|=visible(b,reputation,hasRep);
 unsigned columns=(shown(dip)?4u:3u)+(unsigned)hasRep;
 float rw=minf(570*ui,available*.41f),rh=50*ui;
 float cell=(rw-42*ui)/(float)columns,icon=28*ui,text_x=icon+7*ui;
 float resourceX=left-6*ui,resourceY=top-4*ui;
 changed|=rect(b,resource,resourceX,resourceY,rw,rh);
 changed|=put(b,resource,"bg_btn_income",rw-36*ui,0,36*ui,rh);
 changed|=put(b,resource,"img_res_bg",0,0,rw,rh);
 static const char icons[3][16]={"img_res_mat","img_res_ind","img_res_knw"};
 static const char labels[3][22]={"lbl_res_material","lbl_res_industry","lbl_res_knowledge"};
 for(unsigned i=0;i<3;i++){
  unsigned col=i+(i>0?(unsigned)hasRep:0u);float sx=16*ui+cell*col;
  changed|=put(b,resource,icons[i],sx,(rh-icon)*.5f,icon,icon);
  changed|=put(b,resource,labels[i],sx+text_x,0,maxf(12*ui,cell-text_x-8*ui),rh);
 }
 if(hasRep){
  changed|=rect(b,reputation,16*ui+cell,0,cell,rh);
  changed|=put(b,reputation,"hud124_reputation_icon",0,11*ui,28*ui,28*ui);
  changed|=put(b,reputation,"hud124_reputation_text",35*ui,0,cell-40*ui,rh);
  char text[64];unsigned rn=hud_digits(text,(unsigned)rep);
  const char *grade=*(unsigned char*)(b+JL_PLATE_LANG110)==2?(rep>=80?" Trusted":rep>=60?" Reliable":rep>=40?" Wary":" Distrusted"):(rep>=80?" 守信":rep>=60?" 可信":rep>=40?" 存疑":" 失信");
  hud_append(text+rn,grade);changed|=hud_text(b,find(b,reputation,"hud124_reputation_text"),text);
 }
 changed|=rect(b,dip,16*ui+cell*(3u+(unsigned)hasRep),0,cell,rh);
 changed|=put(b,dip,"img_res_diplomacy",0,(rh-icon)*.5f,icon,icon);
 changed|=put(b,dip,"lbl_res_diplomacy",text_x,0,maxf(12*ui,cell-text_x-8*ui),rh);
 A income=find(b,resource,"gbox_round_income"),owned=find(b,resource,"gbox_cur_owned");
 changed|=rect(b,income,0,54*ui,rw,48*ui);
 changed|=put(b,income,"hud2937_income_caption",10*ui,0,82*ui,48*ui);
 static const char incomeIcons[4][28]={"img_round_income_mat","img_round_income_ind","img_round_income_knw","img_round_income_diplomacy"};
 static const char incomeLabels[4][32]={"lbl_round_income_material","lbl_round_income_industry","lbl_round_income_knowledge","lbl_round_income_diplomacy"};
 float incomeCell=(rw-98*ui)/(shown(dip)?4.f:3.f);
 for(unsigned i=0;i<4;i++){
  changed|=put(b,income,incomeIcons[i],96*ui+i*incomeCell,12*ui,24*ui,24*ui);
  changed|=put(b,income,incomeLabels[i],124*ui+i*incomeCell,0,incomeCell-30*ui,48*ui);
 }
 float owned_y=shown(income)?106*ui:54*ui;
 changed|=rect(b,owned,0,owned_y,rw,48*ui);
 changed|=put(b,owned,"owned_icons_scroll",12*ui,3*ui,rw-24*ui,42*ui);
 float extra=shown(owned)?owned_y+48*ui:(shown(income)?102*ui:50*ui);
 /* Existing unit/terrain contents and their native visibility/height remain
  * authoritative. Move the panel beneath all currently expanded resource rows. */
 A info=find(b,form,"gbox_areainfo");
 if(info){float h=number(info,0x40);changed|=rect(b,info,left,top+extra+10.f,338,h);}
 changed|=hud_area_name124(b,form,k);
 float status_x=right-136*ui;
 changed|=put(b,form,"group_round",status_x,top+2*ui,70*ui,38*ui);
 changed|=put(b,form,"hud176_round_content",0,0,70*ui,38*ui);
 A roundContent=find(b,form,"hud176_round_content");
 changed|=hud_gap2937(b,roundContent,4*ui);
 changed|=put(b,roundContent,"hud2937_round_icon_back",0,0,24*ui,24*ui);
 changed|=put(b,roundContent,"hud2937_round_icon",1*ui,1*ui,22*ui,22*ui);
 changed|=put(b,roundContent,"lbl_round",0,0,38*ui,38*ui);
 changed|=put(b,form,"group_population",width*.5f+40*ui,top+2*ui,108*ui,38*ui);
 changed|=put(b,form,"lbl_population",42*ui,0,66*ui,38*ui);
 changed|=put(b,form,"hud_original_population_icon",8*ui,7*ui,24*ui,24*ui);
 changed|=hud_live(form,k,b,top,right,resourceX+rw);
 A clock=find(b,form,"ew6_room_clock");
 changed|=rect(b,clock,status_x,top+76.f,248,60);
 changed|=put(b,form,"lbl_reset31",status_x,top+(shown(clock)?142.f:76.f),248,58);
 A battle=find(b,form,"gbox_battle");
 changed|=put(b,battle,"btn_pause",right-50*ui,top-2*ui,52*ui,52*ui);
 changed|=put(b,form,"btn_countrytech",right-50*ui,top+66*ui,52*ui,52*ui);
 unsigned automatic=shown(find(b,battle,"btn_auto"))+shown(find(b,battle,"btn_camp"));
 float automatic_h=automatic?52*ui*(float)automatic+8*ui*(float)(automatic-1):0.f;
 changed|=put(b,battle,"hud176_right_stack",right-50*ui,top+184*ui,52*ui,automatic_h);
 changed|=hud_gap2937(b,find(b,battle,"hud176_right_stack"),8*ui);
 changed|=put(b,battle,"btn_auto",0,0,52*ui,52*ui);
 changed|=put(b,battle,"btn_camp",0,0,52*ui,52*ui);
 changed|=put(b,form,"btn_country_replace",right-124*ui,top+134*ui,128*ui,38*ui);
 changed|=put(b,battle,"btn_end",right-126*ui,bottom-146*ui,116*ui,116*ui);
 changed|=put(b,battle,"btn_skip",right-126*ui,bottom-146*ui,116*ui,116*ui);
 changed|=put(b,form,"gbox_aiaction",right-294*ui,bottom-112*ui,156*ui,64*ui);
 changed|=put(b,form,"hud2932_quick_back",left-2*ui,bottom-214*ui,380*ui,216*ui);
 changed|=put(b,form,"btn_diplomacy",left+10*ui,bottom-200*ui,80*ui,80*ui);
 changed|=put(b,form,"hud124_build",left+10*ui,bottom-96*ui,80*ui,80*ui);
 changed|=put(b,form,"dispatch162_open",left+134*ui,bottom-194*ui,224*ui,68*ui);
 changed|=put(b,form,"btn_intrinsic_open92",left+134*ui,bottom-90*ui,224*ui,68*ui);
 changed|=put(b,form,"hud2923_icon_dispatch162_open",18*ui,18*ui,32*ui,32*ui);
 changed|=put(b,form,"hud2923_label_dispatch162_open",60*ui,0,158*ui,68*ui);
 changed|=put(b,form,"hud2923_icon_btn_intrinsic_open92",18*ui,18*ui,32*ui,32*ui);
 changed|=put(b,form,"hud2923_label_btn_intrinsic_open92",60*ui,0,158*ui,68*ui);
 A actions=find(b,form,"gbox_gamefunc"),viewer=find(b,form,"hud176_actions_scroll");
 unsigned count=0,visited=0;
 for(A p=actions?*(A*)(clean(actions)+0x120):0;p&&visited++<128;p=*(A*)(clean(p)+0x138)){
  if(shown(p))count++;
  changed|=rect(b,p,0,0,76*ui,76*ui);
 }
 changed|=put(b,actions,"btn_recruit_army",0,0,76*ui,76*ui);
 changed|=put(b,actions,"eng24_fort",6*ui,6*ui,64*ui,64*ui);
 changed|=hud_gap2937(b,actions,10*ui);
 float strip_x=left+386*ui;
 float aw=right-159*ui-strip_x,total=count?ui*(76.f*(float)count+10.f*(float)(count-1)):0.f;
 changed|=rect(b,viewer,strip_x,bottom-92*ui,aw,108*ui);
 changed|=visible(b,viewer,shown(actions)&&count>0);
 changed|=rect(b,actions,0,8*ui,maxf(aw,total),100*ui);
 A hint=find(b,form,"hud176_actions_hint");
 changed|=rect(b,hint,strip_x,bottom-118*ui,aw,24*ui);
 changed|=visible(b,hint,shown(actions)&&total>aw+1.f);
 changed|=drawer_fit2925(form,b,k,left,top,right,bottom);
 return changed;
}

#pragma clang section text=".textpresentation2928" rodata=".ropresentation2928"
#include "diplomacy_layout2932.inc"
