/* Fit the real scenario briefing, objective guide and settlement controls inside
 * the safe portion of the measured native form. Navigation and reward ownership
 * stay with the existing scene callbacks. */
typedef struct {float x,y,w,h;} CampaignBox2926;
static float cp_min2926(float a,float c){return a<c?a:c;}
static float cp_max2926(float a,float c){return a>c?a:c;}
static float cp_value2926(Addr p,unsigned off){return *(float*)(clean166(p)+off);}
static Addr cp_find2926(Addr p,const char*k,Addr b){
 return p?((Addr(*)(Addr,const char*))(b+0x2e51c4))(p,k):0;
}
static int cp_visible2926(Addr p){return p&&*(unsigned char*)(clean166(p)+0x154);}
static int cp_near2926(float a,float v){return a-v>-.02f&&a-v<.02f;}
static int cp_rect2926(Addr p,float x,float y,float w,float h,Addr b){
 if(!p||w<=0.f||h<=0.f)return 0;
 Addr q=clean166(p);
 if(cp_near2926(cp_value2926(q,0x3c),w)&&cp_near2926(cp_value2926(q,0x40),h)&&
    cp_near2926(cp_value2926(q,0x5c),x)&&cp_near2926(cp_value2926(q,0x60),y)&&
    cp_value2926(q,0x64)==0.f&&cp_value2926(q,0x68)==0.f&&
    *(unsigned*)(q+0x54)==0u&&*(unsigned*)(q+0x58)==2u)return 0;
 float m[4]={x,y,0.f,0.f};
 ((void(*)(Addr,float,float))(b+0x2e5ce8))(p,w,h);
 ((void(*)(Addr,int))(b+0x2e5c1c))(p,0);((void(*)(Addr,int))(b+0x2e5c68))(p,2);
 ((void(*)(Addr,const float*))(b+0x2e4e64))(p,m);return 1;
}
static int cp_put2926(Addr owner,const char*id,float x,float y,float w,float h,Addr b){
 return cp_rect2926(cp_find2926(owner,id,b),x,y,w,h,b);
}
static int cp_safe2926(Addr parent,Addr k,CampaignBox2926*out){
 if(!parent||!k)return 0;
 float dw=cp_value2926(parent,0xb8),dh=cp_value2926(parent,0xbc);
 float x=cp_value2926(parent,0xc0),y=cp_value2926(parent,0xc4);
 float rw=cp_value2926(parent,0xc8),rh=cp_value2926(parent,0xcc),d=cp_value2926(k,0x9c);
 if(!(rw>0&&rh>0&&dw>0&&dh>0&&d>0))return 0;
 float vw=*(int*)(k+0x58),vh=*(int*)(k+0x5c);
 float l=cp_max2926(0.f,cp_value2926(k,0x70)*d-x)*dw/rw;
 float t=cp_max2926(0.f,cp_value2926(k,0x74)*d-y)*dh/rh;
 float r=cp_max2926(0.f,x+rw-vw+cp_value2926(k,0x78)*d)*dw/rw;
 float bt=cp_max2926(0.f,y+rh-vh+cp_value2926(k,0x7c)*d)*dh/rh;
 out->x=l;out->y=t;out->w=dw-l-r;out->h=dh-t-bt;
 return out->w>=285.f&&out->h>=194.f;
}
static float cp_text_height2926(Addr label,float available){
 if(!label||available<40.f)return 32.f;
 const char*s=string92(clean166(label)+0x180);
 unsigned lines=1;float line=0;
 if(s)for(unsigned n=0;s[n];n++){
  unsigned char c=s[n];if(c=='\n'){lines++;line=0;continue;}
  if((c&0xc0)==0x80)continue;
  float advance=c<128?12.f:25.f;line+=advance;
  if(line>available-8.f){lines++;line=advance;}
 }
 return lines*30.f+12.f;
}
static int cp_guide2926(Addr pane,Addr k,Addr b){
 CampaignBox2926 s;if(!cp_safe2926(pane,k,&s))return 0;
 float w=cp_min2926(s.w-12.f,1190.f),h=cp_min2926(s.h-10.f,640.f);
 float pad=cp_min2926(26.f,cp_max2926(12.f,w*.028f));
 float head=cp_min2926(58.f,cp_max2926(39.f,h*.115f));
 float status=cp_min2926(53.f,cp_max2926(35.f,h*.1f)),foot=cp_min2926(56.f,cp_max2926(42.f,h*.11f));
 float chip=cp_min2926(194.f,w*.25f),gutter=12.f,inner=w-2.f*pad,closeW=cp_min2926(62.f,head+4.f);
 float top=pad*.6f,scrollY=top+head+status,footerY=h-pad*.6f-foot,scrollH=footerY-8.f-scrollY;
 if(scrollH<62.f)return 0;
 Addr shell=cp_find2926(pane,"mission2922_body",b);
 int changed=cp_rect2926(shell,s.x+(s.w-w)*.5f,s.y+(s.h-h)*.5f,w,h,b);
 changed|=cp_put2926(shell,"mission2922_title",pad,top,inner-chip-2*gutter-closeW,head,b);
 changed|=cp_put2926(shell,"mission2926_round",w-pad-closeW-gutter-chip,top,chip,head,b);
 changed|=cp_put2926(shell,"mission2926_close",w-pad-closeW,top,closeW,head,b);
 changed|=cp_put2926(shell,"mission2922_summary",pad,top+head,inner,status,b);
 changed|=cp_put2926(shell,"mission2922_scroll",pad,scrollY,inner,scrollH,b);
 Addr primary=cp_find2926(shell,"mission2922_text",b),detail=cp_find2926(shell,"mission2926_detail",b);
 Addr optional=cp_find2926(shell,"mission2926_optional",b),optTitle=cp_find2926(shell,"mission2926_opt_title",b);
 int hasOptional=cp_visible2926(optional);
 int two=hasOptional&&s.w/s.h<=1.72f&&inner>=530.f;
 float full=inner-2*gutter,column=two?(inner-3.f*gutter)*.5f:full;
 float ha=cp_text_height2926(primary,column),hb=cp_text_height2926(detail,full);
 float extra=hasOptional?cp_text_height2926(optional,column):0.f,optHead=32.f;
 float oy=two?2.f:ha+6.f,ox=two?2*gutter+column:gutter;
 float groupH=hasOptional?cp_max2926(ha+2.f,oy+optHead+extra):ha+2.f;
 changed|=cp_put2926(shell,"mission2922_content",0,0,inner,cp_max2926(scrollH,groupH+hb+16.f),b);
 changed|=cp_rect2926(primary,gutter,2.f,column,ha,b);
 if(hasOptional){
  changed|=cp_rect2926(optTitle,ox,oy,column,optHead,b);
  changed|=cp_rect2926(optional,ox,oy+optHead,column,extra,b);
 }
 changed|=cp_rect2926(detail,gutter,groupH+8.f,full,hb,b);
 static const char controls[][22]={"mission2922_orders","mission2922_finish","mission2922_close"};
 Addr fields[3];unsigned count=0;
 for(unsigned i=0;i<3;i++){Addr p=cp_find2926(shell,controls[i],b);if(cp_visible2926(p))fields[count++]=p;}
 if(count){float bw=(inner-gutter*(count-1))/count;
  for(unsigned j=0;j<count;j++)changed|=cp_rect2926(fields[j],pad+j*(bw+gutter),footerY,bw,foot,b);
 }
 return changed;
}
static int cp_brief2926(Addr form,Addr k,Addr b){
 Addr parent=cp_find2926(form,"gbox_stageInfo",b),card=cp_find2926(parent,"campaign_brief_card2926",b);
 CampaignBox2926 s;if(!card||!cp_safe2926(parent,k,&s))return 0;
 float w=cp_min2926(830.f,s.w-20.f),h=cp_min2926(s.h-14.f,354.f),pad=14.f,foot=46.f,top=42.f;
 float bh=h-pad*2-foot,scrollH=bh-top-10.f;
 if(scrollH<44)return 0;
 int changed=cp_rect2926(card,s.x+(s.w-w)*.5f,s.y+s.h-h-7.f,w,h,b);
 changed|=cp_put2926(card,"gbox_description",0,0,w,bh,b);
 changed|=cp_put2926(card,"campaign_brief_scroll2926",pad,top,w-pad*2,scrollH,b);
 Addr label=cp_find2926(card,"lbl_desc",b);
 float lw=w-2*pad-12.f,lh=cp_max2926(scrollH,cp_text_height2926(label,lw));
 changed|=cp_put2926(card,"campaign_brief_text2926",0,0,w-2*pad,lh,b);
 changed|=cp_rect2926(label,4,0,lw,lh,b);
 Addr startLabel=cp_find2926(parent,"campaign_start2926",b);
 if(startLabel){
  unsigned lang=*(unsigned char*)(b+JL_PLATE_LANG110);
  const char*current=string92(clean166(startLabel)+0x180);
  const char*title=lang==1?"开始战斗":lang==2?"Start battle":0;
  if(!title&&(!current||!*current||same166(current,"confirm")))title="Start";
  if(title&&!same166(current,title))((void(*)(Addr,const char*))(b+0x2eb5b4))(startLabel,title);
 }
 float bw=cp_min2926(240.f,w*.42f);
 changed|=cp_put2926(parent,"btn_start",s.x+(s.w+w)*.5f-bw-pad,s.y+s.h-7.f-foot-pad*.45f,bw,foot,b);
 return changed;
}
static int cp_results2926(Addr form,Addr k,Addr b){
 Addr content=cp_find2926(form,"group_content",b);
 if(!content)return 0;
 CampaignBox2926 s;if(!cp_safe2926(form,k,&s))return 0;
 float w=cp_min2926(s.w-16.f,1250.f),h=cp_min2926(s.h-12.f,600.f);
 float pad=cp_min2926(24.f,cp_max2926(12.f,w*.025f)),gap=12.f,iw=w-2.f*pad;
 float head=cp_min2926(140.f,cp_max2926(59.f,h*.21f));
 float reserve=cp_min2926(78.f,cp_max2926(45.f,h*.13f));
 float ry=head+gap,bodyH=h-ry-pad;
 int changed=cp_rect2926(content,s.x+(s.w-w)*.5f,s.y+(s.h-h)*.5f,w,h,b);
 changed|=cp_put2926(content,"anim_gameover",pad,0,iw*.67f,head,b);
 float exitSize=cp_min2926(58.f,head-gap),roundW=cp_min2926(iw*.24f,242.f);
 changed|=cp_put2926(content,"group_round",w-pad-exitSize-gap-roundW,gap,roundW,cp_min2926(head-gap,56.f),b);
 /* The full-screen stock callback remains the only dismissal target. The visible
  * corner marker inherits its show/hide state after the result animation. */
 Addr closeButton=cp_find2926(form,"btn_close",b);
 changed|=cp_put2926(closeButton,"campaign_result_exit2926",s.x+(s.w+w)*.5f-pad-exitSize,s.y+(s.h-h)*.5f+gap,exitSize,exitSize,b);
 Addr group=cp_find2926(content,"group_rewards",b),challenge=cp_find2926(content,"group_challenge",b);
 Addr conquest=cp_find2926(content,"group_conquest",b);
 int finishedConquest=cp_visible2926(conquest);
 int conditions=cp_visible2926(challenge)&&!finishedConquest;
 int two=conditions&&s.w/s.h<=1.72f&&iw>=520.f;
 float leftW=two?(iw-gap)*.56f:iw,gw=two?iw-gap-leftW:iw;
 float gy=two?ry:((conditions||finishedConquest)?ry+bodyH*.63f:ry);
 float gh=two?bodyH:h-pad-gy;
 changed|=cp_rect2926(group,two?pad+leftW+gap:pad,gy,gw,gh,b);
 /* When the bonus option is hidden the actual awards use its entire column. */
 int bonus=cp_visible2926(cp_find2926(group,"gb_adreward",b));
 float awardH=cp_min2926(66.f,bonus?gh*.49f:gh),cell=cp_min2926(190.f,(gw-8.f)/3.f);
 Addr row=cp_find2926(group,"repeater_rewards",b);
 if(row){
  if(!cp_near2926(cp_value2926(row,0x1b8),cell)){*(float*)(clean166(row)+0x1b8)=cell;changed=1;}
  changed|=cp_rect2926(row,(gw-cell*3.f)*.5f,two?8.f:0.f,cell*3.f,awardH,b);
  Addr first=clean166(*(Addr*)(clean166(row)+0x1d0)),end=clean166(*(Addr*)(clean166(row)+0x1d8));
  if(first&&end>=first&&end-first<=32*8&&(end-first)%8==0)
   for(Addr p=first;p<end;p+=8){Addr container=clean166(*(Addr*)p);if(!container)continue;
    Addr icon=cp_find2926(container,"img_icon",b),plate=icon?*(Addr*)(clean166(icon)+0x118):0;
    if(plate){float pw=cp_min2926(170.f,cell-8.f);
     changed|=cp_rect2926(plate,(cell-pw)*.5f,0,pw,cp_min2926(44.f,awardH),b);}
   }
 }
 if(bonus){float bh=cp_min2926(reserve,gh-awardH);
  Addr ad=cp_find2926(group,"gb_adreward",b);
  if(bh>24){changed|=cp_rect2926(ad,0,gh-bh,gw,bh,b);
   float bw=cp_min2926(170.f,gw*.45f);changed|=cp_put2926(ad,"btn_ok",gw-bw,0,bw,bh,b);
   changed|=cp_put2926(ad,"img_adreward_tips",0,0,gw-bw-8.f,bh,b);
   changed|=cp_put2926(ad,"lbl_adreward",5,1,gw-bw-18.f,bh-2.f,b);}
 }
 if(finishedConquest){
  float ch=gy-ry-gap;
  changed|=cp_rect2926(conquest,pad,ry,iw,ch,b);
  float banner=cp_min2926(64.f,ch*.38f),score=cp_min2926(130.f,iw*.21f);
  changed|=cp_put2926(conquest,"group_nation",0,0,cp_min2926(210.f,iw*.46f),banner,b);
  changed|=cp_put2926(conquest,"group_total_score",iw-score,0,score,banner,b);
  Addr scores=cp_find2926(conquest,"rpt_score",b);
  if(scores){float cw=iw/5;
   if(!cp_near2926(cp_value2926(scores,0x1b8),cw)){
    *(float*)(clean166(scores)+0x1b8)=cw;changed=1;
   }
   changed|=cp_rect2926(scores,0,banner,iw,ch-banner,b);
  }
 }
 if(conditions){
  float ch=two?bodyH:gy-ry-gap;
  changed|=cp_rect2926(challenge,pad,ry,leftW,ch,b);
  Addr score=cp_find2926(challenge,"group_total_score",b);
  float sh=cp_visible2926(score)?cp_min2926(52.f,ch*.18f):0.f;
  float hh=cp_min2926(35.f,cp_max2926(13.f,(ch-12.f-sh)*.17f));
  float rh=cp_min2926(46.f,cp_max2926(12.f,(ch-12.f-sh-2.f*hh)/3.f));
  static const char heads[][29]={"campaign_result_primary2926","campaign_result_optional2926"};
  for(unsigned i=0;i<2;i++){
   Addr t=cp_find2926(challenge,heads[i],b);
   if(t&&(!cp_near2926(cp_value2926(t,0x3c),leftW-16.f)||!cp_near2926(cp_value2926(t,0x40),hh))){
    ((void(*)(Addr,float,float))(b+0x2e5ce8))(t,leftW-16.f,hh);changed=1;
   }
  }
  /* VGroup owns row order. Fit the existing checkmarks and star icons
   * alongside each row label, which still receives the stock live condition. */
  for(unsigned i=0;i<3;i++){
   char id[]="bg_cond0";id[7]+=(char)i;
   Addr item=cp_find2926(challenge,id,b);if(!item)continue;
   if(!cp_near2926(cp_value2926(item,0x3c),leftW)||!cp_near2926(cp_value2926(item,0x40),rh)){
    ((void(*)(Addr,float,float))(b+0x2e5ce8))(item,leftW,rh);changed=1;
   }
   float mark=cp_min2926(36.f,rh);
   changed|=cp_put2926(item,"lbl_cond",8,0,leftW-2*mark-20,rh,b);
   changed|=cp_put2926(item,"img_check1",leftW-2*mark-6,(rh-mark)*.5f,mark,mark,b);
   changed|=cp_put2926(item,"img_check2",leftW-mark-4,(rh-mark)*.5f,mark,mark,b);
  }
  if(sh)changed|=cp_rect2926(score,0,0,cp_min2926(leftW,170.f),sh,b);
 }
 return changed;
}
static int cp_forms2926(Addr form,Addr b){
 const char*kind=string92(clean166(form)+0xd0);int mode=
  same166(kind,"form_battle")?1:same166(kind,"form_scenarioStage")?2:same166(kind,"form_victory")?3:0;
 if(!mode)return 0;
 Addr pane=mode==1?cp_find2926(form,"campaign_mission2922",b):0;
 if(mode==1&&!cp_visible2926(pane))return 0;
 Addr k=((Addr(*)(void))(b+0x1dcb3c))();if(!k)return 0;
 return mode==1?cp_guide2926(pane,k,b):mode==2?cp_brief2926(form,k,b):cp_results2926(form,k,b);
}
