/* A real seventh pack in the original player. The small preference is separate
 * from campaign saves and is read lazily before the first menu playback. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "native_layout72.h"
#include "music_shuffle2922.h"
#include "music_titles2922.h"
#include "menu_theme2922.h"
#include "cw_menu_catalog.h"
typedef unsigned long P; typedef unsigned U;
extern P ui_base50(void);
extern void music_stock155(P,const char*,int);
#define MUSIC155_STATE JL_MUSIC165
#define MUSIC155_MAGIC 0x1554d534u
#define CW_TAG_SHIFT 24u
#define CW_PREV_SHIFT 20u
#define CW_TAG_MASK (7u<<CW_TAG_SHIFT)
#define CW_PREV_MASK (7u<<CW_PREV_SHIFT)
#define PACK_STATE 0x16d0000ul
#define THEME_OFF 0u
#define THEME_KB 1u
#define THEME_HISTORY 2u
#define HISTORY_NAME "history.mp3"
#define HISTORY_ASSET "audio/history.mp3"
/* High bits do not overlap the battle cue formerly stored in reserved. */
#define MENU_MANUAL2923 0x80000000u
#define MENU_PENDING2923 0x40000000u
typedef struct {U magic,pack,track,reserved,livepack,livecue,serial,pending,choosing,paused,painted,theme;P form;U prevpack,prevcue;} Pref;
_Static_assert(sizeof(Pref)<=64,"music preference reservation");
static int eq(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static U limit(U pack){if(pack==0)return 1;if(pack<=3)return 2;if(pack==4)return 5;if(pack==5)return 3;if(pack==6)return 4;if(pack==7)return MUSIC_COUNT2922;return 0;}
const char* music_title2922(P b,U cue){
 return cue&&cue<=MUSIC_COUNT2922?music_titles2922[cue-1][*(unsigned char*)(b+JL_PLATE_LANG110)==2]:0;
}
static U player_track2925(U pack,U track,U previous){
 if(pack==7&&(track==9||track==10))return previous==11?8u:11u;
 return track;
}
static void save(P b,Pref*s){
 U d[4]={MUSIC155_MAGIC,s->pack,s->track,MUSIC155_MAGIC^s->pack^s->track};
 P f=((P(*)(const char*,const char*))(b+0x1757438))("crownless-music155.dat","wb");
 if(!f)return;
 ((P(*)(const void*,P,P,P))(b+0x160820))(d,1,sizeof(d),f);
 ((int(*)(P))(b+0x163740))(f);
}
static Pref* pref(P b){
 Pref*s=(void*)(b+MUSIC155_STATE);if(s->magic==MUSIC155_MAGIC)return s;
 for(U i=0;i<sizeof(*s);i++)((unsigned char*)s)[i]=0;
 s->magic=MUSIC155_MAGIC;s->pack=7;s->track=1;
 P f=((P(*)(const char*,const char*))(b+0x1757438))("crownless-music155.dat","rb");
 if(f){U d[5]={0};P n=((P(*)(void*,P,P,P))(*(P*)(b+0x8efe50)))(d,1,sizeof(d),f);
  ((int(*)(P))(b+0x163740))(f);
  if(n==16&&d[0]==MUSIC155_MAGIC&&d[1]<=7&&d[2]>=1&&d[2]<=limit(d[1])&&d[3]==(d[0]^d[1]^d[2])){s->pack=d[1];s->track=player_track2925(d[1],d[2],0);}
 }
 return s;
}
static void select(P b,U pack,U track){Pref*s=pref(b);if(s->pack==pack&&s->track==track)return;s->pack=pack;s->track=track;save(b,s);}
static int scene_track(const char*n){
 if(eq(n,"begin.mp3"))return 1;if(eq(n,"bgm.mp3"))return 12;
 if(eq(n,"battle1.mp3"))return 3;if(eq(n,"battle2.mp3"))return 4;
 if(eq(n,"battle3.mp3"))return 5;if(eq(n,"battle4.mp3"))return 6;
 if(eq(n,"gallery_bgm/1.mp3"))return 7;if(eq(n,"gallery_bgm/2.mp3"))return 8;
 return 0;
}
static int is_pack_path(const char*name);
/* Page BGM (GalleryBgmSettings) is requested as music/<File> at 0x1749f74;
 * the separate gallery playlist uses music2/<File> at 0x17488b8. Apply the
 * aliases before BOTH the existence probe and playback, retaining unknown
 * original paths. Explicit playlist pack cues must not change the saved pack. */
static const char* scene_name(const char*n){
 const char*p="music/",*s=n;if(!n)return n;
 if(eq(n,"music/1.mp3"))return "gallery_bgm/1.mp3";
 if(eq(n,"music/2.mp3"))return "gallery_bgm/2.mp3";
 while(*p&&*s==*p){s++;p++;}
 if(!*p&&scene_track(s))return s;
 p="music2/";s=n;
 while(*p&&*s==*p){s++;p++;}
 return !*p&&(scene_track(s)||is_pack_path(s))?s:n;
}
static void path(char*out,U pack,U track){
 U i=0;out[i++]=(char)('0'+pack);out[i++]='/';
 if(track>=100)out[i++]=(char)('0'+track/100);
 if(track>=10)out[i++]=(char)('0'+(track/10)%10);
 out[i++]=(char)('0'+track%10);out[i++]='.';out[i++]='m';out[i++]='p';out[i++]='3';out[i]=0;
}
static P child(P form,const char*key,P b){return form?((P(*)(P,const char*))(b+0x2e51c4))(form,key):0;}
static void visible(P node,int yes,P b){if(node)((void(*)(P,int))(b+0x2e5740))(node,yes);}
static void keynum(char*out,const char*prefix,U n){U i=0;while(prefix[i]){out[i]=prefix[i];i++;}if(n>=10)out[i++]=(char)('0'+n/10);out[i++]=(char)('0'+n%10);out[i]=0;}
static void remember(P b,U pack,U cue){
 Pref*s=pref(b);s->reserved&=~CW_TAG_MASK;s->livepack=pack;s->livecue=cue;s->paused=0;s->serial++;
 P st=b+PACK_STATE;
 if(*(U*)st==0x42474d34u){
  *(U*)(st+0x14)=pack;*(U*)(st+0x18)=pack?1:0;*(U*)(st+0x1c)=0;*(U*)(st+0x58)=pack?cue:0;*(U*)(st+0x20)=0;
 }
}
static void remember_path(P b,const char*name){
 int cue=scene_track(name);if(cue){remember(b,0,(U)cue);return;}
 if(name[0]>='1'&&name[0]<='7'&&name[1]=='/'){
  U pack=(U)(name[0]-'0'),n=0,i=2;
  while(i<5&&name[i]>='0'&&name[i]<='9')n=n*10+(U)(name[i++]-'0');
  if(n&&n<=limit(pack)&&eq(name+i,".mp3")){remember(b,pack,n);return;}
 }
 /* Unknown paths must not inherit the previous track's title. */
 remember(b,0,0);
}
#include "music_battle2925.h"
/* Called from the actual SceneBattle manager tick on the game thread. */
__attribute__((used)) void music_battle_tick2925(P kernel,P scene,P b){
 BattleMusic2925 *active=battle_state2925(b);
 if(!active->owner)return;
 Pref*s=pref(b);
 if(s->livecue!=active->cue||s->livepack!=7||s->pack!=7){cancel_battle2925(b);return;}
 if(((P(*)(P))(b+0x1df644))(kernel)!=scene)return;
 P now=music_now2925(b);
 if(!now||now<active->pollAt)return;
 active->pollAt=now+1000000000ul;
 int playback=battle_playback2925(b);
 if(playback==1)active->heard=1;
 else if(playback==2&&active->heard)next_battle2925(b,s,active->owner);
}
/* Tag 1..7 identifies a menu song independently of the upstream player's real pack entries.
 * Nonmenu playback clears it. The saved pack/cue and shared game volume retain their formats. */
static U theme_tag(Pref*s){return (s->reserved & CW_TAG_MASK)>>CW_TAG_SHIFT;}
static const char*menu_song(U choice){
 static const char files[7][21]={"cw_menu/menu_T0.mp3","cw_menu/menu_T1.ogg","cw_menu/menu_T2.ogg",
  "cw_menu/menu_T3.ogg","cw_menu/menu_T4.ogg","cw_menu/menu_T5.ogg","cw_menu/menu_T6.ogg"};
 return choice<7?files[choice]:0;
}
static void remember_menu(P b,Pref*s,U choice){
 /* The native player validates this value against the installed pack's catalog on open.
  * Expose the user's last actual player item for transport; the live label uses the menu tag. */
 remember(b,7,s->track);
 s->reserved=(s->reserved&~CW_TAG_MASK)|((choice+1u)<<CW_TAG_SHIFT);
}
static void menu_play2923(P b,Pref*s,P owner,U choice,int takeover){
 const char*song=menu_song(choice);if(!owner||!song||s->pack!=7)return;
 if(takeover)s->reserved&=~MENU_MANUAL2923;
 if(s->reserved&MENU_MANUAL2923)return;
 cancel_battle2925(b);
 if(*(U*)(b+PACK_STATE)==0x42474d34u)s->paused=*(U*)(b+PACK_STATE+0x20)!=0;
 if(s->paused){s->reserved|=MENU_PENDING2923;return;}
 s->reserved&=~MENU_PENDING2923;
 if(s->serial&&theme_tag(s)==choice+1u)return;
 s->theme=THEME_OFF;music_stock155(owner,song,1);remember_menu(b,s,choice);
}
__attribute__((used)) void music_menu_theme155(P owner,U choice){
 P b=ui_base50();menu_play2923(b,pref(b),owner,choice,1);
}
static int is_theme_path(const char*name,Pref*s){
 if(!name||s->livepack!=7||s->livecue!=19u)return 0;
 char current[20];path(current,7,s->livecue);return eq(name,current);
}
static int is_history_path(const char*name){return name&&eq(name,HISTORY_NAME);}
static void theme_play_prev(P b,Pref*s,P owner){
 U tag=(s->reserved&CW_PREV_MASK)>>CW_PREV_SHIFT;
 s->reserved&=~CW_PREV_MASK;
 if(tag&&s->pack==7){menu_play2923(b,s,owner,tag-1u,0);return;}
 U pack=s->prevpack,cue=s->prevcue;
 char resolved[20];const char*name=0;
 if(pack&&cue){path(resolved,pack,cue);name=resolved;}
 else if(s->pack){path(resolved,s->pack,s->pack==7?1u:s->track);name=resolved;}
 else name="begin.mp3";
 if(owner&&name)music_stock155(owner,name,1);
 if(name)remember_path(b,name);
}
static void theme_restore(P b,Pref*s,P owner){
 /* Clear the lock first so a later begin.mp3 / gallery / player cue can run. */
 int was_kb=s->theme==THEME_KB;
 s->theme=THEME_OFF;
 if(!was_kb||!(s->livepack==7&&s->livecue==19u))return;
 theme_play_prev(b,s,owner);
}
/* Senate's existence probe: the content FS lives at *(* (base+0x8f2970) ) and
 * official 0x15b2a0(fs, "audio/history.mp3", 2) returns a handle or null.
 * Missing file or an unset FS slot → 0, so history keeps the current track
 * (official / cand4 behaviour). The handle is released via 0x157420. */
__attribute__((used,noinline)) int music_history_present155(void){
 P b=ui_base50();
 P slot=*(P*)(b+0x8f2970);if(!slot)return 0;
 P fs=*(P*)slot;if(!fs)return 0;
 char buf[32];const char*n=HISTORY_ASSET;unsigned i=0;
 while(n[i]&&i+1<sizeof(buf)){buf[i]=n[i];i++;}buf[i]=0;
 P h=((P(*)(P,const char*,int))(b+0x15b2a0))(fs,buf,2);
 if(!h)return 0;
 ((void(*)(P))(b+0x157420))(h);
 return 1;
}
static void history_restore(P b,Pref*s,P owner){
 if(s->theme!=THEME_HISTORY)return;
 s->theme=THEME_OFF;
 theme_play_prev(b,s,owner);
}
__attribute__((used)) void music_kb_theme155(P owner,int on){
 P b=ui_base50();Pref*s=pref(b);
 if(!on){if(s->theme==THEME_KB)theme_restore(b,s,owner);return;}
 s->reserved&=~(MENU_MANUAL2923|MENU_PENDING2923);
 if(s->theme==THEME_HISTORY)return;
 if(s->theme==THEME_KB&&s->livepack==7&&s->livecue==19u&&!s->paused)return;
 if(!s->theme){s->prevpack=s->livepack;s->prevcue=s->livecue;s->reserved=(s->reserved&~CW_PREV_MASK)|(theme_tag(s)<<CW_PREV_SHIFT);}
 s->theme=THEME_KB;
 cancel_battle2925(b);U cue=19;
 char resolved[20];path(resolved,7,cue);
 if(owner)music_stock155(owner,resolved,1);
 remember(b,7,cue);
}
__attribute__((used)) unsigned music_kb_theme_state155(void){
 P b=ui_base50();Pref*s=pref(b);
 return (s->theme==THEME_KB?1u:0u)|((s->theme==THEME_KB&&s->livepack==7&&s->livecue==19u)?2u:0u);
}
__attribute__((used)) void music_history_theme155(P owner,int on){
 P b=ui_base50();Pref*s=pref(b);
 if(!on){history_restore(b,s,owner);return;}
 s->reserved&=~(MENU_MANUAL2923|MENU_PENDING2923);
 if(!music_history_present155())return;
 if(!s->theme){s->prevpack=s->livepack;s->prevcue=s->livecue;s->reserved=(s->reserved&~CW_PREV_MASK)|(theme_tag(s)<<CW_PREV_SHIFT);}
 s->theme=THEME_HISTORY;cancel_battle2925(b);
 if(owner)music_stock155(owner,HISTORY_NAME,1);
 remember_path(b,HISTORY_NAME);
}
__attribute__((used)) unsigned music_history_theme_state155(void){
 P b=ui_base50();Pref*s=pref(b);
 return s->theme==THEME_HISTORY?1u:0u;
}
/* Common restore used by CSceneMain Open and the music gate's return paths. */
__attribute__((used)) void music_menu_restore155(P owner){
 /* SceneMain immediately issues begin.mp3. Drop only the scene lock here:
  * restoring an old cue first caused two plays in one return transition. */
 (void)owner;P b=ui_base50();menu_theme_open2930(b);
 Pref*s=pref(b);s->theme=THEME_OFF;s->reserved&=~(MENU_MANUAL2923|MENU_PENDING2923);
}
static int is_pack_path(const char*name){
 if(!name||name[0]<'1'||name[0]>'7'||name[1]!='/')return 0;
 U n=0,i=2;while(i<5&&name[i]>='0'&&name[i]<='9')n=n*10+(U)(name[i++]-'0');
 return n&&eq(name+i,".mp3");
}
static U scene_choice2922(U cue){
 /* Only the real SceneBattle Open starts a shuffle bag. Other screen cues
  * have stable meanings in pack 7; MAP uses original authored track 2. */
 return cue==12?2:cue;
}
__attribute__((used)) void music_play155(P owner,const char*name,int loop){
 if(!name){music_stock155(owner,name,loop);return;}
 P b=ui_base50();Pref*s=pref(b);
 name=scene_name(name);
 int cue=scene_track(name);
 if(cue==1&&s->pack==7){
  s->theme=THEME_OFF;menu_play2923(b,s,owner,menu_theme_selected2922(b),0);return;
 }
 if(cue&&cue!=1)s->reserved&=~(MENU_MANUAL2923|MENU_PENDING2923);
 if(s->theme){
  if(s->theme==THEME_KB&&is_theme_path(name,s)){
   if(!s->paused)return;
  }else if(s->theme==THEME_HISTORY&&is_history_path(name)){
   if(!s->paused)return;
  }else if(cue==1||cue==7||cue==8||is_pack_path(name)){
   /* Menu begin.mp3 (SceneMain Open and any return that replays the
    * menu cue), Senate, or the in-game player takes over the lock.
    * Swallowing begin.mp3 left 7/19 playing after a 王国会战 return
    * that did not go through era_back_wrap. */
   s->theme=THEME_OFF;
  }else{
   /* A scene theme owns the loop; swallow other stock BGM. */
   return;
  }
 }
 char resolved[20];
 if(cue&&s->pack){path(resolved,s->pack,s->pack==7?scene_choice2922((U)cue):s->track);name=resolved;}
 else if(cue>=3&&cue<=6)name="bgm.mp3"; /* Upstream has no battle1..4 assets. */
 else if(cue==8)name="gallery_bgm/1.mp3";
 if(s->theme==THEME_KB&&!is_theme_path(name,s))return;
 if(s->theme==THEME_HISTORY&&!is_history_path(name))return;
 cancel_battle2925(b);
 music_stock155(owner,name,cue?1:loop);remember_path(b,name);
}
/* SceneBattle's shared Open (campaign AND conquest) currently requests
 * bgm.mp3, not the old, now-unreferenced battle%d selector. Bind that actual
 * call site, without changing menu, map, player, volume or saved-pack rules. */
__attribute__((used)) void music_battle156(P owner,const char*name,int loop){
 P b=ui_base50();Pref*s=pref(b);s->theme=THEME_OFF;
 if(s->pack==7){
  if(!owner)return;
  BattleMusic2925 *active=battle_state2925(b);
  if(active->owner==owner&&s->livecue==active->cue&&s->livepack==7)return;
  next_battle2925(b,s,owner);return;
 }
 music_play155(owner,name,loop);
}
/* The Senate checks asset existence before calling the common scene player.
 * Apply the same selection to that check, including its missing original cue2. */
__attribute__((used)) int music_gallery_path155(char*out,P size,const char*fmt,const char*name){
 P b=ui_base50();Pref*s=pref(b);name=scene_name(name);int cue=scene_track(name);char resolved[20];
 if(cue&&s->pack){path(resolved,s->pack,s->pack==7?scene_choice2922((U)cue):s->track);name=resolved;}
 else if(cue>=3&&cue<=6)name="bgm.mp3";
 else if(cue==8)name="gallery_bgm/1.mp3";
 return ((int(*)(char*,P,const char*,const char*))(b+0x158f10))(out,size,fmt,name);
}
/* Upstream's player uses its metadata-aware route rather than scene playback.
 * Persist the verified selector state, retaining its seek/cache/loop behavior. */
__attribute__((used)) void music_player155(P owner,const char*name,int loop){
 P b=ui_base50();Pref*s=pref(b);cancel_battle2925(b);s->theme=THEME_OFF; /* in-game player takes over */
 s->reserved=(s->reserved&~MENU_PENDING2923)|MENU_MANUAL2923;
 P st=b+PACK_STATE;U pack=*(U*)(st+0x14),index=*(U*)(st+0x1c),count=*(U*)(st+0x18);
 if(pack>=1&&pack<=7&&index<count&&index<256){
  U *slot=(U*)(st+0x58+index*4),track=player_track2925(pack,*slot,s->livepack==pack?s->livecue:0);
  if(track!=*slot){*slot=track;char *nativeName=(char*)(st+0x458);path(nativeName,pack,track);name=nativeName;}
  if(track>=1&&track<=limit(pack))select(b,pack,track);
 }
 ((void(*)(P,const char*,int))(b+0x16e6a90))(owner,name,loop);
 remember_path(b,name);
}
__attribute__((used)) void music_original155(P owner,const char*name,int loop){P b=ui_base50();Pref*s=pref(b);cancel_battle2925(b);s->reserved=(s->reserved&~MENU_PENDING2923)|MENU_MANUAL2923;select(b,0,1);music_stock155(owner,name,loop);remember_path(b,name);}
__attribute__((used)) void music_init155(P scene){
 P b=ui_base50();((void(*)(P))(b+0x16e49a8))(scene);
 Pref*s=pref(b);P st=b+PACK_STATE;
 if(!scene||!*(P*)(st+0x30))return;
 /* Native Init still owns all initialization. Restore the player's current
  * item without playing again or resetting a deliberate original selection. */
 U pack=s->serial?s->livepack:s->pack,track=s->serial?s->livecue:s->track;
 s->choosing=0;s->form=0;track=player_track2925(pack,track,0);
 if(pack){
  if(!((int(*)(void))(b+0x16e54d4))()||!((int(*)(U,U))(b+0x16e5b70))(pack,track))return;
  *(U*)(st+0x14)=pack;*(U*)(st+0x18)=1;*(U*)(st+0x58)=track;
 }
 *(U*)(st+0x20)=s->paused;
}

/* The settings entry remains visible when the full player is closed. Read
 * the same live/requested pack as the player instead of an unrelated static
 * caption. The label's private userdata is only a repaint stamp. */
static void music_entry124(P scene,P b){
 if(!scene)return;P form=*(P*)(scene+0x60);if(!form)return;
 P label=child(form,"settings_music_pack124",b);if(!label)return;
 Pref*s=pref(b);U pack=s->serial?s->livepack:s->pack;
 U lang=*(unsigned char*)(b+JL_PLATE_LANG110);
 U stamp=0x12410000u|(lang<<8)|pack;
 if(*(P*)(label+0x1a0)==stamp)return;
 char key[24];keynum(key,"bgm",pack);
 ((void(*)(P,const char*))(b+0x2eb864))(label,key);
 ((void(*)(P,U))(b+0x2eba34))(label,0xffcae8f5u);
 *(float*)(label+0x158)=1.f;visible(label,1,b);
 *(P*)(label+0x1a0)=stamp;
}
/* Scene and player playback share one live identity. The native audio route
 * remains unchanged; labels read its requested path rather than UI defaults. */
__attribute__((used)) void music_refresh165(P scene){
 if(!scene)return;P b=ui_base50(),form=*(P*)(scene+0x60);if(!form)return;Pref*s=pref(b);
 U pack=s->serial?s->livepack:s->pack,cue=s->serial?s->livecue:0;
 for(U i=0;i<=16;i++){char k[48];keynum(k,"lbl_bgm_pack_name_",i);visible(child(form,k,b),i==pack,b);}
 P label=child(form,"lbl_bgm_name_0_0",b);char key[48];
 if(pack&&cue){char prefix[16];keynum(prefix,"bgm",pack);U i=0;while(prefix[i])i++;prefix[i++]='_';prefix[i]=0;keynum(key,prefix,cue);}
 else keynum(key,"music165_original_",cue);
 if(label){
  U tag=theme_tag(s);
  const char*title=tag?cw_names[tag-1u][*(unsigned char*)(b+JL_PLATE_LANG110)==2]:(pack==7?music_title2922(b,cue):0);
  ((void(*)(P,const char*))(b+(title?0x2eb5b8:0x2eb864)))(label,title?title:key);visible(label,1,b);
 }
 label=child(form,"music165_pause_caption",b);
 if(label)((void(*)(P,const char*))(b+0x2eb864))(label,s->paused?"music165_resume":"music165_pause");
 label=child(form,"music165_status",b);
 if(label){
  const char*detail=0;int en=*(unsigned char*)(b+JL_PLATE_LANG110)==2;
  if(s->serial&&!s->paused&&pack==7){
   BattleMusic2925 *run=battle_state2925(b);
   if(theme_tag(s))detail=en?"Menu music · looping":"菜单曲目 · 循环播放";
   else if(cue==9)detail=en?"Victory theme":"胜利结算曲";
   else if(cue==10)detail=en?"Defeat theme":"失败结算曲";
   else if(run->owner&&run->cue==cue)detail=en?"Battle music · next track shuffles":"战斗曲目 · 播完随机换曲";
   else if(s->theme==THEME_KB&&cue==19)
    detail=en?"Menu music · looping":"菜单曲目 · 循环播放";
  }
  if(detail)((void(*)(P,const char*))(b+0x2eb868))(label,detail);
  else ((void(*)(P,const char*))(b+0x2eb864))(label,!s->serial?"music165_idle":s->paused?"music165_paused":"music165_playing");
 }
 s->painted=s->serial;s->form=form;
}
static void highlight(P form,Pref*s,P b){
 for(U i=0;i<=16;i++){char k[48];keynum(k,"img_bgm_pack_selected_",i);visible(child(form,k,b),i==s->pending,b);}
}
void music_visibility165(P form,P modal,int show,P b){
 if(!form||modal!=child(form,"gbox_bgm_pack_select_panel",b))return;
 Pref*s=pref(b);s->choosing=show!=0;
 if(show){
  s->pending=s->pack;highlight(form,s,b);
  U count=1;for(U i=1;i<=7;i++)if(*(unsigned char*)(b+PACK_STATE+0x38+i))count++;
  P list=child(form,"vgroup_bgm_pack_select",b);
  if(list)((void(*)(P,float))(b+0x2e5cbc))(list,(float)(count*136-8));
 }
}
__attribute__((used)) void music_pick165(P scene,U pack){
 P b=ui_base50();Pref*s=pref(b);
 if(!s->choosing){((void(*)(P,U))(b+0x16e6440))(scene,pack);return;}
 if(!scene||pack>7||!pack||!*(unsigned char*)(b+PACK_STATE+0x38+pack))return;
 s->pending=pack;highlight(*(P*)(scene+0x60),s,b);
}
extern void music_original_callback165(P,P,P);
__attribute__((used)) void music_original_pick165(P kernel,P button,P scene){
 P b=ui_base50();Pref*s=pref(b);
 if(!s->choosing){music_original_callback165(kernel,button,scene);return;}
 if(scene){s->pending=0;highlight(*(P*)(scene+0x60),s,b);}
}
static void confirm(P kernel,P button,P scene){
 P b=ui_base50();Pref*s=pref(b);if(!scene||!s->choosing)return;U pack=s->pending;
 if(pack==s->pack){((void(*)(P,P,P))(b+0x16e4518))(kernel,button,scene);return;}
 if(pack){if(pack>7||!*(unsigned char*)(b+PACK_STATE+0x38+pack))return;((void(*)(P,U))(b+0x16e6440))(scene,pack);}
 else music_original_callback165(kernel,button,scene);
}
/* R177L (界面 L): 原作者只在战斗场景 Open(0x1e8cac) 调用播放器 init(0x16e49a8)。
 * 启动后直接从主菜单进设置时 PACK_STATE 的 magic/enabled/owner 仍为 0，上一曲/暂停/
 * 下一曲(0x16e46e0/0x16e47dc/0x16e4844) 和切包 0x16e6440 都在入口检查后静默返回；
 * 返回/选择音乐包/选包高亮不检查这些字段，所以“能点”。这里在设置页绑定时补一次同一个
 * init（owner 取本场景 +8，与各场景播放 BGM 用的 owner 相同）；已初始化则不动。 */
#include "settings_controls2926.inc"
void music_bind165(P scene,P b){
 option_switches2926(scene,b);
 if(scene&&*(U*)(b+PACK_STATE)!=0x42474d34u)music_init155(scene);
 music_entry124(scene,b);
 ((void(*)(P,int,const char*,void(*)(P,P,P)))(b+0x1e5ba0))(scene,0,"btn_bgm_pack_confirm165",confirm);}
/* This upstream no-op is shared by scene ticks. Only SceneOption does work;
 * no retained widget pointer is dereferenced after its scene is closed. */
__attribute__((used)) void music_tick165(P scene,float dt){
 (void)dt;P b=ui_base50();if(!scene||*(P*)scene!=b+0x8c65a8)return;
 option_switches2926(scene,b);
 music_entry124(scene,b);
 P form=*(P*)(scene+0x60),panel=child(form,"gbox_bgm_player_panel",b);
 if(!panel||!*(unsigned char*)(panel+0x154))return;
 Pref*s=pref(b);U paused=*(U*)(b+PACK_STATE+0x20)!=0;
 if(paused!=s->paused){s->paused=paused;s->serial++;}
 if(!paused&&(s->reserved&MENU_PENDING2923)&&s->theme==THEME_OFF)
  menu_play2923(b,s,*(P*)(scene+8),menu_theme_selected2922(b),0);
 if(s->form!=form||s->painted!=s->serial)music_refresh165(scene);
}
