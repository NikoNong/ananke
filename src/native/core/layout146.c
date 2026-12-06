/* R146: replace the obsolete live detail reflow, not merely its initial XML. */
typedef unsigned long A;
extern const char *string92(A);
extern void detail_layout_stock146(A,A);
extern void fit_book_positions146(A,A,A);
static A find(A b,A p,const char *id){return p?((A(*)(A,const char*))(b+0x2e51c4))(p,id):0;}
static A direct(A parent,const char *id){
 if(!parent)return 0;
 A p=*(A*)(parent+0x120)&0x00fffffffffffffful;
 for(unsigned count=0;p&&count<512;count++){
  const char*s=string92(p+0xd0),*t=id;
  if(s){while(*s&&*s==*t){s++;t++;}if(*s==*t)return p;}
  A next=*(A*)(p+0x138)&0x00fffffffffffffful;if(next==p)break;p=next;
 }
 return 0;
}
static void rect(A b,A w,float x,float y,float width,float height){
 if(!w)return;
 const float m[4]={x,y,0,0};
 ((void(*)(A,const float*))(b+0x2e4e64))(w,m);
 ((void(*)(A,float,float))(b+0x2e5ce8))(w,width,height);
}
void detail_layout146(A scene,A pane,A b){
 if(!scene||!pane)return;
 if(find(b,pane,"ad124_general_page")){
  /* The final AD page owns its explicit XML rectangles. Do not reapply the
   * former book/arch geometry when the selected general changes. */
  A image=find(b,pane,"img_general");
  if(image)((void(*)(A))(b+0x5428114))(image);
  return;
 }

 if(!find(b,pane,"dossier_border145")){
  detail_layout_stock146(scene,pane);
  if(find(b,pane,"battle_portrait_bottom")){
   /* AD detail keeps equipment and portrait separate; a full portrait fits
    * above the existing name plate instead of being covered by it. The
    * stock bind still owns the selected general, skins and all 8 skills. */
   rect(b,find(b,pane,"tpl_general_photo"),438,0,560,634);
   rect(b,find(b,pane,"ew6_portrait_fit"),30,18,500,522);
   A image=find(b,pane,"img_general");
   if(image)((void(*)(A))(b+0x5428114))(image);
  }
  return;
 }
 A form=*(A*)(scene+0x60);
 rect(b,find(b,pane,"tpl_general_photo"),112,70,456,480);
 rect(b,find(b,pane,"detail_arch"),0,0,456,480);
 rect(b,find(b,pane,"ew6_portrait_fit"),12,12,432,390);
 A plate=find(b,pane,"img_bg_name");
 /* The revised plate owns both exterior badges. Keep its 330-wide frame
  * centered under the 456-wide portrait during live general switches too.
  * Older detail templates still use their original full-width plate. */
 if(direct(plate,"img_rank")&&direct(plate,"img_nobility"))
  rect(b,plate,63,410,330,64);
 else rect(b,plate,0,410,456,64);
 A props=find(b,pane,"group_base_prop");
 /* Portrait templates contain hidden miniature badges with the same IDs.
  * Position the actual detail controls, not the first recursive name hit. */
 rect(b,direct(props,"img_rank"),122,480,56,64);
 rect(b,direct(props,"img_nobility"),502,480,56,64);
 rect(b,find(b,pane,"ew33_exp_row"),112,674,456,28);
 rect(b,find(b,pane,"detail_exp_label"),0,0,65,28);
 rect(b,find(b,pane,"detail_exp_bar"),73,4,383,20);
 rect(b,find(b,form,"btn_pin_general"),120,28,48,42);
 fit_book_positions146(find(b,pane,"group_skill"),scene,b);
 /* The image fitter also runs for static art and the native animated skins.
  * It reads the corrected parent dimensions; no hard-coded square portrait. */
 A image=find(b,pane,"img_general");
 if(image)((void(*)(A))(b+0x5428114))(image);
}
/* Visible bounds in the 25 shipped 78x100 PNGs, alpha >= 70. The backing
 * canvases match but low ranks carry substantially larger transparent insets. */
static const unsigned char rank_ink[][4]={
 {24,31,53,69},
 {14,17,64,82},
 {10,12,68,88},
 {10,12,68,88},
 {6,7,72,93},
 {6,7,72,93},
 {6,7,72,93},
 {24,31,53,69},
 {6,7,72,93},
 {6,3,72,97}
};
static const unsigned char title_ink[][4]={
 {12,17,66,82},
 {24,31,54,69},
 {12,17,66,82},
 {8,12,70,87},
 {8,12,70,87},
 {8,12,70,87},
 {5,7,73,93},
 {24,31,54,69},
 {5,7,73,93},
 {5,7,73,93},
 {5,7,73,93},
 {5,7,73,93},
 {24,31,54,69},
 {4,1,74,98},
 {4,1,74,98}
};
void detail_badge_size146(A image,A b,unsigned level,float width,float height){
 A badge=image?*(A*)(image+0x118):0;
 A plate=badge?*(A*)(badge+0x118):0;
 if(plate && direct(plate,"lbl_name") && direct(plate,"cl_officer_epithet")){
  int rank=direct(plate,"img_rank")==badge && direct(badge,"detail_rank_hd")==image;
  int title=direct(plate,"img_nobility")==badge && direct(badge,"detail_nobility_hd")==image;
  if(rank || title){
   if(find(b,plate,"ad124_nameplate")){
    rect(b,image,8,0,39,50);return;
   }

   const unsigned char *ink=0;
   if(rank && level>=1 && level<=sizeof(rank_ink)/sizeof(*rank_ink))ink=rank_ink[level-1];
   if(title && level>=1 && level<=sizeof(title_ink)/sizeof(*title_ink))ink=title_ink[level-1];
   float slot_w=*(float*)(badge+0x3c),slot_h=*(float*)(badge+0x40);
   if(!(slot_w>0.f && slot_h>0.f)){slot_w=56.f;slot_h=64.f;}
   float x=slot_w*.5f,y=slot_h*.5f;
   if(ink){
    float sx=slot_w*.59f/(float)(ink[2]-ink[0]),sy=slot_h*.61f/(float)(ink[3]-ink[1]);
    float scale=sx<sy?sx:sy;width=78.f*scale;height=100.f*scale;
    x-=(ink[2]+ink[0])*.5f*scale;y-=(ink[3]+ink[1])*.5f*scale;
   }else{width=slot_w*40.f/56.f;height=slot_h*52.f/64.f;x-=width*.5f;y-=height*.5f;}
   rect(b,image,x,y,width,height);return;
  }
 }
 ((void(*)(A,float,float))(b+0x2e5ce8))(image,width,height);
}
void card_fit146(A image,int width,A b){
 if(!image||width<=0)return;
 A tex=*(A*)(image+0x1b8);if(!tex)return;
 unsigned tw=*(unsigned*)(tex+0x18),th=*(unsigned*)(tex+0x1c);
 if(!tw||!th)return;
 float w=(float)width,h=w*(float)th/(float)tw;
 A parent=*(A*)(image+0x118);
 /* The selected redraw is a waist-up painting. A square roster viewport
  * shows its bust at native aspect; fitting the full body made the head tiny.
  * The existing clipped parent crops the lower armour, never the head. */
 const char *name=string92(tex+0x28),*key="image/generalphoto/ew7dyn_1521.png";
 unsigned match=1;
 if(!name)match=0;else for(unsigned i=0;;i++){if(name[i]!=key[i]){match=0;break;}if(!key[i])break;}
 if(match&&parent){float pw=*(float*)(parent+0x3c),ph=*(float*)(parent+0x40);
  if(pw>=140.f&&pw<=260.f&&pw==ph){w=pw;h=w*(float)th/(float)tw;((void(*)(A,float,float))(b+0x2e5ce8))(image,w,h);return;}
 }
 /* Only the revised 200-square roster frame changes the stock width fit. */
 if(parent&&*(float*)(parent+0x3c)==200.f&&*(float*)(parent+0x40)==200.f){
  w=200.f;h=w*(float)th/(float)tw;
  if(h>200.f){w*=200.f/h;h=200.f;}
 }
 ((void(*)(A,float,float))(b+0x2e5ce8))(image,w,h);
}
