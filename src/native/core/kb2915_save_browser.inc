/* 2.9.15 battle-save browser.
 * Include after cty_finish_transition/picker_forget forward declarations.
 * Availability is read from the real per-era file, never profile stars or
 * the live country-map world. Only a confirmed, single-slot removal writes.
 */
typedef struct { A q[3]; } KbSaveString2915;

static const char *kb2915_save_str(KbSaveString2915 *s){
 return (*(unsigned char*)s&1)?(const char*)s->q[2]:(const char*)s+1;
}
static void kb2915_save_str_free(KbSaveString2915 *s,A b){
 if(*(unsigned char*)s&1)((void(*)(A))(b+0x159f50))(s->q[2]);
}
/* 0=absent, 1=readable, 2=incomplete/unsupported, 3=finished.
 * A 0x54-byte official header alone is NOT a resumable world. The actual
 * loader's guard (0x1f4a13c) also checks total length, appended-data length,
 * dimensions and country count in the first 0x70 bytes. It is read-only and
 * never accesses bytes past 0x70. Match it here before offering Continue.
 */
__attribute__((used)) U kb2915_save_probe(A kernel,U era,U *round){
 A b=ui_base50(),cfg=ptr(kernel,0x168);U result=0;
 if(round)*round=0;
 if(!cfg||!era||!((A(*)(A,U))(b+0x19e810))(cfg,era))return 0;
 KbSaveString2915 name=((KbSaveString2915(*)(A,U,U))(b+0x196490))(cfg,2,era);
 const char *raw=kb2915_save_str(&name);
 if(!raw||!*raw){kb2915_save_str_free(&name,b);return 0;}
 A fs=((A(*)(void))(b+0x16d2bc))();
 A resolve=fs?ptr(ptr(fs,0),0x18):0;
 if(!resolve){kb2915_save_str_free(&name,b);return 0;}
 KbSaveString2915 path=((KbSaveString2915(*)(A,KbSaveString2915*))resolve)(fs,&name);
 unsigned char stream[40] __attribute__((aligned(16)));
 unsigned char header[0x70] __attribute__((aligned(16)));
 for(U i=0;i<sizeof(header);i++)header[i]=0;
 ((void(*)(void*))(b+0x170da4))(stream);
 if(((int(*)(void*,const char*,const char*))(b+0x170e4c))(stream,kb2915_save_str(&path),"rb")&1){
  int size=((int(*)(void*))(b+0x1710f8))(stream);
  result=2;
  if(size>=(int)sizeof(header)&&
     (((int(*)(void*,void*,U))(b+0x170f94))(stream,header,sizeof(header))&1)&&
     ((int(*)(const void*,U))(b+0x1f4a13c))(header,(U)size)&&
     *(U*)(header+8)==era&&*(U*)(header+0xc)==2){
   if(header[0x4d])result=3;
   else{result=1;if(round)*round=*(U*)(header+0x28);}
  }
  ((void(*)(void*))(b+0x170e04))(stream);
 }
 ((void(*)(void*))(b+0x170db8))(stream);
 kb2915_save_str_free(&path,b);kb2915_save_str_free(&name,b);
 /* Keep the original availability policy as well, including the Stage
  * service check. This rereads the header if another operation replaced it.
  * All 29 era files can be checked without entering a country-map scene. */
 if(result==1&&!((int(*)(A,U,U))(b+0x196984))(cfg,2,era))result=2;
 return result;
}
static int kb2915_save_en(A b){return *(const unsigned char*)(b+JL_PLATE_LANG110)==2;}
static int kb2915_save_context(Kb2912 *s,A scene,A kernel){
 KbSaveBrowser2915 *p=&s->saves;
 return scene&&kernel&&scene==p->scene&&kernel==p->kernel&&p->form&&
        ptr(scene,8)==kernel&&ptr(scene,0x60)==p->form&&
        (p->country?s->cty_form:s->era_form)==p->form;
}
static void kb2915_save_box(A f,const char *id,float x,float y,float w,float h,float sc,A b){
 A p=child(f,id,b);if(!p)return;
 set_margin4(p,x*sc,y*sc,0.f,0.f,b);set_size(p,w*sc,h*sc,b);
}
/* Kept independent of the shared generated country/era contain table. */
static void kb2915_save_fit(Kb2912 *s,A b){
 KbSaveBrowser2915 *p=&s->saves;
 if(!p->open||!kb2915_save_context(s,p->scene,p->kernel))return;
 A f=p->form;float lw,lh,il,it,ir,ib,d,sc,uw,uh;
 canvas_size(b,&lw,&lh);read_insets(b,&il,&it,&ir,&ib);d=canvas_density(b);
 uw=lw-il-ir;uh=lh-it-ib;if(uw<1.f)uw=1.f;if(uh<1.f)uh=1.f;
 sc=uw/1060.f;if(uh/664.f<sc)sc=uh/664.f;if(sc>1.f)sc=1.f;
 if(sc<0.1f)sc=0.1f;
 popup_hit(child(f,"kb2915_save_overlay",b),1,f,b);
 kb2915_save_box(f,"kb2915_save_win",(il+(uw-1020.f*sc)*0.5f)/d,
                 (it+(uh-624.f*sc)*0.5f)/d,1020.f*sc/d,624.f*sc/d,1.f,b);
 sc/=d;
#define SAVE_BOX2915(id,x,y,w,h) kb2915_save_box(f,id,x,y,w,h,sc,b)
 SAVE_BOX2915("kb2915_save_win_art",0,0,1020,624);
 SAVE_BOX2915("kb2915_save_block",0,0,1020,624);
 SAVE_BOX2915("kb2915_save_title",40,22,940,42);
 SAVE_BOX2915("kb2915_save_summary",40,66,940,30);
 SAVE_BOX2915("kb2915_save_hint",40,98,940,26);
 for(U i=0;i<KB2915_SAVE_ROWS;i++){
  char id[64];keynum(id,sizeof(id),"kb2915_save_row_",i);SAVE_BOX2915(id,40,132.f+64.f*i,940,60);
  keynum(id,sizeof(id),"kb2915_save_row_bg_",i);SAVE_BOX2915(id,0,0,940,60);
  keynum(id,sizeof(id),"kb2915_save_row_hi_",i);SAVE_BOX2915(id,0,0,940,60);
  keynum(id,sizeof(id),"kb2915_save_row_name_",i);SAVE_BOX2915(id,16,0,590,60);
  keynum(id,sizeof(id),"kb2915_save_row_status_",i);SAVE_BOX2915(id,614,0,310,60);
 }
 SAVE_BOX2915("kb2915_save_page",442,548,120,50);
#define SAVE_BUTTON2915(id,x,w) SAVE_BOX2915(id,x,548,w,50);SAVE_BOX2915(id "_art",0,0,w,50);SAVE_BOX2915(id "_lbl",0,0,w,50)
 SAVE_BUTTON2915("kb2915_save_close",40,150);
 SAVE_BUTTON2915("kb2915_save_delete",200,94);
 SAVE_BUTTON2915("kb2915_save_prev",304,132);
 SAVE_BUTTON2915("kb2915_save_next",568,132);
 SAVE_BUTTON2915("kb2915_save_load",720,260);
 SAVE_BUTTON2915("kb2915_save_confirm",720,260);
#undef SAVE_BUTTON2915
#undef SAVE_BOX2915
}
static void kb2915_save_hide(Kb2912 *s,A b){
 KbSaveBrowser2915 *p=&s->saves;
 if(p->form&&kb2915_save_context(s,p->scene,p->kernel))
  popup_hit(child(p->form,"kb2915_save_overlay",b),0,p->form,b);
 p->open=0;
}
static void kb2915_save_labels(Kb2912 *s,A b){
 KbSaveBrowser2915 *p=&s->saves;A f=p->form;int en=kb2915_save_en(b);char buf[160];U at;
#define SAVE_TEXT2915(id,zh,english) text_raw(child(f,id,b),en?english:zh,b)
 SAVE_TEXT2915("kb2915_save_title",p->confirm_era?"删除这份战局存档？":"读取战局存档",p->confirm_era?"Delete this saved battle?":"Load a saved battle");
 if(p->confirm_era){
  SAVE_TEXT2915("kb2915_save_close_lbl","取消","Cancel");
  SAVE_TEXT2915("kb2915_save_confirm_lbl","确认删除","Confirm deletion");
 }else{
  SAVE_TEXT2915("kb2915_save_close_lbl","关闭","Close");
  SAVE_TEXT2915("kb2915_save_delete_lbl","删除","Delete");
 }
 SAVE_TEXT2915("kb2915_save_prev_lbl","上一页","Previous");
 SAVE_TEXT2915("kb2915_save_next_lbl","下一页","Next");
 SAVE_TEXT2915("kb2915_save_load_lbl","读取选中存档","Load selected");
 if(!p->count)SAVE_TEXT2915("kb2915_save_summary","没有找到战局存档","No battle saves found");
 else if(!p->ready)SAVE_TEXT2915("kb2915_save_summary","这些战局都无法继续，可选中存档查看状态。","Select a save to see why it cannot be continued.");
 else{
  at=append(buf,0,sizeof(buf),en?"Readable saves: ":"可继续的战局存档：");
  at=number(buf,at,sizeof(buf),p->ready);if(!en)append(buf,at,sizeof(buf)," 个");
  text_raw(child(f,"kb2915_save_summary",b),buf,b);
 }
 if(p->confirm_era){
  char era_name[96];compose_title(era_name,sizeof(era_name),p->confirm_era,b);
  at=append(buf,0,sizeof(buf),en?"Delete this battle save? ":"删除这个战局存档？ ");
  append(buf,at,sizeof(buf),era_name);
  text_raw(child(f,"kb2915_save_hint",b),buf,b);
 }else if(p->delete_failed)SAVE_TEXT2915("kb2915_save_hint","存档已变化或无法删除，请重新选择。","Save changed or could not be removed. Select it again.");
 else if(p->country)SAVE_TEXT2915("kb2915_save_hint","选择当前时代的存档，可以读取或删除。","Select a save from this era to load or delete.");
 else SAVE_TEXT2915("kb2915_save_hint","选择要管理的时代存档。","Select an era save to load or delete.");
#undef SAVE_TEXT2915
 U pages=(p->count+KB2915_SAVE_ROWS-1)/KB2915_SAVE_ROWS;if(!pages)pages=1;
 if(p->page>=pages)p->page=pages-1;
 at=number(buf,0,sizeof(buf),p->page+1);at=append(buf,at,sizeof(buf)," / ");number(buf,at,sizeof(buf),pages);
 text_raw(child(f,"kb2915_save_page",b),buf,b);
 visible(child(f,"kb2915_save_prev",b),p->page>0,b);
 visible(child(f,"kb2915_save_next",b),p->page+1<pages,b);
 visible(child(f,"kb2915_save_delete",b),!p->confirm_era&&p->selected<p->count,b);
 visible(child(f,"kb2915_save_confirm",b),p->confirm_era!=0,b);
 visible(child(f,"kb2915_save_load",b),!p->confirm_era&&p->selected<p->count&&p->entry[p->selected].status==1,b);
 for(U i=0;i<KB2915_SAVE_ROWS;i++){
  U index=p->page*KB2915_SAVE_ROWS+i;char id[64];
  keynum(id,sizeof(id),"kb2915_save_row_",i);A row=child(f,id,b);visible(row,index<p->count,b);
  if(index>=p->count)continue;
  KbSaveEntry2915 *e=&p->entry[index];
  keynum(id,sizeof(id),"kb2915_save_row_hi_",i);visible(child(f,id,b),index==p->selected,b);
  keynum(id,sizeof(id),"kb2915_save_row_name_",i);compose_title(buf,sizeof(buf),e->era,b);text_raw(child(f,id,b),buf,b);
  keynum(id,sizeof(id),"kb2915_save_row_status_",i);
  if(e->status==1){
   at=append(buf,0,sizeof(buf),en?"Ready · Turn ":"可继续 · 第 ");at=number(buf,at,sizeof(buf),e->round);
   if(!en)append(buf,at,sizeof(buf)," 回合");
  }else append(buf,0,sizeof(buf),e->status==3?(en?"Battle already finished":"战局已结束，无法继续"):(en?"Incomplete / unreadable":"文件不完整，无法继续"));
  text_raw(child(f,id,b),buf,b);set_alpha(row,e->status==1?1.f:0.58f);
 }
 kb2915_save_fit(s,b);
}
static void kb2915_save_scan(Kb2912 *s,U only,A b){
 KbSaveBrowser2915 *p=&s->saves;U ids[KB2915_SAVE_MAX],n;
 p->count=0;p->ready=0;p->page=0;p->selected=~0u;p->confirm_era=0;p->delete_failed=0;
 if(p->country){n=only?1u:0u;if(n)ids[0]=only;}
 else if(only){ids[0]=only;n=1;}else n=playable_ids(s,ids,KB2915_SAVE_MAX);
 if(n>KB2915_SAVE_MAX)n=KB2915_SAVE_MAX;
 for(U i=0;i<n;i++){
  U round=0,status=kb2915_save_probe(p->kernel,ids[i],&round);if(!status)continue;
  p->entry[p->count++]=(KbSaveEntry2915){ids[i],status,round};
  if(status==1)p->ready++;
 }
 p->open=1;kb2915_save_labels(s,b);
}
static void kb2915_save_close(A k,A event,A scene){
 (void)event;A b=ui_base50();Kb2912 *s=st(b);
 if(!kb2915_save_context(s,scene,k?k:ptr(scene,8)))return;
 if(s->saves.confirm_era){s->saves.confirm_era=0;kb2915_save_labels(s,b);return;}
 kb2915_save_hide(s,b);
}
static void kb2915_save_noop(A k,A event,A scene){(void)k;(void)event;(void)scene;}
static void kb2915_save_open(A k,A event,A scene){
 (void)event;A b=ui_base50();Kb2912 *s=st(b);A kernel=k?k:ptr(scene,8);
 if(!kb2915_save_context(s,scene,kernel))return;
 era_finish(scene,b);quick_close_ui(scene,b);
 visible(child(s->saves.form,"conquest_side_panel",b),0,b);
 kb2915_save_scan(s,0,b);
}
static void kb2915_save_choose(A k,A scene,U row){
 A b=ui_base50();Kb2912 *s=st(b);KbSaveBrowser2915 *p=&s->saves;
 if(!p->open||!kb2915_save_context(s,scene,k?k:ptr(scene,8)))return;
 U index=p->page*KB2915_SAVE_ROWS+row;
 if(index>=p->count)return;
 p->confirm_era=0;p->delete_failed=0;p->selected=index;kb2915_save_labels(s,b);
}
#define SAVE_PICK2915(i) static void kb2915_save_pick##i(A k,A e,A scene){(void)e;kb2915_save_choose(k,scene,i);}
SAVE_PICK2915(0) SAVE_PICK2915(1) SAVE_PICK2915(2) SAVE_PICK2915(3) SAVE_PICK2915(4) SAVE_PICK2915(5)
#undef SAVE_PICK2915
static void kb2915_save_page(A k,A scene,int next){
 A b=ui_base50();Kb2912 *s=st(b);KbSaveBrowser2915 *p=&s->saves;
 if(!p->open||!kb2915_save_context(s,scene,k?k:ptr(scene,8)))return;
 if(next){if((p->page+1)*KB2915_SAVE_ROWS>=p->count)return;p->page++;}else{if(!p->page)return;p->page--;}
 p->selected=~0u;p->confirm_era=0;p->delete_failed=0;
 kb2915_save_labels(s,b);
}
static void kb2915_save_prev(A k,A e,A scene){(void)e;kb2915_save_page(k,scene,0);}
static void kb2915_save_next(A k,A e,A scene){(void)e;kb2915_save_page(k,scene,1);}
/* Keep deletion inside the exact per-era slot namespace used by the stock
 * loader. Never accept a caller-supplied path, HQ, backup or wildcard. */
static int kb2915_slot_name(const char *name,const char *expected){
 if(!name)return 0;
 const char *leaf=name;
 for(const char *p=name;*p;p++)if(*p=='/')leaf=p+1;
 while(*expected&&*leaf==*expected){leaf++;expected++;}
 return !*leaf&&!*expected;
}
static int kb2915_remove_slot(A kernel,U era,A b){
 A cfg=ptr(kernel,0x168);
 if(!cfg||!era||!((A(*)(A,U))(b+0x19e810))(cfg,era))return 0;
 char expected[32];U at=append(expected,0,sizeof(expected),"conquest");
 at=number(expected,at,sizeof(expected),era);append(expected,at,sizeof(expected),".sav");
 KbSaveString2915 name=((KbSaveString2915(*)(A,U,U))(b+0x196490))(cfg,2,era);
 int ok=0;
 if(kb2915_slot_name(kb2915_save_str(&name),expected)){
  A fs=((A(*)(void))(b+0x16d2bc))(),resolve=fs?ptr(ptr(fs,0),0x18):0;
  if(resolve){
   KbSaveString2915 path=((KbSaveString2915(*)(A,KbSaveString2915*))resolve)(fs,&name);
   const char *target=kb2915_save_str(&path);
   if(kb2915_slot_name(target,expected))ok=((int(*)(const char*))(b+0x1587d0))(target)==0;
   kb2915_save_str_free(&path,b);
  }
 }
 kb2915_save_str_free(&name,b);return ok;
}
static void kb2915_save_delete(A k,A event,A scene){
 (void)event;A b=ui_base50();Kb2912 *s=st(b);KbSaveBrowser2915 *p=&s->saves;
 A kernel=k?k:ptr(scene,8);
 if(!p->open||!kb2915_save_context(s,scene,kernel)||p->selected>=p->count)return;
 KbSaveEntry2915 e=p->entry[p->selected];
 if(!e.era||(p->country&&word(scene,0x294)!=e.era))return;
 if(p->confirm_era)return;
 p->confirm_era=e.era;p->delete_failed=0;kb2915_save_labels(s,b);
}
static void kb2915_confirm_delete(A k,A event,A scene){
 (void)event;A b=ui_base50();Kb2912 *s=st(b);KbSaveBrowser2915 *p=&s->saves;
 A kernel=k?k:ptr(scene,8);
 if(!p->open||!p->confirm_era||!kb2915_save_context(s,scene,kernel)||p->selected>=p->count)return;
 KbSaveEntry2915 e=p->entry[p->selected];
 if(p->confirm_era!=e.era||(p->country&&word(scene,0x294)!=e.era))return;
 p->confirm_era=0;
 U round=0,status=kb2915_save_probe(kernel,e.era,&round);
 int ok=status==e.status&&round==e.round&&kb2915_remove_slot(kernel,e.era,b);
 kb2915_save_scan(s,p->country?word(scene,0x294):0,b);
 if(!ok){p->delete_failed=1;kb2915_save_labels(s,b);}
}
/* Uses the original stock load chain. NewGame=2 is a disk load; no fresh
 * campaign/world is manufactured, no currency/progress data is copied. */
static int kb2915_save_dispatch(Kb2912 *s,A scene,A kernel,U era,A b){
 if(!kb2915_save_context(s,scene,kernel)||kb2915_save_probe(kernel,era,0)!=1)return 0;
 A cfg=ptr(kernel,0x168);U country=s->saves.country;
 if(country&&word(scene,0x294)!=era)return 0;
 ((void(*)(A,U,U))(b+0x1968ac))(cfg,2,era);
 kb2915_save_hide(s,b);s->saves.form=0;s->saves.scene=0;s->saves.kernel=0;
 s->direct_start=0;
 if(country){
  /* Exact stock btn_load (0x2bd38c) preservation bit: Close must not
   * destroy the World that the following SceneBattle will initialize. */
  *(unsigned char*)(scene+0x298)=1;
  picker_forget(s);s->cty_anim.scene=0;s->cty_anim.form=0;s->cty_form=0;
 }else{
  *(U*)(scene+0x280)=era;s->selected_era=era;
  U ids[KB2915_SAVE_MAX],n=playable_ids(s,ids,KB2915_SAVE_MAX);
  for(U i=0;i<n&&i<KB2915_SAVE_MAX;i++)if(ids[i]==era){s->selected_slot=i;break;}
  kb2912_era_close(scene,b);
 }
 ((void(*)(A,U,U,U,const char*))(b+0x1d06d0))(kernel,2,0,2,"");
 return 1;
}
static void kb2915_save_load(A k,A event,A scene){
 (void)event;A b=ui_base50();Kb2912 *s=st(b);KbSaveBrowser2915 *p=&s->saves;
 A kernel=k?k:ptr(scene,8);
 if(!p->open||p->confirm_era||!kb2915_save_context(s,scene,kernel)||p->selected>=p->count)return;
 U era=p->entry[p->selected].era;
 if(p->entry[p->selected].status!=1||kb2915_save_dispatch(s,scene,kernel,era,b))return;
 /* File was deleted/replaced after listing: stay on the browser and
  * refresh rather than send an invalid request to the loading screen. */
 kb2915_save_scan(s,p->country?word(scene,0x294):0,b);
}
static void kb2915_load_current(A k,A event,A scene){
 (void)event;A b=ui_base50();Kb2912 *s=st(b);A kernel=k?k:ptr(scene,8);
 if(!kb2915_save_context(s,scene,kernel)||!s->saves.country||s->picker.mode)return;
 cty_finish_transition(scene,b);
 U era=word(scene,0x294);
 if(era&&kb2915_save_dispatch(s,scene,kernel,era,b))return;
 kb2915_save_scan(s,era,b);
}
static int kb2915_save_back(A scene,A kernel,A b){
 Kb2912 *s=st(b);if(!s->saves.open||!kb2915_save_context(s,scene,kernel))return 0;
 if(s->saves.confirm_era){s->saves.confirm_era=0;kb2915_save_labels(s,b);return 1;}
 kb2915_save_hide(s,b);return 1;
}
static void kb2915_save_bind(A scene,A b,int country){
 Kb2912 *s=st(b);KbSaveBrowser2915 *p=&s->saves;A f=ptr(scene,0x60);
 unsigned char *raw=(void*)p;for(U i=0;i<sizeof(*p);i++)raw[i]=0;
 p->scene=scene;p->form=f;p->kernel=ptr(scene,8);p->country=country?1:0;p->selected=~0u;
 if(!f||!child(f,"kb2915_save_overlay",b))return;
 popup_hit(child(f,"kb2915_save_overlay",b),0,f,b);
 if(country){bind(scene,"kb2912_cty_load",kb2915_load_current,b);bind(scene,"btn_load",kb2915_load_current,b);}
 else bind(scene,"btn_load",kb2915_save_open,b);
 bind(scene,"kb2915_save_close",kb2915_save_close,b);
 bind(scene,"kb2915_save_close_bg",kb2915_save_close,b);
 bind(scene,"kb2915_save_block",kb2915_save_noop,b);
 bind(scene,"kb2915_save_prev",kb2915_save_prev,b);
 bind(scene,"kb2915_save_next",kb2915_save_next,b);
 bind(scene,"kb2915_save_load",kb2915_save_load,b);
 bind(scene,"kb2915_save_delete",kb2915_save_delete,b);
 bind(scene,"kb2915_save_confirm",kb2915_confirm_delete,b);
#define SAVE_BIND2915(i) bind(scene,"kb2915_save_row_" #i,kb2915_save_pick##i,b)
 SAVE_BIND2915(0);SAVE_BIND2915(1);SAVE_BIND2915(2);SAVE_BIND2915(3);SAVE_BIND2915(4);SAVE_BIND2915(5);
#undef SAVE_BIND2915
}
