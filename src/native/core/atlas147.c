/* R147: live conquest atlas, navigation memory and a native country sheet.
 * No save writes; current scenario/config/live Country objects gate selection.
 * Animation uses monotonic milliseconds, independent of battle speed. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "country_compat2937.h"
#include "ui50.h"
#include "recommend_widgets106.h"
#include "country_data147.h"
#include "kb2912.h"
typedef unsigned long A;
typedef unsigned U;
#define S147 0xbc9c000ul
#define M147 0x147ac714u
#define N147 512u
typedef struct {U valid,id,index;float offset;} Memory147;
typedef struct {
 U magic;A browser,form,viewer,rpt,vt[66];Memory147 memory[2];
 A browser_anim,drawer;unsigned long browser_start,drawer_start;U drawer_visible;
 A scene,kernel,cform,overlay,panel,scroll,list;U scenario,count,first,opened,pending,closing;
 unsigned short rows[N147];U bound[6];A buttons[6];unsigned long start;
 U binds,frames,opens;
 A cards,touch_popup,cards_vt[29];U touch_mode,touch_id;
 float touch_x,touch_y,touch_box[4];
} Atlas147;
_Static_assert(sizeof(Atlas147)<=0x1fc0,"atlas must not overlap music165 or texture149");
static A ptr(A p,U n){return p?*(A*)(p+n):0;}
static U word(A p,U n){return p?*(U*)(p+n):0;}
static Atlas147 *st(A b){Atlas147*s=(void*)(b+S147);if(s->magic!=M147){unsigned char*p=(void*)s;for(U i=0;i<sizeof(*s);i++)p[i]=0;s->magic=M147;}return s;}
static A child(A p,const char*k,A b){return p?((A(*)(A,const char*))(b+0x2e51c4))(p,k):0;}
/* One full-resolution era gallery is owned by the ordinary Image control.
 * Only its geometry changes with the window. No per-frame texture bind,
 * scene selection mutation, input handler or extra cache ownership. */
int conquest_fit166(A form,A b){
 if(!form)return 0;
 /* Q: the crop exists only in form_selectconquest (r166 conquest_ui.revise).
  * Gate by the form id first so other forms (form_battle: ~840 widgets) do not
  * pay a full recursive child search on every layout pass. */
 {const unsigned char *n=(const unsigned char*)((form&0x00fffffffffffffful)+0xd0);
  const char *id=(*n&1)?(const char*)(*(const A*)(n+0x10)&0x00fffffffffffffful):(const char*)n+1,*expected="form_selectconquest";
  if(!id)return 0;
  while(*expected&&*id==*expected){id++;expected++;}
  if(*expected||*id)return 0;}
 A crop=child(form,"conquest166_crop",b);
 if(!crop)return 0;
 A image=child(crop,"bg_conquest_main",b);
 if(!image||!*(unsigned char*)(image+0x154))return 0;
 A texture=ptr(image,0x1b8)&0x00fffffffffffffful;
 if(!texture)return 0;
 U tw=word(texture,0x18),th=word(texture,0x1c);
 float cw=*(float*)(crop+0xb8),ch=*(float*)(crop+0xbc);
 if(!tw||!th||tw>16384||th>16384||
    !(cw>0.f&&ch>0.f&&cw<32768.f&&ch<32768.f))return 0;
 float scale=cw/(float)tw,other=ch/(float)th;
 if(other>scale)scale=other;
 float width=(float)tw*scale,height=(float)th*scale;
 float dw=width-*(float*)(image+0x3c),dh=height-*(float*)(image+0x40);
 if(dw>-.01f&&dw<.01f&&dh>-.01f&&dh<.01f)return 0;
 ((void(*)(A,float,float))(b+0x2e5ce8))(image,width,height);
 return 1;
}
static void visible(A p,int n,A b){if(p)((void(*)(A,int))(b+0x2e5740))(p,n);}
static void rect(A p,float x,float y,float w,float h,A b){if(!p)return;float m[4]={x,y,0,0};((void(*)(A,float*))(b+0x2e4e64))(p,m);((void(*)(A,float,float))(b+0x2e5ce8))(p,w,h);}
static void bottom(A p,float x,float y,float w,float h,A b){if(!p)return;float m[4]={x,0,0,y};((void(*)(A,float*))(b+0x2e4e64))(p,m);((void(*)(A,float,float))(b+0x2e5ce8))(p,w,h);}
static unsigned long now(A b){long t[2]={0,0};if(((int(*)(int,long*))(b+0x159520))(1,t))return 0;return (unsigned long)t[0]*1000+(unsigned long)t[1]/1000000;}
static float progress(unsigned long start,unsigned ms,A b){unsigned long t=now(b);if(t<start||t-start>=ms)return 1.f;return (float)(t-start)/(float)ms;}
static void tween(A p,float t,float dy,A b){(void)b;if(!p)return;float e=t*t*(3.f-2.f*t);*(float*)(p+0x158)=e;*(float*)(p+0xa0)=0.f;*(float*)(p+0xa4)=dy*(1.f-e);*(unsigned char*)(p+0x37)=1;}
#include "era_touch147.inc"
static U mode(A scene){return *(unsigned char*)(scene+0x288)?1:0;}
static U cells(A r){A p=ptr(r,0x1d0),e=ptr(r,0x1d8),cap=ptr(r,0x1e0);return e>=p&&cap>=e&&(e-p)%8==0&&(e-p)/8<=N147?(U)((e-p)/8):0;}
static A cell(A r,U i){return i<cells(r)?((A*)ptr(r,0x1d0))[i]:0;}
/* P0 2.9.11 热修：era() 直接返回指针时，LTO（ld.lld -static，非 PIE）会把查找改写成「&eras147[i]」绝对指针表，
 * 表里是链接期常量、运行期不加模块基址 → 真机进「王国会战」读 0x675df50 闪退。改为先求下标，取址只在调用处做（adrp/add，PC 相对）。
 * 构建门禁 Gate A/B（build_native92.py）保证整份注入代码不再出现绝对指针。 */
static U era_index(U id){for(U i=0;i<sizeof(eras147)/sizeof(*eras147);i++)if(eras147[i].id==id)return i;return ~0u;}
static const Era147 *era(U id){U i=era_index(id);return i==~0u?0:&eras147[i];}
static const char*txt(U i){return (const char*)country_text147+i;}
static void key147(char *dst,const char *prefix,U index){U at=append92(dst,0,48,prefix);number92(dst,at,48,index);}
void atlas_texture147(A image,const char*old,A b){
 char name[80];U n=0;if(!old)return;
 while(old[n]&&n<sizeof(name)-6){name[n]=old[n];n++;}name[n]=0;
 if(n>=4&&name[n-4]=='.'&&name[n-3]=='p'&&name[n-2]=='n'&&name[n-1]=='g'){
  name[n-3]='w';name[n-2]='e';name[n-1]='b';name[n]='p';name[n+1]=0;
 }
 ((void(*)(A,const char*))(b+0x2ea57c))(image,name);
}
/* KB 王国会战：模式名按当前语言词典 main_conquest 显示（zh 王国会战 / en Kingdoms at War，来自 overhaul）。
 * 标签用引擎自己的 setTextKey（CLabel 虚表 +0x78 = 0x2eb864，与 conquer_task 标题同一路径）；
 * 只对 CLabel（虚表 0x8d1f28）调用。回退文字仅在词典取不到时使用。 */
static void key_text147(A parent,const char*name,const char*key,A b){
 A l=child(parent,name,b);
 if(l&&*(A*)l==b+0x8d1f28)((void(*)(A,const char*))(*(A*)(*(A*)l+0x78)))(l,key);
}
static const char*mode_name147(A b){
 A k=((A(*)(void))(b+0x1dcb3c))();
 const char*t=k?((const char*(*)(A,const char*))(b+0x1de71c))(k,"main_conquest"):0;
 if(t&&*t){const char*m="main_conquest";U i=0;while(m[i]&&m[i]==t[i])i++;if(m[i]!=t[i])return t;}
 return "王国会战";
}
void atlas_card147(A c,A def,U index,A b){
 if(!c||!def||!child(c,"atlas147_crop",b))return;
 (void)index;A im=child(c,"img_main_conquest",b);U n;
 /* The large WebP includes a baked-in country strip. Crop in the renderer
  * at its audited poster rectangle (142,25,448,588); do not squash it. */
 if(im)rect(im,-142.f*364.f/448.f,-25.f*364.f/448.f,774.f*364.f/448.f,801.f*364.f/448.f,b);
 const Era147*e=era(word(def,0));
 text92(c,"atlas147_era",e?txt(e->name):mode_name147(b),b);
 key_text147(c,"atlas147_caption","main_conquest",b);
 if(e){char label[80];n=number92(label,0,sizeof(label),e->countries);append92(label,n,sizeof(label)," 个可选国家");text92(c,"atlas147_count",label,b);}
}
void atlas_capture147(void *scene0,A b){
 A scene=(A)scene0;Atlas147*s=st(b);if(s->browser!=scene||ptr(scene,0x60)!=s->form||!s->viewer)return;
 U index=word(scene,0x290);A c=cell(s->rpt,index),button=child(c,"btn_enter",b),d=ptr(button,0x1a0);if(!d)return;
 float offset=*(float*)(s->viewer+0x238);if(!(offset<=0.f&&offset>-1000000.f))return;
 s->memory[mode(scene)]=(Memory147){1,word(d,0),index,offset};
}
void atlas_restore_id147(A scene,A b){
 Atlas147*s=st(b);A f=ptr(scene,0x60),k=ptr(scene,8),config=ptr(k,0x168);
 if(!child(f,"atlas147_title",b))return;
 key_text147(f,"atlas147_title","main_conquest",b);
 if(!config)return;
 Memory147 m=s->memory[mode(scene)];if(!m.valid||!m.id||m.index>=N147)return;
 A d=((A(*)(A,U))(b+0x19eb24))(config,m.id-1);
 if(!d||word(d,0)!=m.id||!*(unsigned char*)(d+0x54))return;
 /* Restore before Open builds its map: avoid loading the first scenario
  * and immediately tearing it down to restore the user's later scenario. */
 *(U*)(scene+0x280)=m.id;*(U*)(scene+0x294)=m.index;
}
static void browser_tick(A scene,float dt){
 A b=ui_base50();Atlas147*s=st(b);if(s->browser!=scene||ptr(scene,0x60)!=s->form)return;
 if(s->browser_anim){float t=progress(s->browser_start,200,b);tween(s->browser_anim,t,12.f,b);if(t>=1.f)s->browser_anim=0;}
 if(s->drawer){U shown=*(unsigned char*)(s->drawer+0x154)!=0;if(shown&&!s->drawer_visible){s->drawer_start=now(b);tween(s->drawer,0.f,10.f,b);}s->drawer_visible=shown;if(shown&&s->drawer_start){float t=progress(s->drawer_start,160,b);tween(s->drawer,t,10.f,b);if(t>=1)s->drawer_start=0;}}
 /* SceneManager supplies simulation seconds (and may call more than once
  * per rendered frame). The era tween uses its own monotonic wall clock. */
 kb2912_era_tick(scene,dt,b);
}
static void browser_close(A scene){A b=ui_base50();Atlas147*s=st(b);atlas_capture147((void*)scene,b);era_touch_close147(scene,b);kb2912_era_close(scene,b);if(s->browser==scene){
 /* The scene may already own a replacement form. A cached old form can
  * have been freed, so never inspect it unless the live source still agrees. */
 A image=ptr(scene,0x60)==s->form?child(child(s->form,"conquest166_crop",b),"bg_conquest_main",b):0;
 /* SetTexture requires a non-null filename. The original SetImage(null)
  * path clears both sprite/texture ownership without parsing a filename. */
 if(image&&ptr(image,0x1b8))((void(*)(A,const char*))(b+0x2ea954))(image,0);
 s->browser_anim=0;s->browser=0;s->form=0;
 }((void(*)(A))(b+0x1e6ad0))(scene);}
void atlas_open147(void *scene0,A b){
 A scene=(A)scene0,f=ptr(scene,0x60);if(!f||!child(f,"atlas147_title",b))return;
 Atlas147*s=st(b);A*old=(A*)ptr(scene,0);
 if(s->browser_anim&&s->browser==scene&&s->form==f)tween(s->browser_anim,1.f,0.f,b);
 if((A)old==b+0x8ccba8){for(U i=0;i<66;i++)s->vt[i]=old[(int)i-2];s->vt[2+4]=(A)browser_tick;s->vt[2+8]=(A)browser_close;*(A**)scene=s->vt+2;}
 else if(old!=s->vt+2)return;
 s->browser=scene;s->form=f;s->viewer=child(f,"gbox_conquest",b);s->rpt=child(f,"rpt_conquest",b);s->drawer=child(f,"conquest_side_panel",b);s->drawer_visible=0;s->drawer_start=0;
 /* A cached form can survive Close. Restore only this decorative image's
  * released ownership on Open/Resume; selection and idle ticks never bind it. */
 A image=child(child(f,"conquest166_crop",b),"bg_conquest_main",b);
 if(image&&!ptr(image,0x1b8))((void(*)(A,const char*))(b+0x2ea57c))(image,"image/crownless/era-gallery166.png");
 Memory147 m=s->memory[mode(scene)];
 if(m.valid){U count=cells(s->rpt),index=count;for(U i=0;i<count;i++){A c=cell(s->rpt,i),d=ptr(child(c,"btn_enter",b),0x1a0);if(d&&word(d,0)==m.id){index=i;break;}}
  if(index<count){*(U*)(scene+0x280)=m.id;if(word(scene,0x290)!=index)((void(*)(A,int))(b+0x2b3dc8))(scene,(int)index);
   ((void(*)(A))(b+0x2e7e00))(f);float d[2]={*(float*)(s->viewer+0x238)-m.offset,0};((void(*)(A,float*,int))(b+0x2ee1e0))(s->viewer,d,1);}
 }
 s->browser_anim=s->viewer;s->browser_start=now(b);tween(s->viewer,0.f,12.f,b);
 kb2912_on_atlas_open(scene0,b);
 era_touch_open147(scene,b);
}
void atlas_selected147(A scene,int selected,A b){
 Atlas147*s=st(b);if(s->browser_anim&&s->browser==scene)tween(s->browser_anim,1.f,0.f,b);
 extern void conquest_cards55(void*,int,A);conquest_cards55((void*)scene,selected,b);
 if(s->browser==scene){A c=cell(s->rpt,(U)selected);s->browser_anim=child(c,"btn_enter",b);s->browser_start=now(b);tween(s->browser_anim,0.f,8.f,b);}
}
static int current(Atlas147*s,A scene,A kernel){return s->scene==scene&&s->kernel==kernel&&ptr(scene,8)==kernel&&ptr(scene,0x60)==s->cform&&word(scene,0x294)==s->scenario;}
static int live(Atlas147*s,U id,A b){
 A config=ptr(s->kernel,0x168);if(!config)return 0;A r=((A(*)(A,U,U))(b+0x19eb5c))(config,s->scenario,id);if(!r||(word(r,0x14)+1u)<2u)return 0;
 A manager=((A(*)(A,const char*))(b+0x1dd674))(s->kernel,"Country");A p=ptr(manager,0x28),e=ptr(manager,0x30);if(!p||e<p||(e-p)%8||(e-p)/8>8192)return 0;
 for(;p<e;p+=8){A d=ptr(ptr(p,0),8);if(d&&country_same2937(s->scenario,word(d,0),id))return 1;}return 0;
}
static void rows(Atlas147*s,A b,int force){
 float y=*(float*)(s->scroll+0x23c);if(!(y<=0.f&&y>-1000000.f))y=0;
 U first=(U)(-y/160.f);if(first)s->first=first-1;else s->first=0;
 for(U i=0;i<6;i++){U pos=s->first+i;A button=s->buttons[i];if(!force&&s->bound[i]==pos+1)continue;
  s->bound[i]=pos+1;visible(button,pos<s->count,b);if(pos>=s->count)continue;
  const CountryRow147*r=country_rows147+s->rows[pos];char k[64];rect(button,0.f,(float)pos*160.f,984.f,148.f,b);
  key147(k,"country147_name_",i);text92(s->cform,k,txt(r->name),b);key147(k,"country147_troops_",i);text92(s->cform,k,txt(r->troops),b);key147(k,"country147_tech_",i);text92(s->cform,k,txt(r->tech),b);
  key147(k,"country147_debut165_",i);visible(child(s->cform,k,b),r->debut,b);s->binds++;
 }
}
static void finish(Atlas147*s,A b){visible(s->overlay,0,b);tween(s->panel,1.f,0.f,b);s->opened=0;s->closing=0;}
static void close_sheet(A kernel,A event,A scene){(void)event;A b=ui_base50();Atlas147*s=st(b);if(!current(s,scene,kernel)||!s->opened)return;s->pending=0;s->closing=1;s->start=now(b);}
static void open_sheet(A kernel,A event,A scene){
 (void)event;A b=ui_base50();Atlas147*s=st(b);if(!current(s,scene,kernel)||s->opened)return;
 s->count=0;for(U i=0;i<sizeof(country_rows147)/sizeof(*country_rows147)&&s->count<N147;i++){const CountryRow147*r=country_rows147+i;if(r->scenario==s->scenario&&live(s,r->country,b))s->rows[s->count++]=(unsigned short)i;}
 s->first=0;s->pending=0;s->closing=0;s->opened=1;s->opens++;
 ((void(*)(A,float,float))(b+0x2e5ce8))(s->list,984.f,s->count?(float)s->count*160.f:438.f);
 visible(s->overlay,1,b);visible(child(s->cform,"country147_empty",b),s->count==0,b);
 ((void(*)(A))(b+0x2e7e00))(s->cform);float d[2]={0,*(float*)(s->scroll+0x23c)};((void(*)(A,float*,int))(b+0x2ee1e0))(s->scroll,d,1);
 rows(s,b,1);s->start=now(b);tween(s->panel,0.f,16.f,b);
}
static void choose(A kernel,A scene,U i){A b=ui_base50();Atlas147*s=st(b);if(!current(s,scene,kernel)||!s->opened||s->closing||i>=6)return;U pos=s->bound[i]-1;if(pos>=s->count)return;const CountryRow147*r=country_rows147+s->rows[pos];if(!live(s,r->country,b))return;s->pending=r->country;s->closing=1;s->start=now(b);}
#define PICK(I) static void pick##I(A k,A e,A s){(void)e;choose(k,s,I);}
PICK(0) PICK(1) PICK(2) PICK(3) PICK(4) PICK(5)
void country_layout147(void *scene0,A b){A f=ptr((A)scene0,0x60);if(!child(f,"btn_country147",b))return;bottom(child(f,"btn_achievement",b),12,90,76,64,b);bottom(child(f,"btn_country147",b),104,90,76,64,b);bottom(child(f,"btn_load",b),12,16,246,58,b);}
void country_open147(void *scene0,A b){
 A scene=(A)scene0,f=ptr(scene,0x60);if(!f||!child(f,"country147_overlay",b))return;
 Ui50*u=(void*)(b+UI50_OFFSET);if(u->magic!=UI50_MAGIC){u->magic=UI50_MAGIC;u->version=UI50_VERSION;}
 country_open52(scene0,b);Atlas147*s=st(b);s->scene=scene;s->kernel=ptr(scene,8);s->cform=f;s->scenario=word(scene,0x294);s->opened=0;s->pending=0;s->closing=0;
 s->overlay=child(f,"country147_overlay",b);s->panel=child(f,"country147_panel",b);s->scroll=child(f,"country147_scroll",b);s->list=child(f,"country147_list",b);
 visible(s->overlay,0,b);country_layout147(scene0,b);
 void(*bind)(A,int,const char*,void(*)(A,A,A))=(void*)(b+0x1e5ba0);
 bind(scene,0,"btn_country147",open_sheet);bind(scene,0,"country147_mask",close_sheet);bind(scene,0,"country147_close",close_sheet);
 bind(scene,0,"country147_row_0",pick0);bind(scene,0,"country147_row_1",pick1);bind(scene,0,"country147_row_2",pick2);bind(scene,0,"country147_row_3",pick3);bind(scene,0,"country147_row_4",pick4);bind(scene,0,"country147_row_5",pick5);
 for(U i=0;i<6;i++){char k[48];key147(k,"country147_row_",i);s->buttons[i]=child(f,k,b);s->bound[i]=0;}
 kb2912_on_country_open(scene0,b);
}
void country_update147(void *scene0,A b){
 A scene=(A)scene0;Atlas147*s=st(b);if(!current(s,scene,ptr(scene,8)))return;
 if(s->opened){s->frames++;if(s->closing){float t=progress(s->start,120,b);tween(s->panel,1.f-t,12.f,b);if(t>=1.f){U id=s->pending;finish(s,b);s->pending=0;if(id){Ui50*u=(void*)(b+UI50_OFFSET);U seq=(u->country_request52+2u)&~1u;if(!seq)seq=2;u->country_request_epoch52=u->country_epoch52;u->country_request_mode52=s->scenario;u->country_id52=id;__atomic_store_n(&u->country_request52,seq,__ATOMIC_RELEASE);}}}
 else {float t=progress(s->start,180,b);if(t<1.f||*(float*)(s->panel+0x158)<1.f)tween(s->panel,t,16.f,b);rows(s,b,0);}}
 kb2912_on_country_tick(scene0,b);
 /* Requests below can start battle or replace the country scene. Animate
  * only before that dispatch, while the checked form still belongs here. */
 country_tick52(scene0,b);
}
int country_back147(A scene,A kernel,A b){Atlas147*s=st(b);if(!current(s,scene,kernel)||!s->opened)return 0;close_sheet(kernel,0,scene);return 1;}
