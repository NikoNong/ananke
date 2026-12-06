#ifndef KB2912_H
#define KB2912_H
#include "native_layout72.h"
/* Called from atlas_open147 / country_open147 after the stock hooks. */
void kb2912_on_atlas_open(void *scene, unsigned long b);
void kb2912_on_country_open(void *scene, unsigned long b);
void kb2912_on_country_tick(void *scene, unsigned long b);
/* This one call site retains all original map hit/drag/selectability logic. */
void kb2913_country_map_dispatch(unsigned long kernel,const char *name,unsigned long params);
int kb2913_country_picker_back(unsigned long scene,unsigned long kernel,unsigned long b);
/* SceneSelectConquest's existing RW vtable calls these on the game thread.
 * dt is simulation seconds: fixed-duration UI tweens must use a monotonic
 * wall clock rather than accumulate dt (which includes the selected speed). */
void kb2912_era_tick(unsigned long scene, float dt, unsigned long b);
void kb2912_era_close(unsigned long scene, unsigned long b);
void kb2912_era_swipe(unsigned long scene, int direction, unsigned long b);
/* Reserved 30th-entry hook (快速选择 / 全部年代). Empty in stage 1. */
void kb2912_quick_all(void *scene, unsigned long b);
int kb2912_quick_jump(unsigned conquest_id);
unsigned kb2912_playable_count(void);
/* Test / pack helpers: load a v1 or v2 manifest blob. Returns 1 on success. */
int kb2912_load_bytes(const void *data, unsigned size);
int kb2912_load_file(const char *path);
/* Manifest query for offline tests (0 if not loaded). */
unsigned kb2912_era_count(void);
unsigned kb2912_country_count(void);
unsigned kb2912_era_country_count(unsigned conquest_id);
unsigned kb2912_loaded_version(void);
unsigned kb2912_manifest_crc(void);
int kb2912_era_is_fallback(unsigned conquest_id);
unsigned kb2912_country_flags(unsigned conquest_id, unsigned country_id);
int kb2912_start_allowed(unsigned conquest_id, unsigned country_id);
unsigned kb2912_start_disabled_count(void);
int kb2912_select_era(unsigned conquest_id);
int kb2912_era_paths(unsigned conquest_id, char *bg, unsigned bg_cap, char *mm, unsigned mm_cap);
int kb2912_load_meta_bytes(const void *data, unsigned size);
int kb2912_card_path(unsigned conquest_id, char *dst, unsigned cap);
int kb2912_desc_primary_key(unsigned row_id, char *dst, unsigned cap);
int kb2912_country_meta(unsigned conquest_id, unsigned country_id,
                        char *leader, unsigned lcap, char *photo, unsigned pcap,
                        unsigned *star, unsigned *diff, unsigned *n_enemy);
#endif
