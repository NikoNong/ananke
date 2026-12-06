#include "receipts92.h"
#include "rep_bundle2934.h"
#include "diplomacy_view124.h"
extern void rep_select_country124(A,A,A);
extern int rep_list_country124(A,unsigned,unsigned,A);
#define DIP_AD_STATS (DIP_AD_ROWS+2u)
/* Same active-country collection as the released dip_ws relation repeater
 * (0x2062bf8); rows retain the stock country click callback at 0x20637ec. */
static void dip_table_key2932(char out[40],unsigned i){unsigned n=hud_append(out,"dip_ad_country_");hud_digits(out+n,i);}
/* Retained exported callback for queued legacy commands; page arrows are gone. */
static void dip_table_page2932(A kernel,A widget,A scene){(void)kernel;(void)widget;(void)scene;}
static A dip_table_create2932(A root,A page,A b){
 A table=find(b,page,"dip_ad_table");if(table)return table;
 A scene=hud_ptr(b+0x4b32390,0);
 if(!scene||hud_ptr(scene,0x60)!=clean(root))return 0;
 static const char xml[]="<GroupBox id=\"dip_ad_table\" width=\"600\" height=\"310\" clipped=\"false\"><Image id=\"dip_table_paper\" touch=\"false\" texture=\"ui/ad124/paper.png\" drawmode=\"tile\" margin=\"18\" /><Image id=\"dip_table_frame_tl\" touch=\"false\" texture=\"ui/ad124/frame_tl.png\" drawmode=\"stretch\" /><Image id=\"dip_table_frame_tr\" touch=\"false\" texture=\"ui/ad124/frame_tr.png\" drawmode=\"stretch\" /><Image id=\"dip_table_frame_bl\" touch=\"false\" texture=\"ui/ad124/frame_bl.png\" drawmode=\"stretch\" /><Image id=\"dip_table_frame_br\" touch=\"false\" texture=\"ui/ad124/frame_br.png\" drawmode=\"stretch\" /><Image id=\"dip_table_frame_top\" touch=\"false\" texture=\"ui/ad124/frame_top.png\" drawmode=\"stretch\" /><Image id=\"dip_table_frame_bottom\" touch=\"false\" texture=\"ui/ad124/frame_bottom.png\" drawmode=\"stretch\" /><Image id=\"dip_table_frame_left\" touch=\"false\" texture=\"ui/ad124/frame_left.png\" drawmode=\"stretch\" /><Image id=\"dip_table_frame_right\" touch=\"false\" texture=\"ui/ad124/frame_right.png\" drawmode=\"stretch\" /><GroupBox id=\"dip_ad_heading_art\" touch=\"false\"><Image texture=\"ui/ad124/title_left.png\" drawmode=\"stretch\" touch=\"false\" width=\"40\" halign=\"left\" /><Image texture=\"ui/ad124/title_middle.png\" drawmode=\"stretch\" touch=\"false\" margin=\"40,0,40,0\" /><Image texture=\"ui/ad124/title_right.png\" drawmode=\"stretch\" touch=\"false\" width=\"40\" halign=\"right\" /></GroupBox><Label id=\"dip_ad_heading\" font=\"font_diplomacy124_small\" color=\"#F5E8CA\" htextalign=\"center\" vtextalign=\"center\" touch=\"false\" visible=\"true\" /><Label id=\"dip_ad_columns\" font=\"font_diplomacy124_small\" color=\"#392C23\" htextalign=\"center\" vtextalign=\"center\" touch=\"false\" visible=\"false\" /><Label id=\"dip_ad_page_caption\" font=\"font_diplomacy124_small\" color=\"#392C23\" htextalign=\"center\" vtextalign=\"center\" touch=\"false\" visible=\"true\" /><Label id=\"dip_ad_page\" width=\"1\" height=\"1\" visible=\"false\" touch=\"false\" /><Label id=\"dip_ad_stamp\" width=\"1\" height=\"1\" visible=\"false\" touch=\"false\" /><ScrollViewer id=\"dip_ad_scroll124\" scrollmode=\"vertical\" scrollbars=\"false\" clipped=\"true\" touch=\"true\"><GroupBox id=\"dip_ad_content124\" width=\"600\" height=\"1\" clipped=\"false\" /></ScrollViewer><Image id=\"dip_ad_track124\" texture=\"blank.png\" color=\"#554630\" drawmode=\"stretch\" touch=\"false\" /><Image id=\"dip_ad_thumb124\" texture=\"blank.png\" color=\"#C6A65E\" drawmode=\"stretch\" touch=\"false\" /><Image id=\"dip_ad_balance_back124\" texture=\"blank.png\" color=\"#372D25\" drawmode=\"stretch\" touch=\"false\" /><Image id=\"dip_ad_balance_ours124\" texture=\"blank.png\" color=\"#4A7B48\" drawmode=\"stretch\" touch=\"false\" /><Image id=\"dip_ad_balance_peer124\" texture=\"blank.png\" color=\"#A63E35\" drawmode=\"stretch\" touch=\"false\" /><Label id=\"dip_ad_balance_caption124\" font=\"font_diplomacy124_small\" color=\"#F5E8CA\" htextalign=\"center\" vtextalign=\"center\" touch=\"false\" /></GroupBox>";
 table=create_menu_widget(page,b,xml,sizeof(xml),"GroupBox");if(!table)return 0;
 A page_state=find(b,table,"dip_ad_page"),stamp=find(b,table,"dip_ad_stamp");if(!page_state||!stamp)return 0;
 *du(page_state)=*du(stamp)=0;
 A content=find(b,table,"dip_ad_content124");if(!content)return 0;
 void(*bind)(A,unsigned,const char*,void(*)(A,A,A))=(void*)(b+0x1e5ba0);

 for(unsigned c=0;c<6;c++){
  char xml[320];unsigned n=hud_append(xml,"<Label id='dip_ad_header_");
  n+=hud_digits(xml+n,c);n+=hud_append(xml+n,"' height='27' font='font_diplomacy124_small' color='#392C23' adaptive='true' htextalign='center' vtextalign='center' touch='false'/>");
  create_menu_widget(table,b,xml,n+1,"Label");
 }

 for(unsigned i=0;i<DIP_AD_ROWS;i++){
  char row[4096],id[40];dip_table_key2932(id,i);unsigned n=hud_append(row,"<Button id='");
  n+=hud_append(row+n,id);n+=hud_append(row+n,"' width='600' height='34' normaltexture='' darkpressed='true'><Image id='dip_ad_selected124' texture='blank.png' color='#CBB78266' drawmode='stretch' touch='false'/><Image id='dip_ad_crest124' texture='ui/diplomacy124/shield_frame124.png' drawmode='stretch' touch='false'/><Image id='dip_ad_flag' drawmode='stretch' width='26' height='26' halign='left' valign='center' touch='false'/>");
  const char keys[][24]={"name","units","cities","treaty","trade","attitude"};
  for(unsigned c=0;c<6;c++){
   n+=hud_append(row+n,"<Label id='dip_ad_");n+=hud_append(row+n,keys[c]);
   n+=hud_append(row+n,"' height='34' font='font_diplomacy124_small' color='#392C23' adaptive='true' breakwords='true' htextalign='center' vtextalign='center' touch='false'/>");
  }
  n+=hud_append(row+n,"<Image id='dip_ad_strength_back124' texture='blank.png' color='#9A8B72' drawmode='stretch' touch='false'/><Image id='dip_ad_strength_fill124' texture='blank.png' color='#517449' drawmode='stretch' touch='false'/><Image id='dip_ad_treaty_icon124' drawmode='stretch' touch='false'/><Image id='dip_ad_trade_icon124' texture='ui/diplomacy124/relation_trade.png' drawmode='stretch' touch='false'/><Image id='dip_ad_opinion_icon124' drawmode='stretch' touch='false'/></Button>");
  A item=create_menu_widget(content,b,row,n+1,"Button");if(item)*du(item)=0;
  bind(scene,0,id,rep_select_country124);
 }
 return table;
}
static unsigned dip_human2932(A state){
 unsigned n=hud_num(state,24),id=0;if(!n||n>256)return 0;
 for(unsigned i=0;i<n;i++){
  A row=state+0x24+28*i;
  if(hud_num(row,20)&&hud_num(row,24)==1){unsigned c=hud_num(row,0);if(id&&id!=c)return 0;id=c;}
 }
 return id;
}
static int dip_stats2932(A world,A b,const unsigned ids[DIP_AD_STATS],unsigned cities[DIP_AD_STATS],unsigned units[DIP_AD_STATS],unsigned ranks[DIP_AD_STATS],unsigned long power[DIP_AD_STATS]){
 for(unsigned i=0;i<DIP_AD_STATS;i++)cities[i]=units[i]=ranks[i]=0,power[i]=0;
 unsigned long strength[1024]={0};
 A map=hud_ptr(world,0x288);if(!map||!hud_ptr(map,0x1e0))return 0;
 unsigned count=hud_num(map,0x150);if(!count||count>49152)return 0;
 for(unsigned i=0;i<count;i++){
  A area=clean(((A(*)(A,unsigned))(b+0x1b9948))(map,i));if(!area||hud_ptr(area,0x1d0)!=map)continue;
  A owner=hud_ptr(area,0x120),cfg=hud_ptr(owner,8),building=hud_ptr(area,0xe8),bcfg=hud_ptr(building,8);
  if(cfg&&bcfg&&hud_num(bcfg,4)==9&&*(unsigned char*)(area+0x14)){
   unsigned cid=hud_num(cfg,0);for(unsigned r=0;r<DIP_AD_STATS;r++)if(ids[r]==cid)cities[r]++;
  }
  A army=hud_ptr(area,0x128),armyowner=hud_ptr(army,0x28),armydef=hud_ptr(armyowner,8);
  if(armydef&&hud_ptr(army,0xd0)==area&&hud_ptr(army,8)&&(int)hud_num(army,0x44)>0){
   unsigned cid=hud_num(armydef,0),hp=hud_num(army,0x44);if(cid<1024)strength[cid]+=(unsigned long)hp;for(unsigned r=0;r<DIP_AD_STATS;r++)if(ids[r]==cid)units[r]++;
  }
 }
 for(unsigned r=0;r<DIP_AD_STATS;r++)if(ids[r]&&ids[r]<1024){power[r]=strength[ids[r]];ranks[r]=1;A state=b+0x39ffa50;for(unsigned j=0,n=(hud_num(state,24)>256?256:hud_num(state,24));j<n;j++){A row=state+0x24+28*j;unsigned id=hud_num(row,0);if(hud_num(row,20)&&id<1024&&strength[id]>strength[ids[r]])ranks[r]++;}}
 return 1;
}
static unsigned dip_contract2932(unsigned human,unsigned cid,unsigned kind,A b){
 const Receipts92 *bank=(const Receipts92*)(b+JL_RECEIPTS92);
 ReceiptKey92 key={127305u,human<cid?human:cid,human<cid?cid:human,10+kind};
 const Receipt92 *r=receipts_lookup92(&bank->live,key);return r&&r->lo;
}
static void dip_signed2934(char *out,int value){
 unsigned at=0;if(value<0){out[at++]='-';value=-value;}else if(value>0)out[at++]='+';
 hud_digits(out+at,(unsigned)value);
}
static void dip_treaty2934(char *out,unsigned grade,int partner,int en){
 const char *military=grade==0?(en?"War":"交战"):grade==1?(en?"Peace":"和平"):grade==2?(en?"Passage":"通行"):grade==3?(en?"Ally":"同盟"):"—";
 unsigned n=hud_append(out,military);
 if(grade>=1&&grade<=3&&partner)hud_append(out+n,en?"+Partner":"·伙伴");
}
/* Native repaint still fills the embedded card labels. Refresh these cheap
 * values on every layout pass, outside the expensive country-table cache. */
static int dip_metrics2934(A page,A state,A b,unsigned human,unsigned peer){
 int en=den(b),changed=0;char buf[128];
 for(unsigned side=0;side<2;side++){
  int score=rep_display_score2934(state,side?peer:human,b);
  hud_text(b,find(b,page,side?"dip_ws_right_credit_text":"dip_ws_left_credit_text"),en?"Reputation":"信誉");
  if(score>=0)hud_digits(buf,(unsigned)score);else hud_append(buf,"—");
  hud_text(b,find(b,page,side?"dip_ws_right_credit_value":"dip_ws_left_credit_value"),buf);
 }
 int attitude=rep_display_attitude2934(state,peer,b);int available=attitude!=-1000;
 unsigned n=hud_append(buf,en?"Attitude: ":"态度：");
 if(available)dip_signed2934(buf+n,attitude);else hud_append(buf+n,"—");
 hud_text(b,find(b,page,"dip_ws_summary"),buf);
 hud_text(b,find(b,page,"dip_ws_friendship_title"),en?"Attitude":"态度");
 A axis=find(b,page,"dip_ws_friendship_axis"),pointer=find(b,page,"dip_ws_friendship_pointer");
 changed|=visible(b,pointer,available);
 if(available&&axis){
  /* Keep the shipped -200..200 scale; show the full un-clamped total above. */
  int plotted=attitude<-200?-200:attitude>200?200:attitude;
  float width=number(axis,0x3c);if(width<4.f||width>320.f)width=320.f;
  changed|=rect(b,pointer,(float)(plotted+200)*(width-4.f)/400.f,0.f,4.f,28.f);
 }
 return changed;
}
static int dip_table2932(A root,A page,A b,float x,float y,float width,float height){
 A state=b+0x39ffa50,world=hud_ptr(b+0x37c3ad0,0);
 if(!world||hud_num(state,0)!=0x31445045u||hud_num(state,8)!=1||hud_num(state,12)!=hud_num(world,0x1f8))return 0;
 unsigned human=dip_human2932(state);if(!human||!(height>150.f&&width>160.f))return 0;
 A table=dip_table_create2932(root,page,b);if(!table)return 0;
 A page_state=find(b,table,"dip_ad_page"),stamp=find(b,table,"dip_ad_stamp"),viewer=find(b,table,"dip_ad_scroll124"),content=find(b,table,"dip_ad_content124");if(!page_state||!stamp||!viewer||!content)return 0;
 unsigned all[256],count=0,n=hud_num(state,24);if(n>256)return 0;
 for(unsigned i=0;i<n;i++){A row=state+0x24+28*i;unsigned cid=hud_num(row,0);if(rep_list_country124(state,human,cid,b))all[count++]=cid;}
 int changed=rect(b,table,x,y,width,height);float sk=height/430.f;
 changed|=put(b,table,"dip_table_paper",18*sk,18*sk,width-36*sk,height-36*sk);
 const char corner[4][3]={"tl","tr","bl","br"};for(unsigned i=0;i<4;i++){char key[48];unsigned p=hud_append(key,"dip_table_frame_");hud_append(key+p,corner[i]);changed|=put(b,table,key,i%2?width-32*sk:0,i>=2?height-32*sk:0,32*sk,32*sk);}
 changed|=put(b,table,"dip_table_frame_top",32*sk,0,width-64*sk,24*sk);changed|=put(b,table,"dip_table_frame_bottom",32*sk,height-24*sk,width-64*sk,24*sk);changed|=put(b,table,"dip_table_frame_left",0,32*sk,24*sk,height-64*sk);changed|=put(b,table,"dip_table_frame_right",width-24*sk,32*sk,24*sk,height-64*sk);
 changed|=put(b,table,"dip_ad_heading_art",(width-298*sk)*.5f,-15*sk,298*sk,40*sk);
 changed|=put(b,table,"dip_ad_heading",(width-298*sk)*.5f,-15*sk,298*sk,40*sk);
 changed|=visible(b,find(b,table,"dip_ad_columns"),0);
 float body_y=70*sk,body_h=height-112*sk,rh=body_h/7.f,inner=width-44*sk;
 if(!(body_h>0.f&&rh>0.f&&inner>0.f))return changed;
 changed|=rect(b,viewer,12*sk,body_y,inner,body_h);
 changed|=rect(b,content,0,0,inner,(float)count*rh);
 float offset=dip_scroll_offset124(-number(viewer,0x23c),(float)count*rh,body_h);
 float current=-number(viewer,0x23c),old_rh=*(float*)(clean(page_state)+0x1a0);
 if(old_rh>0.f&&old_rh!=rh)offset=dip_scroll_offset124(current*rh/old_rh,(float)count*rh,body_h);
 *(float*)(clean(page_state)+0x1a0)=rh;
 if(current!=offset){float delta[2]={0.f,offset-current};((void(*)(A,const float*,int))(b+0x2ee1e0))(viewer,delta,1);*du(stamp)=0;changed=1;}
 unsigned first=dip_scroll_first124(offset,rh,count);
 float thumb=dip_scroll_thumb124((float)count*rh,body_h),limit=dip_scroll_limit124((float)count*rh,body_h);
 changed|=put(b,table,"dip_ad_track124",width-26*sk,body_y,8*sk,body_h);
 changed|=put(b,table,"dip_ad_thumb124",width-28*sk,body_y+(limit>0.f?offset*(body_h-thumb)/limit:0.f),12*sk,thumb);
 changed|=visible(b,find(b,table,"dip_ad_track124"),limit>0.f);changed|=visible(b,find(b,table,"dip_ad_thumb124"),limit>0.f);
 changed|=put(b,table,"dip_ad_page_caption",20*sk,height-37*sk,width-40*sk,26*sk);
 const float sizes[6]={.35f,.18f,.08f,.17f,.10f,.12f};
 const char keys[6][24]={"dip_ad_name","dip_ad_units","dip_ad_cities","dip_ad_treaty","dip_ad_trade","dip_ad_attitude"};
 float header_x=12*sk;
 for(unsigned c=0;c<6;c++){char key[40];unsigned p=hud_append(key,"dip_ad_header_");hud_digits(key+p,c);changed|=put(b,table,key,header_x,39*sk,inner*sizes[c],27*sk);header_x+=inner*sizes[c];}
 unsigned ids[DIP_AD_STATS]={0},cities[DIP_AD_STATS],units[DIP_AD_STATS],ranks[DIP_AD_STATS];unsigned long power[DIP_AD_STATS];
 ids[DIP_AD_ROWS]=human;ids[DIP_AD_ROWS+1]=hud_num(b,0x4b324a8);
 for(unsigned i=0;i<DIP_AD_ROWS;i++){
  char key[40];dip_table_key2932(key,i);A item=find(b,content,key);unsigned index=first+i;if(!item)continue;
  changed|=visible(b,item,index<count);if(index>=count){*du(item)=0;continue;}ids[i]=all[index];
  changed|=rect(b,item,0,(float)index*rh,inner,rh-2*sk);
  changed|=put(b,item,"dip_ad_selected124",0,0,inner,rh-2*sk);changed|=visible(b,find(b,item,"dip_ad_selected124"),ids[i]==ids[DIP_AD_ROWS+1]);
  float px=0;for(unsigned c=0;c<6;c++){float cw=inner*sizes[c];float inset=c==0?30*sk:c>=3?18*sk:0.f;changed|=put(b,item,keys[c],px+inset,0,cw-inset,rh-(c==1?12:2)*sk);px+=cw;}
  float sx=inner*sizes[0]+4*sk,sw=inner*sizes[1]-8*sk;
  changed|=put(b,item,"dip_ad_strength_back124",sx,rh-10*sk,sw,5*sk);
  changed|=put(b,item,"dip_ad_treaty_icon124",inner*(sizes[0]+sizes[1]+sizes[2]),(rh-18*sk)*.5f,18*sk,18*sk);
  changed|=put(b,item,"dip_ad_trade_icon124",inner*(sizes[0]+sizes[1]+sizes[2]+sizes[3]),(rh-18*sk)*.5f,18*sk,18*sk);
  changed|=put(b,item,"dip_ad_opinion_icon124",inner*(1.f-sizes[5]),(rh-18*sk)*.5f,18*sk,18*sk);
 }
 long ts[2]={0,0};int timed=((int(*)(int,long*))(b+0x159520))(1,ts)==0&&ts[0]>=0;A tick=timed?(A)ts[0]/2ul:1ul;
 const Receipts92*receipts=(const Receipts92*)(b+JL_RECEIPTS92);
 A token=(tick<<8)^(A)first^((A)hud_num(state,32)<<40)^world^((A)receipts->live.revision<<16)^((A)count<<56)^((A)ids[DIP_AD_ROWS+1]<<24);
 if(*du(stamp)==token&&token)return changed;
 int stats_ready=dip_stats2932(world,b,ids,cities,units,ranks,power),en=den(b);char buf[128];
 unsigned side_cities[2]={cities[DIP_AD_ROWS],cities[DIP_AD_ROWS+1]},side_units[2]={units[DIP_AD_ROWS],units[DIP_AD_ROWS+1]},side_ranks[2]={ranks[DIP_AD_ROWS],ranks[DIP_AD_ROWS+1]};
 dip_cards_metrics124(page,state,b,human,ids[DIP_AD_ROWS+1],side_cities,side_units,side_ranks,stats_ready);
 unsigned pos=hud_append(buf,en?"Countries: ":"共 ");pos+=hud_digits(buf+pos,count);if(!en)hud_append(buf+pos," 个势力 · 上下滑动查看");hud_text(b,find(b,table,"dip_ad_page_caption"),buf);
 hud_text(b,find(b,table,"dip_ad_heading"),en?"Known countries":"已知势力");
 const char heads_zh[6][20]={"势力","兵力 / 排名","城市","条约","贸易","态度"};const char heads_en[6][20]={"Country","Strength / rank","Cities","Treaty","Trade","Opinion"};
 for(unsigned c=0;c<6;c++){char key[40];unsigned p=hud_append(key,"dip_ad_header_");hud_digits(key+p,c);hud_text(b,find(b,table,key),en?heads_en[c]:heads_zh[c]);}
 float balance=dip_strength_fraction124(power[DIP_AD_ROWS],power[DIP_AD_ROWS+1]),barw=width-48*sk;int has_power=stats_ready&&(power[DIP_AD_ROWS]||power[DIP_AD_ROWS+1]);
 changed|=put(b,table,"dip_ad_balance_back124",22*sk,-86*sk,barw+4*sk,24*sk);
 changed|=put(b,table,"dip_ad_balance_ours124",24*sk,-84*sk,barw*balance,20*sk);
 changed|=put(b,table,"dip_ad_balance_peer124",24*sk+barw*balance,-84*sk,barw*(1.f-balance),20*sk);
 changed|=visible(b,find(b,table,"dip_ad_balance_ours124"),has_power);changed|=visible(b,find(b,table,"dip_ad_balance_peer124"),has_power);
 changed|=put(b,table,"dip_ad_balance_caption124",12*sk,-120*sk,width-24*sk,30*sk);
 hud_text(b,find(b,table,"dip_ad_balance_caption124"),en?"Current army strength":"当前兵力对比");
 A kernel=hud_ptr(world,8);
 for(unsigned i=0;i<DIP_AD_ROWS;i++)if(ids[i]){
  char key[40];dip_table_key2932(key,i);A item=find(b,content,key);unsigned cid=ids[i];if(!item)continue;
  if(*du(item)!=cid){*du(item)=cid;pos=hud_append(buf,"flag_");pos+=hud_digits(buf+pos,cid);hud_append(buf+pos,".png");A flag=find(b,item,"dip_ad_flag");if(flag)((void(*)(A,const char*))(b+0x2ea954))(flag,buf);}
  changed|=put(b,item,"dip_ad_crest124",2*sk,(rh-30*sk)*.5f,28*sk,30*sk);changed|=dip_art2932(b,find(b,item,"dip_ad_flag"),8*sk,(rh-30*sk)*.5f+8*sk,16*sk,16*sk);
  pos=hud_append(buf,"country_");hud_digits(buf+pos,cid);const char *country=((const char*(*)(A,const char*))(b+0x1de71c))(kernel,buf);hud_text(b,find(b,item,"dip_ad_name"),country?country:buf);
  if(stats_ready)hud_digits(buf,ranks[i]);else hud_append(buf,"—");hud_text(b,find(b,item,"dip_ad_units"),buf);
  if(stats_ready)hud_digits(buf,cities[i]);else hud_append(buf,"—");hud_text(b,find(b,item,"dip_ad_cities"),buf);
  float strength=dip_strength_fraction124(power[i],power[DIP_AD_ROWS]);int row_power=stats_ready&&(power[i]||power[DIP_AD_ROWS]);
  changed|=put(b,item,"dip_ad_strength_fill124",inner*sizes[0]+4*sk,rh-10*sk,(inner*sizes[1]-8*sk)*strength,5*sk);
  changed|=visible(b,find(b,item,"dip_ad_strength_back124"),row_power);changed|=visible(b,find(b,item,"dip_ad_strength_fill124"),row_power);
  A pair=clean(((A(*)(A,unsigned,unsigned))(b+0x2030a5c))(state,human,cid));unsigned grade=pair?hud_num(pair,20):99;
  dip_treaty2934(buf,grade,dip_contract2932(human,cid,2,b),en);hud_text(b,find(b,item,"dip_ad_treaty"),buf);
  A treaty=find(b,item,"dip_ad_treaty_icon124");const char* art=grade==0?"ui/diplomacy124/relation_enemy.png":grade==3?"ui/diplomacy124/relation_friend.png":"ui/diplomacy124/relation_partner.png";
  if(treaty&&grade<=3)((void(*)(A,const char*))(b+0x2ea57c))(treaty,art);changed|=visible(b,treaty,grade<=3);
  unsigned trade=dip_contract2932(human,cid,1,b);hud_text(b,find(b,item,"dip_ad_trade"),trade?(en?"Yes":"有"):"—");changed|=visible(b,find(b,item,"dip_ad_trade_icon124"),trade);
  int opinion=rep_display_attitude2934(state,cid,b);if(opinion!=-1000)dip_signed2934(buf,opinion);else hud_append(buf,"—");hud_text(b,find(b,item,"dip_ad_attitude"),buf);
  A opinion_icon=find(b,item,"dip_ad_opinion_icon124");int band=dip_opinion_band124(opinion);
  if(opinion_icon&&opinion!=-1000)((void(*)(A,const char*))(b+0x2ea57c))(opinion_icon,band<0?"ui/diplomacy124/opinion_hostile124.png":band>0?"ui/diplomacy124/opinion_friendly124.png":"ui/diplomacy124/opinion_neutral124.png");changed|=visible(b,opinion_icon,opinion!=-1000);
 }
 *du(stamp)=token?token:1;return changed;
}
void rep_list_page124(A kernel,A widget,A scene){dip_table_page2932(kernel,widget,scene);}
