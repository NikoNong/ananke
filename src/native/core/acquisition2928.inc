#pragma clang section text=".text2928" rodata=".rodata2928"
/* Read-only acquisition encyclopedia. Shares the real wardrobe, never awards,
 * equips, recruits, changes ownership or writes a save while browsing. */
#define ACQ_MAX_ROWS 20000u
#define ACQ_MAX_BYTES (16u*1024u*1024u)
typedef struct {WU magic,version,bytes,rows,rowoff,stride,reloff,rels,groupoff,groups,stroff,strbytes,reserved[4];} AcqHeader;
typedef struct {WU kind,id,name[2],icon,summary[2],weapon[2],detail[2],mask,initial[2],rel,count,sources,subtype,iconkind,iw,ih,group[2],reserved;} AcqRow;
typedef struct {WU kind,id,label[2];} AcqRel;
typedef struct {WU kind,lang,word;} AcqGroup;
_Static_assert(sizeof(AcqHeader)==64&&sizeof(AcqRow)==96&&sizeof(AcqRel)==16&&sizeof(AcqGroup)==12,"ACQ8 disk ABI");
enum { Q_PAPER,Q_TITLE,Q_CLOSE,Q_STATUS,Q_SOURCE,Q_TYPE,Q_INITIAL,Q_EMPTY,Q_PREV,Q_NEXT,Q_PAGES,Q_MAT,Q_ICON,Q_NAME,Q_WEAPON,Q_SCROLL,Q_DETAIL,Q_HINT,Q_RELPREV,Q_RELNEXT,Q_BACK,Q_GROUPS,Q_GPAPER,Q_GTITLE,Q_GPREV,Q_GNEXT,Q_GALL,Q_GCLOSE,Q_GPAGES,Q_TOTAL };
static const char acq_keys[][12]={"paper","title","close","status","source","type","initial","empty","prev","next","pages","mat","icon","name","weapon","scroll","detail","hint","relprev","relnext","back","groups","gpaper","gtitle","gprev","gnext","gall","gclose","gpages"};
typedef struct {
 A form,panel,entry,part[Q_TOTAL],tabs[3],skinTabs[3],row[8],rowName[8],related[2],groupButton[12];
 WU open,kind,lang,dirty,status,source,type,initial,page,slots,selected,visible[8],matches;
 WU relatedPage,groupsOpen,groupPage,groupVisible[12],groupCount,pressed,finger,backKind,backId,resetScroll,fit;
 float px,py,lastY,x,y,w,h,headerW;
} AcqScreen;
typedef struct {WU magic,loaded,failed,pad;AcqHeader*book;AcqScreen screen[2];} AcqState;
_Static_assert(JL_ACQUISITION2928>=0xbcd4000ul,"acquisition must not overlap the wardrobe/engine window");
_Static_assert(WARD_ACTIVE_DRIVER+sizeof(A)<=JL_ACQUISITION2928,"wardrobe/acquisition overlap");
_Static_assert(sizeof(AcqState)<=0x4000&&JL_ACQUISITION2928+sizeof(AcqState)<=JL_END72,"acquisition state reservation");
static AcqState *acq_state(A b){
 AcqState*s=(void*)(b+JL_ACQUISITION2928);
 if(s->magic!=0x2928ac18u){unsigned char*p=(void*)s;for(WU i=0;i<sizeof(*s);i++)p[i]=0;s->magic=0x2928ac18u;}
 return s;
}
static int acq_span(WU at,WU count,WU stride,WU bytes){return at<=bytes&&count<=(bytes-at)/stride;}
static int acq_word_ok(AcqHeader*h,WU off){
 if(off>=h->strbytes)return 0;const char*p=(const char*)h+h->stroff;
 for(WU i=off;i<h->strbytes&&i-off<=262144u;i++)if(!p[i])return 1;return 0;
}
static const char *acq_word(AcqHeader*h,WU off){return (const char*)h+h->stroff+off;}
static AcqRow *acq_rows(AcqHeader*h){return (void*)((A)h+h->rowoff);}
static AcqRel *acq_rels(AcqHeader*h){return (void*)((A)h+h->reloff);}
static AcqGroup *acq_groups(AcqHeader*h){return (void*)((A)h+h->groupoff);}
static AcqHeader *acq_load(A b){
 AcqState*s=acq_state(b);if(s->loaded)return s->book;s->loaded=1;
 WU bytes=0;AcqHeader*h=(void*)((A(*)(const char*,WU*))(b+0x17a3dfc))("crownless/acquisition/catalogue2928.bin",&bytes);
 if(!h){s->failed=1;return 0;}
 int ok=bytes>=64&&bytes<=ACQ_MAX_BYTES;
 if(ok)ok=h->magic==0x38514341u&&h->version==1&&h->bytes==bytes&&h->stride==96&&h->rows&&h->rows<=ACQ_MAX_ROWS&&
  h->rowoff==64&&h->reloff==h->rowoff+96*h->rows&&h->rels<=200000&&h->groupoff==h->reloff+16*h->rels&&
  h->groups<=ACQ_MAX_ROWS*2&&h->stroff==h->groupoff+12*h->groups&&h->strbytes&&h->strbytes==bytes-h->stroff&&
  acq_span(h->rowoff,h->rows,96,bytes)&&acq_span(h->reloff,h->rels,16,bytes)&&acq_span(h->groupoff,h->groups,12,bytes)&&acq_span(h->stroff,h->strbytes,1,bytes);
 if(ok){AcqRow*r=acq_rows(h);AcqRel*rel=acq_rels(h);AcqGroup*g=acq_groups(h);
  for(WU i=0;ok&&i<h->rows;i++){
   ok=r[i].kind<=1&&r[i].id&&r[i].rel<=h->rels&&r[i].count<=h->rels-r[i].rel&&r[i].iconkind<=1&&r[i].iw&&r[i].ih&&r[i].iw<=16384&&r[i].ih<=16384&&r[i].group[0]&&r[i].group[1]&&r[i].group[0]<=h->groups&&r[i].group[1]<=h->groups;
   WU words[]={r[i].name[0],r[i].name[1],r[i].icon,r[i].summary[0],r[i].summary[1],r[i].weapon[0],r[i].weapon[1],r[i].detail[0],r[i].detail[1],r[i].initial[0],r[i].initial[1]};
   for(WU j=0;ok&&j<11;j++)ok=acq_word_ok(h,words[j]);
   if(ok&&r[i].kind==0)ok=*acq_word(h,r[i].weapon[0])&&*acq_word(h,r[i].weapon[1]);
  }
  for(WU i=0;ok&&i<h->rels;i++)ok=rel[i].kind<=1&&rel[i].id&&acq_word_ok(h,rel[i].label[0])&&acq_word_ok(h,rel[i].label[1]);
  for(WU i=0;ok&&i<h->groups;i++)ok=g[i].kind<=1&&g[i].lang<=1&&acq_word_ok(h,g[i].word);
 }
 if(!ok){((void(*)(void*))(b+0x1580f0))(h);s->failed=1;return 0;}
 s->book=h;return h;
}
static A acq_find(A parent,const char*key,A b){char id[48]="acquisition_";ward_copy(id+12,key,sizeof(id)-12);return find165(b,parent,id);}
static AcqScreen *acq_screen(A f,A b){
 int hq=named165(f,"form_generalbank");if(!hq&&!named165(f,"form_itembank"))return 0;
 A p=acq_find(f,"panel",b);WardScreen*ws=ward_screen(f,b);if(!p||!ws)return 0;
 AcqScreen*s=&acq_state(b)->screen[hq];
 if(s->form==f&&s->panel==p&&*(A*)(clean(p)+0x1a0)==(A)s)return s;
 unsigned char*raw=(void*)s;for(WU i=0;i<sizeof(*s);i++)raw[i]=0;
 s->form=f;s->panel=p;s->entry=ws->entry;s->lang=99;s->selected=~0u;s->dirty=1;*(A*)(clean(p)+0x1a0)=(A)s;
 for(WU i=0;i<Q_TOTAL;i++)s->part[i]=acq_find(p,acq_keys[i],b);
 for(WU i=0;i<3;i++){char key[]="tab0";key[3]+=(char)i;s->tabs[i]=acq_find(p,key,b);s->skinTabs[i]=acq_find(ws->panel,key,b);}
 for(WU i=0;i<8;i++){char key[20]="row0";key[3]+=(char)i;s->row[i]=acq_find(p,key,b);ward_copy(key+4,"_name",16);s->rowName[i]=acq_find(s->row[i],key,b);}
 for(WU i=0;i<2;i++){char key[]="related0";key[7]+=(char)i;s->related[i]=acq_find(p,key,b);}
 for(WU i=0;i<12;i++){char key[16]="group";ward_number(key+5,key+15,i);s->groupButton[i]=acq_find(p,key,b);}
 return s;
}
static void acq_header(AcqScreen*s,A panel,A title,A close,A*tabs,float w,A b){
 int en=s->lang==2;float pad=w<780?18:26,tw=en?190:166,cw=en?94:88,x=pad+tw+8,available=w-pad-cw-10-x;
 ward_rect(title,pad,12,tw,44,b);ward_text(title,en?"Encyclopedia":"全图鉴集",b);
 ward_rect(close,w-pad-cw,12,cw,44,b);ward_caption(close,en?"Back":"返回",b);
 for(WU i=0;i<3;i++){
  static const char zh[][16]={"将领","装备","皮肤"},eng[][16]={"Generals","Equipment","Skins"};char line[40];char*p=ward_append(line,line+39,(s->open?s->kind:2)==i?"· ":"");ward_append(p,line+39,en?eng[i]:zh[i]);
  ward_rect(tabs[i],x+i*(available/3.f),12,available/3.f-6,44,b);ward_caption(tabs[i],line,b);ward_show(tabs[i],1,b);
 }
 (void)panel;
}
static WU acq_status_mask(WU ix){static const WU m[]={0,1,2,4,8};return ix<5?m[ix]:0;}
static WU acq_source_mask(WU ix){static const WU m[]={0,16,32,64,128,256,512};return ix<7?m[ix]:0;}
static WU acq_type_mask(WU ix){static const WU m[]={0,64,1,2,4,8,16,32};return ix<8?m[ix]:0;}
static int acq_has_cjk(const char *s){
 const unsigned char *p=(const unsigned char*)s;if(!p)return 0;
 while(*p){if(p[0]>=0xe4&&p[0]<=0xe9&&p[1]&&p[2])return 1;p++;}
 return 0;
}
static int acq_placeholder(const char *s){
 if(!s||!*s||s[0]=='?')return 1;
 for(const char *p=s;*p;p++)if(*p<'0'||*p>'9')return 0;
 return 1;
}
static const char *acq_translate(A b,const char *key){
 if(!key||!*key)return 0;
 A k=((A(*)(void))(b+0x1dcb3c))();if(!k)return 0;
 const char *t=((const char*(*)(A,const char*))(b+0x1de71c))(k,key);
 if(!t||!*t)return 0;
 const char *a=key,*c=t;while(*a&&*a==*c){a++;c++;}
 return *a==*c?0:t;
}
/* Baked catalogue names for internal keys ("kr", "1618", "???") are not what
 * the player should see. Prefer a live string-table hit, and drop the row
 * when neither side is a real Chinese name. English keeps a non-placeholder. */
static const char *acq_person_name(AcqHeader *h,AcqRow *r,int en,A b,char *buf,unsigned cap){
 const char *baked=acq_word(h,r->name[en]);
 if(en)return acq_placeholder(baked)?0:baked;
 if(baked&&acq_has_cjk(baked)&&!acq_placeholder(baked))return baked;
 char key[48];char *p=ward_append(key,key+sizeof(key)-1,"rg_general_name_");ward_number(p,key+sizeof(key)-1,r->id);
 const char *live=acq_translate(b,key);
 if((!live||!acq_has_cjk(live))&&baked&&*baked)live=acq_translate(b,baked);
 if(!live||acq_placeholder(live)||!acq_has_cjk(live))return 0;
 ward_copy(buf,live,cap);return buf;
}
static int acq_match(AcqScreen*s,AcqRow*r);
static int acq_listed(AcqScreen *s,AcqHeader *h,AcqRow *r,A b){
 if(!h||!acq_match(s,r))return 0;
 if(r->kind)return 1;
 char buf[160];return acq_person_name(h,r,s->lang==2,b,buf,sizeof(buf))!=0;
}
static int acq_match(AcqScreen*s,AcqRow*r){
 WU sm=acq_status_mask(s->status),cm=acq_source_mask(s->source),tm=acq_type_mask(s->type);
 return r->kind==s->kind&&(!sm||(r->mask&sm))&&(!cm||(r->mask&cm))&&(!sm||!cm||(r->reserved&(1u<<((s->status-1)*7+s->source-1))))&&(!s->kind||!tm||(r->subtype&tm))&&(!s->initial||r->group[s->lang==2]==s->initial);
}
static void acq_filter_caption(A widget,const char*prefix,const char*value,A b){char line[128];char*p=ward_append(line,line+127,prefix);p=ward_append(p,line+127,value);ward_append(p,line+127," ›");ward_caption(widget,line,b);}
static void acq_group_refresh(AcqScreen*s,AcqHeader*h,A b){
 A p=s->part[Q_GROUPS];ward_show(p,s->groupsOpen,b);if(!s->groupsOpen)return;
 WU count=0;AcqGroup*g=acq_groups(h);for(WU i=0;i<h->groups;i++)if(g[i].kind==s->kind&&g[i].lang==(s->lang==2))count++;
 WU pages=(count+11)/12;if(s->groupPage>=pages)s->groupPage=pages?pages-1:0;s->groupCount=count;
 float w=tb_min2925(680.f,s->w-30),hh=tb_min2925(432.f,s->h-24),gap=8,pad=18,bw=(w-2*pad-3*gap)/4,bh=(hh-120-2*gap)/3;
 ward_rect(p,(s->w-w)*.5f,(s->h-hh)*.5f,w,hh,b);ward_rect(s->part[Q_GPAPER],0,0,w,hh,b);
 ward_rect(s->part[Q_GTITLE],pad,8,w-2*pad,40,b);ward_text(s->part[Q_GTITLE],s->lang==2?"Choose an initial":"按首字点选",b);
 for(WU j=0;j<12;j++)s->groupVisible[j]=0;
 WU ordinal=0;for(WU i=0;i<h->groups;i++)if(g[i].kind==s->kind&&g[i].lang==(s->lang==2)){
  if(ordinal>=s->groupPage*12&&ordinal<s->groupPage*12+12)s->groupVisible[ordinal%12]=i+1;ordinal++;
 }
 for(WU j=0;j<12;j++){WU ix=s->groupVisible[j];ward_show(s->groupButton[j],ix!=0,b);if(!ix)continue;
  ward_rect(s->groupButton[j],pad+(j%4)*(bw+gap),54+(j/4)*(bh+gap),bw,bh,b);ward_caption(s->groupButton[j],acq_word(h,g[ix-1].word),b);}
 float nav=(w-2*pad-3*gap)/4,y=hh-56;
 WU keys[]={Q_GPREV,Q_GALL,Q_GCLOSE,Q_GNEXT};static const char zh[][16]={"上一页","全部","返回","下一页"},en[][16]={"Previous","All","Back","Next"};
 for(WU i=0;i<4;i++){ward_rect(s->part[keys[i]],pad+i*(nav+gap),y,nav,42,b);ward_caption(s->part[keys[i]],s->lang==2?en[i]:zh[i],b);}
 ward_show(s->part[Q_GPREV],s->groupPage>0,b);ward_show(s->part[Q_GNEXT],s->groupPage+1<pages,b);
 ward_show(s->part[Q_GPAGES],0,b);
}
static void acq_refresh(AcqScreen*s,A b){
 AcqHeader*h=acq_load(b);int en=s->lang==2;float w=s->w,hh=s->h,pad=w<780?18:26;
 ward_rect(s->part[Q_PAPER],0,0,w,hh,b);acq_header(s,s->panel,s->part[Q_TITLE],s->part[Q_CLOSE],s->tabs,w,b);
 static const char zs[][32]={"全部","当前可用","往期","时间待确认","未开放"},es[][32]={"All","Current","Past","Date unknown","Not open"};
 static const char zc[][24]={"全部","常驻","限时","周年","关卡","模式","其它"},ec[][24]={"All","Permanent","Limited","Anniversary","Stage","Mode","Other"};
 static const char zt[][24]={"全部装备","专武","武器","防具","坐骑","书籍","饰品","其它"},et[][24]={"All equipment","Exclusive","Weapons","Armor","Mounts","Books","Accessories","Other"};
 WU filters=s->kind?4:3;float fw=(w-2*pad-(filters-1)*6)/filters;
 for(WU i=0;i<4;i++){WU slot=i==3&&!s->kind?2:i;ward_rect(s->part[Q_STATUS+i],pad+slot*(fw+6),65,fw,44,b);}
 ward_show(s->part[Q_TYPE],s->kind!=0,b);
 acq_filter_caption(s->part[Q_STATUS],en?"Status: ":"状态：",en?es[s->status]:zs[s->status],b);
 acq_filter_caption(s->part[Q_SOURCE],en?"Source: ":"来源：",en?ec[s->source]:zc[s->source],b);
 acq_filter_caption(s->part[Q_TYPE],"",s->kind?(en?et[s->type]:zt[s->type]):(en?"All generals":"全部将领"),b);
 acq_filter_caption(s->part[Q_INITIAL],en?"Initial: ":"首字母：",s->initial&&h?acq_word(h,acq_groups(h)[s->initial-1].word):(en?"All":"全部"),b);
 float list=(w-3*pad)*.34f,top=121,bottom=hh-84,sideX=pad*2+list,sideW=w-pad-sideX;
 /* Names need two lines in English; a narrow list needs three.  Count the
  * gaps before choosing the page size, otherwise eight fixed rows clip text. */
 float rowHeight=list<220.f?86.f:60.f;
 WU slots=(WU)((bottom-top+6.f)/(rowHeight+6.f));if(slots>8)slots=8;if(slots<1)slots=1;s->slots=slots;
 AcqRow*rows=h?acq_rows(h):0;WU n=0;for(WU i=0;h&&i<h->rows;i++)if(acq_listed(s,h,rows+i,b))n++;
 WU pages=(n+slots-1)/slots;if(s->page>=pages)s->page=pages?pages-1:0;s->matches=n;
 for(WU i=0;i<8;i++)s->visible[i]=~0u;
 WU ordinal=0;int selected=0;for(WU i=0;h&&i<h->rows;i++)if(acq_listed(s,h,rows+i,b)){
  if(ordinal>=s->page*slots&&ordinal<s->page*slots+slots){s->visible[ordinal%slots]=i;if(s->selected==i)selected=1;}ordinal++;
 }
 if(!selected){s->selected=n?s->visible[0]:~0u;s->relatedPage=0;s->resetScroll=1;}
 float rh=(bottom-top-(slots-1)*6)/slots;
 for(WU i=0;i<8;i++){int show=i<slots&&s->visible[i]!=~0u;ward_show(s->row[i],show,b);if(!show)continue;
  AcqRow*r=rows+s->visible[i];char shown[160];const char *nm=r->kind?acq_word(h,r->name[en]):acq_person_name(h,r,en,b,shown,sizeof(shown));
  char line[220];char*p=ward_append(line,line+219,s->selected==s->visible[i]?"· ":"");ward_append(p,line+219,nm?nm:"");
  ward_rect(s->row[i],pad,top+i*(rh+6),list,rh,b);ward_rect(s->rowName[i],10,2,list-20,rh-4,b);ward_text(s->rowName[i],line,b);
 }
 ward_rect(s->part[Q_EMPTY],pad,top,list,bottom-top,b);ward_show(s->part[Q_EMPTY],!n,b);
 ward_text(s->part[Q_EMPTY],h?(en?"No matching entries.":"没有符合条件的条目。"):(en?"Catalogue could not be loaded.":"图鉴资料未能载入。"),b);
 float nav=tb_min2925(104.f,list*.33f);ward_rect(s->part[Q_PREV],pad,bottom+18,nav,44,b);ward_rect(s->part[Q_NEXT],pad+list-nav,bottom+18,nav,44,b);ward_rect(s->part[Q_PAGES],pad+nav,bottom+18,list-2*nav,44,b);
 ward_caption(s->part[Q_PREV],en?"Previous":"上一页",b);ward_caption(s->part[Q_NEXT],en?"Next":"下一页",b);char page[32];ward_pair(page,n?s->page+1:0,pages);ward_text(s->part[Q_PAGES],page,b);
 ward_show(s->part[Q_PREV],s->page>0,b);ward_show(s->part[Q_NEXT],s->page+1<pages,b);
 int has=s->selected!=~0u&&h;for(WU i=Q_MAT;i<=Q_BACK;i++)ward_show(s->part[i],has,b);for(WU i=0;i<2;i++)ward_show(s->related[i],0,b);
 if(has){AcqRow*r=rows+s->selected;
  ward_rect(s->part[Q_MAT],sideX,top,sideW,bottom-top,b);float pic=70;
  const char*icon=acq_word(h,r->icon);ward_show(s->part[Q_ICON],*icon!=0,b);
  float iw=pic,ih=pic,ratio=(float)r->iw/r->ih;if(ratio>1)ih=pic/ratio;else iw=pic*ratio;
  ward_rect(s->part[Q_ICON],sideX+10+(pic-iw)*.5f,top+8+(pic-ih)*.5f,iw,ih,b);
  ((void(*)(A,const char*))(b+(r->iconkind?0x2ea954:0x2ea57c)))(s->part[Q_ICON],icon);
  char shown[160];const char *nm=r->kind?acq_word(h,r->name[en]):acq_person_name(h,r,en,b,shown,sizeof(shown));
  ward_rect(s->part[Q_NAME],sideX+pic+20,top+8,sideW-pic-30,pic,b);ward_text(s->part[Q_NAME],nm?nm:"",b);
  float weaponH=r->kind?0:66,bodyY=top+pic+16+weaponH;
  ward_rect(s->part[Q_WEAPON],sideX+12,top+pic+16,sideW-24,weaponH,b);ward_text(s->part[Q_WEAPON],acq_word(h,r->weapon[en]),b);ward_show(s->part[Q_WEAPON],r->kind==0,b);
  float scrollH=bottom-bodyY-32;if(scrollH<48)scrollH=48;
  ward_rect(s->part[Q_SCROLL],sideX+12,bodyY,sideW-24,scrollH,b);ward_rect(s->part[Q_DETAIL],0,0,sideW-34,scrollH,b);ward_text(s->part[Q_DETAIL],acq_word(h,r->detail[en]),b);
  ward_rect(s->part[Q_HINT],sideX+12,bottom-28,sideW-24,26,b);ward_text(s->part[Q_HINT],en?"Swipe to read every source":"上下滑动查看全部获取方式",b);
  WU rp=(r->count+1)/2;if(s->relatedPage>=rp)s->relatedPage=0;float relX=sideX,relW=sideW;
  if(s->backId){float bw=tb_min2925(136,sideW*.29f);ward_rect(s->part[Q_BACK],sideX,bottom+10,bw,60,b);ward_caption(s->part[Q_BACK],en?"Go back":"返回上一条",b);relX+=bw+6;relW-=bw+6;}ward_show(s->part[Q_BACK],s->backId!=0,b);
  float arrow=r->count>2?32:0;float rw=r->count==1?relW:(relW-2*arrow-6)/2;
  ward_rect(s->part[Q_RELPREV],relX,bottom+10,arrow,60,b);ward_rect(s->part[Q_RELNEXT],relX+relW-arrow,bottom+10,arrow,60,b);
  ward_show(s->part[Q_RELPREV],r->count>2&&s->relatedPage>0,b);ward_show(s->part[Q_RELNEXT],r->count>2&&s->relatedPage+1<rp,b);
  for(WU i=0;i<2;i++){WU ri=s->relatedPage*2+i;int show=ri<r->count;ward_show(s->related[i],show,b);if(show){AcqRel*rel=acq_rels(h)+r->rel+ri;ward_rect(s->related[i],relX+arrow+i*(rw+6),bottom+10,rw,60,b);ward_caption(s->related[i],acq_word(h,rel->label[en]),b);}}
  s->fit=1;
 }
 if(h)acq_group_refresh(s,h,b);else{s->groupsOpen=0;ward_show(s->part[Q_GROUPS],0,b);}
}
static __attribute__((noinline)) int acquisition_layout2928(A f,A b,A k,int wardrobeChanged){
 AcqScreen*s=acq_screen(f,b);WardScreen*ws=ward_screen(f,b);if(!s||!ws)return 0;WU lang=*(unsigned char*)(b+JL_PLATE_LANG110);
 int changed=0;if(s->lang!=lang){s->lang=lang;s->initial=0;s->dirty=1;s->resetScroll=1;ward_caption(s->entry,lang==2?"Encyclopedia":"全图鉴集",b);changed=1;}
 if(ws->open){if(!wardrobeChanged&&!changed&&s->headerW==ws->w)return 0;acq_header(s,ws->panel,ws->part[W_TITLE],ws->part[W_CLOSE],s->skinTabs,ws->w,b);s->headerW=ws->w;return 1;}
 if(!s->open)return changed;
 ToolbarBounds2925 box;if(!tb_bounds2925(f,k,&box))return changed;
 float w=tb_min2925(1120,box.width-16),h=tb_min2925(638,box.height-12),x=box.left+(box.width-w)*.5f,y=box.top+(box.height-h)*.5f;
 if(w<500||h<340)return changed;
 if(s->w!=w||s->h!=h||s->x!=x||s->y!=y){s->w=w;s->h=h;s->x=x;s->y=y;s->dirty=1;s->resetScroll=1;ward_rect(s->panel,x,y,w,h,b);}
 if(s->dirty){acq_refresh(s,b);s->dirty=0;return 1;}return changed;
}
static __attribute__((noinline)) int acquisition_finish2928(A f,A b){
 AcqScreen*s=acq_screen(f,b);if(!s||!s->open||!s->fit)return 0;s->fit=0;
 A label=s->part[Q_DETAIL],scroll=s->part[Q_SCROLL];if(!label||!scroll||s->selected==~0u)return 0;
 A weapon=s->part[Q_WEAPON];
 if(weapon&&*(unsigned char*)(weapon+0x154)){
  float natural=((float(*)(A))(b+0x2ebbb8))(weapon);
  if(natural>=0&&natural<256){
   float bottom=*(float*)(scroll+0x60)+*(float*)(scroll+0x40),top=*(float*)(weapon+0x60)+natural+6;
   if(bottom-top>=40){tb_size2925(weapon,*(float*)(weapon+0x3c),natural+2,b);ward_rect(scroll,*(float*)(scroll+0x5c),top,*(float*)(scroll+0x3c),bottom-top,b);}
  }
 }
 float h=((float(*)(A))(b+0x2ebbb8))(label),visible=*(float*)(scroll+0x40),width=*(float*)(label+0x3c);
 if(h<0||h>65500)h=65500;h=tb_max2925(visible,h+12);
 tb_size2925(label,width,h,b);ward_show(s->part[Q_HINT],h>visible+1,b);
 if(s->resetScroll){float d[2]={*(float*)(scroll+0x238),*(float*)(scroll+0x23c)};((void(*)(A,const float*,int))(b+0x2ee1e0))(scroll,d,1);s->resetScroll=0;}
 return 1;
}
#define ACQ_BLANK 1000u
#define ACQ_ENTRY 1001u
#define ACQ_SCROLL 1002u
#define ACQ_TAB 1010u
#define ACQ_ROW 1020u
#define ACQ_GROUP 1040u
#define ACQ_REL 1060u
static WU acq_target(AcqScreen*s,WardScreen*ws,float x,float y,A b){
 if(ws->open){if(ws->traitsOpen)return 0;for(WU i=0;i<3;i++)if(ward_hit(s->skinTabs[i],x,y))return ACQ_TAB+i;return 0;}
 if(!s->open)return ward_target(ws,x,y,b)==WARD_ENTRY?ACQ_ENTRY:0;
 if(s->groupsOpen){
  A groups=s->part[Q_GROUPS];
  if(!groups || !*(unsigned char*)(clean(groups)+0x154))s->groupsOpen=0;
  else{
   for(WU i=0;i<12;i++)if(s->groupVisible[i]&&ward_hit(s->groupButton[i],x,y))return ACQ_GROUP+i;
   WU k[]={Q_GPREV,Q_GNEXT,Q_GALL,Q_GCLOSE};
   for(WU i=0;i<4;i++)if(ward_hit(s->part[k[i]],x,y))return 1+k[i];
   return ward_hit(s->panel,x,y)||ward_hit(s->part[Q_GPAPER],x,y)?ACQ_BLANK:0;
  }
 }
 for(WU i=0;i<3;i++)if(ward_hit(s->tabs[i],x,y))return ACQ_TAB+i;
 for(WU i=0;i<8;i++)if(s->visible[i]!=~0u&&ward_hit(s->row[i],x,y))return ACQ_ROW+i;
 for(WU i=0;i<2;i++)if(ward_hit(s->related[i],x,y))return ACQ_REL+i;
 WU k[]={Q_CLOSE,Q_STATUS,Q_SOURCE,Q_TYPE,Q_INITIAL,Q_PREV,Q_NEXT,Q_RELPREV,Q_RELNEXT,Q_BACK};
 for(WU i=0;i<10;i++)if(ward_hit(s->part[k[i]],x,y))return 1+k[i];
 if(ward_hit(s->part[Q_SCROLL],x,y))return ACQ_SCROLL;
 if(!ward_hit(s->panel,x,y)&&!ward_hit(s->part[Q_PAPER],x,y))return 0;
 return ACQ_BLANK;
}
static void acq_go(AcqScreen*s,WU kind,WU id,A b){
 AcqHeader*h=acq_load(b);if(!h)return;AcqRow*r=acq_rows(h);
 s->kind=kind;s->status=s->source=s->type=s->initial=s->relatedPage=0;
 WU ordinal=0;
 for(WU i=0;i<h->rows;i++)if(acq_listed(s,h,r+i,b)){if(r[i].id==id){s->selected=i;s->page=ordinal/(s->slots?s->slots:1);s->dirty=1;s->resetScroll=1;return;}ordinal++;}
}
static void acq_click(AcqScreen*s,WardScreen*ws,WU action,A b){
 if(action==ACQ_ENTRY){s->open=1;s->kind=0;s->page=s->status=s->source=s->type=s->initial=s->backId=s->relatedPage=s->groupsOpen=0;s->selected=~0u;ward_show(s->panel,1,b);}
 else if(action>=ACQ_TAB&&action<ACQ_TAB+3){WU kind=action-ACQ_TAB;
  if(kind==2){s->open=0;ward_show(s->panel,0,b);if(!ws->open)ward_click(ws,WARD_ENTRY,b);return;}
  ws->open=0;ws->traitsOpen=0;ws->pressed=0;ward_show(ws->panel,0,b);s->open=1;s->kind=kind;s->page=s->status=s->source=s->type=s->initial=s->backId=s->relatedPage=0;s->selected=~0u;ward_show(s->panel,1,b);
 }else if(action==1+Q_CLOSE){s->open=0;ward_show(s->panel,0,b);}
 else if(action==1+Q_STATUS){s->status=(s->status+1)%5;s->page=0;}
 else if(action==1+Q_SOURCE){s->source=(s->source+1)%7;s->page=0;}
 else if(action==1+Q_TYPE){if(s->kind)s->type=(s->type+1)%8;s->page=0;}
 else if(action==1+Q_INITIAL){s->groupsOpen=1;s->groupPage=0;}
 else if(action==1+Q_GCLOSE){s->groupsOpen=0;}
 else if(action==1+Q_GALL){s->initial=s->page=s->groupsOpen=0;}
 else if(action==1+Q_GPREV){if(s->groupPage)s->groupPage--;}
 else if(action==1+Q_GNEXT){s->groupPage++;}
 else if(action>=ACQ_GROUP&&action<ACQ_GROUP+12){s->initial=s->groupVisible[action-ACQ_GROUP];s->page=s->groupsOpen=0;}
 else if(action==1+Q_PREV){if(s->page)s->page--;}
 else if(action==1+Q_NEXT){s->page++;}
 else if(action>=ACQ_ROW&&action<ACQ_ROW+8){s->selected=s->visible[action-ACQ_ROW];s->relatedPage=0;}
 else if(action==1+Q_RELPREV){if(s->relatedPage)s->relatedPage--;}
 else if(action==1+Q_RELNEXT){s->relatedPage++;}
 else if(action==1+Q_BACK){WU kind=s->backKind,id=s->backId;s->backId=0;acq_go(s,kind,id,b);}
 else if(action>=ACQ_REL&&action<ACQ_REL+2){AcqHeader*h=acq_load(b);if(!h||s->selected>=h->rows)return;AcqRow*r=acq_rows(h)+s->selected;WU ix=s->relatedPage*2+action-ACQ_REL;if(ix>=r->count)return;AcqRel*rel=acq_rels(h)+r->rel+ix;s->backKind=r->kind;s->backId=r->id;acq_go(s,rel->kind,rel->id,b);}
 else return;
 s->dirty=1;s->resetScroll=1;
}
static __attribute__((noinline)) int acquisition_input2928(A f,A event,A b){
 if(!event)return 0;AcqScreen*s=acq_screen(f,b);WardScreen*ws=ward_screen(f,b);if(!s||!ws)return 0;
 A e=clean(event);if(*(WU*)e!=1)return 0;WU phase=*(WU*)(e+8),finger=*(WU*)(e+20);
 float x=*(float*)(e+12),y=*(float*)(e+16);
 if(phase>=3){s->pressed=0;return 0;}
 if(phase==0){
  s->pressed=0;WU a=acq_target(s,ws,x,y,b);if(!a)return 0;s->pressed=a;s->finger=finger;s->px=x;s->py=y;s->lastY=y;return 1;}
 if(!s->pressed)return 0;if(s->finger!=finger){s->pressed=0;return 0;}
 if(s->pressed==ACQ_SCROLL){if(phase==1){A scroll=s->part[Q_SCROLL];float rendered=*(float*)(scroll+0xcc),design=*(float*)(scroll+0x40);float scale=rendered>0?design/rendered:1;
   float d[2]={0,(s->lastY-y)*scale};((void(*)(A,const float*,int))(b+0x2ee1e0))(scroll,d,1);s->lastY=y;}
  if(phase==2)s->pressed=0;return 1;}
 float threshold=tb_min2925(32,tb_max2925(10,tb_read2925(s->open?s->panel:s->entry,0xc8)*.03f)),dx=x-s->px,dy=y-s->py;
 if(dx*dx+dy*dy>threshold*threshold)s->pressed=ACQ_BLANK;
 if(phase==2){WU a=s->pressed;s->pressed=0;if(a!=ACQ_BLANK&&a==acq_target(s,ws,x,y,b))acq_click(s,ws,a,b);}
 return 1;
}
#pragma clang section text=".text147" rodata=".rodata147"
