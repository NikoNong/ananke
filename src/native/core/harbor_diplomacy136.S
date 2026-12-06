#include "native_layout72.h"
#include "registers92.inc"
.text
.macro d136_base reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.macro d136_publish name,target
.global \name
\name:
 /* The preceding original call published the relation table. Preserve this
  * following world-state publish too, before observing the committed result. */
 stp x19,x30,[sp,#-16]!
 d136_base x16,x17
 mov x17,#(\target & 0xffff)
 movk x17,#(\target >> 16),lsl #16
 add x16,x16,x17
 blr x16
 registers_save92
 d136_base x1,x9
 mov x0,#0xfa50
 movk x0,#0x39f,lsl #16
 add x0,x0,x1
 bl harbor_diplomacy136
 registers_restore92
 add sp,sp,#0x2c0
 ldp x19,x30,[sp],#16
 ret
.endm
d136_publish harbor_diplomacy_publish136,0x200e85c
d136_publish harbor_diplomacy_restore136,0x203c1b0

/* Shared routines also accept preview state. Carry the original state pointer
 * through the complete callee; the C observer ignores every scratch address.
 * Execute the displaced prologue inside a called trampoline so the original
 * saved LR still returns here, including the original early-error returns. */
.macro d136_wrap name
.global \name
\name:
 stp x19,x30,[sp,#-16]!
 mov x19,x0
 bl \name\()_original
 registers_save92
 mov x0,x19
 d136_base x1,x9
 bl harbor_diplomacy136
 registers_restore92
 add sp,sp,#0x2c0
 ldp x19,x30,[sp],#16
 ret
.endm
d136_wrap harbor_diplomacy_apply136
harbor_diplomacy_apply136_original:
 mov x8,x0
 b rep_apply_body
d136_wrap harbor_diplomacy_rebuild136
harbor_diplomacy_rebuild136_original:
 sub sp,sp,#0x170
 b harbor_diplomacy_rebuild_continue136
d136_wrap harbor_diplomacy_sync136
harbor_diplomacy_sync136_original:
 stp x29,x30,[sp,#-0x60]!
 b harbor_diplomacy_sync_continue136
.global harbor_diplomacy_extend136
harbor_diplomacy_extend136:
 /* Dynamic country registration writes the live table directly. Observe
  * even an error return after a partial extension; an unseen missing pair
  * must never be accepted as peace by the continuous-stay rule. */
 stp x19,x30,[sp,#-16]!
 bl harbor_diplomacy_extend136_original
 registers_save92
 d136_base x1,x9
 mov x0,#0xfa50
 movk x0,#0x39f,lsl #16
 add x0,x0,x1
 bl harbor_diplomacy136
 registers_restore92
 add sp,sp,#0x2c0
 ldp x19,x30,[sp],#16
 ret
harbor_diplomacy_extend136_original:
 str d8,[sp,#-0x70]!
 b harbor_diplomacy_extend_continue136
.global harbor_diplomacy_turn136
harbor_diplomacy_turn136:
 /* Original final write after every pair has advanced, still with state x0.
  * Observe only the live state; replay and AI scratch states are ignored. */
 registers_save92
 ldr w2,[x0,#0x20]
 str w1,[x0,#0x20]
 d136_base x3,x9
 bl ai_coalition_turn2925
 ldr x0,[sp]
 d136_base x1,x9
 bl harbor_diplomacy136
 registers_restore92
 add sp,sp,#0x2c0
.global harbor_diplomacy_turn_resume136
harbor_diplomacy_turn_resume136:
 b harbor_diplomacy_turn_continue136

/* Registration validates the CCountry and its live eligibility *before* this
 * equality test. Seen keys are polity IDs, while the World vector contains
 * individual corps. A second corps must not add a duplicate config row. */
.global diplomacy_roster_duplicate2925
diplomacy_roster_duplicate2925:
 b.eq 1f
 b diplomacy_compare_next2925
1:
 add x19,x19,#8
 cmp x19,x20
 b.hs 2f
 b diplomacy_roster_actor2925
2:
 ldr w9,[x21,#0xa68]
 b diplomacy_roster_finished2925

/* Keep the polity active when any of its validated live corps is active.
 * The caller also needs NZCV for template==player immediately afterwards. */
.global diplomacy_combine_liveness2925
diplomacy_combine_liveness2925:
 ldrb w9,[x24,x27]
 cmp w8,w9
 csel w8,w8,w9,hs
 strb w8,[x24,x27]
 cmp w26,w28
 b diplomacy_store_player2925

/* The stock wallet/negotiation resolver found another matching template in
 * the verified World vector. The C routine resolves only a unique active
 * recipient or the actual human player. Ambiguous AI treasuries stay closed. */
.global diplomacy_recipient2925
diplomacy_recipient2925:
 registers_save92
 mov x0,x11
 mov x1,x22
 mov x2,x19
 d136_base x3,x9
 bl diplomacy_recipient_choice2925
 mov x22,x0
 registers_restore92
 add sp,sp,#0x2c0
 cbnz x22,1f
 b diplomacy_recipient_error2925
1:
 b diplomacy_recipient_continue2925

/* The original terrain cost has already checked the occupant. Its building
 * body owner compare incorrectly denies even an allied empty stable. */
.global diplomacy_facility_move2925
diplomacy_facility_move2925:
 b.ne 1f
 b facility_move_continue2925
1:
 stp x0,x30,[sp,#-16]!
 mov x1,x0
 mov x0,x21
 mov w2,wzr
 d136_base x3,x9
 bl diplomacy_facility2925
 cmp w0,#1
 ldp x0,x30,[sp],#16
 b.ne 2f
 b facility_move_continue2925
2:
 b facility_move_refuse2925

.global diplomacy_facility_button2925
diplomacy_facility_button2925:
 stp x0,x30,[sp,#-16]!
 mov x0,x20
 mov x1,x21
 mov w2,#1
 d136_base x3,x9
 bl diplomacy_facility2925
 mov w8,w0
 ldp x0,x30,[sp],#16
 tbnz w8,#31,1f
 cbz w8,2f
 b facility_button_show2925
2:
 b facility_button_skip2925
1:
 ldr x8,[x20,#0x120]
 b facility_button_stock2925

.macro d2925_facility_check name,refuse,allow
.global \name
\name:
 cbnz x0,1f
 b \refuse
1:
 stp x0,x30,[sp,#-16]!
 mov x1,xzr
 mov w2,#1
 d136_base x3,x9
 bl diplomacy_facility2925
 mov w8,w0
 ldp x0,x30,[sp],#16
 cbnz w8,2f
 b \refuse
2:
 b \allow
.endm
d2925_facility_check diplomacy_facility_confirm2925,facility_confirm_skip2925,facility_confirm_continue2925
d2925_facility_check diplomacy_facility_apply2925,facility_apply_skip2925,facility_apply_continue2925

.global diplomacy_facility_order_gate2925
diplomacy_facility_order_gate2925:
 stp x0,x30,[sp,#-16]!
 mov x1,x19
 d136_base x2,x9
 bl diplomacy_facility_order2925
 mov w8,w0
 ldp x0,x30,[sp],#16
 tbnz w8,#31,1f
 mov w0,w8
 b facility_order_return2925
1:
 ldr x8,[x0,#0x120]
 b facility_order_stock2925

.global diplomacy_muster_offer2925
diplomacy_muster_offer2925:
 d136_base x1,x9
 b diplomacy_muster_auto2925

.global diplomacy_muster_press2925
diplomacy_muster_press2925:
 stp x0,x1,[sp,#-32]!
 stp x2,x30,[sp,#16]
 d136_base x3,x9
 bl diplomacy_muster_manual2925
 mov w8,w0
 ldp x2,x30,[sp,#16]
 ldp x0,x1,[sp],#32
 cbnz w8,1f
 b muster_manual_stock2925
1:
 ret

.global diplomacy_muster_accept2925
diplomacy_muster_accept2925:
 stp x0,x30,[sp,#-16]!
 mov x0,x19
 mov x1,x20
 d136_base x2,x9
 bl diplomacy_muster_stale2925
 mov w8,w0
 ldp x0,x30,[sp],#16
 cbnz w8,1f
 ldr w8,[x20,#0x20]
 b muster_accept_stock2925
1:
 b muster_accept_handled2925

.section .textpresentation2928,"ax",@progbits
#include "rep_apply.inc"
