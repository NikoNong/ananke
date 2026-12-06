#ifndef KB2915_SAVE_BROWSER_H
#define KB2915_SAVE_BROWSER_H
/* UI state only; never serialized into a player's profile or battle save. */
#define KB2915_SAVE_MAX 32u
#define KB2915_SAVE_ROWS 6u
typedef struct { U era, status, round; } KbSaveEntry2915;
typedef struct {
 A scene, kernel, form;
 U country, open, count, ready, page, selected, confirm_era, delete_failed;
 KbSaveEntry2915 entry[KB2915_SAVE_MAX];
} KbSaveBrowser2915;
_Static_assert(sizeof(KbSaveBrowser2915)<=0x200,"save browser RW bound");
#endif
