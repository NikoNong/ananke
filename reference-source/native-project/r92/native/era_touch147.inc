/* Instance-only carousel input. CWidget::Input is vtable slot +0x50;
 * the copied GroupBox table lives in Atlas147's reserved RW state. */
typedef struct {U type,extra,kind;float x,y;U id;} EraTouchEvent147;
_Static_assert(sizeof(EraTouchEvent147)==24,"native pointer event prefix");
static A era_touch_stock147(A group,A event,A b){
 return ((A(*)(A,A))(b+0x2e58cc))(group,event);
}
static float era_abs147(float v){return v<0.f?-v:v;}
static int era_touch_box147(A group,float *r){
 A p=group&0x00fffffffffffffful;
 r[0]=*(float*)(p+0xc0);r[1]=*(float*)(p+0xc4);
 r[2]=*(float*)(p+0xc8);r[3]=*(float*)(p+0xcc);
 return r[0]==r[0]&&r[1]==r[1]&&r[2]>0.f&&r[2]<65536.f&&r[3]>0.f&&r[3]<65536.f;
}
static int era_touch_inside147(const float *r,float x,float y){
 return x>=r[0]&&x<r[0]+r[2]&&y>=r[1]&&y<r[1]+r[3];
}
static void era_touch_unpress147(Atlas147*s,A group,A b){
 /* Native CButton ignores kind=3. Its move-out path (kind=1) clears only
  * the matching pointer's press and never sends a click. No guessed writes
  * to the Button object layout and no synthetic release over another card. */
 EraTouchEvent147 out={1,0,1,-65536.f,-65536.f,s->touch_id};
 era_touch_stock147(group,(A)&out,b);
}
static void era_touch_reset147(Atlas147*s){s->touch_mode=0;s->touch_id=~0u;}
static A era_touch_input147(A group,A event){
 A b=ui_base50();Atlas147*s=st(b);
 if(!group||!event)return 0;
 if(group!=s->cards||!s->browser||!s->form||
    ptr(s->browser,0x60)!=s->form)return era_touch_stock147(group,event,b);
 A g=group&0x00fffffffffffffful,e=event&0x00fffffffffffffful;
 if(!*(unsigned char*)(g+0x154)){
  era_touch_reset147(s);return 0;
 }
 if(s->touch_popup&&*(unsigned char*)((s->touch_popup&0x00fffffffffffffful)+0x154)){
  if(s->touch_mode)era_touch_unpress147(s,group,b);
  era_touch_reset147(s);return 0;
 }
 if(word(e,0)!=1)return era_touch_stock147(group,event,b);
 U kind=word(e,8),id=word(e,20);
 float x=*(float*)(e+12),y=*(float*)(e+16),r[4];
 if(kind>3||!(x==x&&y==y)||!era_touch_box147(group,r)){
  if(s->touch_mode){era_touch_unpress147(s,group,b);era_touch_reset147(s);return 1;}
  return era_touch_stock147(group,event,b);
 }
 if(kind==0){
  if(!era_touch_inside147(r,x,y)){
   if(s->touch_mode)era_touch_unpress147(s,group,b);
   era_touch_reset147(s);return era_touch_stock147(group,event,b);
  }
  if(s->touch_mode){
   era_touch_unpress147(s,group,b);
   if(id!=s->touch_id){s->touch_mode=3;return 1;}
  }
  era_touch_reset147(s);
  s->touch_mode=1;s->touch_id=id;s->touch_x=x;s->touch_y=y;
  for(U i=0;i<4;i++)s->touch_box[i]=r[i];
  return era_touch_stock147(group,event,b);
 }
 if(!s->touch_mode)return era_touch_stock147(group,event,b);
 /* A second finger never becomes a card click while the first is pending. */
 if(id!=s->touch_id){era_touch_unpress147(s,group,b);s->touch_mode=3;return 1;}
 if(kind==3){era_touch_unpress147(s,group,b);era_touch_reset147(s);return 1;}
 for(U i=0;i<4;i++)if(era_abs147(r[i]-s->touch_box[i])>.05f){
  era_touch_unpress147(s,group,b);s->touch_mode=3;break;
 }
 float dx=x-s->touch_x,dy=y-s->touch_y,ax=era_abs147(dx),ay=era_abs147(dy);
 float threshold=s->touch_box[2]*.024f;
 if(threshold<12.f)threshold=12.f;if(threshold>48.f)threshold=48.f;
 if(s->touch_mode==1){
  if(ay>=threshold&&ay>=ax){era_touch_unpress147(s,group,b);s->touch_mode=3;}
  else if(ax>=threshold&&ax>ay*1.35f){era_touch_unpress147(s,group,b);s->touch_mode=2;}
 }
 if(kind==2){
  U mode=s->touch_mode;era_touch_reset147(s);
  if(mode==2){kb2912_era_swipe(s->browser,dx<0.f?1:-1,b);return 1;}
  if(mode==3)return 1;
  return era_touch_stock147(group,event,b); /* unchanged native tap */
 }
 return s->touch_mode==1?era_touch_stock147(group,event,b):1;
}
static void era_touch_open147(A scene,A b){
 Atlas147*s=st(b);A form=ptr(scene,0x60),group=child(form,"kb2912_era_carousel",b);
 if(s->cards&&s->form==form&&child(form,"kb2912_era_carousel",b)==s->cards&&s->touch_mode)
  era_touch_unpress147(s,s->cards,b);
 era_touch_reset147(s);s->cards=0;s->touch_popup=0;
 if(!group)return;
 A *old=(A*)ptr(group,0);
 if((A)old==b+0x8d15f8){
  /* GroupBox has slots 0..26 (last is Arrange), preceded by two RTTI words. */
  for(U i=0;i<29;i++)s->cards_vt[i]=old[(int)i-2];
  s->cards_vt[2+10]=(A)era_touch_input147;
  *(A**)(group&0x00fffffffffffffful)=s->cards_vt+2;
 }else if(old!=s->cards_vt+2)return;
 s->cards=group;s->touch_popup=child(form,"kb2912_quick_popup",b);
}
static void era_touch_close147(A scene,A b){
 Atlas147*s=st(b);if(s->browser!=scene)return;
 A form=ptr(scene,0x60);
 if(form==s->form&&s->cards&&child(form,"kb2912_era_carousel",b)==s->cards){
  if(s->touch_mode)era_touch_unpress147(s,s->cards,b);
  A g=s->cards&0x00fffffffffffffful;
  if(*(A**)g==s->cards_vt+2)*(A*)g=b+0x8d15f8;
 }
 era_touch_reset147(s);s->cards=0;s->touch_popup=0;
}
