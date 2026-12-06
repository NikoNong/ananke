/* Visible loading uses the engine's render-before-load event and fade-out.
 * Never calls gameplay/GL APIs from a worker; no artificial percent or delay. */
#pragma clang section text=".text147" rodata=".rodata147"
typedef unsigned long A;
typedef unsigned U;
extern A ui_base50(void);
static A ptr(A p,U n){return p?*(A*)(p+n):0;}
static A child(A f,const char*k,A b){return f?((A(*)(A,const char*))(b+0x2e51c4))(f,k):0;}
static const char *string(A p){return (*(unsigned char*)p&1)?(const char*)ptr(p,16):(const char*)(p+1);}
static int equal(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void text(A f,const char*k,const char*v,A b){A w=child(f,k,b);if(w)((void(*)(A,const char*))(b+0x2eb5b4))(w,v);}
static unsigned long clock149(A b){long t[2]={0,0};if(((int(*)(int,long*))(b+0x159520))(1,t))return 0;return (A)t[0]*1000+(A)t[1]/1000000;}

/* Eight small dust motes move behind the preview, without extra asset loads,
 * layout rebuilding, or animation of hidden scenes. */
void pool_motion149(void *owner,A b){
 A f=ptr((A)owner,0x60),panel=child(f,"luck_panel",b);if(!panel)return;
 for(A p=panel;p;p=ptr(p,0x118))if(!*(unsigned char*)(p+0x154))return;
 A layer=child(panel,"luck_motes149",b);if(!layer)return;
 float width=*(float*)(layer+0xb8),height=*(float*)(layer+0xbc);if(width<=0||height<=0)return;
 unsigned long now=clock149(b);char key[]="luck_mote149_0";
 for(U i=0;i<8;i++){
  key[13]='0'+i;A dot=child(layer,key,b);if(!dot)continue;
  float t=(float)((now+i*2701ul)%17000ul)/17000.f;
  *(float*)(dot+0xa0)=(width-8.f)*(float)(13+i*31u%83u)/100.f-(18.f+53.f*i);
  *(float*)(dot+0xa4)=height*(1.f-t)-80.f;
  *(float*)(dot+0x158)=t<.15f?t/.15f:t>.85f?(1.f-t)/.15f:1.f;
  *(unsigned char*)(dot+0x37)=1;
 }
}

void loading_open149(A scene,A args){
 (void)args;A b=ui_base50();
 *(U*)(scene+0x3c8)=1;*(unsigned char*)(scene+0x3cc)=0;*(unsigned char*)(scene+0x3cd)=0;
 *(float*)(scene+0x3d0)=-1.f;
 ((A(*)(A,const char*,int))(b+0x1e6998))(scene,"form_loading",1);
 A form=ptr(scene,0x60);if(!form)return;
 const char *target=string(scene+0x280);
 int battle=equal(target,"SceneBattle"),conquest=equal(target,"SceneConquest");
 text(form,"loading149_heading",battle?"正在准备战场":conquest?"正在载入时代地图":"正在载入",b);
 text(form,"loading149_hint",battle?"正在载入地图与部队，请稍候。":conquest?"正在准备国家与地图，请稍候。":"正在准备画面与资源，请稍候。",b);
 A gui=((A(*)(void))(b+0x2e8ef4))();
 ((void(*)(A,A))(b+0x2e4f30))(gui,form);
 ((void(*)(A,U,A))(b+0x2e9848))(gui,10002,form);
 ((void(*)(A))(b+0x2e7e00))(form);
 /* GUI event 10002 fires only AFTER fade-in has reached 1 in a prior
  * rendered frame. The old mode-0 path installed a null overlay. */
 *(float*)(form+0x158)=1.f;
}

void loading_tick149(A scene,A kernel,float dt){
 (void)kernel;(void)dt;A b=ui_base50(),form=ptr(scene,0x60);if(!form)return;
 /* SceneLoading+0x270 is the 48-byte GUISystem *module*, not the
  * 0x10400-byte GUI singleton. Keep the same instance as Open and the stock
  * SceneLoading tick; reading/writing fade state on the module corrupts
  * unrelated heap memory and never completes the actual GUI transition. */
 A gui=((A(*)(void))(b+0x2e8ef4))();if(!gui)return;
 U phase=*(U*)(gui+0x102cc);
 float alpha=*(float*)(gui+0x102c8);
 /* Keep the actual loading page visible across synchronous world creation;
  * only follow the engine's exit fade once the new scene has finished Open. */
 *(float*)(form+0x158)=phase==1?alpha:1.f;
 A bar=child(form,"loading149_motion",b);
 if(bar){unsigned long tick=clock149(b)%1600;float t=(float)(tick<=800?tick:1600-tick)/800.f;
  *(float*)(bar+0xa0)=344.f*t;*(unsigned char*)(bar+0x37)=1;}
 if(*(unsigned char*)(scene+0x3cd)){
  *(unsigned char*)(scene+0x3cd)=0;
  extern int loading_failed161(A);
  int failed=loading_failed161(ptr(scene,8));
  text(form,"loading149_heading",failed?"战局未能载入":"准备就绪",b);
  if(failed)text(form,"loading149_hint","正在返回菜单，可重试或导出运行诊断。",b);
  ((void(*)(A,U))(b+0x2e9824))(gui,10003);
 }
}
