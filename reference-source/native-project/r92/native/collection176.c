/* Collection-specific presentation. Claim eligibility, payout, storage and
 * all original handlers are retained. Native calls keep allocation tags. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "ui50.h"
typedef unsigned long A;
static A clean(A p){return p&0x00fffffffffffffful;}
static int same(const char*a,const char*b){if(!a)return 0;while(*a&&*a==*b){a++;b++;}return *a==*b;}
static const char *str(A p){p=clean(p);return *(unsigned char*)p&1?(const char*)clean(*(A*)(p+16)):(const char*)(p+1);}
static A find(A b,A p,const char*id){return p?((A(*)(A,const char*))(b+0x2e51c4))(p,id):0;}
static int shown(A p){return p&&*(unsigned char*)(clean(p)+0x154);}
static void show(A b,A p,int visible){if(p&&shown(p)!=!!visible)((void(*)(A,int))(b+0x2e5740))(p,visible);}
static void text(A b,A p,const char*s){if(p)((void(*)(A,const char*))(b+0x2eb5b4))(p,s);}
static void rect(A b,A p,float x,float y,float w,float h){
 if(!p)return;
 A q=clean(p);
 const float m[4]={x,y,0,0};
 if(*(float*)(q+0x5c)!=x||*(float*)(q+0x60)!=y||*(float*)(q+0x64)!=0.f||*(float*)(q+0x68)!=0.f)
  ((void(*)(A,const float*))(b+0x2e4e64))(p,m);
 if(*(float*)(q+0x3c)!=w||*(float*)(q+0x40)!=h)
  ((void(*)(A,float,float))(b+0x2e5ce8))(p,w,h);
}
static void id(char*out,const char*prefix,unsigned card,int item){
 while(*prefix)*out++=*prefix++;
 if(card>=100)*out++='0'+card/100;
 *out++='0'+card/10%10;*out++='0'+card%10;
 if(item>=0){*out++='_';*out++='0'+item/10;*out++='0'+item%10;}
 *out=0;
}
static int slot(A p){
 const char*t=str(clean(p)+0xd0),*prefix="mcol_card_";
 while(*prefix)if(*t++!=*prefix++)return -1;
 unsigned n=0,digits=0;
 while(*t>='0'&&*t<='9'&&digits++<3)n=n*10+(*t++-'0');
 return !*t&&digits>=2&&n<256?(int)n:-1;
}
static int hex(char c){return (c>='0'&&c<='9')||(c>='A'&&c<='F')||(c>='a'&&c<='f');}
/* Authored names and captions may carry light rich-text colors intended for
 * the old dark frames. Preserve their words while using the new ink color. */
static void ink(A b,A label){
 if(!label)return;
 const char*s=str(clean(label)+0x180);char out[1024];unsigned n=0,open=0,changed=0;
 for(unsigned i=0;s[i]&&n+1<sizeof(out);){
  if(s[i]=='['&&s[i+1]=='#'){
   unsigned j=0;while(j<6&&hex(s[i+2+j]))j++;
   if(j==6&&s[i+8]=='#'){i+=9;open++;changed=1;continue;}
  }
  if(s[i]==']'&&open){open--;i++;changed=1;continue;}
  out[n++]=s[i++];
 }
 out[n]=0;if(changed)text(b,label,out);
}

/* 0x36afc8 formats a KEY; it does not translate it. The original caller used
 * that KEY as snprintf's format and CLabel translated it only afterwards.
 * Resolve the real localized template first; the existing count/snprint call
 * immediately after this hook remains unchanged. */
__attribute__((used)) const char *collection_progress_format176(const char *key){
 A b=ui_base50(),kernel=((A(*)(void))(b+0x1dcb3c))();
 const char*fmt=kernel?((const char*(*)(A,const char*))(b+0x1de71c))(kernel,key):0;
 unsigned count=0,valid=1;
 if(fmt&&*fmt&&!same(fmt,key)){
  for(unsigned i=0;fmt[i]&&i<200;i++)if(fmt[i]=='%'){
   if(fmt[i+1]=='%'){i++;continue;}
   if(fmt[i+1]=='d'){count++;i++;}else{valid=0;break;}
  }
  if(valid&&count==1)return fmt;
 }
 return "需要 %d 名将领";
}

static const char layers[3][24]={"tmp_body","museum_asset_test_bg","tmp_title"};
static void layers176(A root,A panel,A b,int entering){
 A state=find(b,panel,"collection176_hidden_state");if(!state)return;
 const char*s=str(clean(state)+0x180);
 if(entering){
  if(*s)return;
  char flags[4]={0};
  for(unsigned i=0;i<3;i++){A p=find(b,root,layers[i]);flags[i]=p?(shown(p)?'1':'0'):'-';show(b,p,0);}
  text(b,state,flags);
 }else if(s[0]&&s[1]&&s[2]){
  char flags[3]={s[0],s[1],s[2]};
  for(unsigned i=0;i<3;i++)if(flags[i]!='-')show(b,find(b,root,layers[i]),flags[i]=='1');
  text(b,state,"");
 }
}

static void receipt176(A popup,A b){
 A items=find(b,popup,"collection176_receipt_items");if(!items)return;
 A generals=find(b,popup,"mcol_popup_general_section");
 A groups[4];unsigned people=0,rewards=0;char key[80];
 for(unsigned j=0;j<4;j++){
  id(key,"mcol_popup_general_",j,-1);groups[j]=find(b,generals,key);
  if(shown(generals)&&shown(groups[j]))people++;
 }
 for(unsigned j=0;j<18;j++){id(key,"mcol_reward_",256,j);rewards+=shown(find(b,items,key))?1:0;}
 float width=people?740.f:1088.f;unsigned cols=people?6:9;
 rect(b,items,people?22.f:46.f,92.f,width,486.f);
 rect(b,find(b,items,"collection176_receipt_items_title"),2,2,width-4.f,38);
 unsigned rows=(rewards+cols-1)/cols,position=0;
 float top=52.f+(434.f-(float)rows*104.f-(rows?(float)(rows-1)*24.f:0.f))*.5f;
 for(unsigned j=0;j<18;j++){
  id(key,"mcol_reward_",256,j);A group=find(b,items,key);if(!shown(group))continue;
  unsigned row=position/cols,col=position%cols,n=rewards-row*cols;if(n>cols)n=cols;
  float left=(width-(float)n*110.f-(float)(n-1)*8.f)*.5f;
  rect(b,group,left+(float)col*118.f,top+(float)row*128.f,110,104);position++;
 }
 if(people){
  cols=people==1?1:2;rows=(people+cols-1)/cols;position=0;
  top=52.f+(434.f-(float)rows*204.f-(float)(rows-1)*10.f)*.5f;
  for(unsigned j=0;j<4;j++)if(shown(groups[j])){
   unsigned row=position/cols,col=position%cols,n=people-row*cols;if(n>cols)n=cols;
   float left=(344.f-(float)n*152.f-(float)(n-1)*12.f)*.5f;
   rect(b,groups[j],left+(float)col*164.f,top+(float)row*214.f,152,204);position++;
   id(key,"mcol_popup_general_name_",j,-1);ink(b,find(b,groups[j],key));
  }
 }
}

/* TmpForm's auto width/height are NaN. Its ordinary fixed-body comparison
 * therefore cannot contribute these collection sheets to the GUI fit. Only
 * the visible collection/receipt participates; unrelated museum pages and
 * every other form retain their current density and layout rules. */
void collection_bounds176(A form,A b,float *width,float *height){
 if(!form||!same(str(clean(form)+0xd0),"form_museum"))return;
 static const char keys[2][24]={"museum_collection_panel","mcol_reward_popup"};
 for(unsigned i=0;i<2;i++){
  A p=find(b,form,keys[i]);if(!shown(p))continue;
  if(i==1)receipt176(p,b);
  float w=*(float*)(clean(p)+0x3c),h=*(float*)(clean(p)+0x40);
  if(w>0.f&&w<32768.f&&(!(*width>0.f)||w>*width))*width=w;
  if(h>0.f&&h<32768.f&&(!(*height>0.f)||h>*height))*height=h;
 }
}

void collection_after176(A root){
 A b=ui_base50(),panel=find(b,root,"museum_collection_panel");
 if(!panel||!find(b,panel,"collection176_hidden_state"))return;
 if(shown(panel))layers176(root,panel,b,1);
 A content=find(b,panel,"museum_collection_content");if(!content)return;
 /* Native sibling chains are in reverse insertion order. Index direct
  * children once, avoiding 256 recursive scans through 27,000 descendants. */
 volatile A cards[256];for(unsigned i=0;i<256;i++)cards[i]=0;
 A child=*(A*)(clean(content)+0x120);unsigned visits=0;
 while(child&&visits++<512){int index=slot(child);if(index>=0)cards[index]=child;
  A next=*(A*)(clean(child)+0x138);if(next==child)break;child=next;}
 float y=0;unsigned visible=0;char key[80];
 for(unsigned i=0;i<256;i++){
  A card=cards[i];if(!shown(card))continue;
  unsigned need=0,rewards=0;
  for(unsigned j=0;j<8;j++){id(key,"mcol_req_",i,j);need+=shown(find(b,card,key))?1:0;}
  for(unsigned j=0;j<18;j++){id(key,"mcol_reward_",i,j);rewards+=shown(find(b,card,key))?1:0;}
  float cell=need?(1052.f-(float)(need-1)*12.f)/(float)need:126.f;if(cell>188.f)cell=188.f;
  float start=(1100.f-(float)need*cell-(need?(float)(need-1)*12.f:0.f))*.5f;
  unsigned position=0;
  for(unsigned j=0;j<8;j++){
   id(key,"mcol_req_",i,j);A group=find(b,card,key);if(!shown(group))continue;
   rect(b,group,start+(cell+12.f)*(float)position++,166.f,cell,196.f);
   id(key,"mcol_req_name_",i,j);A name=find(b,group,key);rect(b,name,0,128.f,cell,68.f);ink(b,name);
   /* Portrait and its original frame share the exact authored aspect ratio. */
   A p=*(A*)(clean(group)+0x120);unsigned visits=0;
   while(p&&visits++<12){A next=*(A*)(clean(p)+0x138),vt=clean(*(A*)clean(p));
    if(vt==b+0x8d1e28){const char*t=str(clean(p)+0xd0);
     if(t[0]=='m'&&t[9]=='l')rect(b,p,(cell-42.f)*.5f,40,42,42);
     else rect(b,p,(cell-112.f)*.5f,0,112,122);
    }p=next;
   }
  }
  position=0;
  for(unsigned j=0;j<18;j++){
   id(key,"mcol_reward_",i,j);A group=find(b,card,key);if(!shown(group))continue;
   unsigned col=position%9,row=position/9,inrow=rewards-row*9;if(inrow>9)inrow=9;
   float left=(1100.f-(float)inrow*108.f-(float)(inrow-1)*8.f)*.5f;
   rect(b,group,left+(float)col*116.f,412.f+(float)row*96.f,108,88);position++;
  }
  id(key,"collection176_require_",i,-1);ink(b,find(b,card,key));
  id(key,"collection176_reward_",i,-1);ink(b,find(b,card,key));
  float height=516.f+(rewards>9?96.f:0.f);
  rect(b,card,0,y,1100,height);y+=height+16.f;visible++;
 }
 ((void(*)(A,float,float))(b+0x2e5ce8))(content,1100.f,visible?y-16.f:1.f);
}

__attribute__((used)) void collection_close176(A event,A message,A scene){
 A b=ui_base50(),root=scene?*(A*)(clean(scene)+0x60):0;
 if(!root)root=*(A*)(b+0x1160020);
 A panel=find(b,root,"museum_collection_panel");
 if(panel){layers176(root,panel,b,0);show(b,find(b,root,"mcol_reward_popup"),0);show(b,panel,0);}
 /* Same original scene callback and arguments, after restoring its layers. */
 ((void(*)(A,A,A))(b+0x25e378))(event,message,scene);
}
__attribute__((used)) void collection_close_bind176(A owner,unsigned action,const char*key,A original){
 (void)original;A b=ui_base50();
 ((void(*)(A,unsigned,const char*,A))(b+0x1e5ba0))(owner,action,key,(A)&collection_close176);
}
