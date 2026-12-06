/* The warehouse and the general roster share this overlay. Only an explicit
 * equip goes through the stock skin toggle; browsing never constructs a General. */
#include "goldskin2928.h"
#include "skin_catalog_art2926.h"
#include "save_sync.h"

#define WARD_CAP 256u
#define WARD_ART_COUNT (sizeof(wardrobe_art)/sizeof(*wardrobe_art))
typedef unsigned WU;
typedef struct {WU id,owner;} WardSkin;
typedef struct {WU count,owners,who[WARD_CAP]; WardSkin skin[WARD_CAP];} WardBook;
typedef struct {WU n,*ids,*owners;unsigned char *owned,*active;} WardRegistry;
enum { W_PAPER,W_TITLE,W_ALL,W_OWN,W_LOCK,W_CLOSE,W_EMPTY,W_PREV,W_PAGES,W_NEXT,
       W_MAT,W_PORTRAIT,W_HERO,W_VARIANT,W_STATUS,W_OLDER,W_NEWER,W_WEAR,W_TRAIT,W_TRAIT_CARD,W_TRAIT_NAME,W_TRAIT_INFO,W_TRAIT_BACK,W_SOURCE,W_PAY,W_HERO_PLATE,W_EPITHET,W_TOTAL };
#include "wardrobe_traits2925.h"
#include "ward_sources2925.h"
static const char ward_keys[][18]={"paper","title","all","owned","locked","close","empty","prev","pages","next",
    "mat","preview","hero","variant","status","older","newer","wear","trait","traitcard","traitname","traitinfo","traitback","source","pay","hero_plate","epithet"};
typedef struct {A button,photo,name,status,edge;WU owner;} WardCard;
typedef struct {
 A form,panel,entry,part[W_TOTAL]; WardCard card[6];
 WU page,filter,owner,skin,slots,dirty,open,lang,pressed,finger,feedback,traitsOpen;
 float pressX,pressY,left,top,w,h;
} WardScreen;
#define WARD_STATE (JL_MUSIC_SHUFFLE2922+0x1800ul)
#define WARD_ACTIVE_DRIVER (WARD_STATE+3*sizeof(WardScreen))
_Static_assert(WARD_ACTIVE_DRIVER+sizeof(A)<=JL_ACQUISITION2928,"Wardrobe state fits the GUI reservation");
extern unsigned search_id48(void*);
extern __attribute__((visibility("hidden"))) void wardrobe_stock_toggle2926(WU,A,WardRegistry*,A);
static A ward_ptr(A obj,WU off){return obj?*(A*)(clean(obj)+off):0;}
static void ward_copy(char*out,const char*src,unsigned cap){
 if(!cap)return;unsigned n=0;while(src[n]&&n+1<cap){out[n]=src[n];n++;}out[n]=0;
}
static char *ward_append(char*p,char*end,const char*s){while(*s&&p<end)*p++=*s++;*p=0;return p;}
static char *ward_number(char*p,char*end,WU x){char v[12];WU i=0;do{v[i++]=(char)('0'+x%10);x/=10;}while(x);while(i&&p<end)*p++=v[--i];*p=0;return p;}
static void ward_pair(char*buf,WU a,WU c){char *p=ward_number(buf,buf+30,a);p=ward_append(p,buf+30," / ");ward_number(p,buf+30,c);}
static A ward_find(A parent,const char*key,A b){char id[40]="wardrobe_";ward_copy(id+9,key,sizeof(id)-9);return find165(b,parent,id);}
static void ward_text(A w,const char*s,A b){if(w)((void(*)(A,const char*))(b+0x2eb5b4))(w,s);}
static void ward_caption(A w,const char*s,A b){
 if(w)ward_text(ward_ptr(w,0x120),s,b);
}
static int ward_show(A w,int show,A b){
 if(!w||!!*(unsigned char*)(clean(w)+0x154)==!!show)return 0;
 ((void(*)(A,int))(b+0x2e5740))(w,show);return 1;
}
static void ward_rect(A w,float x,float y,float width,float height,A b){
 if(w){tb_size2925(w,width,height,b);tb_margin2925(w,x,y,0,0,b);}
}
extern void officer_preview2927(A,WU,WU,A);
/* WARD_EPITHET2927: presentation uses preview identity; list uses worn state. */
extern const char *officer_epithet2927(unsigned,int);
extern const char *officer_base_title2927(unsigned,unsigned long);
static WardRegistry ward_registry(A b){
 WardRegistry r={*(WU*)(b+0x15b0000),*(WU**)(b+0x1e40050),*(WU**)(b+0x1e40058),
                   *(unsigned char**)(b+0x1e40060),*(unsigned char**)(b+0x1e40068)};
 if(r.n>WARD_CAP||!r.ids||!r.owners||!r.owned||!r.active)r.n=0;
 return r;
}
static int ward_index(WardRegistry*r,WU who,WU id){
 for(WU i=0;i<r->n;i++)if(r->owners[i]==who&&r->ids[i]==id)return (int)i;
 return -1;
}
static WU ward_active(WardRegistry*r,WU who){
 for(WU i=0;i<r->n;i++)if(r->owners[i]==who&&r->owned[i]&&r->active[i])return r->ids[i];
 return 0;
}
static const WardArt *ward_art(WU id){
 const WardArt *extended=gold_field2928(id,GS_ART2928,0);if(extended)return extended;
 int lo=0,hi=(int)WARD_ART_COUNT-1;while(lo<=hi){int mid=(lo+hi)/2;
  if(wardrobe_art[mid].id==id)return &wardrobe_art[mid];if(wardrobe_art[mid].id<id)lo=mid+1;else hi=mid-1;}
 return 0;
}
static void ward_add(WardBook*t,WU who,WU id){
 if(!id||!who||who==id||t->count>=WARD_CAP)return;
 for(WU i=0;i<t->count;i++)if(t->skin[i].id==id)return;
 t->skin[t->count++]=(WardSkin){id,who};
 WU i=0;while(i<t->owners&&t->who[i]<who)i++;
 if(i<t->owners&&t->who[i]==who)return;
 for(WU j=t->owners;j>i;j--)t->who[j]=t->who[j-1];t->who[i]=who;t->owners++;
}
static void ward_book(WardBook*t,WardRegistry*r){
 t->count=t->owners=0;
 for(WU i=0;i<r->n;i++)ward_add(t,r->owners[i],r->ids[i]);
 for(WU i=0;i<WARD_ART_COUNT;i++)ward_add(t,wardrobe_art[i].owner,wardrobe_art[i].id);
 for(WU i=65009;i<=65025;i++){WU owner=gold_owner2928(i);if(owner)ward_add(t,owner,i);}
}
static A ward_general(A k,WU who){
 A hq=ward_ptr(ward_ptr(k,0x2f8),0x70),m=ward_ptr(hq,0x80),mgr=ward_ptr(m,0x10);
 A end=clean(ward_ptr(m,0x18)),first=clean(mgr);
 if(!first||end<first||(end-first)%8||(end-first)/8>8192)return 0;
 for(WU i=0;i<(end-first)/8;i++){
  A g=((A*)mgr)[i];if(g&&search_id48((void*)g)==who)return g;
 }
 return 0;
}
static WU ward_variants(WardBook*t,WardRegistry*r,WU who,WU filter,WU*out,WU*have,WU*total){
 WU n=0;*total=*have=0;
 for(WU i=0;i<t->count;i++)if(t->skin[i].owner==who){
  WU id=t->skin[i].id;int ix=ward_index(r,who,id),owned=ix>=0&&r->owned[ix];
  (*total)++;*have+=owned;
  if(!filter||(filter==1)==!!owned){if(out)out[n]=id;n++;}
 }
 return n;
}
static A ward_def(A k,WU id,A b){
 A cfg=ward_ptr(k,0x168);return cfg?((A(*)(A,WU))(b+0x19c590))(cfg,id):0;
}
static const char *ward_string(A object,unsigned off){
 if(!object)return "";A p=clean(object)+off;return *(unsigned char*)p&1?(const char*)ward_ptr(p,16):(const char*)(p+1);
}
static const char *ward_name(WU id,int en,A k,A b){
 const WardArt*a=ward_art(id);if(a)return en?a->en:a->zh;
 A def=ward_def(k,id,b);const char*s=ward_string(def,0x38);
 return *s?s:(en?"Appearance":"将领造型");
}
static void ward_picture(A w,WU id,float x,float y,float width,float height,A k,A b){
 if(!w)return;const WardArt*a=ward_art(id);char fallback[192]="image/generalphoto/";const char*path="";
 float ratio=1.f;
 if(a){path=a->path;ratio=(float)a->w/a->h;}
 else if(id){const char*photo=ward_string(ward_def(k,id,b),0x38);char*p=fallback+19,*lim=fallback+sizeof(fallback)-6;
  if(*photo){p=ward_append(p,lim,photo);ward_append(p,lim+4,".png");path=fallback;}}
 float dw=width,dh=width/ratio;if(dh>height){dh=height;dw=height*ratio;}
 ward_rect(w,x+(width-dw)*.5f,y+(height-dh)*.5f,dw,dh,b);
 A *cached=(A*)(clean(w)+0x1a0);if(*cached!=(A)id){
  ((void(*)(A,const char*))(b+0x2ea57c))(w,path);*cached=id;
 }
 ward_show(w,id!=0,b);
}
/* The stock controller passes its General, kernel and optional portrait viewer
 * at fixed positions. The private fields follow those positions. */
typedef struct {
 A tag,kernel;unsigned char reserved[0x288-16];A general;
 unsigned char padding[0x2d8-0x290];A viewer;
 char target[1024],temporary[1056];int opened;
} WardDriver;
_Static_assert(__builtin_offsetof(WardDriver,general)==0x288&&__builtin_offsetof(WardDriver,viewer)==0x2d8,"skin controller ABI");
static A ward_open(A b,const char*name,const char*mode){
 return ((A(*)(const char*,const char*))(b+0x15e660))(name,mode);
}
/* Only the gallery controller's writer is redirected. Other stock operations
 * use the same resolved path and mode they supplied before this feature. */
__attribute__((used)) A wardrobe_open_file2926(const char*path,const char*mode,WardDriver*caller,A b){
 A active=__atomic_load_n((A*)(b+WARD_ACTIVE_DRIVER),__ATOMIC_ACQUIRE);
 if(!active||active!=(A)caller||mode[0]!='w')return ward_open(b,path,mode);
 unsigned n=0;
 while(n<sizeof(caller->target)&&path[n])n++;
 if(!n||n==sizeof(caller->target))return 0;
 ward_copy(caller->target,path,sizeof(caller->target));
 ward_copy(caller->temporary,path,sizeof(caller->temporary));
 ward_copy(caller->temporary+n,".wardrobe.tmp",sizeof(caller->temporary)-n);
 A file=ward_open(b,caller->temporary,mode);caller->opened=file!=0;
 return file;
}
static int ward_matches(A f,WardRegistry*r,A b){
 unsigned h[4],rows[WARD_CAP][2];
 A(*read)(void*,A,A,A)=(void*)(b+0x15f3d0);
 if(read(h,1,16,f)!=16||h[0]!=0x324e4b53u||h[1]!=4||h[2]!=r->n||
    read(rows,1,8*r->n,f)!=8*r->n)return 0;
 WU sum=h[0]^h[1]^h[2];
 for(WU i=0;i<r->n;i++){
  WU flags=(WU)r->owned[i]|((WU)r->active[i]<<1);
  if(rows[i][0]!=r->ids[i]||rows[i][1]!=flags)return 0;
  sum^=rows[i][0]^flags;
 }
 return sum==h[3];
}
static int ward_commit(WardDriver*d,WardRegistry*r,A b){
 if(!d->opened)return 0;
 A f=ward_open(b,d->temporary,"r+b");if(!f)return 0;
 int ok=ward_matches(f,r,b);
 if(ok){
  int fd=((int(*)(A))(b+0x161220))(f);
  ok=save_sync_fd((long(*)(long))(b+0x175a46c),fd)==0;
 }
 if(((int(*)(A))(b+0x163740))(f))ok=0;
 return ok&&((int(*)(const char*,const char*))(b+0x157560))(d->temporary,d->target)==0;
}
#include "ward_acquire2925.h"
static A gold_ward_general2928(A k,WU who,A b){
 A g=ward_general(k,who);return g?g:gold_local_actor2928(k,who,b);
}
static const char *gold_price_text2928(A k,WU id,int en,A b){
 if(id>=65017u&&id<=65025u&&!gold_local_actor2928(k,gold_owner2928(id),b))return 0;
 return ward_price_text2925(id,en);
}
__attribute__((used)) int wardrobe_equip2926(A k,WU who,WU id,A b){
 WardRegistry r=ward_registry(b);A g=ward_general(k,who),local=0,pose=0;
 if(id==65025u)return 0;
 if(!g){g=gold_local_actor2928(k,who,b);local=g;}
 if(!g||!r.n||!ward_ptr(g,0x78)||!ward_ptr(k,0x168))return 0;
 WU old=ward_active(&r,who);if(id==old)return 1;
 int slot=ward_index(&r,who,id?id:old);if(slot<0||!r.owned[slot])return 0;
 if(id){A d=ward_def(k,id,b);if(!d||!((int(*)(A,A))(b+0xae8000))(g,d))return 0;}
 if(local){pose=gold_prepare_pose2928(k,g,who,id,b);if(!pose)return 0;}
 else if(!((int(*)(A))(b+0x1e4a000))(g))return 0;
 WardDriver driver;driver.tag=(A)wardrobe_stock_toggle2926;driver.kernel=k;driver.general=g;driver.viewer=0;
 driver.temporary[0]=0;driver.opened=0;
 A *writer=(A*)(b+WARD_ACTIVE_DRIVER),idle=0;
 if(!__atomic_compare_exchange_n(writer,&idle,(A)&driver,0,__ATOMIC_ACQ_REL,__ATOMIC_RELAXED))return -1;
 wardrobe_stock_toggle2926(slot,(A)&driver,&r,b);
 int ok=ward_active(&r,who)==id&&ward_commit(&driver,&r,b);
 if(!ok){
  WU current=ward_active(&r,who);
  if(current!=old){
   int undo=ward_index(&r,who,old?old:current);
   if(undo>=0&&r.owned[undo])wardrobe_stock_toggle2926(undo,(A)&driver,&r,b);
  }
  if(driver.temporary[0])((int(*)(const char*))(b+0x1587d0))(driver.temporary);
 }
 if(ok&&local){*(A*)(clean(g)+0x78)=pose;gold_invalidate_deployed2928(b);}
 if(ok&&gold_role2928(who))gold_invalidate_deployed2928(b);
 __atomic_store_n(writer,0,__ATOMIC_RELEASE);return ok?1:-1;
}
static const char *ward_title(WU id,int en,A k,A b){
 const WardArt*a=ward_art(id);if(a)return en?a->en:a->zh;
 const char *fallback=ward_string(ward_def(k,id,b),0x38);
 return *fallback?fallback:(en?"General":"将领");
}
static int ward_same(const char*a,const char*b){
 while(*a&&*a==*b){a++;b++;}return *a==*b;
}
static WardScreen *ward_screen(A f,A b){
 int hq=named165(f,"form_generalbank");
 if(!hq&&!named165(f,"form_itembank")){
  if(!named165(f,"form_generalinfo_tmpwindow"))return 0;hq=2;
 }
 A panel=ward_find(f,"panel",b);if(!panel)return 0;
 WardScreen*s=(WardScreen*)(b+WARD_STATE)+hq;
 if(s->form==f&&s->panel==panel&&ward_ptr(panel,0x1a0)==(A)s)return s;
 unsigned char *bytes=(unsigned char*)s;for(unsigned i=0;i<sizeof(*s);i++)bytes[i]=0;
 s->form=f;s->panel=panel;s->entry=hq==1?find165(b,f,"btn_skin_shop"):ward_find(f,"open",b);s->lang=99;s->dirty=1;
 *(A*)(clean(panel)+0x1a0)=(A)s;
 for(WU i=0;i<W_TOTAL;i++)s->part[i]=ward_find(panel,ward_keys[i],b);
 for(WU i=0;i<6;i++){
  char key[24]="card0";key[4]+=(char)i;WardCard*c=&s->card[i];c->button=ward_find(panel,key,b);
  ward_copy(key+5,"_photo",18);c->photo=ward_find(c->button,key,b);
  ward_copy(key+5,"_name",18);c->name=ward_find(c->button,key,b);
  ward_copy(key+5,"_state",18);c->status=ward_find(c->button,key,b);
  ward_copy(key+5,"_selected",18);c->edge=ward_find(c->button,key,b);
 }
 return s;
}
/* The combat detail label already has a verified live General as its source. */
void gold_seen_general2928(A label,A g,A b){
 A win=label;for(unsigned depth=0;win&&depth<48;depth++){
  if(named165(win,"form_generalinfo_tmpwindow")){
   A entry=ward_find(win,"open",b),cfg=ward_ptr(g,0x78);
   if(entry&&cfg){
    WU who=*(WU*)clean(cfg),role=gold_role2928(who);
    *(WU*)(clean(entry)+0x1a0)=role?who:0;
   }
   return;
  }
  A parent=ward_ptr(win,0x118);if(!parent||parent==win)return;win=parent;
 }
}
static void ward_refresh(WardScreen*s,A k,A b){
 WardRegistry r=ward_registry(b);WardBook book;ward_book(&book,&r);
 int en=s->lang==2;float w=s->w,h=s->h,pad=w<780.f?18.f:26.f;
 float footer=54.f,top=116.f,bottom=h-footer-15.f;
 float list=(w-3*pad)*(w/h<1.52f?.48f:.57f);
 unsigned cols=list>=475.f?2:1,rows=bottom-top>=237.f?3:2;
 unsigned previousSlots=s->slots;
 s->slots=rows*cols;
 float sideX=2*pad+list,sideW=w-pad-sideX,cardW=(list-(cols-1)*9.f)/cols,cardH=(bottom-top-(rows-1)*8.f)/rows;
 ward_rect(s->part[W_PAPER],0,0,w,h,b);ward_rect(s->part[W_TITLE],pad,12,w-2*pad-155.f,47,b);
 ward_rect(s->part[W_CLOSE],w-pad-104.f,12,104,47,b);
 ward_caption(s->part[W_CLOSE],en?"Back":"返回",b);
 WU people[WARD_CAP],n=0,have=0,total=0;
 for(WU i=0;i<book.owners;i++)if(ward_variants(&book,&r,book.who[i],s->filter,0,&have,&total))people[n++]=book.who[i];
 /* A resize can switch between one and two columns. Follow the selected
  * general to its new page. An explicit page change retains its requested
  * page, and removal by the current filter retains the normal fallback. */
 if(s->owner&&((previousSlots&&previousSlots!=s->slots)||
               (s->skin==~0u&&named165(s->form,"form_generalinfo_tmpwindow")))){
  for(WU i=0;i<n;i++)if(people[i]==s->owner){s->page=i/s->slots;break;}
 }
 unsigned pages=(n+s->slots-1)/s->slots;if(s->page>=pages)s->page=pages?pages-1:0;
 unsigned first=s->page*s->slots,last=first+s->slots;if(last>n)last=n;
 int selected=0;for(WU i=first;i<last;i++)if(people[i]==s->owner)selected=1;
 if(!selected){s->owner=n?people[first]:0;s->skin=~0u;s->feedback=0;}
 char line[240],*end=line+sizeof(line)-1;
 char *p=ward_append(line,end,en?"Wardrobe  ·  ":"皮肤图鉴  ·  ");
 p=ward_number(p,end,n);ward_append(p,end,en?" generals":" 位将领");ward_text(s->part[W_TITLE],line,b);
 static const char zn[][22]={"全部","已获得皮肤","未获得皮肤"},eng[][22]={"All","Owned skins","Missing skins"};
 for(WU i=0;i<3;i++){
  float tw=(list-12.f)/3.f;A btn=s->part[W_ALL+i];
  ward_rect(btn,pad+i*(tw+6.f),64.f,tw,43.f,b);
  p=ward_append(line,end,s->filter==i?"· ":"");ward_append(p,end,en?eng[i]:zn[i]);ward_caption(btn,line,b);
 }
 for(WU i=0;i<6;i++){
  WardCard*c=&s->card[i];c->owner=0;int shown=i<s->slots&&first+i<last;
  ward_show(c->button,shown,b);if(!shown)continue;
  c->owner=people[first+i];float x=pad+(i%cols)*(cardW+9.f),y=top+(i/cols)*(cardH+8.f);
  ward_rect(c->button,x,y,cardW,cardH,b);float pic=tb_min2925(cardH-14.f,cardW*.31f);
  WU worn=ward_active(&r,c->owner);
  ward_picture(c->photo,worn?worn:c->owner,8.f,(cardH-pic)*.5f,pic,pic,k,b);
  float tx=pic+15.f,tw=cardW-tx-6.f;
  ward_rect(c->name,tx,6.f,tw,(cardH-12.f)*.55f,b);
  ward_rect(c->status,tx,cardH*.54f,tw,cardH*.41f,b);
  ward_text(c->name,ward_title(c->owner,en,k,b),b);
 officer_preview2927(c->name,c->owner,ward_active(&r,c->owner),b);
  ward_variants(&book,&r,c->owner,0,0,&have,&total);
  p=ward_append(line,end,en?"Owned ":"已获 ");p=ward_number(p,end,have);p=ward_append(p,end,"/");ward_number(p,end,total);
  ward_text(c->status,line,b);
  ward_rect(c->edge,6.f,cardH-6.f,cardW-12.f,3.f,b);
  ward_show(c->edge,c->owner==s->owner,b);
 }
 ward_rect(s->part[W_EMPTY],pad,top,list,bottom-top,b);
 ward_show(s->part[W_EMPTY],!n,b);ward_text(s->part[W_EMPTY],en?"No matching skins.":"没有符合条件的皮肤。",b);
 float nav=tb_min2925(122.f,list*.31f);
 ward_rect(s->part[W_PREV],pad,bottom+8.f,nav,45.f,b);
 ward_rect(s->part[W_NEXT],pad+list-nav,bottom+8.f,nav,45.f,b);
 ward_rect(s->part[W_PAGES],pad+nav,bottom+8.f,list-2*nav,45.f,b);
 ward_caption(s->part[W_PREV],en?"Previous":"上一页",b);ward_caption(s->part[W_NEXT],en?"Next":"下一页",b);
 ward_pair(line,n?s->page+1:0,pages);ward_text(s->part[W_PAGES],line,b);
 ward_show(s->part[W_PREV],s->page>0,b);ward_show(s->part[W_NEXT],s->page+1<pages,b);
 for(WU i=W_MAT;i<=W_WEAR;i++)ward_show(s->part[i],s->owner!=0,b);
 ward_show(s->part[W_TRAIT],0,b);ward_show(s->part[W_SOURCE],0,b);ward_show(s->part[W_TRAIT_CARD],0,b);
 ward_show(s->part[W_HERO_PLATE],s->owner!=0,b);ward_show(s->part[W_EPITHET],0,b);
 if(!s->owner){s->traitsOpen=0;return;}
 WU variants[WARD_CAP],count=ward_variants(&book,&r,s->owner,s->filter,variants,&have,&total);
 WU active=ward_active(&r,s->owner),slot=0;
 if(s->skin==~0u){s->skin=count?variants[0]:0;
  for(WU i=0;i<count;i++)if(active&&variants[i]==active)s->skin=active;}
 for(WU i=0;i<count;i++)if(variants[i]==s->skin)slot=i+1;
 if(!slot)s->skin=0;
 int ix=ward_index(&r,s->owner,s->skin);
 int owned=!s->skin||(ix>=0&&r.owned[ix]),recruited=gold_ward_general2928(k,s->owner,b)!=0;
 const char *epithet=officer_epithet2927(s->skin,en);
 if(!epithet||!*epithet)epithet=officer_base_title2927(s->owner,b);
 int hasEpithet=epithet&&*epithet;
 float heroY=61.f,titleH=en?36.f:28.f,headerH=hasEpithet?38.f+titleH:40.f;
 float artTop=heroY+headerH+5.f,artBottom=h-148.f;
 ward_rect(s->part[W_HERO_PLATE],sideX,heroY,sideW,headerH,b);
 ward_rect(s->part[W_HERO],sideX+8.f,heroY+2.f,sideW-16.f,34.f,b);
 ward_text(s->part[W_HERO],ward_title(s->owner,en,k,b),b);
 officer_preview2927(s->part[W_HERO],s->owner,s->skin,b);
 ward_rect(s->part[W_EPITHET],sideX+8.f,heroY+36.f,sideW-16.f,titleH,b);
 ward_text(s->part[W_EPITHET],hasEpithet?epithet:"",b);
 ward_show(s->part[W_EPITHET],hasEpithet,b);
 ward_rect(s->part[W_MAT],sideX,artTop,sideW,artBottom-artTop,b);
 ward_picture(s->part[W_PORTRAIT],s->skin?s->skin:s->owner,sideX+8,artTop+4,sideW-16,artBottom-artTop-8,k,b);
 float arrow=tb_min2925(56.f,sideW*.16f);
 ward_rect(s->part[W_OLDER],sideX,artBottom+2,arrow,45,b);
 ward_rect(s->part[W_NEWER],sideX+sideW-arrow,artBottom+2,arrow,45,b);
 ward_rect(s->part[W_VARIANT],sideX+arrow+2,artBottom,sideW-2*arrow-4,50,b);
 const char*title=s->skin?ward_title(s->skin,en,k,b):(en?"Original":"原装");
 p=ward_append(line,end,title);
 if(s->skin&&ward_same(title,ward_title(s->owner,en,k,b))){p=ward_append(line,end,en?" · Skin ":" · 造型 ");ward_number(p,end,slot);}
 ward_text(s->part[W_VARIANT],line,b);
 ward_rect(s->part[W_STATUS],sideX,artBottom+51,sideW,35,b);
 const char*status=!recruited?(owned?(en?"General not recruited":"将领未招募"):(en?"General and skin not owned":"将领未招募 · 皮肤未获得")):
  !owned?(en?"Skin not owned":"皮肤未获得"):s->skin==active?(en?"Equipped":"当前穿戴"):(en?"Ready to equip":"已获得，可以换上");
 const char *price=s->skin?gold_price_text2928(k,s->skin,en,b):0;
 unsigned goldRole=gold_role2928(s->skin?s->skin:s->owner);
 if(goldRole==2&&!recruited)status=en?"Only while commanding this general":"在本局指挥本人时可换装";
 if(goldRole==3)status=en?"Gallery preview":"图鉴展示";
 if(!owned&&price)status=price;
 if(s->feedback==2)status=en?"Could not save. Try again.":"换装未保存，请重试。";
 if(s->feedback==1)status=en?"Appearance saved.":"换好了，已保存";
 if(s->feedback==3)status=recruited?(en?"Purchased. Ready to equip.":"购买成功，可以换上了"):(en?"Purchased. General not recruited.":"已获得皮肤，将领尚未招募");
 if(s->feedback==4)status=en?"Already owned.":"已经拥有这套皮肤";
 if(s->feedback==5)status=en?"Insufficient funds or materials.":"持有的货币或材料不足";
 if(s->feedback==6)status=en?"Purchase could not be saved.":"购买未完成";
 if(s->feedback==7)status=en?"Currently unavailable.":"当前无法购买";
 ward_text(s->part[W_STATUS],status,b);
 ward_rect(s->part[W_WEAR],sideX+sideW*.07f,bottom+8,sideW*.86f,45,b);
 const char*action=!owned?(price?(en?"Purchase":"购买皮肤"):(en?"How to obtain":"查看获取方式")):!recruited?(en?"Not recruited":"尚未招募"):
    s->skin==active?(en?"Equipped":"使用中"):s->skin?(en?"Equip skin":"换上这套皮肤"):(en?"Restore original":"换回原装");
 if(goldRole>=2&&!recruited&&!price)action=en?"Where to find this general":"查看出场位置";
 ward_caption(s->part[W_WEAR],action,b);
 const WardTrait *trait=ward_trait(s->skin);
 if(!s->skin){s->traitsOpen=0;return;}
 float chip=tb_min2925(130.f,(sideW-16.f)*.5f);
 ward_rect(s->part[W_SOURCE],sideX+4.f,artTop+4.f,chip,40.f,b);
 ward_caption(s->part[W_SOURCE],en?"Source":"获取方式",b);
 ward_show(s->part[W_SOURCE],1,b);
 if(trait){
  ward_rect(s->part[W_TRAIT],sideX+sideW-chip-4.f,artTop+4.f,chip,40.f,b);
  ward_caption(s->part[W_TRAIT],en?"Skin effect":"皮肤效果",b);
  ward_show(s->part[W_TRAIT],1,b);
 }
 if(!s->traitsOpen)return;
 int effect=s->traitsOpen==1, buying=s->traitsOpen==3 && !owned && price;
 if(effect&&!trait){s->traitsOpen=0;return;}
 float cw=tb_min2925(650.f,w-22.f),ch=tb_min2925(s->traitsOpen==2?424.f:292.f,h-18.f);
 ward_rect(s->part[W_TRAIT_CARD],(w-cw)*.5f,(h-ch)*.5f,cw,ch,b);
 ward_rect(s->part[W_TRAIT_NAME],16.f,12.f,cw-32.f,52.f,b);
 ward_rect(s->part[W_TRAIT_INFO],24.f,69.f,cw-48.f,ch-138.f,b);
 float bw=tb_min2925(165.f,(cw-44.f)*.5f);
 float bx=buying?cw*.5f-bw-6.f:(cw-bw)*.5f;
 ward_rect(s->part[W_TRAIT_BACK],bx,ch-58.f,bw,43.f,b);
 const char *dialogTitle=effect?(en?trait->en:trait->zh):ward_title(s->skin,en,k,b);
 ward_text(s->part[W_TRAIT_NAME],dialogTitle,b);
 char info[640];char*e=info+sizeof(info)-1;char*q=info;*q=0;
 if(effect)ward_append(q,e,en?trait->english:trait->detail);
 else if(buying){q=ward_append(q,e,en?"Purchase this skin for ":"购买这套皮肤需要");q=ward_append(q,e,price);ward_append(q,e,en?".":"。");}
 else{
  const char*src=ward_source_text2925(s->skin,en);
  if(price){q=ward_append(q,e,en?"Price: ":"所需花费：");q=ward_append(q,e,price);q=ward_append(q,e,"\n");}
  ward_append(q,e,src?src:(en?"No acquisition route is listed in this version.":"本版本尚未列出获取途径。"));
 }
 ward_text(s->part[W_TRAIT_INFO],info,b);
 ward_caption(s->part[W_TRAIT_BACK],buying?(en?"Cancel":"取消"):(en?"Back":"返回"),b);
 ward_show(s->part[W_PAY],buying,b);
 if(buying){
  ward_rect(s->part[W_PAY],cw*.5f+6.f,ch-58.f,bw,43.f,b);
  ward_caption(s->part[W_PAY],en?"Confirm":"确认购买",b);
 }
 ward_show(s->part[W_TRAIT_CARD],1,b);
}
static int wardrobe_layout2926(A form,A b,A k){
 WardScreen*s=ward_screen(form,b);if(!s)return 0;
 WU lang=*(unsigned char*)(b+JL_PLATE_LANG110);
 if(s->lang!=lang){s->lang=lang;ward_caption(s->entry,lang==2?"Wardrobe":"皮肤图鉴",b);s->dirty=1;}
 if(!s->open)return 0;
 ToolbarBounds2925 box;if(!tb_bounds2925(form,k,&box))return 0;
 float w=tb_min2925(1120.f,box.width-16.f),h=tb_min2925(638.f,box.height-12.f);
 float x=box.left+(box.width-w)*.5f,y=box.top+(box.height-h)*.5f;
 if(w<300||h<282)return 0;
 if(s->w!=w||s->h!=h||s->left!=x||s->top!=y){
  s->w=w;s->h=h;s->left=x;s->top=y;s->dirty=1;s->pressed=0;
  ward_rect(s->panel,x,y,w,h,b);
 }
 if(!s->dirty)return 0;
 ward_refresh(s,k,b);s->dirty=0;return 1;
}
#define WARD_ENTRY 100u
#define WARD_BLANK 101u
#define WARD_CARD 110u
static int ward_hit(A w,float x,float y){
 if(!w||!*(unsigned char*)(clean(w)+0x154))return 0;
 float*r=(float*)(clean(w)+0xc0);
 return r[2]>0&&r[3]>0&&x>=r[0]&&x<r[0]+r[2]&&y>=r[1]&&y<r[1]+r[3];
}
static WU ward_target(WardScreen*s,float x,float y,A b){
 if(!s->open){
  if(!ward_hit(s->entry,x,y))return 0;
  static const char modals[][22]={"skinshop_panel","luck_panel","cooperation_panel","sort63_panel"};
  for(WU i=0;i<4;i++){A p=find165(b,s->form,modals[i]);if(p&&*(unsigned char*)(clean(p)+0x154))return 0;}
  return WARD_ENTRY;
 }
 if(s->traitsOpen){
  /* A portrait tick can leave the dialog flag set after the card was hidden.
   * Swallowing every later touch is the idle soft-lock. */
  A card=s->part[W_TRAIT_CARD];
  if(!card||!*(unsigned char*)(clean(card)+0x154)){s->traitsOpen=0;}
  else{
   if(ward_hit(s->part[W_TRAIT_BACK],x,y))return 1+W_TRAIT_BACK;
   if(s->traitsOpen==3 && ward_hit(s->part[W_PAY],x,y))return 1+W_PAY;
   if(ward_hit(card,x,y))return WARD_BLANK;
   return 0;
  }
 }
 if(ward_hit(s->part[W_SOURCE],x,y))return 1+W_SOURCE;
 if(ward_hit(s->part[W_TRAIT],x,y))return 1+W_TRAIT;
 for(WU i=0;i<6;i++)if(s->card[i].owner&&ward_hit(s->card[i].button,x,y))return WARD_CARD+i;
 static const unsigned char controls[]={W_ALL,W_OWN,W_LOCK,W_CLOSE,W_PREV,W_NEXT,W_OLDER,W_NEWER,W_WEAR};
 for(WU i=0;i<sizeof(controls);i++)if(ward_hit(s->part[controls[i]],x,y))return 1+controls[i];
 /* Misses outside the sheet belong to the roster back arrow and the rest of
  * the generals screen. A blanket BLANK used to capture those taps. */
 if(!ward_hit(s->panel,x,y)&&!ward_hit(s->part[W_PAPER],x,y))return 0;
 return WARD_BLANK;
}
static void ward_click(WardScreen*s,WU what,A b){
 if(what==WARD_ENTRY){
  ((void(*)(void))(b+0xad3600))();s->open=1;s->page=s->filter=s->owner=s->feedback=s->traitsOpen=0;s->skin=~0u;
  if(named165(s->form,"form_generalinfo_tmpwindow")){
   WU who=*(WU*)(clean(s->entry)+0x1a0);
   if(who){WardRegistry r=ward_registry(b);WardBook all;ward_book(&all,&r);
    for(WU i=0;i<all.owners;i++)if(all.who[i]==who){s->owner=who;s->page=i/(s->slots?s->slots:1);break;}}
  }
  ward_show(s->panel,1,b);
 }else if(what==1+W_TRAIT){s->traitsOpen=ward_trait(s->skin)!=0;}
 else if(what==1+W_TRAIT_BACK){s->traitsOpen=0;}
 else if(what==1+W_SOURCE){s->traitsOpen=s->skin?2:0;}
 else if(what==1+W_PAY){
  if(s->traitsOpen!=3||!s->skin)return;
  A k=((A(*)(void))(b+0x1dcb3c))();
  s->traitsOpen=0;
  int result=ward_buy2925(k,s->skin,b);
  s->feedback=result==1?3:result==2?4:result==-1?5:result==0?7:6;
  if((result==1||result==2)&&s->filter==2){
   WardRegistry refreshed=ward_registry(b);WardBook all;ward_book(&all,&refreshed);s->filter=0;
   for(WU i=0;i<all.owners;i++)if(all.who[i]==s->owner){s->page=i/(s->slots?s->slots:1);break;}
  }
 }
 else if(what==1+W_CLOSE){s->open=0;ward_show(s->panel,0,b);}
 else if(what>=WARD_CARD&&what<WARD_CARD+6){s->owner=s->card[what-WARD_CARD].owner;s->skin=~0u;s->feedback=0;}
 else if(what>=1+W_ALL&&what<=1+W_LOCK){s->filter=what-1-W_ALL;s->page=s->owner=s->feedback=0;}
 else if(what==1+W_PREV||what==1+W_NEXT){if(what==1+W_NEXT)s->page++;else if(s->page)s->page--;s->feedback=0;}
 else if(what==1+W_OLDER||what==1+W_NEWER){
  WardRegistry r=ward_registry(b);WardBook book;ward_book(&book,&r);
  WU v[WARD_CAP+1],have,total;v[0]=0;
  WU n=1+ward_variants(&book,&r,s->owner,s->filter,v+1,&have,&total),i=0;
  while(i<n&&v[i]!=s->skin)i++;
  s->skin=v[(i+(what==1+W_NEWER?1:n-1))%n];s->feedback=0;
 }else if(what==1+W_WEAR){
  A k=((A(*)(void))(b+0x1dcb3c))();WardRegistry r=ward_registry(b);
  if(!s->owner)return;
  if(gold_role2928(s->skin)>=2&&!gold_local_actor2928(k,s->owner,b)){s->traitsOpen=2;s->dirty=1;return;}
  int picked=ward_index(&r,s->owner,s->skin);
  if(s->skin&&(picked<0||!r.owned[picked])){
   s->traitsOpen=gold_price_text2928(k,s->skin,s->lang==2,b)?3:2;s->dirty=1;return;
  }
  if(ward_active(&r,s->owner)==s->skin||!gold_ward_general2928(k,s->owner,b))return;
  int result=wardrobe_equip2926(k,s->owner,s->skin,b);s->feedback=result>0?1:result<0?2:0;
 }else return;
 s->dirty=1;
}
static int wardrobe_input2926(A f,A ev,A b){
 if(!ev)return 0;WardScreen*s=ward_screen(f,b);if(!s)return 0;
 A e=clean(ev);if(*(WU*)e!=1)return 0;WU phase=*(WU*)(e+8),finger=*(WU*)(e+20);
 float x=*(float*)(e+12),y=*(float*)(e+16);
 /* Cancel, a second pointer, or a portrait reload that never delivers the
  * matching up used to leave pressed set. The next down then became BLANK
  * and every control, including 返回, stopped responding. */
 if(phase>=3){s->pressed=0;return 0;}
 if(phase==0){
  s->pressed=0;
  WU action=ward_target(s,x,y,b);if(!action)return 0;
  s->pressed=action;s->finger=finger;s->pressX=x;s->pressY=y;return 1;
 }
 if(!s->pressed)return 0;
 if(finger!=s->finger){s->pressed=0;return 0;}
 float threshold=tb_min2925(32.f,tb_max2925(10.f,tb_read2925(s->open?s->panel:s->entry,0xc8)*.03f));
 float dx=x-s->pressX,dy=y-s->pressY;if(dx*dx+dy*dy>threshold*threshold)s->pressed=WARD_BLANK;
 if(phase==2){
  WU action=s->pressed;s->pressed=0;
  if(action!=WARD_BLANK&&action==ward_target(s,x,y,b))ward_click(s,action,b);
 }
 return 1;
}
