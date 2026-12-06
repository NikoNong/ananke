/* Display-only correction for absent pass rewards. Original reward binding
 * at 27a5e0..27a984 writes each group's actual quantity to lbl_num, including
 * zero for an absent premium reward. It still sets img_ok on unlocked saves.
 * Do not advertise that empty slot as a reward or expose its claim hit target.
 * No receipt, claim status, item, quantity, callback or userdata is changed. */
static int rr_show2935(A w,int yes,A b){
 if(!w||!!*(unsigned char*)(clean(w)+0x154)==!!yes)return 0;
 ((void(*)(A,int))(b+0x2e5740))(w,yes);return 1;
}
static int rr_quantity2935(A label){
 if(!ct_kind2932(label,"6CLabel"))return -1;
 const char *s=ct_string2932(clean(label)+0x180);
 if(!s||!*s)return -1;
 int seen=0,nonzero=0;
 for(unsigned i=0;s[i]&&i<32;i++){
  if(s[i]>='0'&&s[i]<='9'){seen=1;nonzero|=s[i]!='0';}
  else if(s[i]!=','&&s[i]!=' '&&s[i]!='.')return -1;
 }
 return seen?nonzero:-1;
}
/* Generic achievements bind the real record to btn_get+0x1a0. The stock
 * refresh writes numeric zero and leaves tpl_item unfilled for entries whose
 * table has no prizes. Render that absence explicitly; never alter the record,
 * claim callback, quantities or grant path. Encrypted fields use the existing
 * config representation and checksum, as in reward_slots157.c. */
static int rr_number2936(A p,unsigned *out){
 p=clean(p);unsigned *w=(void*)p,seed=w[4],v=w[seed&3]^(seed+0x24d4e5u),h=0;
 for(unsigned i=0;i<4;i++)h=h*131+((v>>(8*i))&255);
 if((h^(unsigned)p)!=w[5])return 0;*out=v;return 1;
}
static int rr_caption2936(A label,const char*text,A b){
 if(!ct_kind2932(label,"6CLabel")||ct_eq2932(ct_string2932(clean(label)+0x180),text))return 0;
 ((void(*)(A,const char*))(b+0x2eb5b8))(label,text);return 1;
}
static int rr_achievements2936(A form,A b){
 A rep=find165(b,form,"rpt_items");if(!rep)return 0;
 A first=clean(*(A*)(clean(rep)+0x1d0)),last=clean(*(A*)(clean(rep)+0x1d8));
 if(!first||last<first||(last-first)%sizeof(A)||(last-first)/sizeof(A)>4096)return 0;
 int changed=0,en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 for(A at=first;at<last;at+=sizeof(A)){
  A row=clean(*(A*)at),button=find165(b,row,"btn_get");if(!button)continue;
  A record=clean(*(A*)(clean(button)+0x1a0));if(!record)continue;
  A cfg=clean(*(A*)record);if(!cfg||*(unsigned*)cfg!=*(unsigned*)(record+8))continue;
  unsigned gold,medals,gear,princess;
  if(!rr_number2936(cfg+0x1c,&gold)||!rr_number2936(cfg+0x34,&medals)||
     !rr_number2936(cfg+0x68,&gear)||!rr_number2936(cfg+0x80,&princess))continue;
  A items=clean(*(A*)(cfg+0x50)),end=clean(*(A*)(cfg+0x58));
  if(end<items||(end-items)%48||(end-items)/48>256||(!items&&items!=end))continue;
  int item=0,valid=1;
  for(A p=items;p<end;p+=48){unsigned id,count;
   if(!rr_number2936(p,&id)||!rr_number2936(p+24,&count)){valid=0;break;}
   item|=id&&count;
  }
  if(!valid)continue;
  int empty=!gold&&!medals&&!item&&!gear&&!princess;
  changed|=rr_show2935(find165(b,row,"group_gold"),gold!=0,b);
  changed|=rr_show2935(find165(b,row,"group_medal"),medals!=0,b);
  changed|=rr_show2935(find165(b,row,"tpl_item"),item||gear||princess,b);
  A label=find165(b,row,"achievement_empty_reward2936");
  changed|=rr_caption2936(label,en?"No additional reward":"无额外奖励",b);
  changed|=rr_show2935(find165(b,row,"achievement_empty_surface2936"),empty,b);
  changed|=rr_caption2936(find165(b,row,"lbl_complete"),empty?(en?"Completed":"已完成"):(en?"Claimed":"已领取"),b);
 }
 return changed;
}
static char *rr_uint124(char*p,unsigned n){char tmp[10];unsigned k=0;do{tmp[k++]=(char)('0'+n%10u);n/=10u;}while(n&&k<10);while(k)*p++=tmp[--k];return p;}
/* Display-only point cap. The earned score remains untouched in Pass/HQ.
 * The separate live caption retains the original total when over the cap. */
static int rr_pass_points124(A form,A b){
 A shown=find165(b,form,"lbl_point"),actual=find165(b,form,"pass_actual_points124");
 if(!ct_kind2932(shown,"6CLabel")||!ct_kind2932(actual,"6CLabel"))return 0;
 const char *s=ct_string2932(clean(shown)+0x180);if(!s)return 0;
 unsigned earned=0,cap=0,n=0;
 while(s[n]>='0'&&s[n]<='9'&&n<10){if(earned>214748364u)return 0;earned=earned*10u+(unsigned)(s[n++]-'0');}
 if(!n||s[n++]!='/')return 0;unsigned start=n;
 while(s[n]>='0'&&s[n]<='9'&&n-start<10){if(cap>214748364u)return 0;cap=cap*10u+(unsigned)(s[n++]-'0');}
 if(n==start||s[n]||!cap)return 0;
 A stamp=*(A*)(clean(actual)+0x1a0);
 if(earned==cap&&stamp>cap)return 0;
 if(earned<=cap){*(A*)(clean(actual)+0x1a0)=0;return rr_show2935(actual,0,b);}
 char text[96];int en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
 char *p=rr_uint124(text,cap);*p++='/';p=rr_uint124(p,cap);*p=0;
 int changed=rr_caption2936(shown,text,b);
 p=text;const char *prefix=en?"Total: ":"累计：";while(*prefix)*p++=*prefix++;p=rr_uint124(p,earned);*p=0;
 changed|=rr_caption2936(actual,text,b);changed|=rr_show2935(actual,1,b);
 *(A*)(clean(actual)+0x1a0)=earned;return changed;
}
static int rr_size124(A w,float width,float height,A b){
 if(!w||(*(float*)(clean(w)+0x3c)==width&&*(float*)(clean(w)+0x40)==height))return 0;
 ((void(*)(A,float,float))(b+0x2e5ce8))(w,width,height);return 1;
}

/* The UI can be measured while repeater rows are still binding. A nonempty
 * prefix of zero captions is not evidence that the full premium track is
 * empty. Match every bound widget to the live Config::PassSettings vector.
 * Offsets are from the original 12.4 loader193888 / binder27a0dc..27a170. */
static int rr_pass_bindings124(A rep,A kernel,int *premium){
 if(!rep||!kernel||!premium)return 0;
 A cfg=clean(*(A*)(clean(kernel)+0x168));if(!cfg)return 0;
 A first=clean(*(A*)(cfg+0x2908)),last=clean(*(A*)(cfg+0x2910));
 A widgets=clean(*(A*)(clean(rep)+0x1d0)),end=clean(*(A*)(clean(rep)+0x1d8));
 if(!first||last<=first||(last-first)%sizeof(A)||(last-first)/sizeof(A)>4096||
    !widgets||end<widgets||end-widgets!=last-first)return 0;
 int actual=0;
 for(A offset=0;offset<last-first;offset+=sizeof(A)){
  A row=clean(*(A*)(widgets+offset)),entry=clean(*(A*)(first+offset));
  if(!row||!entry||clean(*(A*)(row+0x1a0))!=entry)return 0;
  int gold=*(int*)(entry+0x0c),medals=*(int*)(entry+0x14),gear=*(int*)(entry+0x1c);
  A items=clean(*(A*)(entry+0x38)),items_end=clean(*(A*)(entry+0x40));
  if(gold<0||medals<0||gear<0||items_end<items||(items_end-items)%24||
     (items_end-items)/24>256||(!items&&items!=items_end))return 0;
  actual|=gold||medals||gear||items_end>items;
 }
 *premium|=actual;return 1;
}

static int reward_readability2935(A form,A b){
 if(named165(form,"form_achievement"))return rr_achievements2936(form,b);
 if(!named165(form,"form_pass"))return 0;
 A rep=find165(b,form,"rpt_items");if(!rep)return 0;
 A first=*(A*)(clean(rep)+0x1d0),last=*(A*)(clean(rep)+0x1d8);
 if(!first||last<first||(last-first)%sizeof(A)||(last-first)/sizeof(A)>4096)return 0;
 A kernel=clean(((A(*)(void))(b+0x1dcb3c))());
 int changed=rr_pass_points124(form,b),premium=0;
 int complete=rr_pass_bindings124(rep,kernel,&premium);
 for(A at=first;at<last;at+=sizeof(A)){
  A row=*(A*)clean(at),g=find165(b,row,"group_reward2");
  int q=g?rr_quantity2935(find165(b,g,"lbl_num")):-1;
  if(q<0)complete=0;else premium|=q;
 }
 int single=complete&&!premium;
 for(A at=first;at<last;at+=sizeof(A)){
  A row=*(A*)clean(at);
  for(unsigned i=0;i<2;i++){
   A group=find165(b,row,i?"group_reward2":"group_reward1");if(!group)continue;
   int quantity=rr_quantity2935(find165(b,group,"lbl_num"));if(quantity<0)continue;
   A plate=*(A*)(clean(group)+0x118);
   if(i)changed|=rr_show2935(plate,!single,b);
   changed|=rr_show2935(group,quantity,b);
   changed|=rr_show2935(find165(b,plate,"empty_reward2935"),!quantity,b);
  }
 }
 if(complete){
  changed|=rr_size124(form,1146.f,single?500.f:678.f,b);
  A scroll=find165(b,form,"sclv_pass");if(scroll)changed|=rr_size124(scroll,*(float*)(clean(scroll)+0x3c),single?340.f:510.f,b);
  A all=find165(b,form,"group_pass"),back=find165(b,form,"rpt_backitems");
  if(all)changed|=rr_size124(all,*(float*)(clean(all)+0x3c),single?340.f:510.f,b);
  changed|=rr_size124(rep,*(float*)(clean(rep)+0x3c),single?340.f:510.f,b);
  if(back)changed|=rr_size124(back,*(float*)(clean(back)+0x3c),single?340.f:510.f,b);
  A flag=find165(b,form,"pass_free_flag124");
  if(flag){float y=single?170.f:320.f;if(*(float*)(clean(flag)+0x60)!=y){
   float m[4]={30.f,y,0,0};((void(*)(A,const float*))(b+0x2e4e64))(flag,m);changed=1;
  }}
 }
 return changed;
}
