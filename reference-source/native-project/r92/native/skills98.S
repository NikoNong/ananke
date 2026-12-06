/* r98: exclusive-skill / gold-name runtime hooks (rebuilt from R100 behaviour). */
#include "native_layout72.h"
#include "registers92.inc"
.text
.macro s98_base reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.macro s98_jump target
 s98_base x16,x17
 mov x17,#(\target & 0xffff)
 movk x17,#(\target >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm

/* The original reset frame leaves sp+8 free. Store the validated grade-I
 * row there across the unmodified price, refund and payment callbacks. */
.global skill_reset_check2925
skill_reset_check2925:
 mov x0,x21
 s98_base x1,x9
 bl skill_reset_base2925
 cbz x0,.Lreset_invalid2925
 str x0,[sp,#8]
 mov x0,x19
 s98_jump 0x207d98
.Lreset_invalid2925:
 s98_jump 0x207e38

.global skill_reset_store2925
skill_reset_store2925:
 mov x0,x19
 mov w1,w21
 ldr x2,[sp,#8]
 s98_base x3,x9
 bl skill_reset_commit2925
 mov w0,#1
 s98_jump 0x207e3c

/* HUD visibility only. The caller already verified the playable army,
 * owner, attached general and battle mode. A scenario general without a
 * personal FitArmyId uses its existing army row as the picker anchor. */
.global scenario_troop_button2925
scenario_troop_button2925:
 cmp w27,#1
 b.ge .Ltroop_ready2925
 ldr x9,[x23,#8]
 cbz x9,.Ltroop_no_row2925
 ldr w27,[x9]
.Ltroop_no_row2925:
 cmp w27,#1
.Ltroop_ready2925:
 s98_jump 0xdc1c18

.global skin_wearable_entry2925
skin_wearable_entry2925:
 s98_base x2,x9
 b skin_wearable2925

/* Native assignment / compact World load, after all ordinary grades and
 * equipment have been restored, before the original Army refresh. */
.global skills_army_refresh2923
skills_army_refresh2923:
 stp x0,x30,[sp,#-0x10]!
 s98_base x1,x9
 bl skills_army2923
 ldp x0,x30,[sp],#0x10
 s98_jump 0x1959ec

/* Five compact writer calls: keep their real General ABI pointer. */
.global skills_world_grade_entry2923
skills_world_grade_entry2923:
 s98_base x3,x9
 b skills_world_grade2923

/* The stock writer preserves x28 across every call and never uses it itself.
 * Each invocation owns its own view, including nested cache notifications. */
.global skin_save_entry106
skin_save_entry106:
 sub sp,sp,#96
 stp x28,x30,[sp]
 stp x0,x1,[sp,#16]
 add x1,sp,#32
 s98_base x2,x9
 bl skin_snapshot106
 mov x28,x0
 ldp x0,x1,[sp,#16]
 bl .Lstock_skin_save106
 ldp x28,x30,[sp]
 add sp,sp,#96
 ret
.Lstock_skin_save106:
 sub sp,sp,#0x70
 s98_jump 0x1bd17b8
.global skin_save_bounds106
skin_save_bounds106:
 cbz x28,1f
 ldp x8,x10,[x28]
 s98_jump 0x1bd17e0
1: ldp x8,x10,[x19,#0xb0]
 s98_jump 0x1bd17e0
.global skin_save_begin106
skin_save_begin106:
 cbz x28,1f
 ldr x8,[x28]
 s98_jump 0x1bd19d0
1: ldr x8,[x19,#0xb0]
 s98_jump 0x1bd19d0
.global skin_choices_entry106
skin_choices_entry106:
 registers_save92
 mov x0,x19
 ldr x1,[sp,#0x2d0]
 add x2,sp,#0x2f0
 mov w3,w21
 mov w4,w23
 mov w5,w24
 s98_base x6,x9
 bl skin_choices106
 registers_restore92
 add sp,sp,#0x2c0
 mov x22,x19
 s98_jump 0x1bd16cc
.global skin_empty_entry106
skin_empty_entry106:
 registers_save92
 mov x0,x19
 ldr x1,[sp,#0x2d0]
 mov w2,w24
 s98_base x3,x9
 bl skin_empty_cosmetic106
 cbz w0,1f
 registers_restore92
 add sp,sp,#0x2c0
 ldr x27,[sp,#0x10]
 s98_jump 0x1bd172c
1: registers_restore92
 add sp,sp,#0x2c0
 ldr x8,[x19,#0xb0]
 s98_jump 0x1bd1658
.global skin_commit_entry106
skin_commit_entry106:
 registers_save92
 mov x0,x19
 mov x1,x27
 mov w2,w24
 s98_base x3,x9
 bl skin_commit106
 registers_restore92
 add sp,sp,#0x2c0
 s98_jump 0x1bd1730

/* 0x1d4f3c skill list icon (bl): signature icon first, then the stock name; shows the image. */
.global skills_icon_list98
skills_icon_list98:
 stp x29,x30,[sp,#-0x10]!
 mov x2,x20
 s98_base x3,x9
 mov w4,#1
 bl skills_icon98
 ldp x29,x30,[sp],#0x10
 ret

/* 0x2b6b68 skill detail icon (bl). */
.global skills_icon_detail98
skills_icon_detail98:
 stp x29,x30,[sp,#-0x10]!
 mov x2,x22
 s98_base x3,x9
 mov w4,#0
 bl skills_icon98
 ldp x29,x30,[sp],#0x10
 ret

/* 0x1c9394 recruit: grant exclusive skills to the recruited general (x21). */
.global skills_recruit_entry98
skills_recruit_entry98:
 registers_save92
 mov x0,x21
 s98_base x1,x9
 bl skills_recruit98
 registers_restore92
 add sp,sp,#0x2c0
 ldr x0,[x19]
 s98_jump 0x1c9398

/* 0x2eb864 setText(std::string) second form: same gold handling as set_text92. */
.global gold_set_text_entry98
gold_set_text_entry98:
 cbz x1,1f
 stp x29,x30,[sp,#-0x30]!
 mov x29,sp
 stp x19,x20,[sp,#0x10]
 stp x21,x22,[sp,#0x20]
 mov x19,x0
 mov x20,x1
 mov x0,x1
 s98_base x1,x9
 mov x2,x19
 bl officer_match_label2927
 mov w21,w0
 mov x0,x19
 mov x1,x20
 s98_base x16,x17
 mov x17,#0xb868
 movk x17,#0x2e,lsl #16
 add x16,x16,x17
 blr x16
 mov x0,x19
 mov x1,x20
 s98_base x2,x9
 bl nameplate_bind110
 mov w1,w0
 mov x0,x19
 mov w3,w21
 s98_base x2,x9
 bl officer_finish2927
 mov x0,x19
 mov x1,x20
 s98_base x2,x9
 mov x3,sp
 mov x4,x24
 mov x5,x27
 bl officer_real_context2927
 mov x0,x19
 ldp x21,x22,[sp,#0x20]
 ldp x19,x20,[sp,#0x10]
 ldp x29,x30,[sp],#0x30
1:ret

/* 0x2eba34 setColor(value): keep gold while the label is marked; remember the requested colour. */
.global gold_colour_entry98
gold_colour_entry98:
 stp x29,x30,[sp,#-0x20]!
 mov x29,sp
 str x19,[sp,#0x10]
 mov x19,x0
 s98_base x2,x9
 bl gold_colour98
 mov w1,w0
 mov x0,x19
 ldr x19,[sp,#0x10]
 ldp x29,x30,[sp],#0x20
 ldr x8,[x0,#0x1c0]
 s98_jump 0x2eba38

/* 0x2eba58 setColor(const Color3B&). */
.global gold_colour_ptr_entry98
gold_colour_ptr_entry98:
 stp x29,x30,[sp,#-0x20]!
 mov x29,sp
 str x19,[sp,#0x10]
 mov x19,x0
 s98_base x2,x9
 bl gold_colour_ptr98
 mov x1,x0
 mov x0,x19
 ldr x19,[sp,#0x10]
 ldp x29,x30,[sp],#0x20
 stp x20,x19,[sp,#-0x20]!
 s98_jump 0x2eba5c
