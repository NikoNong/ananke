#ifndef COUNTRY_PICKER2913_STATE_H
#define COUNTRY_PICKER2913_STATE_H
/* Transient UI only. Appended within the existing 12 KiB JL_KB2912 RW area. */
#define COUNTRY_PICKER_ROWS2913 10u
typedef struct {
 A scene,kernel,form,scroll,list,map_root,list_root,map_block,list_block;
 A faction_root,faction_block,faction_scroll,faction_text;
 A rows[COUNTRY_PICKER_ROWS2913][4],saved_country;
 U epoch,mode,return_mode,era,saved_page,saved_cell,first,count;
 U bound[COUNTRY_PICKER_ROWS2913],fit_dirty,scroll_reset;
 float row_height,row_width,top_row;
 /* The final member survives forget(): a hidden old scene may still point
  * here until its original Close/destructor restores the stock vtable. */
 U victory_row2928,victory_actor_plus2928;
 A vt[27]; /* 2 RTTI words + 25 CSceneConquest primary virtual methods. */
} KbCountryPicker2913;
_Static_assert(sizeof(KbCountryPicker2913)<=0x800,"country picker RW bound");
#endif
