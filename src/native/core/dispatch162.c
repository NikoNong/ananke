/* Live army dispatch: bounded, read-only snapshots; selection alone calls the
 * stock map/camera path. No game rules, RNG, receipts or save data are changed.
 * R162 audit: max strength is army+0x48 (stock wounded predicate 0x1f6764).
 * AI 0x23b198 is NOT a damage forecast and is deliberately not displayed. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "ui50.h"
#include "city_recruit_map2930.h"
#include "recommend_widgets106.h"
typedef unsigned long A;
typedef unsigned U;
_Static_assert(sizeof(Ui50)<=0x19000,"R162 UI state reservation");
extern const char*crownless_text92(const char*,A);
static A clean(A p){return p&0x00fffffffffffffful;}
static A ptr(A p,U n){return p?clean(*(A*)(clean(p)+n)):0;}
static U word(A p,U n){return p?*(U*)(clean(p)+n):0;}
static Dispatch162*state(A b){return &((Ui50*)(b+UI50_OFFSET))->dispatch162;}
static U prop(A k,const char*n,A b){return ((U(*)(A,const char*))(b+0x1ddc9c))(k,n);}
static A country(A k,A b){
 A m=clean(((A(*)(A,const char*))(b+0x1dd674))(k,"Country"));if(!m)return 0;
 A c=clean(((A(*)(A))(b+0x1b74dc))(m));
 if(c&&!*(unsigned char*)(c+0x138))return c;
 c=clean(((A(*)(A))(b+0x1b7510))(m));
 return c&&!*(unsigned char*)(c+0x138)?c:0;
}
static void key(char*out,const char*prefix,U i){U n=append92(out,0,48,prefix);number92(out,n,48,i);}
static void hide_rows(Dispatch162*s,A b){
 s->count=s->total=0;
 for(U i=0;i<6;i++){char k[48];key(k,"dispatch162_row_",i);show92(s->form,k,0,b);}
 show92(s->form,"dispatch162_prev",0,b);show92(s->form,"dispatch162_next",0,b);
 text92(s->form,"dispatch162_page","",b);
}
static int ready(A scene,A b){return scene&&((int(*)(A))(b+0x1e8ae4))(scene);}
static U flags(A a){
 U hp=word(a,0x44),max=word(a,0x48),move=word(a,0x4c);
 return 1u|((int)move>0?2u:0u)|((int)max>0&&(A)hp*2<=max?4u:0u)|(!ptr(a,0x30)?8u:0u);
}
/* Visit actual map cells. Country+0x50 is a landholding list and omits
 * deployed troops on allied or hostile terrain. Unit ownership controls the roster. */
static int scan(Dispatch162*s,U counts[4],const DispatchRow162*find,A*found,A b){
 A c=s->country,map=s->map;U tiles=cr_cells2930(map),matched=0;
 if(!c||!tiles||ptr(c,0x3e0)!=map)return 0;
 for(U i=0;i<4;i++)counts[i]=0;
 for(U t=0;t<tiles;t++){
  A area=cr_area2930(map,t,b),a=ptr(area,0x128),cfg=ptr(a,8);
  if(!a||!cfg||ptr(a,0x28)!=c||ptr(a,0xd0)!=area||(int)word(a,0x44)<=0||
     !cr_troop2930(cr_army_type2930(cfg,b)))continue;
  U f=flags(a);
  for(U j=0;j<4;j++)if(f&(1u<<j))counts[j]++;
  if(find&&area==find->area&&a==find->army&&cfg==find->config&&t==find->tile)*found=area;
  if(!(f&(1u<<s->filter)))continue;
  if(!find&&matched>=s->page*6&&matched<s->page*6+6)
   s->rows[matched-s->page*6]=(DispatchRow162){area,a,cfg,t,0};
  matched++;
 }
 if(!find){s->total=matched;s->count=matched>s->page*6?matched-s->page*6:0;if(s->count>6)s->count=6;}
 return 1;
}
static void row_text(Dispatch162*s,U i,A b){
 DispatchRow162*r=s->rows+i;char k[48],out[224];U at=0;
 A g=ptr(r->army,0x30),cfg=ptr(g,0x78);
 const char*name=cfg?crownless_text92(string92(cfg+8),b):0;
 at=append92(out,0,112,name&&name[0]?name:"未任命将领");
 at=append92(out,at,sizeof(out)," · ");
 const char*unit=crownless_text92(string92(r->config+8),b);
 append92(out,at,sizeof(out),unit&&unit[0]?unit:"部队");
 key(k,"dispatch162_name_",i);text92(s->form,k,out,b);
 at=append92(out,0,sizeof(out),"兵力 ");at=number92(out,at,sizeof(out),word(r->army,0x44));
 at=append92(out,at,sizeof(out)," / ");U max=word(r->army,0x48);
 if((int)max>0)at=number92(out,at,sizeof(out),max);else at=append92(out,at,sizeof(out),"—");
 at=append92(out,at,sizeof(out),"    行动力 ");U move=word(r->army,0x4c);
 at=number92(out,at,sizeof(out),(int)move>0?move:0);
 if(flags(r->army)&4)append92(out,at,sizeof(out),"    低兵力");
 key(k,"dispatch162_stats_",i);text92(s->form,k,out,b);
}
/* Read the exact formatted country population already published by the
 * stock HUD. Only a ready, single-player conquest may advertise its extra
 * capacity. Counts are never recalculated or cached on an army filter. */
static int dispatch_population2926(Dispatch162*s,A b){
 A world=clean(((A(*)(A,const char*))(b+0x1dd674))(s->kernel,"Battle"));
 if(!world||ptr(world,8)!=clean(s->kernel)||word(world,0x1f4)!=2||
    *(unsigned char*)(world+0x254)||ptr(world,0x288)!=s->map)return 0;
 A label=child92(s->form,"lbl_population",b);
 if(!label||ptr(label,0)!=b+0x8d1f28)return 0;
 const char*source=string92(label+0x180);if(!source)return 0;
 const char*value=source;U numbers[2]={0,0};
 for(unsigned n=0;n<2;n++){
  while(*value==' ')value++;
  if(*value<'0'||*value>'9')return 0;
  do{if(numbers[n]>9999999u)return 0;numbers[n]=numbers[n]*10+(U)(*value++-'0');}while(*value>='0'&&*value<='9');
  while(*value==' ')value++;
  if(!n){if(*value!='/')return 0;value++;}
 }
 if(*value||!numbers[1])return 0;
 char line[300];int en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 U at=append92(line,0,sizeof(line),en?"Population  ":"人口  ");
 at=append92(line,at,sizeof(line),source);
 if(numbers[0]>=numbers[1])at=append92(line,at,sizeof(line),en?" (at capacity)":"（已达上限）");
 append92(line,at,sizeof(line),en?". Cities and active bonuses set the base. Solo conquest adds 1 per 6 base capacity, rounded up, to a maximum of 32.":"。领地与生效加成决定基础上限，单机征服每 6 点再加 1 点，向上取整，最多加 32 点。");
 text92(s->form,"dispatch162_hint",line,b);return 1;
}
static void render(A scene,A b,int reset){
 Dispatch162*s=state(b);A k=ptr(scene,8),form=ptr(scene,0x60);if(!k||!form)return;
 if(reset||s->scene!=scene||s->form!=form){s->filter=0;s->page=0;}
 s->scene=scene;s->kernel=k;s->form=form;s->map=ptr(scene,0x2b8);s->world=ptr(scene,0x2d0);s->country=country(k,b);
 s->round=prop(k,"GameRound",b);s->mode=prop(k,"BattleMode",b);s->ident=prop(k,"BattleIdent",b);s->opened=1;
 show92(form,"dispatch162_overlay",1,b);hide_rows(s,b);
 for(U i=0;i<4;i++){char keybuf[48];key(keybuf,"dispatch162_selected_",i);show92(form,keybuf,i==s->filter,b);}
 text92(form,"dispatch162_summary","",b);
 if(!s->map||!s->world||!s->country||!ready(scene,b)){
  text92(form,"dispatch162_hint","当前正在结算或不是己方操作回合，请稍后刷新。",b);return;
 }
 U counts[4]={0};
 if(!scan(s,counts,0,0,b)){hide_rows(s,b);text92(form,"dispatch162_hint","战场名单暂不可用，请稍后刷新。",b);return;}
 if(!s->count&&s->page){s->page=0;if(!scan(s,counts,0,0,b)){hide_rows(s,b);return;}}
 char out[224];int en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 U at=append92(out,0,sizeof(out),en?"National forces  ":"本国部队 ");
 number92(out,at,sizeof(out),counts[0]);
 text92(form,"dispatch162_summary",out,b);
 static const char hints[4][180]={"点击部队定位到地图；只查看你当前指挥的部队。","行动力大于零的部队；实际移动仍受地形、士气和行动限制。","当前兵力不超过上限一半，便于安排撤退或整备。","未任命将领的部队，便于检查配将遗漏。"};
 if(s->filter||!s->count||!dispatch_population2926(s,b))
  text92(form,"dispatch162_hint",s->count?hints[s->filter]:"当前筛选没有符合条件的部队。",b);
 for(U i=0;i<s->count;i++){char keybuf[48];key(keybuf,"dispatch162_row_",i);row_text(s,i,b);show92(form,keybuf,1,b);}
 at=number92(out,0,sizeof(out),s->total?s->page+1:0);at=append92(out,at,sizeof(out)," / ");number92(out,at,sizeof(out),(s->total+5)/6);
 text92(form,"dispatch162_page",out,b);show92(form,"dispatch162_prev",s->page>0,b);show92(form,"dispatch162_next",(s->page+1)*6<s->total,b);
}
static int current(Dispatch162*s,A scene,A b){
 return s->opened&&s->scene==scene&&s->kernel==ptr(scene,8)&&s->form==ptr(scene,0x60)&&
 s->map==ptr(scene,0x2b8)&&s->world==ptr(scene,0x2d0)&&s->country==country(s->kernel,b)&&
 s->round==prop(s->kernel,"GameRound",b)&&s->mode==prop(s->kernel,"BattleMode",b)&&s->ident==prop(s->kernel,"BattleIdent",b);
}
static void close_panel(A k,A e,A scene){(void)k;(void)e;A b=ui_base50();Dispatch162*s=state(b);scene=clean(scene);
 if(s->scene==scene&&s->form==ptr(scene,0x60)){show92(s->form,"dispatch162_overlay",0,b);s->opened=0;}}
static void open_panel(A k,A e,A scene){(void)k;(void)e;render(clean(scene),ui_base50(),1);}
static void refresh(A k,A e,A scene){(void)k;(void)e;A b=ui_base50();if(state(b)->scene==clean(scene))render(clean(scene),b,0);}
static void filter(A scene,U mode){A b=ui_base50();Dispatch162*s=state(b);scene=clean(scene);if(s->scene!=scene||!s->opened)return;s->filter=mode;s->page=0;render(scene,b,0);}
#define FILTER(N) static void filter##N(A k,A e,A s){(void)k;(void)e;filter(s,N);}
FILTER(0) FILTER(1) FILTER(2) FILTER(3)
static void prev(A k,A e,A scene){(void)k;(void)e;A b=ui_base50();Dispatch162*s=state(b);scene=clean(scene);if(s->scene==scene&&s->opened&&s->page){s->page--;render(scene,b,0);}}
static void next(A k,A e,A scene){(void)k;(void)e;A b=ui_base50();Dispatch162*s=state(b);scene=clean(scene);if(s->scene==scene&&s->opened&&(s->page+1)*6<s->total){s->page++;render(scene,b,0);}}
static void choose(A scene,U index){
 A b=ui_base50();Dispatch162*s=state(b);scene=clean(scene);if(s->scene!=scene||!s->opened||index>=s->count)return;
 if(!current(s,scene,b)||!ready(scene,b)){render(scene,b,0);return;}
 DispatchRow162 row=s->rows[index];A area=0;U counts[4];
 if(!scan(s,counts,&row,&area,b)||!area||!(flags(row.army)&(1u<<s->filter))){render(scene,b,0);text92(s->form,"dispatch162_hint","部队状态已变化，名单已刷新，请重新选择。",b);return;}
 A camera=ptr(s->map,0x1d8);if(!camera||!ptr(s->map,0x1e0)||!ptr(scene,0x2e0)){text92(s->form,"dispatch162_hint","地图仍在准备，请稍后刷新。",b);return;}
 float zoom=*(float*)(camera+0x30);if(!(zoom>0.f&&zoom<100.f))return;
 close_panel(0,0,scene);
 /* Native scene selection also refreshes its side panel. Native map focus
  * retains zoom and passes through the original author's camera hooks. */
 ((void(*)(A,A))(b+0x1e8b90))(scene,area);
 ((void(*)(A,int,float))(b+0x1b9d6c))(s->map,(int)row.tile,zoom);
}
#define PICK(N) static void pick##N(A k,A e,A s){(void)k;(void)e;choose(s,N);}
PICK(0) PICK(1) PICK(2) PICK(3) PICK(4) PICK(5)
void dispatch_bind162(A scene,A b){
 scene=clean(scene);Dispatch162*s=state(b);*s=(Dispatch162){0};
 if(!scene)return;
 /* Scene event registration can precede its form/children. Register by ID
  * just like the stock battle actions; lookup the current form on click. */
 void(*bind)(A,int,const char*,void(*)(A,A,A))=(void*)(b+0x1e5ba0);
 bind(scene,0,"dispatch162_open",open_panel);bind(scene,0,"dispatch162_close",close_panel);bind(scene,0,"dispatch162_mask",close_panel);bind(scene,0,"dispatch162_refresh",refresh);
 bind(scene,0,"dispatch162_filter_0",filter0);bind(scene,0,"dispatch162_filter_1",filter1);bind(scene,0,"dispatch162_filter_2",filter2);bind(scene,0,"dispatch162_filter_3",filter3);
 bind(scene,0,"dispatch162_prev",prev);bind(scene,0,"dispatch162_next",next);
 bind(scene,0,"dispatch162_row_0",pick0);bind(scene,0,"dispatch162_row_1",pick1);bind(scene,0,"dispatch162_row_2",pick2);bind(scene,0,"dispatch162_row_3",pick3);bind(scene,0,"dispatch162_row_4",pick4);bind(scene,0,"dispatch162_row_5",pick5);
 A form=ptr(scene,0x60);if(form)show92(form,"dispatch162_overlay",0,b);
}
int dispatch_back162(A scene,A kernel,A b){
 Dispatch162*s=state(b);scene=clean(scene);if(!s->opened||s->scene!=scene||s->kernel!=clean(kernel)||s->form!=ptr(scene,0x60))return 0;
 close_panel(kernel,0,scene);return 1;
}
