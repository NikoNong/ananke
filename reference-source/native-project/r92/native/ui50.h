#include "native_layout72.h"
#ifndef TTZL_UI50_H
#define TTZL_UI50_H
#include "search48.h"
#define UI50_OFFSET JL_UI72
#define UI50_MAGIC 0x3035494au
#define UI50_VERSION 1u
#define UI50_SHOP_TABS 8u
typedef struct {
 qs_uptr form,world,map,player,sampledMs;
 qs_u32 stage,round,clockless,dirty,valid;
 int count;
} HudArmy176;
typedef struct {qs_uptr vector,begin,capacity;qs_u32 key,start,count,shown;} ShopTab50;
typedef struct {qs_uptr image,general,definition;qs_u32 loaded,reserved;} Portrait52;
typedef struct {
 qs_uptr owner,viewer,repeater,begin,end;
 qs_u32 frame,frame_valid,dirty,seen_dirty,complete,first,last;
 qs_u32 decode_calls,batches,max_batch;
} HqSchedule159;
typedef struct {qs_uptr ms;qs_u32 seq,event,frame,a,b,reserved;} EngineEvent161;
typedef struct {
 qs_u32 magic,sequence,pending,close_requested;
 qs_uptr kernel,failed_scene;
 EngineEvent161 events[24];
} EngineState161;
typedef struct {qs_uptr area,army,config;qs_u32 tile,reserved;} DispatchRow162;
typedef struct {
 qs_uptr scene,kernel,form,map,world,country;
 qs_u32 opened,filter,page,count,total,round,mode,ident;
 DispatchRow162 rows[6];
} Dispatch162;
typedef struct {
 qs_u32 magic,sequence,budget,frames;
 int fd;
 qs_u32 busy;
} LayoutTrace171;
#define SETTINGS_SHEET155_N 14u
typedef struct {
 qs_uptr form;
 unsigned char saved[SETTINGS_SHEET155_N];
 unsigned char stashed;
} SettingsSheet155;
typedef struct {
 qs_u32 magic,version,command_seq,command,command_id,command_context,command_epoch,reserved;
 qs_uptr shop_owner;
 qs_u32 shop_tabs,shop_count,shop_initial_tab,shop_valid;
 ShopTab50 tabs[UI50_SHOP_TABS];
 qs_uptr shop_items[QS_MAX];
 qs_u32 command_unit,command_battle;
 qs_u32 rate_seq52,rate_requested52;
 qs_uptr portrait_owner52,portrait_viewer52;
 qs_u32 portrait_epoch52,portrait_count52;
 Portrait52 portraits52[1024];
 qs_uptr country_owner52;
 qs_u32 country_epoch52,country_mode52,country_request52,country_request_epoch52;
 qs_u32 country_request_mode52,country_id52,country_ack52,country_result52;
 qs_uptr browser_owner53,browser_table53[66];
 float browser_scroll53[2];
 qs_u32 browser_valid53[2];
 qs_u32 portrait_frame149,portrait_frame_valid149;
 HqSchedule159 hq159;
 EngineState161 engine161;
 Dispatch162 dispatch162;
 /* Entry-only diagnostics; appended so existing state offsets stay fixed. */
 qs_u32 entry_budget170,entry_frames170;
 LayoutTrace171 layout_trace171;
 /* Transient settings visibility belongs in the existing RW state segment.
  * Appending preserves every older Ui50 field offset and save format. */
 SettingsSheet155 settings_sheet155;
 /* A failed atomic battle save is presented after its write stack returns. */
 _Alignas(8) unsigned saveguard2922[8];
 /* Validated disk-load provenance; appended without changing older offsets. */
 _Alignas(8) unsigned long frontier_restore2928[3];
 qs_u32 uiPercent2930,inUiScale2930;
 HudArmy176 hudArmy176;
} Ui50;
qs_uptr ui_base50(void);
void ui_bind50(void *,qs_uptr,int);
void search_open_context50(void *,qs_uptr,int);
void search_close_context50(void *,qs_uptr);
void search_bank_filter50(void *,qs_uptr);
int search_shop_apply50(void *,qs_uptr);
void settings_bind52(void *,qs_uptr);
void settings_open52(void *,qs_uptr);
void skill_tip_layout52(void *,qs_uptr);
void portraits_reset52(void *,qs_uptr);
void portraits_tick59(void *,qs_uptr);
void portrait_bind52(void *,void *,qs_uptr);
int portrait_draw52(void *,qs_uptr);
void country_open52(void *,qs_uptr);
void country_close52(void *,qs_uptr);
void country_tick52(void *,qs_uptr);
void country_layout52(void *,qs_uptr);
void browser_bind53(void *,qs_uptr);
void browser_open53(void *,qs_uptr);
#endif
