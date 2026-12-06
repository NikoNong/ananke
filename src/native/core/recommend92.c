/* Appointment advice retains stock eligibility and assignment. History is
 * a sort priority only, followed by troop suitability and stock order. */
#include "native_layout72.h"
#include "recommend_widgets106.h"
#include "recommend_countries2925.h"
#define RECOMMEND_STATE92 JL_RECOMMEND92
#define RECOMMEND_MAX92 8192u
#define RECOMMEND_PAGE92 6u
typedef struct { RP92 general,config; RU92 id,index; int score; RU92 ability; } RecommendRow92;
typedef struct {
 RP92 scene,kernel,form,manager,map,area,army,info,begin,end;
 RU92 count,page,opened,mask,status;
 RecommendRow92 rows[RECOMMEND_MAX92];
 char context[384],name[192],score[256],values[256],pageText[96];
 /* r95: shown = overlay currently up (Android back closes it first);
  * seen = non-empty rows in the stock list; taps = open presses. */
 RU92 shown,seen,taps;
 /* 2.9.30: stock chrome hidden while the guide is up. bit0/bit1 = stock
  * btn_prev/btn_next were visible, bit2 = window title was visible, bit3 =
  * saved, bit4 = stock close × (inner_winbtn_close) was visible (build2938).
  * Restored by chrome2930(s,0,b) on every path that drops the guide. */
 RU92 chrome,detailId08;
} RecommendState92;
_Static_assert(sizeof(RecommendState92)<=0x50000,"appointment guide state allocation");
extern RP92 ui_base50(void);
extern RU92 search_id48(void *);
extern const char *crownless_text92(const char *,RP92);
static RP92 p92(RP92 p,RU92 n){return *(RP92 *)(p+n)&0x00fffffffffffffful;}
static RU92 w92(RP92 p,RU92 n){return *(RU92 *)(p+n);}
static RecommendState92 *state92(RP92 b){return (void *)(b+RECOMMEND_STATE92);}
/* Android's allocator may tag callback args and object returns. Compare the
 * same address representation as p92; tags are not different identities. */
static RP92 clean157(RP92 p){return p&0x00fffffffffffffful;}
static int vector92(RP92 begin,RP92 end,RP92 cap,RU92 size){
 return end>=begin&&cap>=end&&!(begin%size)&&!(end%size)&&!(cap%size)&&
  (end-begin)/size<=RECOMMEND_MAX92&&(!end||begin>=65536);
}
static RP92 object92(RP92 k,const char *name,RP92 b){return clean157(((RP92 (*)(RP92,const char *))(b+0x1dd674))(k,name));}
RP92 child92(RP92 f,const char *name,RP92 b){return ((RP92 (*)(RP92,const char *))(b+0x2e51c4))(f,name);}
void show92(RP92 f,const char *name,int visible,RP92 b){
 RP92 c=child92(f,name,b);if(c)((void (*)(RP92,int))(b+0x2e5740))(c,visible);
}
void text92(RP92 f,const char *name,const char *value,RP92 b){
 RP92 c=child92(f,name,b);if(c)((void (*)(RP92,const char *))(b+0x2eb5b4))(c,value);
}
const char *string92(RP92 p){return *(unsigned char *)p&1?(const char *)p92(p,16):(const char *)(p+1);}
RU92 append92(char *dst,RU92 at,RU92 size,const char *src){
 if(!src)return at;
 while(*src){
  unsigned char c=*src;RU92 n=c<128?1:(c&0xe0)==0xc0?2:(c&0xf0)==0xe0?3:(c&0xf8)==0xf0?4:1;
  if(at+n>=size)break;
  for(RU92 j=0;j<n;j++){if(!src[j]){dst[at]=0;return at;}dst[at++]=src[j];}src+=n;
 }
 dst[at]=0;return at;
}
RU92 number92(char *dst,RU92 at,RU92 size,RU92 value){
 char digits[11];RU92 n=0;do{digits[n++]=(char)('0'+value%10);value/=10;}while(value&&n<10);
 while(n&&at+1<size)dst[at++]=digits[--n];dst[at]=0;return at;
}
void widget92(char *dst,const char *prefix,RU92 index){
 RU92 at=append92(dst,0,48,prefix);at=number92(dst,at,48,index);append92(dst,at,48,"_92");
}
static int locked92(RP92 scene,RU92 id){
 RP92 begin=p92(scene,0x288),end=p92(scene,0x290),cap=p92(scene,0x298);
 if(!vector92(begin,end,cap,4))return 1;
 for(RP92 at=begin;at<end;at+=4)if(*(RU92 *)at==id)return 1;
 return 0;
}
static RP92 owned92(RP92 manager,RU92 id,RP92 b){return clean157(((RP92 (*)(RP92,RU92))(b+0x1c8d58))(manager,id));}
static int candidate177(RP92 scene,RP92 manager,RP92 general,RP92 b,RU92 *id){
 (void)scene;if(!general||general<65536||(general&7))return 0;
 *id=search_id48((void *)general);
 return *id&&owned92(manager,*id,b)==general&&p92(general,0x78);
}
static int eligible92(RP92 scene,RP92 manager,RP92 general,RP92 b,RU92 *id){
 return candidate177(scene,manager,general,b,id)&&!locked92(scene,*id);
}
/* Use the high index bit for the ranking key, never for stock indexing. */
#define LOCAL2925 0x80000000u
#define INDEX177(r) ((r)->index&~LOCAL2925)
int historical_fit2925(RU92 key,RU92 id){
 RU92 lo=0,hi=sizeof(historical2925)/sizeof(*historical2925);
 while(lo<hi){
  RU92 mid=(lo+hi)/2,realm=historical2925[mid][0],person=historical2925[mid][1];
  if(realm<key||(realm==key&&person<id))lo=mid+1;else hi=mid;
 }
 return lo<sizeof(historical2925)/sizeof(*historical2925)&&historical2925[lo][0]==key&&historical2925[lo][1]==id;
}
static int better92(const RecommendRow92 *a,const RecommendRow92 *b){
 if((a->index^b->index)&LOCAL2925)return (a->index&LOCAL2925)!=0;
 return a->score>b->score||(a->score==b->score&&INDEX177(a)<INDEX177(b));
}
/* Worst-first heap followed by extraction gives deterministic descending
 * scores; equal scores keep the original list order, including same-ID rows. */
static void sift92(RecommendRow92 *rows,RU92 count,RU92 root){
 for(;;){RU92 c=root*2+1;if(c>=count)return;
  if(c+1<count&&better92(rows+c,rows+c+1))c++;
  if(!better92(rows+root,rows+c))return;
  RecommendRow92 t=rows[root];rows[root]=rows[c];rows[c]=t;root=c;
 }
}
static void sort92(RecommendRow92 *rows,RU92 count){
 for(RU92 i=count/2;i;i--)sift92(rows,count,i-1);
 for(RU92 i=count;i>1;i--){RecommendRow92 t=rows[0];rows[0]=rows[i-1];rows[i-1]=t;sift92(rows,i-1,0);}
}
/* Called only by the original scene's engine-thread button callback. */
int recommend_collect92(RP92 scene,RP92 kernel,RP92 b){
 scene=clean157(scene);kernel=clean157(kernel);
 RecommendState92 *s=state92(b);s->count=0;s->status=4;s->seen=0;
 s->map=s->area=s->army=s->info=0;s->mask=0;
 if(!scene||!kernel||p92(scene,8)!=kernel||!p92(scene,0x60))return 0;
 s->scene=scene;s->kernel=kernel;s->form=p92(scene,0x60);s->manager=p92(scene,0x2b0);
 s->begin=p92(scene,0x270);s->end=p92(scene,0x278);
 if(!s->manager||!vector92(s->begin,s->end,p92(scene,0x280),8))return 0;
 s->map=object92(kernel,"Map",b);s->area=s->map?p92(s->map,0x60):0;s->army=s->area?p92(s->area,0x128):0;
 s->info=s->army?p92(s->army,8):0;s->status=2;
 if(!s->info||p92(s->army,0xd0)!=s->area||p92(s->area,0x1d0)!=s->map)return 0;
 s->mask=((RU92 (*)(RP92))(b+0x6f0070c))(s->info);
 if(!s->mask||(s->mask&~0x1feu))return 0;
 s->status=6;
 RP92 country=p92(s->army,0x28),countryDefinition=country?p92(country,8):0;
 RP92 world=countryDefinition?object92(kernel,"Battle",b):0;
 RU92 era=world&&w92(world,0x1f4)==2?w92(world,0x1f8):0,cid=countryDefinition?w92(countryDefinition,0):0;
 RU92 realm=era&&era<=31&&cid<1024?(era<<10)|cid:0;
 for(RP92 at=s->begin;at<s->end;at+=8){
  RP92 g=p92(at,0);RU92 id;
  if(!g)continue;
  s->seen++;
  if(!eligible92(scene,s->manager,g,b,&id))continue;
  RU92 local=realm&&historical_fit2925(realm,id)?LOCAL2925:0;
  RP92 cfg=p92(g,0x78);RU92 ability=((RU92 (*)(RP92))(b+0x6f13658))(cfg);
  if(!ability||ability>=65536||!p92(b+0x6f9a050,ability*8))continue;
  int score=((int (*)(RP92,RP92))(b+0x6f00cc8))(g,s->info);
  if(score<0||score>200)continue;
  s->rows[s->count++]=(RecommendRow92){g,cfg,id,(RU92)((at-s->begin)/8)|local,score,ability};
 }
 /* r95: 3 = the list is empty; 5 = only non-appointable entries (for
  * example a campaign stage's generic commanders). */
 sort92(s->rows,s->count);s->status=s->count?1:s->seen?5:3;return (int)s->count;
}
static const char ability_names92[][16]={"","步兵","骑兵","弓兵","器械","火枪","火炮","要塞","舰船"};
static const char attr_names92[][16]={"统率 ","武力 ","内政 ","学识 ","魅力 "};
static RU92 combination92(char *dst,RU92 at,RU92 size,RU92 mask){
 RU92 used=0;for(RU92 i=1;i<=8;i++)if(mask&(1u<<i)){
  if(used++)at=append92(dst,at,size,"＋");at=append92(dst,at,size,ability_names92[i]);
 }return at;
}
static int current92(RecommendState92 *s,RP92 scene,RP92 kernel,RP92 b){
 scene=clean157(scene);kernel=clean157(kernel);
 if(!s->opened||scene!=s->scene||kernel!=s->kernel||p92(scene,8)!=kernel||p92(scene,0x60)!=s->form||
    p92(scene,0x270)!=s->begin||p92(scene,0x278)!=s->end||p92(scene,0x2b0)!=s->manager)return 0;
 RP92 map=object92(kernel,"Map",b);if(map!=s->map||!map||p92(map,0x60)!=s->area)return 0;
 return p92(s->area,0x128)==s->army&&p92(s->army,8)==s->info&&p92(s->army,0xd0)==s->area;
}
static int row_current92(RecommendState92 *s,const RecommendRow92 *row,RP92 b){
 RU92 id;
 return s->begin+INDEX177(row)*8<s->end&&p92(s->begin+INDEX177(row)*8,0)==row->general&&
  candidate177(s->scene,s->manager,row->general,b,&id)&&id==row->id&&p92(row->general,0x78)==row->config;
}
/* 2.9.30: the guide pages with the edge arrows btn_recommend_prev92/next92,
 * which sit exactly where the stock btn_prev/btn_next of form_selectgeneral
 * sit. While the guide is up the stock arrows (they page the hidden stock
 * list) and the window title (drawn across the guide header) are hidden.
 * build2938: the stock close × of the TmpWindow is hidden too; it sat on top
 * of the guide over 配将建议 and took its taps (hidden widgets take no taps). */
#define PRESENT2930 __attribute__((noinline,section(".textpresentation2928")))
#define PRESENT_READ2930 __attribute__((section(".ropresentation2928")))
static const char stock_prev2930[] PRESENT_READ2930="btn_prev",stock_next2930[] PRESENT_READ2930="btn_next",
 window_title2930[] PRESENT_READ2930="lbl_window_title",guide_prev2930[] PRESENT_READ2930="btn_recommend_prev92",
 guide_next2930[] PRESENT_READ2930="btn_recommend_next92",window_close2938[] PRESENT_READ2930="inner_winbtn_close";
static PRESENT2930 int visible2930(RP92 f,const char *name,RP92 b){RP92 c=child92(f,name,b);return c&&*(unsigned char *)(c+0x154);}
static PRESENT2930 void chrome2930(RecommendState92 *s,int open,RP92 b){
 RP92 f=s->form;if(!f)return;
 if(open){
  if(!(s->chrome&8u))s->chrome=8u|(visible2930(f,stock_prev2930,b)?1u:0)|(visible2930(f,stock_next2930,b)?2u:0)|
   (visible2930(f,window_title2930,b)?4u:0)|(visible2930(f,window_close2938,b)?16u:0);
  show92(f,stock_prev2930,0,b);show92(f,stock_next2930,0,b);show92(f,window_title2930,0,b);
  show92(f,window_close2938,0,b);return;
 }
 show92(f,guide_prev2930,0,b);show92(f,guide_next2930,0,b);
 if(s->chrome&8u){show92(f,stock_prev2930,(s->chrome&1u)!=0,b);show92(f,stock_next2930,(s->chrome&2u)!=0,b);
  show92(f,window_title2930,(s->chrome&4u)!=0,b);show92(f,window_close2938,(s->chrome&16u)!=0,b);}
 s->chrome=0;
}
static void render92(RecommendState92 *s,RP92 b){
 RU92 pages=(s->count+RECOMMEND_PAGE92-1)/RECOMMEND_PAGE92;if(!pages)pages=1;
 if(s->page>=pages)s->page=pages-1;
 char key[48];for(RU92 i=0;i<RECOMMEND_PAGE92;i++){
  RU92 at=s->page*RECOMMEND_PAGE92+i;widget92(key,"card_recommend",i);show92(s->form,key,at<s->count,b);
  if(at>=s->count)continue;
  RecommendRow92 *row=s->rows+at;
  const char *name=crownless_text92(string92(row->config+8),b);
  append92(s->name,0,sizeof(s->name),name);widget92(key,"lbl_recommend_name",i);text92(s->form,key,s->name,b);
  RU92 pos=append92(s->score,0,sizeof(s->score),"适性 ");pos=number92(s->score,pos,sizeof(s->score),row->score/10);
  pos=append92(s->score,pos,sizeof(s->score),".");pos=number92(s->score,pos,sizeof(s->score),row->score%10);
  pos=append92(s->score,pos,sizeof(s->score),"/20 · ");combination92(s->score,pos,sizeof(s->score),s->mask);
  widget92(key,"lbl_recommend_score",i);text92(s->form,key,s->score,b);
  pos=0;for(RU92 j=0;j<5;j++){
   if(j)pos=append92(s->values,pos,sizeof(s->values),j==3?"\n":"  ");
   pos=append92(s->values,pos,sizeof(s->values),attr_names92[j]);
   int value=((int (*)(RU92,RU92))(b+0x6f0a820))(row->ability,j);
   if(value<0||value>1000)pos=append92(s->values,pos,sizeof(s->values),"—");
   else pos=number92(s->values,pos,sizeof(s->values),(value+5)/10);
  }
  widget92(key,"lbl_recommend_values",i);text92(s->form,key,s->values,b);
  {widget92(key,"btn_recommend_select",i);show92(s->form,key,1,b);
   widget92(key,"btn_recommend_select_off",i);show92(s->form,key,0,b);
   widget92(key,"lbl_recommend_busy",i);show92(s->form,key,0,b);}
 }
 RU92 pos=append92(s->pageText,0,sizeof(s->pageText),"第 ");pos=number92(s->pageText,pos,sizeof(s->pageText),s->page+1);
 pos=append92(s->pageText,pos,sizeof(s->pageText)," / ");pos=number92(s->pageText,pos,sizeof(s->pageText),pages);
 append92(s->pageText,pos,sizeof(s->pageText)," 页");text92(s->form,"lbl_recommend_page92",s->pageText,b);
 show92(s->form,"btn_recommend_prev92",s->page>0,b);show92(s->form,"btn_recommend_next92",s->page+1<pages,b);
 text92(s->form,"lbl_recommend_status92",s->count?"":s->status==2?"请先选择需要任命将领的部队。":
  s->status==4?"选将列表已变化或界面尚未就绪，请关闭后重新打开。":
  s->status==5?"这支部队当前没有可任命的闲置总部将领。":"当前没有可推荐的已拥有将领。",b);
}
static void context177(RecommendState92 *s,RP92 b){
 RU92 at=append92(s->context,0,sizeof(s->context),"当前部队：");
 at=append92(s->context,at,sizeof(s->context),s->info?crownless_text92(string92(s->info+8),b):"未选择");
 at=append92(s->context,at,sizeof(s->context),"\n本国历史将领优先，同组按部队适性排序，");
 at=number92(s->context,at,sizeof(s->context),s->count);append92(s->context,at,sizeof(s->context)," 位将领可供选择。");
 text92(s->form,"lbl_recommend_context92",s->context,b);
}
static void open92(RP92 k,RP92 element,RP92 scene){
 k=clean157(k);scene=clean157(scene);
 /* r95: every tap opens the guide. Even when the list cannot be read yet the
  * overlay comes up and its status line explains why. */
 (void)element;RP92 b=ui_base50();if(scene<0x10000||(scene&7)||!p92(scene,0x60))return;
 RecommendState92 *s=state92(b);s->detailId08=0;s->opened=0;s->page=0;
 RP92 form=p92(scene,0x60);
 if(s->scene!=scene || s->kernel!=k || s->form!=form)s->chrome=0;
 s->scene=scene;s->kernel=k;s->form=form;
 recommend_collect92(scene,k,b);s->opened=1;s->form=p92(scene,0x60);s->taps++;
 /* R177G2 */chrome2930(s,1,b);context177(s,b);render92(s,b);show92(s->form,"gbox_recommend92",1,b);
 s->shown=1;
}
static void close92(RP92 k,RP92 element,RP92 scene){
 k=clean157(k);scene=clean157(scene);
 (void)element;RP92 b=ui_base50();RecommendState92 *s=state92(b);
 if(s->scene==scene&&s->kernel==k&&p92(scene,0x60)==s->form){show92(s->form,"gbox_recommend92",0,b);chrome2930(s,0,b);s->detailId08=0;s->opened=0;s->shown=0;}
}
static void stale92(RP92 k,RP92 scene,RP92 b){
 k=clean157(k);scene=clean157(scene);
 RecommendState92 *s=state92(b);
 if(s->scene!=scene||s->kernel!=k||p92(scene,0x60)!=s->form)return;
 s->detailId08=0;s->count=0;s->page=0;s->status=4;s->opened=0;render92(s,b);
}
static void page92(RP92 k,RP92 scene,int delta){
 k=clean157(k);scene=clean157(scene);
 RP92 b=ui_base50();RecommendState92 *s=state92(b);if(!current92(s,scene,k,b)){stale92(k,scene,b);return;}
 RU92 pages=(s->count+RECOMMEND_PAGE92-1)/RECOMMEND_PAGE92;
 s->detailId08=0;
 if(delta<0&&s->page)s->page--;
 if(delta>0&&s->page+1<pages)s->page++;
 render92(s,b);
}
static void prev92(RP92 k,RP92 e,RP92 scene){(void)e;page92(k,scene,-1);}
static void next92(RP92 k,RP92 e,RP92 scene){(void)e;page92(k,scene,1);}
int recommend_detail92(RP92 k,RP92 scene,RU92 card,RP92 b){
 k=clean157(k);scene=clean157(scene);
 RecommendState92 *s=state92(b);RU92 index=s->page*RECOMMEND_PAGE92+card;
 if(card>=RECOMMEND_PAGE92||index>=s->count||!current92(s,scene,k,b)||!row_current92(s,s->rows+index,b))return 0;
 s->detailId08=s->rows[index].id;
 if(open_general_info106(k,s->rows[index].general,b))return 1;
 s->detailId08=0;return 0;
}
int open_general_info106(RP92 k,RP92 general,RP92 b){
 unsigned char params[0x130] __attribute__((aligned(16)));
 ((void (*)(void *))(b+0x36c8d8))(params);
 RP92 (*append)(void *,int,int)=(void *)p92(p92((RP92)params,0),0x88);
 RP92 mode=append(params,0,4),value=mode?append(params,8,8):0;
 if(mode&&value){*(RU92 *)(mode+8)=0;*(RP92 *)(value+8)=general;
  ((void (*)(RP92,const char *,void *))(b+0x1df654))(k,"SceneGeneralInfo",params);
 }
 ((void (*)(void *))(b+0x36c944))(params);return mode&&value;
}
/* R177G: 选择 = 把该行将领 ID 写入原版「当前选中」scene+0x26c，再调用原版 btn_select_general 回调 0x259418。
 * 打开后被别处占用（锁定表新增）则刷新列表，不调用。 */
static int select177(RP92 rk,RP92 e,RP92 rscene,RU92 card,RP92 b){
 RP92 k=clean157(rk),scene=clean157(rscene);
 RecommendState92 *s=state92(b);RU92 index=s->page*RECOMMEND_PAGE92+card;
 if(card>=RECOMMEND_PAGE92||index>=s->count||!current92(s,scene,k,b)||!row_current92(s,s->rows+index,b))return 0;
 RecommendRow92 *row=s->rows+index;
 if(locked92(scene,row->id)){recommend_collect92(scene,k,b);context177(s,b);render92(s,b);return 1;}  /* R177G2 */
 *(RU92 *)(scene+0x26c)=row->id;
 chrome2930(s,0,b);s->detailId08=0;s->opened=0;s->shown=0;
 ((void (*)(RP92,RP92,RP92))(b+0x259418))(rk,e,rscene);
 return 1;
}
#define SELECT177(N) static void select##N##177(RP92 k,RP92 e,RP92 sc){RP92 b=ui_base50();if(!select177(k,e,sc,N,b))stale92(k,sc,b);}
SELECT177(0) SELECT177(1) SELECT177(2) SELECT177(3) SELECT177(4) SELECT177(5)
static PRESENT2930 void missing08(RP92 k,RP92 scene,RP92 b){
 RecommendState92 *s=state92(b);s->detailId08=0;
 if(current92(s,scene,k,b)){
  recommend_collect92(scene,k,b);context177(s,b);render92(s,b);
 }else stale92(k,scene,b);
}
/* Consume one detail return only on its original list and unit. The stock
 * roster may be rebuilt or re-sorted while the general sheet is above it. */
static PRESENT2930 int resume08(RecommendState92 *s,RP92 scene,RP92 form,RP92 b){
 RU92 id=s->detailId08;s->detailId08=0;
 if(!id||!form||s->scene!=scene||p92(scene,8)!=s->kernel||p92(scene,0x2b0)!=s->manager)return 0;
 RP92 map=object92(s->kernel,"Map",b);
 if(!map||map!=s->map||p92(map,0x60)!=s->area||!s->area||p92(s->area,0x128)!=s->army||
    !s->army||p92(s->army,8)!=s->info||p92(s->army,0xd0)!=s->area)return 0;
 if(s->form!=form)s->chrome=0;
 recommend_collect92(scene,s->kernel,b);
 for(RU92 i=0;i<s->count;i++)if(s->rows[i].id==id){s->page=i/RECOMMEND_PAGE92;break;}
 s->opened=1;s->shown=1;chrome2930(s,1,b);context177(s,b);render92(s,b);
 show92(form,"gbox_recommend92",1,b);return 1;
}
#define INFO92(N) static void info##N##92(RP92 k,RP92 e,RP92 s){(void)e;RP92 b=ui_base50();if(!recommend_detail92(k,s,N,b))missing08(k,s,b);}
INFO92(0) INFO92(1) INFO92(2) INFO92(3) INFO92(4) INFO92(5)
void recommend_bind92(RP92 scene,RP92 b){
 scene=clean157(scene);
 if(!scene)return;
 void (*bind)(RP92,int,const char *,void (*)(RP92,RP92,RP92))=(void *)(b+0x1e5ba0);
 bind(scene,0,"btn_recommend_open92",open92);bind(scene,0,"btn_recommend_close92",close92);
 bind(scene,0,"btn_recommend_mask92",close92);bind(scene,0,"btn_recommend_prev92",prev92);bind(scene,0,"btn_recommend_next92",next92);
 bind(scene,0,"btn_recommend_info0_92",info092);bind(scene,0,"btn_recommend_info1_92",info192);
 bind(scene,0,"btn_recommend_info2_92",info292);bind(scene,0,"btn_recommend_info3_92",info392);
 bind(scene,0,"btn_recommend_info4_92",info492);bind(scene,0,"btn_recommend_info5_92",info592);
 bind(scene,0,"btn_recommend_select0_92",select0177);bind(scene,0,"btn_recommend_select1_92",select1177);  /* R177G */
 bind(scene,0,"btn_recommend_select2_92",select2177);bind(scene,0,"btn_recommend_select3_92",select3177);
 bind(scene,0,"btn_recommend_select4_92",select4177);bind(scene,0,"btn_recommend_select5_92",select5177);
 RecommendState92 *s=state92(b);
 RP92 form=p92(scene,0x60);
 if(resume08(s,scene,form,b))return;
 /* The engine can re-bind the same window after resuming or resizing it. */
 if(form && s->scene==scene && s->form==form && (s->chrome&8u))chrome2930(s,0,b);
 s->opened=0;s->shown=0;s->chrome=0;
 if(form){show92(form,"gbox_recommend92",0,b);show92(form,guide_prev2930,0,b);show92(form,guide_next2930,0,b);}
}
/* r95: Android back closes the open guide first (returns 1 when consumed). */
int recommend_back95(RP92 scene,RP92 kernel,RP92 b){
 scene=clean157(scene);kernel=clean157(kernel);
 RecommendState92 *s=state92(b);
 if(!s->shown)return 0;
 if(s->scene!=scene||s->kernel!=kernel||!s->form||p92(scene,0x60)!=s->form)return 0;
 RP92 box=child92(s->form,"gbox_recommend92",b);
 if(!box||!*(unsigned char *)(box+0x154)){chrome2930(s,0,b);s->shown=0;return 0;}
 show92(s->form,"gbox_recommend92",0,b);chrome2930(s,0,b);s->detailId08=0;s->opened=0;s->shown=0;return 1;
}
