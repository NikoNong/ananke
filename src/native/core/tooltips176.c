/* Reward detail tips use the clicked widget's current rendered rectangle.
 * Repeater item positions are content-local and omit ScrollViewer offsets.
 * Retain the stock labels/formatter and empty-slot guard; all new widgets are
 * owned by the existing tip. No saved progression or reward rules change. */
#pragma clang section text=".text147" rodata=".rodata147"
typedef unsigned long A176;
extern A176 ui_base50(void);
extern A176 create_menu_widget(A176,A176,const char *,unsigned,const char *);
extern void reward_item157(A176,A176,A176);
static A176 clean176(A176 p){return p&0x00fffffffffffffful;}
static A176 ptr176(A176 p,unsigned off){return p?*(A176*)(clean176(p)+off):0;}
static float val176(A176 p,unsigned off){return *(float*)(clean176(p)+off);}
static unsigned flag176(A176 p,unsigned off){return *(unsigned char*)(clean176(p)+off);}
static A176 child176(A176 p,const char *id,A176 b){return p?((A176(*)(A176,const char*))(b+0x2e51c4))(p,id):0;}
static A176 parent176(A176 p,const char *id,A176 b){return p?((A176(*)(A176,const char*))(b+0x2e528c))(p,id):0;}
static void visible176(A176 p,int yes,A176 b){if(p)((void(*)(A176,int))(b+0x2e5740))(p,yes);}
static float min176(float a,float b){return a<b?a:b;}
static float max176(float a,float b){return a>b?a:b;}
static float clamp176(float v,float lo,float hi){return min176(max176(v,lo),hi);}
static int size176(float v){return v>0.f&&v<65536.f;}
static int same176(float a,float b){float d=a-b;return d>-.02f&&d<.02f;}
static int scenario176(A176 form){
 if(!form)return 0;
 A176 slot=clean176(form)+0xd0;
 const char *name=(const char*)((*(unsigned char*)slot&1)?clean176(*(A176*)(slot+16)):slot+1);
 const char *expected="form_scenarioAchievement";
 if(!name)return 0;
 while(*expected)if(*name++!=*expected++)return 0;
 return !*name;
}
static void rect176(A176 p,float x,float y,float w,float h,A176 b){
 float margins[4]={x,y,0,0};
 ((void(*)(A176,float))(b+0x2e5c90))(p,w);
 ((void(*)(A176,float))(b+0x2e5cbc))(p,h);
 ((void(*)(A176,int))(b+0x2e5c1c))(p,0);
 ((void(*)(A176,int))(b+0x2e5c68))(p,2);
 ((void(*)(A176,const float*))(b+0x2e4e64))(p,margins);
}
static int belongs176(A176 p,A176 root){
 for(unsigned i=0;p&&i<128;i++,p=ptr176(p,0x118))if(clean176(p)==clean176(root))return 1;
 return 0;
}
/* Validate against the live tree before reading a retained clicked pointer.
 * A repeater can discard its old rows while the form and tip survive. */
static A176 live176(A176 node,A176 wanted,unsigned *budget,unsigned depth){
 if(!node||!depth||!*budget)return 0;
 --*budget;if(node==wanted)return node;
 for(A176 c=ptr176(node,0x120);c&&*budget;c=ptr176(c,0x138)){
  A176 found=live176(c,wanted,budget,depth-1);if(found)return found;
 }
 return 0;
}
static void close176(A176 kernel,A176 button,A176 scene){
 (void)kernel;(void)button;
 if(!scene)return;A176 b=ui_base50(),tip=ptr176(scene,0x278);
 A176 animator=ptr176(scene,0x288);
 if(animator&&tip)((void(*)(A176,A176))(b+0x1ecddc))(animator,tip);
 if(button)*(A176*)(clean176(button)+0x1a0)=0;
 visible176(tip,0,b);
}
static A176 prepare176(A176 scene,A176 tip,A176 desc,A176 b){
 static const char scroll_xml[]=
  "<ScrollViewer id='scr_reward_desc176' scrollmode='vertical' margin='12,60,12,8' vscrollbarimage=' '>"
  "<GroupBox id='reward_desc_content176' width='406' height='100'/></ScrollViewer>";
 static const char close_xml[]=
  "<Button id='btn_reward_tip_close176' width='84' height='52' normalimage='genbtn2.png' drawmode='extend' halign='right' valign='top'>"
  "<Label id='reward_tip_close_caption176' string='关闭' font='font_text_2' color='#fff1d0'/></Button>";
 A176 scroll=child176(tip,"scr_reward_desc176",b);
 if(!scroll)scroll=create_menu_widget(tip,b,scroll_xml,sizeof(scroll_xml),"ScrollViewer");
 A176 content=child176(scroll,"reward_desc_content176",b);
 if(!scroll||!content)return 0;
 A176 oldparent=ptr176(desc,0x118);
 if(clean176(oldparent)!=clean176(content)){
  if(!oldparent||!belongs176(desc,tip))return 0;
  /* Native RemoveChild/AddChild compare complete tagged parent identities. */
  ((void(*)(A176,A176))(b+0x2e4f30))(oldparent,desc);
  ((void(*)(A176,A176,int))(b+0x2e4e94))(content,desc,0);
 }
 A176 close=child176(tip,"btn_reward_tip_close176",b);
 if(!close){
  close=create_menu_widget(tip,b,close_xml,sizeof(close_xml),"Button");
  if(close)((void(*)(A176,int,const char*,void(*)(A176,A176,A176)))(b+0x1e5ba0))
    (scene,0,"btn_reward_tip_close176",close176);
 }
 return close;
}

/* Called after the first actual Arrange in form_layout165. A second native
 * pass applies changed extents/position. The anchor is retained on our own
 * close button's user-data slot; it never outlives this form's widget tree. */
__attribute__((used)) int reward_tip_fit176(A176 form,A176 b){
 if(!scenario176(form))return 0;
 A176 tip=child176(form,"img_list_tips",b),close=child176(tip,"btn_reward_tip_close176",b);
 if(!tip||!close)return 0;
 if(!flag176(tip,0x154)){*(A176*)(clean176(close)+0x1a0)=0;return 0;}
 A176 anchor=ptr176(close,0x1a0),parent=ptr176(tip,0x118);
 A176 scroll=child176(tip,"scr_reward_desc176",b),content=child176(scroll,"reward_desc_content176",b);
 A176 desc=child176(content,"lbl_list_desc",b),name=child176(tip,"lbl_list_name",b);
 if(!anchor||!parent||!scroll||!content||!desc||!name)return 0;
 A176 viewer=child176(form,"scr_rewards",b);
 if(!viewer)return 0;
 unsigned budget=8192;anchor=live176(viewer,anchor,&budget,64);
 if(!anchor){*(A176*)(clean176(close)+0x1a0)=0;visible176(tip,0,b);return 1;}
 float ax=val176(anchor,0xc0),ay=val176(anchor,0xc4),aw=val176(anchor,0xc8),ah=val176(anchor,0xcc);
 float vx=val176(viewer,0xc0),vy=val176(viewer,0xc4),vw=val176(viewer,0xc8),vh=val176(viewer,0xcc);
 if(!size176(aw)||!size176(ah)||!size176(vw)||!size176(vh))return 0;
 if(ax+aw<=vx||ax>=vx+vw||ay+ah<=vy||ay>=vy+vh){
  *(A176*)(clean176(close)+0x1a0)=0;visible176(tip,0,b);return 1;
 }
 float px=val176(parent,0xc0),py=val176(parent,0xc4),pw=val176(parent,0xc8),ph=val176(parent,0xcc);
 float localw=val176(parent,0xb8),localh=val176(parent,0xbc);
 if(!size176(pw)||!size176(ph)||!size176(localw)||!size176(localh))return 0;
 float sx=pw/localw,sy=ph/localh;
 if(!(sx>.05f&&sx<8.f&&sy>.05f&&sy<8.f))return 0;
 /* Intersect with the logical render canvas, then convert to parent-local
  * units exactly once. No repeater row index or saved scroll sum is used. */
 A176 k=((A176(*)(void))(b+0x1dcb3c))();
 float canvasw=k?(float)*(int*)(clean176(k)+0x58):px+pw;
 float canvash=k?(float)*(int*)(clean176(k)+0x5c):py+ph;
 if(!size176(canvasw)||!size176(canvash))return 0;
 float left=(max176(px,0.f)-px)/sx+12.f,top=(max176(py,0.f)-py)/sy+12.f;
 float right=(min176(px+pw,canvasw)-px)/sx-12.f,bottom=(min176(py+ph,canvash)-py)/sy-12.f;
 if(right-left<180.f||bottom-top<112.f)return 0;
 float width=min176(430.f,right-left),max_body=min176(280.f,bottom-top-68.f);
 float textheight=((float(*)(A176))(b+0x2ebbb8))(desc);
 if(!(textheight>=0.f&&textheight<100000.f))textheight=max_body;
 textheight=max176(48.f,textheight+8.f);
 float body=min176(textheight,max_body),height=body+68.f;
 float x=(ax-px)/sx,y=(ay+ah-py)/sy+8.f;
 if(y+height>bottom){
  y=(ay-py)/sy-height-8.f;
  if(y<top){
   y=(ay+ah*.5f-py)/sy-height*.5f;
   float beside=(ax+aw-px)/sx+12.f;
   if(beside+width<=right)x=beside;
   else if((ax-px)/sx-width-12.f>=left)x=(ax-px)/sx-width-12.f;
  }
 }
 x=clamp176(x,left,right-width);y=clamp176(y,top,bottom-height);
 int changed=!same176(val176(tip,0x3c),width)||!same176(val176(tip,0x40),height)||
   !same176(val176(tip,0xa0)+val176(tip,0x95),x)||!same176(val176(tip,0xa4)+val176(tip,0x99),y)||
   !same176(val176(desc,0x3c),width-24.f)||!same176(val176(desc,0x40),textheight);
 if(!changed)return 0;
 ((void(*)(A176,float))(b+0x2e5c90))(tip,width);
 ((void(*)(A176,float))(b+0x2e5cbc))(tip,height);
 rect176(name,12.f,4.f,width-110.f,44.f,b);
 /* The original anonymous first child is the header divider. */
 A176 divider=ptr176(tip,0x120);
 if(divider&&divider!=name&&divider!=scroll&&divider!=close)
  rect176(divider,12.f,54.f,width-24.f,2.f,b);
 rect176(scroll,12.f,60.f,width-24.f,body,b);
 rect176(content,0.f,0.f,width-24.f,textheight,b);
 rect176(desc,0.f,0.f,width-24.f,textheight,b);
 rect176(close,width-92.f,4.f,84.f,52.f,b);
 /* Do not use 0x2e5534 alone: forms165 runs a second Arrange when we return 1,
  * which recomputes positions from XML margins and throws an un-margined tip
  * back to (0,0) under the TmpWindow chrome. rect176 writes width/height,
  * left/top align, and margins so the second pass keeps the tip at the item. */
 rect176(tip,x,y,width,height,b);
 return 1;
}

/* Form input already receives current canvas coordinates from nativeTouch.
 * A new touch outside dismisses and continues through the original form.
 * Inside touches and their move/up events go only to the real tip subtree:
 * otherwise ScrollViewer's unclaimed down also arms the underlying list. */
__attribute__((used)) int reward_tip_input176(A176 form,A176 event,A176 b){
 if(!scenario176(form)||!event)return 0;
 A176 e=clean176(event);
 unsigned kind=*(unsigned*)(e+8);
 if(*(unsigned*)e!=1||kind>3)return 0;
 A176 tip=child176(form,"img_list_tips",b),close=child176(tip,"btn_reward_tip_close176",b);
 if(!tip||!close||!flag176(tip,0x154))return 0;
 float x=*(float*)(e+12),y=*(float*)(e+16);
 float tx=val176(tip,0xc0),ty=val176(tip,0xc4),tw=val176(tip,0xc8),th=val176(tip,0xcc);
 if(!size176(tw)||!size176(th)||!(x==x&&y==y))return 0;
 if(kind==0&&(x<tx||x>=tx+tw||y<ty||y>=ty+th)){
  *(A176*)(clean176(close)+0x1a0)=0;visible176(tip,0,b);
  return 0;
 }
 A176 scroll=child176(tip,"scr_reward_desc176",b);
 /* The stock viewer retains its last pointer id after release. A fresh
  * header/close press must not accidentally resume that older text drag. */
 if(kind==0&&scroll)*(int*)(clean176(scroll)+0x228)=-1;
 ((A176(*)(A176,A176))(b+0x2e58cc))(tip,event);
 return 1;
}

__attribute__((used)) void reward_tooltip176(A176 kernel,A176 button,A176 scene){
 if(!button||!scene)return;
 A176 cfg=ptr176(button,0x1a0);if(!cfg||!*(unsigned*)clean176(cfg))return;
 A176 b=ui_base50(),tip=ptr176(scene,0x278),form=ptr176(scene,0x60);
 A176 group=parent176(button,"group_item",b),desc=child176(tip,"lbl_list_desc",b);
 if(!tip||!form||!group||!ptr176(group,0x118)||!desc||!child176(tip,"lbl_list_name",b))return;
 if(!parent176(button,"tpl_item1",b)&&!parent176(button,"tpl_item2",b))return;
 reward_item157(kernel,button,scene);
 A176 close=prepare176(scene,tip,desc,b);if(!close)return;
 *(A176*)(clean176(close)+0x1a0)=button;
 /* A two-second fade is incompatible with reading/dragging long descriptions.
  * Close stays explicit; stock scene suspension/closure also hides the tip. */
 A176 animator=ptr176(scene,0x288);
 if(animator)((void(*)(A176,A176))(b+0x1ecddc))(animator,tip);
 visible176(tip,1,b);*(float*)(clean176(tip)+0x158)=1.f;
 A176 scroll=child176(tip,"scr_reward_desc176",b);
 float reset[2]={val176(scroll,0x238),val176(scroll,0x23c)};
 ((void(*)(A176,const float*,int))(b+0x2ee1e0))(scroll,reset,1);
 /* Actual Arrange populates current render rectangles before our fit hook.
  * Repeat once only to measure a newly wrapped label at its final width. */
 ((void(*)(A176))(b+0x2e7e00))(form);
 ((void(*)(A176))(b+0x2e7e00))(form);
}
