#include "native_layout72.h"
.text
.macro base50 reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.macro jump50 address
 base50 x16,x17
 mov x17,#(\address & 0xffff)
 movk x17,#(\address >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
.global ui_base50
ui_base50:
 base50 x0,x9
 ret
.global skill_image_entry50
.global equipment_image_entry50
equipment_image_entry50:
 base50 x2,x9
 b equipment_image50
skill_image_entry50:
 stp x29,x30,[sp,#-16]!
 mov x2,x20
 base50 x3,x9
 bl skill_image50
 ldp x29,x30,[sp],#16
 ret
/* Call the whole original initializer, then install a new, separately named
 * event binding. Its return value and all callee-saved registers survive. */
.macro bind50 name,address,search,first
.global \name
\name:
 stp x19,x20,[sp,#-32]!
 stp x29,x30,[sp,#16]
 mov x19,x0
 bl \name\()_stock
 mov x20,x0
 mov x0,x19
 base50 x1,x9
 mov w2,#\search
 bl ui_bind50
 mov x0,x20
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#32
 ret
\name\()_stock:
 .if (\address == 0x295fb8)
 jump50 0x5427d38
 .elseif (\address == 0x2b2be0)
 jump50 0x7180620
 .elseif (\address == 0x2b3a70)
 jump50 0x7180690
 .else
 .inst \first
 jump50 (\address+4)
 .endif
.endm
bind50 ui_main_init50,0x252028,0,0xf81e0ff3
bind50 ui_option_init50,0x26b95c,4,0xa9be4ff4
bind50 ui_pause_init50,0x27aa70,0,0xf81e0ff3
bind50 ui_select_init50,0x259324,1,0xa9be4ff4
bind50 ui_bank_init50,0x295ab8,1,0xa9be4ff4
bind50 ui_shop_init50,0x297020,1,0xd10203ff
bind50 ui_conquest_init50,0x2bce64,2,0xf81d0ff5
bind50 ui_selectconquest_init50,0x295778,3,0xa9be4ff4
bind50 ui_battle_init69,0x26e51c,5,0xf81e0ff3
/* Stock country-panel Open supplies form in x19 and BattleMode in w20.
 * Extend only control visibility, then replay the original flag-producing call.
 * Its comparison flags are consumed by the original scene immediately. */
.global battle_controls_entry69
battle_controls_entry69:
 stp x0,x1,[sp,#-96]!
 stp x2,x3,[sp,#16]
 stp x4,x5,[sp,#32]
 stp x6,x7,[sp,#48]
 stp x29,x30,[sp,#64]
 mov x0,x19
 mov w1,w20
 base50 x2,x9
 bl battle_controls69
 ldp x29,x30,[sp,#64]
 ldp x6,x7,[sp,#48]
 ldp x4,x5,[sp,#32]
 ldp x2,x3,[sp,#16]
 ldp x0,x1,[sp],#96
 jump50 0x16f671c
.global bank_open_entry50
bank_open_entry50:
 stp x0,x30,[sp,#-16]!
 base50 x1,x9
 mov w2,#2
 bl search_open_context50
 ldp x0,x30,[sp],#16
 str x19,[sp,#-32]!
 jump50 0x295fd4
.global shop_open_entry50
shop_open_entry50:
 stp x19,x30,[sp,#-16]!
 mov x19,x0
 bl shop_open_stock50
 mov x0,x19
 base50 x1,x9
 mov w2,#3
 bl search_open_context50
 ldp x19,x30,[sp],#16
 ret
shop_open_stock50:
 str x19,[sp,#-32]!
 jump50 0x29839c
.macro close50 name,address,first
.global \name
\name:
 stp x0,x30,[sp,#-16]!
 base50 x1,x9
 bl search_close_context50
 ldp x0,x30,[sp],#16
 .if (\address == 0x295fb8)
 jump50 0x5427d38
 .elseif (\address == 0x2b2be0)
 jump50 0x7180620
 .elseif (\address == 0x2b3a70)
 jump50 0x7180690
 .else
 .inst \first
 jump50 (\address+4)
 .endif
.endm
close50 bank_uninit_entry50,0x295fb8,0xa9bf7bfd
close50 shop_uninit_entry50,0x298380,0xa9bf7bfd
close50 bank_destruct_entry50,0x295a28,0xf81e0ff3
close50 shop_destruct_entry50,0x296f68,0xf81e0ff3
.global bank_filter_entry50
bank_filter_entry50:
 stp x29,x30,[sp,#-16]!
 bl bank_fill_stock50
 mov x0,x19
 base50 x1,x9
 bl search_bank_filter50
 ldp x29,x30,[sp],#16
 ret
bank_fill_stock50:
 jump50 0x1c9da0
.macro tick50 name,address
.global \name
\name:
 stp x0,x30,[sp,#-32]!
 str q0,[sp,#16]
 base50 x1,x9
 bl search_tick48
 ldr q0,[sp,#16]
 ldp x0,x30,[sp],#32
 .if (\address == 0x296830)
 jump50 0x774092c
 .else
 sub sp,sp,#0x50
 jump50 (\address+4)
 .endif
.endm
tick50 bank_tick_entry50,0x296830
tick50 shop_tick_entry50,0x299640
.global option_open_entry52
.global settings_music_visible_entry155
settings_music_visible_entry155:
 base50 x2,x9
 b settings_music_visible155
option_open_entry52:
 stp x19,x20,[sp,#-32]!
 stp x29,x30,[sp,#16]
 mov x19,x0
 bl option_open_stock52
 mov x20,x0
 mov x0,x19
 base50 x1,x9
 bl settings_open52
 mov x0,x20
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#32
 ret
option_open_stock52:
 sub sp,sp,#0x70
 jump50 0x26c5d4
.global skill_tip_entry52
skill_tip_entry52:
 stp x19,x20,[sp,#-48]!
 stp x21,x22,[sp,#16]
 stp x29,x30,[sp,#32]
 mov x19,x0
 mov w21,w1
 bl skill_tip_stock52
 mov x20,x0
 mov x0,x19
 base50 x1,x9
 bl skill_tip_layout52
 mov x0,x19
 mov w1,w21
 mov w2,#0
 base50 x3,x9
 bl general_tip_selected2930
 mov x0,x20
 ldp x29,x30,[sp,#32]
 ldp x21,x22,[sp,#16]
 ldp x19,x20,[sp],#48
 ret
skill_tip_stock52:
 str x21,[sp,#-48]!
 jump50 0x2c622c
.global equip_tip_entry2930
equip_tip_entry2930:
 stp x19,x20,[sp,#-48]!
 stp x21,x22,[sp,#16]
 stp x29,x30,[sp,#32]
 mov x19,x0
 mov w21,w1
 bl equip_tip_stock2930
 mov x20,x0
 mov x0,x19
 mov w1,w21
 mov w2,#1
 base50 x3,x9
 bl general_tip_selected2930
 mov x0,x20
 ldp x29,x30,[sp,#32]
 ldp x21,x22,[sp,#16]
 ldp x19,x20,[sp],#48
 ret
equip_tip_stock2930:
 stp x22,x21,[sp,#-0x30]!
 jump50 0x2c633c
.global portrait_entry52
portrait_entry52:
 base50 x2,x9
 b portrait_bind52
.global portrait_stock52
portrait_stock52:
 str x21,[sp,#-48]!
 jump50 0x1d438c
.global portrait_definition_entry59
portrait_definition_entry59:
 base50 x2,x9
 b portrait_definition59
.global portrait_definition_stock59
portrait_definition_stock59:
 stp x22,x21,[sp,#-48]!
 jump50 0x1d4264
.global shop_build_entry59
shop_build_entry59:
 stp x0,x1,[sp,#-32]!
 stp x29,x30,[sp,#16]
 base50 x2,x9
 bl portrait_shop_begin59
 ldp x29,x30,[sp,#16]
 ldp x0,x1,[sp],#32
 jump50 0x738043c
.global portrait_draw_entry52
portrait_draw_entry52:
 stp x0,x30,[sp,#-16]!
 base50 x1,x9
 bl portrait_draw52
 mov w9,w0
 ldp x0,x30,[sp],#16
 cbz w9,portrait_skip52
 str x19,[sp,#-32]!
 jump50 0x2eac48
portrait_skip52:
 ret
.macro after52 name,address,first,callback
.global \name
\name:
 stp x19,x20,[sp,#-32]!
 stp x29,x30,[sp,#16]
 mov x19,x0
 bl \name\()_stock
 mov x20,x0
 mov x0,x19
 base50 x1,x9
 bl \callback
 mov x0,x20
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#32
 ret
\name\()_stock:
 .if (\address == 0x295fb8)
 jump50 0x5427d38
 .elseif (\address == 0x2b2be0)
 jump50 0x7180620
 .elseif (\address == 0x2b3a70)
 jump50 0x7180690
 .else
 .inst \first
 jump50 (\address+4)
 .endif
.endm
after52 country_open_entry52,0x2bda18,0xd10183ff,country_open52
/* SceneConquest::Update (vtable +0x20), not its Back handler (+0x88).
 * Preserve the stock map update and float dt before servicing the request. */
after52 country_tick_entry52,0x2bd63c,0xd10103ff,country_tick52
after52 country_layout_entry52,0x2bdcb4,0xd10343ff,country_layout52
after52 browser_open_entry53,0x2b2be0,0xd10683ff,browser_open53
after52 browser_resume_entry59,0x2b3a70,0xa9be4ff4,browser_open53
.global browser_enter_entry59
browser_enter_entry59:
 /* Enter-country switches scenes with ChangeScene, which need not invoke
  * this browser's virtual Close. Capture while its live viewer still exists. */
 stp x0,x1,[sp,#-48]!
 stp x2,x30,[sp,#16]
 mov x0,x2
 base50 x1,x9
 bl browser_capture59
 ldp x2,x30,[sp,#16]
 ldp x0,x1,[sp],#48
 jump50 0x71806c0
.global campaign_layout_entry54
campaign_layout_entry54:
 base50 x1,x9
 b campaign_layout54
.global conquest_cards_entry55
conquest_cards_entry55:
 /* Original function has saved its frame, TLS cookie and callee registers.
  * Rejoin before script/camera/state updates, omitting just card tweens. */
 mov x0,x19
 mov w1,w20
 base50 x2,x9
 bl conquest_cards55
 add x22,x19,#0x290
 add x26,x19,#0x294
 jump50 0x2b40d8
.global country_close_entry52
country_close_entry52:
 stp x0,x30,[sp,#-16]!
 base50 x1,x9
 bl country_close52
 ldp x0,x30,[sp],#16
 jump50 0x1e6a28
#ifdef TTZL_PUBLIC55
.global public_append_limit55
public_append_limit55:
 /* Count the actual definition slots. Commander has six; historical kits
  * retain their existing fixed counts. Original replacement path is intact. */
 ldr x12,[x19,#0x78]
 ldp x12,x13,[x12,#0x88]
 sub x12,x13,x12
 cmp x11,x12,asr #3
 b.hs .Lpublic_full55
 jump50 0x207214
.Lpublic_full55:
 jump50 0x207240
#endif
