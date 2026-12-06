/* The canonical World file contains all the fields displayed by the native
 * six-slot menu. Independent imports often carry only .sav. Reconstruct the
 * menu's existing 32-byte v3 metadata from that World, including its saved
 * local date, so a missing, torn or older .meta can never hide a valid slot
 * or turn a failed overwrite into a newly dated result. */
typedef struct { unsigned char tag[8]; U schema,ident,country,script; long timestamp; } SlotMeta2925;
_Static_assert(sizeof(SlotMeta2925)==32,"legacy manual slot metadata");
static int valid_slot(U id){return id>=1&&id<=206&&id%100>=1&&id%100<=6;}

__attribute__((used)) P manual_slot_write2925(P world,const char*filename){
 P b=ui_base50();SaveGuard2922*s=state(b);U id=slot_id(filename);
 if(!id||!world||s->manual_request||s->busy)return b+0xdb1f74;
 U before=s->sequence;s->manual_request=id;
 FN(b,0x1b0920,void(*)(P,const char*))(world,filename);
 int committed=s->manual_request==(MANUAL_COMMITTED|id);s->manual_request=0;
 if(!committed&&s->sequence==before){s->io_errno=0;failed(s,18,0);}
 return b+(committed?0xdb1eac:0xdb1f74);
}

static void slot_name(P b,char*out,U id,const char*fmt){
 FN(b,0x158f10,int(*)(char*,P,const char*,...))(out,32,fmt,id);
}
typedef struct { P words[3]; } SlotPathString2925;
static int same_leaf(const char*a,const char*b){
 while(*a&&*a==*b){a++;b++;}return *a==*b;
}
static int world_leaf(const char *name){
 if(!name||!*name)return 0;
 const char*p=name;
 if(same_leaf(p,"headquarter.sav")||same_leaf(p,"headquarter.bak")||same_leaf(p,"campaign.sav"))return 1;
 unsigned int n;
 if(p[0]=='m'&&p[1]=='c'&&p[2]=='s')p+=3;
 else if(p[0]=='c'&&p[1]=='o'&&p[2]=='n'&&p[3]=='q'&&p[4]=='u'&&p[5]=='e'&&p[6]=='s'&&p[7]=='t')p+=8;
 else if(p[0]=='h'&&p[1]=='i'&&p[2]=='s'&&p[3]=='t'&&p[4]=='o'&&p[5]=='r'&&p[6]=='y')p+=7;
 else return 0;
 n=0;while(*p>='0'&&*p<='9'&&n<10){p++;n++;}
 return n&&(same_leaf(p,".sav")||same_leaf(p,".sav.tmp")||same_leaf(p,".meta")||same_leaf(p,".meta.tmp"));
}
__attribute__((used)) P manual_slot_path_fallback2925(const SlotPathString2925*input,SlotPathString2925*out){
 P b=ui_base50();P resume=b+0x16d4fc;
 const char*app=*(const char* const*)(b+0x8f3238);
 if(!input||!out||(app&&app[0]=='/'))return resume;
 const char*name=(*(const unsigned char*)input&1)?(const char*)input->words[2]:(const char*)input+1;
 if(!world_leaf(name))return resume;
 const char*directory=FN(b,0x15e650,const char*(*)(const char*))("CROWNLESS_WORLD_SAVE_DIR");
 if(!directory||directory[0]!='/')return resume;
 char path[1024];U used=0;
 while(directory[used]&&used<sizeof(path)-2){path[used]=directory[used];used++;}
 if(directory[used]||!used)return resume;
 if(path[used-1]!='/')path[used++]='/';
 while(*name&&used<sizeof(path)-1)path[used++]=*name++;
 if(*name)return resume;
 path[used]=0;out->words[0]=0;out->words[1]=0;out->words[2]=0;
 FN(b,0x16c87c,void(*)(void*,const char*,P))(out,path,used);
 return 0;
}
__attribute__((used)) P manual_slot_open2925(const char*name,const char*access){
 P b=ui_base50();char path[1024];
 if(!name||!access)return 0;
 if(FN(b,0x175821c,int(*)(const char*,char*))(name,path)&&path[0]=='/')
  return FN(b,0x15e660,P(*)(const char*,const char*))(path,access);
 /* The stock short-name resolver remains useful for first startup while the
  * headquarters root is being initialized. Never pass a relative asset name
  * to bionic fopen; / is not the Android application's private directory. */
 U n=0;while(n<23&&name[n])n++;
 if(!n||n>=23)return 0;
 SlotPathString2925 input={{0}},resolved;
 unsigned char*short_name=(unsigned char*)&input;
 short_name[0]=(unsigned char)(n*2);
 for(U i=0;i<=n;i++)short_name[1+i]=(unsigned char)name[i];
 P fs=FN(b,0x16d2bc,P(*)(void))(),vtable=fs?*(P*)fs:0;
 if(!vtable||!*(P*)(vtable+24))return 0;
 resolved=((SlotPathString2925(*)(P,const void*))(*(P*)(vtable+24)))(fs,&input);
 const char*raw=(*(unsigned char*)&resolved&1)?(const char*)resolved.words[2]:(const char*)&resolved+1;
 P file=raw&&raw[0]=='/'?FN(b,0x15e660,P(*)(const char*,const char*))(raw,access):0;
 if(*(unsigned char*)&resolved&1)FN(b,0x159f50,void(*)(P))(resolved.words[2]);
 return file;
}
static int read_slot(P b,U slot,SlotMeta2925 *out){
 if(!valid_slot(slot))return 0;
 char name[32];slot_name(b,name,slot,"mcs%u.sav");
 P f=manual_slot_open2925(name,"rb");
 if(!f)return 0;
 unsigned char h[0x70] __attribute__((aligned(16)));
 int ok=FN(b,0x15f3d0,P(*)(void*,P,P,P))(h,1,sizeof(h),f)==sizeof(h);
 long bytes=0;
 if(ok&&FN(b,0x15cdf0,int(*)(P,long,int))(f,0,2)==0)
  bytes=FN(b,0x158070,long(*)(P))(f);
 FN(b,0x163740,int(*)(P))(f);
 if(!ok||bytes<=0||bytes>0x2400000L||!FN(b,0x1f4a13c,int(*)(const void*,U))(h,(U)bytes))return 0;
 U mode=word(h+12),id=word(h+8);
 if(!id||(slot>=100?mode!=1:mode!=2&&mode!=4))return 0;
 int tm[16]={0};
 U year=word(h+0x38),month=word(h+0x3c),day=word(h+0x40),hour=word(h+0x44),min=word(h+0x48);
 long date=0;
 if(year>=1970&&year<=9999&&month>=1&&month<=12&&day>=1&&day<=31&&hour<24&&min<60){
  tm[1]=(int)min;tm[2]=(int)hour;tm[3]=(int)day;tm[4]=(int)month-1;tm[5]=(int)year-1900;tm[8]=-1;
  date=FN(b,0x1602c0,long(*)(void*))(tm);
 }
 SlotMeta2925 m={{'E','W','6','M','S','V','1',0},3,id,word(h+0x10),id,date>0?date:0};
 *out=m;return 1;
}
__attribute__((used)) int manual_slot_probe2925(U id){
 P b=ui_base50();
 return read_slot(b,id,(SlotMeta2925*)(b+0x1694300));
}
__attribute__((used)) int manual_slot_meta2925(U slot,U era,U country,long time_,U script){
 (void)era;(void)country;(void)time_;(void)script;
 P b=ui_base50();SlotMeta2925 m;
 if(!read_slot(b,slot,&m))return 0;
 /* Maintain the original companion file for old clients as well. A failed
  * companion refresh cannot invalidate the already committed World, and
  * the readable header is authoritative if the two operations were split
  * by interruption or an out-of-space condition. */
 char tmp[32],dest[32];slot_name(b,tmp,slot,"mcs%u.meta.tmp");slot_name(b,dest,slot,"mcs%u.meta");
 P f=manual_slot_open2925(tmp,"wb");
 if(f){
  int ok=FN(b,0x160820,P(*)(const void*,P,P,P))(&m,1,sizeof(m),f)==sizeof(m);
  if(ok)ok=FN(b,0x161930,int(*)(P))(f)==0;
  if(ok){int fd=FN(b,0x161220,int(*)(P))(f);ok=save_sync_fd(FN(b,0x175a46c,long(*)(long)),fd)==0;}
  int closed=FN(b,0x163740,int(*)(P))(f);
  int committed=ok&&!closed&&FN(b,0x17582fc,int(*)(const char*,const char*))(tmp,dest);
  if(!committed){
   char path[1024];
   if(FN(b,0x175821c,int(*)(const char*,char*))(tmp,path)&&path[0]=='/')
    FN(b,0x1587d0,int(*)(const char*))(path);
  }
 }
 return 1;
}

/* All three native load menus copy their selected manual World to the active
 * name before opening the battle. Keep that active file until the copied bytes
 * have been synchronized, closed, and compared with the still-open source. */
static int slot_seek(P b,P file,long offset,int origin){
 return FN(b,0x15cdf0,int(*)(P,long,int))(file,offset,origin)==0;
}
static P slot_read(P b,P file,void *buffer,P bytes){
 return FN(b,0x15f3d0,P(*)(void*,P,P,P))(buffer,1,bytes,file);
}
static int slot_target(P b,U number,const unsigned char *header,const char *dest,const char *temp){
 U id=word(header+8),mode=word(header+12);char expected[48];
 if(!id||!dest||!temp)return 0;
 if(number>=100){
  if(mode!=1)return 0;
  if(number>=200)slot_name(b,expected,id,"history%u.sav");
  else if(!same_leaf(dest,"campaign.sav"))return 0;
 }else{
  if(mode!=2&&mode!=4)return 0;
  slot_name(b,expected,id,"conquest%u.sav");
 }
 if((number<100||number>=200)&&!same_leaf(expected,dest))return 0;
 FN(b,0x158f10,int(*)(char*,P,const char*,...))(expected,sizeof(expected),"%s.tmp",dest);
 return same_leaf(expected,temp);
}
static int transfer_slot(P b,P source,P target,U total,int verify){
 unsigned char src[4096],copy[4096];
 while(total){
  U size=total<sizeof(src)?total:sizeof(src);
  if(slot_read(b,source,src,size)!=size)return 0;
  if(verify){
   if(slot_read(b,target,copy,size)!=size)return 0;
   for(U i=0;i<size;i++)if(src[i]!=copy[i])return 0;
  }else if(FN(b,0x160820,P(*)(const void*,P,P,P))(src,1,size,target)!=size)return 0;
  total-=size;
 }
 unsigned char extra;
 if(slot_read(b,source,&extra,1)||FN(b,0x163e90,int(*)(P))(source))return 0;
 return !verify||(!slot_read(b,target,&extra,1)&&!FN(b,0x163e90,int(*)(P))(target));
}
__attribute__((used)) int manual_slot_restore2925(const char *name,const char *dest,const char *suggested){
 P b=ui_base50();SaveGuard2922*s=state(b);
 U number=slot_id(name);if(!number||!claim_io(s))return 0;
 P source=0,target=0;long bytes=0;U error=0;
 int ok=0,owns_temp=0;char path[1024],temp[1100];
 unsigned char header[0x70] __attribute__((aligned(16)));
 source=manual_slot_open2925(name,"rb");
 if(!source){error=io_error(b);goto done;}
 if(!slot_seek(b,source,0,2))goto done;
 bytes=FN(b,0x158070,long(*)(P))(source);
 if(bytes<(long)sizeof(header)||bytes>0x2400000L||!slot_seek(b,source,0,0)||
    slot_read(b,source,header,sizeof(header))!=sizeof(header)||
    !FN(b,0x1f4a13c,int(*)(const void*,U))(header,(U)bytes)||
    !slot_target(b,number,header,dest,suggested)||!slot_seek(b,source,0,0))goto done;
 if(!FN(b,0x175821c,int(*)(const char*,char*))(dest,path)||path[0]!='/')goto done;
 /* Use a distinct suffix from both the normal World writer and the original
  * game's .sav.tmp. Neither owns this temporary copy. */
 int length=FN(b,0x158f10,int(*)(char*,P,const char*,...))(temp,sizeof(temp),"%s.crownless-restore.tmp",path);
 if(length<=0||(P)length>=sizeof(temp))goto done;
 target=FN(b,0x15e660,P(*)(const char*,const char*))(temp,"wb");
 if(!target){error=io_error(b);goto done;}
 owns_temp=1;
 if(!transfer_slot(b,source,target,(U)bytes,0)||
    FN(b,0x161930,int(*)(P))(target)!=0){error=io_error(b);goto done;}
 int fd=FN(b,0x161220,int(*)(P))(target);
 long synced=fd<0?-1:save_sync_fd(FN(b,0x175a46c,long(*)(long)),fd);
 if(synced){error=fd<0?io_error(b):(U)(-synced);goto done;}
 int closed=FN(b,0x163740,int(*)(P))(target);target=0;
 if(closed){error=io_error(b);goto done;}
 target=FN(b,0x15e660,P(*)(const char*,const char*))(temp,"rb");
 if(!target||!slot_seek(b,source,0,0)){error=io_error(b);goto done;}
 if(!transfer_slot(b,source,target,(U)bytes,1))goto done;
 closed=FN(b,0x163740,int(*)(P))(target);target=0;
 if(closed){error=io_error(b);goto done;}
 closed=FN(b,0x163740,int(*)(P))(source);source=0;
 if(closed){error=io_error(b);goto done;}
 if(FN(b,0x157560,int(*)(const char*,const char*))(temp,path)){error=io_error(b);goto done;}
 owns_temp=0;ok=1;
 done:
 if(target)FN(b,0x163740,int(*)(P))(target);
 if(source)FN(b,0x163740,int(*)(P))(source);
 if(owns_temp)FN(b,0x1587d0,int(*)(const char*))(temp);
 if(ok){s->pending=0;s->failure=0;s->io_errno=0;}
 else{s->io_errno=error;failed(s,19,(U)(bytes>0?bytes:0));}
 release_io(s);return ok;
}
