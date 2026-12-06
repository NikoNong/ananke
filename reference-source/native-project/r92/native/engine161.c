/* Load failure recovery and bounded, local lifecycle evidence. Runs only on
 * the original game thread; never changes a save or retries world creation. */
#pragma clang section text=".text147" rodata=".rodata147"
#include "ui50.h"
#include "difficulty2918_internal.h"
#include "realism_supply_ui2918.h"
#include "stage_reward_ui2918.h"
#include "perf_q.h"
typedef unsigned long A;
typedef unsigned U;
extern void layout_trace_arm171(U,A);
extern void layout_trace_done171(A);
extern void layout_trace_cancel171(A);
extern void frontier_player_header2928(A,U,int);
extern int frontier_player_load2928(A,A,U,U,U);
_Static_assert(sizeof(Ui50)<=0x19000,"UI state must end before campaign state");
static A clean(A p){return p&0x00fffffffffffffful;}
static A ptr(A p,U at){return p?clean(*(A*)(clean(p)+at)):0;}
static EngineState161 *state(A b){
 EngineState161*s=&((Ui50*)(b+UI50_OFFSET))->engine161;
 if(s->magic!=0x161e714u){unsigned char*p=(void*)s;for(U i=0;i<sizeof(*s);i++)p[i]=0;s->magic=0x161e714u;}
 return s;
}
static U put(char*out,U n,U cap,const char*s){while(*s&&n+1<cap)out[n++]=*s++;return n;}
static U number(char*out,U n,U cap,A value){char tmp[24];U count=0;do{tmp[count++]=(char)('0'+value%10);value/=10;}while(value);while(count&&n+1<cap)out[n++]=tmp[--count];return n;}
static A clock161(A b){long t[2]={0,0};if(((int(*)(int,long*))(b+0x159520))(1,t))return 0;return (A)t[0]*1000+(A)t[1]/1000000;}
/* A compiler-created table of absolute string pointers would need runtime
 * relocations in this injected ELF segment. Keep these returns PC-relative. */
__attribute__((optnone,noinline)) static const char*event_name(U e){
 if(e==1)return "world_begin";if(e==2)return "world_ok";if(e==3)return "world_failed";
 if(e==4)return "map_texture_missing";if(e==5)return "failed_scene_close";
 if(e==6)return "return_to_menu";if(e==7)return "existing_scene_kept";
 if(e==8)return "layout_begin";if(e==9)return "layout_measure_ok";
 if(e==10)return "layout_arrange_ok";if(e==11)return "layout_position_ok";
 if(e==12)return "layout_done";if(e==13)return "entry_gui_done";
 if(e==14)return "layout_invalidate";
 /* R177 read-only save-load diagnostics. */
 if(e==15)return "load_input";if(e==16)return "load_reason";
 if(e==17)return "save_refused";if(e==18)return "world_state";
 if(e==19)return "load_file";if(e==20)return "load_world";
 if(e==21)return "load_open_failed";if(e==22)return "menu_gui";
 if(e==23)return "opponent_action";return "unknown";
}
/* Two fixed files, one bounded snapshot. An incomplete write never replaces
 * the last complete trace. No per-frame I/O, asset names, pointers or save data. */
static void persist(EngineState161*s,A base){
 const char*root=(const char*)(base+0x9600e0);char path[352],tmp[352];U at=0;
 if(root[0]!='/')return;
 while(root[at]&&at<255){if((unsigned char)root[at]<32)return;path[at]=root[at];at++;}
 if(root[at])return;if(path[at-1]!='/')path[at++]='/';
 at=put(path,at,sizeof(path),"crownless-engine161.log");path[at]=0;
 U q=put(tmp,0,sizeof(tmp),path);q=put(tmp,q,sizeof(tmp),".tmp");tmp[q]=0;
 if(s->sequence==1){
  /* R177: keep the previous process's trace (for example the session that
   * wrote a battle save) as crownless-engine161.prev.log. Missing file is fine. */
  char prev[352];U r=put(prev,0,sizeof(prev),root);if(r&&prev[r-1]!='/')prev[r++]='/';
  r=put(prev,r,sizeof(prev),"crownless-engine161.prev.log");prev[r]=0;
  ((int(*)(const char*,const char*))(base+0x157560))(path,prev);
 }
 char out[3072];U n=put(out,0,sizeof(out),"Crownless engine R161\nseq ms frame event a b\n");
 U count=s->sequence<24?s->sequence:24,start=s->sequence-count;
 for(U i=0;i<count;i++){
  EngineEvent161*e=&s->events[(start+i)%24];
  n=number(out,n,sizeof(out),e->seq);n=put(out,n,sizeof(out)," ");
  n=number(out,n,sizeof(out),e->ms);n=put(out,n,sizeof(out)," ");
  n=number(out,n,sizeof(out),e->frame);n=put(out,n,sizeof(out)," ");
  n=put(out,n,sizeof(out),event_name(e->event));n=put(out,n,sizeof(out)," ");
  n=number(out,n,sizeof(out),e->a);n=put(out,n,sizeof(out)," ");
  n=number(out,n,sizeof(out),e->b);n=put(out,n,sizeof(out),"\n");
 }
 int fd=((int(*)(const char*,int,...))(base+0x1564a0))(tmp,0xa0241,0600);if(fd<0)return;
 U written=0;for(U retry=0;written<n&&retry<8;retry++){
  /* 0x155ec0 is the libc write PLT used by the existing crash recorder.
   * Another Ghidra entry named write is an upstream wrapper, not this ABI. */
  long got=((long(*)(int,const void*,A))(base+0x155ec0))(fd,out+written,n-written);
  if(got<=0||got>(long)(n-written))break;written+=(U)got;
 }
 int closed=((int(*)(int))(base+0x157760))(fd);
 if(written==n&&!closed)((int(*)(const char*,const char*))(base+0x157560))(tmp,path);
}
static void record(U event,U a,U c,A base){
 EngineState161*s=state(base);
 if(s->sequence==0xffffffffu)s->sequence=0;
 U next=s->sequence+1;EngineEvent161*e=&s->events[s->sequence%24];
 *e=(EngineEvent161){clock161(base),next,event,*(U*)(base+JL_SPEED72+24),a,c,0};
 s->sequence=next;persist(s,base);
}
/* R177: exported breadcrumb for campaign63/roster61 load and save layers. */
__attribute__((used)) void crownless_trace161(U event,U a,U c){record(event,a,c,ui_base50());}
/* R177: observe the three stages of the original LoadGame 0x1af3a4. Each
 * replaces one original BL and returns the callee's result unchanged. */
__attribute__((used)) int load_open177(A stream,A path,A mode){
 A base=ui_base50();int r=((int(*)(A,A,A))(base+0x170e4c))(stream,path,mode);
 if(!(r&1))record(21,0,0,base);
 return r;
}
__attribute__((used)) int load_header177(A data,U size){
 A base=ui_base50();int r=((int(*)(A,U))(base+0x1f4a13c))(data,size);
 frontier_player_header2928(data,size,r);
 U detail=(U)(r&1);
 if(data&&size>=0x70){const unsigned char*h=(const unsigned char*)data;
  U magic=h[0]|(U)h[1]<<8|(U)h[2]<<16|(U)h[3]<<24,version=h[4]|(U)h[5]<<8|(U)h[6]<<16|(U)h[7]<<24;
  U extra=h[0x34]|(U)h[0x35]<<8|(U)h[0x36]<<16|(U)h[0x37]<<24;
  if(magic==0x45415359u)detail|=2;detail|=(version&0xffu)<<8;if(extra<=size-0xdc)detail|=4;}
 record(19,size,detail,base);
 return r;
}
__attribute__((used)) int load_world177(A world,A raw,U len,U mode,U flags){
 A base=ui_base50();int r=frontier_player_load2928(world,raw,len,mode,flags);
 record(20,len,(U)r,base);
 return r;
}
__attribute__((used)) void map_failure161(A owner,U map,U tile){
 (void)owner;record(4,map,tile,ui_base50());
}
__attribute__((used)) int world_load161(A world){
 A base=ui_base50();Ui50*u=(void*)(base+UI50_OFFSET);
 layout_trace_cancel171(base);
 u->entry_budget170=0;u->entry_frames170=0;
 record(1,*(U*)(world+0x1f4),*(U*)(world+0x1f8),base);
 int result=((int(*)(A))(base+0x1b1fb0))(world);
 if(result){EngineState161*s=state(base);if(s->kernel==ptr(world,8)){s->pending=0;s->failed_scene=0;s->close_requested=0;}}
 if(!result){
  difficulty2918_clear_world(base);
  /* R177: read-only snapshot of the world fields the original/author loader
   * checks (0x1b1fb0, 0x1f4a1e8). No pointer is followed beyond the manager. */
  A w=clean(world);U flags=0,countries=0;
  if(*(unsigned char*)(w+0x255))flags|=1;if(*(unsigned char*)(w+0x218))flags|=2;
  if(*(unsigned char*)(w+0x256))flags|=4;if(*(unsigned char*)(w+0x254))flags|=8;
  A m=ptr(world,0x290);if(m)flags|=16;
  if(*(U*)(w+0x38))flags|=32;if(*(U*)(w+0x3c))flags|=64;
  if(m){A first=*(A*)(m+0x28),last=*(A*)(m+0x30);if(first&&last>first&&last-first<=0x8000)countries=(U)((last-first)/8);else if(first||last)flags|=128;}
  record(18,flags,countries,base);
 }
 record(result?2:3,(U)result,0,base);
 if(result){u->entry_budget170=64;u->entry_frames170=2;layout_trace_arm171(1,base);}
 return result;
}
/* Normal game-thread breadcrumbs, never a signal-time memory walk. Only the
 * first two GUI passes after a successful load, at most 64 writes. IDs are
 * hashed from the fixed layout key, not dynamic player text or heap pointers.
 * No diagnostic I/O during steady play. The existing atomic snapshot and
 * bounded ring keep the last completed phase if a subsequent call aborts. */
extern const char*string92(A);
void entry_phase170(A form,U phase,A base){
 Ui50*u=(void*)(base+UI50_OFFSET);if(!u->entry_budget170||!u->entry_frames170)return;
 const char*name=string92(clean(form)+0xd0);U hash=2166136261u;
 if(name)for(U i=0;i<96&&name[i];i++)hash=(hash^(unsigned char)name[i])*16777619u;
 A vt=clean(*(A*)clean(form));U kind=vt>=base&&vt-base<0x10000000ul?(U)(vt-base):0;
 u->entry_budget170--;record(phase,hash,kind,base);
}
void entry_gui_done170(A base){
 layout_trace_done171(base);
 Ui50*u=(void*)(base+UI50_OFFSET);if(!u->entry_frames170)return;
 if(u->entry_budget170){u->entry_budget170--;record(13,u->entry_frames170,0,base);}
 if(!--u->entry_frames170)u->entry_budget170=0;
}
__attribute__((used)) void failed_scene161(A scene){
 A base=ui_base50(),kernel=ptr(scene,8);EngineState161*s=state(base);
 if(kernel){s->kernel=kernel;s->failed_scene=clean(scene);s->pending=1;s->close_requested=0;record(5,0,0,base);}
 ((void(*)(A))(base+0x1f4a40c))(scene);
}
int loading_failed161(A kernel){EngineState161*s=state(ui_base50());return s->pending&&s->kernel==clean(kernel);}
extern void manager_stock161(A,A,float);
extern void undo_tick178(A); /* undo178：撤回就绪时保持原版 btn_undo 可见 */
extern void realism_visibility_manager_tick2918(A,A);
extern void saveguard_ui_tick2922(A,A);
extern void profile_ui_tick2922(A,A);
extern void daily_ui_tick2922(A,A);
__attribute__((used)) void manager_tick161(A manager,A kernel,float dt){
 manager_stock161(manager,kernel,dt);
 A base=ui_base50();undo_tick178(base);
 /* One rendered frame may contain ten simulation updates. These presentation
  * functions only paint current state / attach UI callbacks. Rules, AI,
  * undo validity and failure recovery still run after every stock update. */
 if(perf_ui_refresh2922(base)){
  realism_visibility_manager_tick2918(kernel,base);
  realism_supply_manager_tick2918(kernel,base);
  stage_reward_ui_tick2918(kernel,base);
  saveguard_ui_tick2922(kernel,base);
  profile_ui_tick2922(kernel,base);
  daily_ui_tick2922(kernel,base);
 }
 EngineState161*s=state(base);if(!s->pending)return;
 A m=clean(manager);if(s->kernel!=clean(kernel)||ptr(m,8)!=s->kernel)return;
 /* Complete the original close/fade and pending queue before opening a menu.
  * Opening during SceneBattle::Open can reenter partially built world state. */
 if(ptr(m,0x78)||ptr(m,0x60)!=ptr(m,0x68))return;
 A count=*(A*)(m+0x38);
 if(count){
  if(count>32){s->pending=0;return;}
  A end=m+0x28,node=ptr(m,0x28);int failed_live=0;
  for(A i=0;node&&node!=end&&i<count;i++,node=ptr(node,0))
   if(ptr(node,0x10)==s->failed_scene){failed_live=1;break;}
  if(failed_live){
   if(!s->close_requested){s->close_requested=1;((A(*)(A,const char*))(base+0x1ebabc))(manager,"SceneBattle");}
   return;
  }
  s->pending=0;record(7,0,0,base);return;
 }
 s->pending=0;s->failed_scene=0;s->close_requested=0;record(6,0,0,base);
 ((A(*)(A,const char*,A))(base+0x1eb848))(manager,"SceneMain",0);
 /* R177: GUI transition state right after the menu is requested (K: menu
  * stops responding after a failed battle). Read-only. */
 A gui=((A(*)(void))(base+0x2e8ef4))();
 if(gui)record(22,*(U*)(gui+0x102cc),(U)(*(float*)(gui+0x102c8)*1000.f),base);
}
