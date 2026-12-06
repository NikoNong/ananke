#include "native_layout72.h"
.section .text2913,"ax",@progbits
.global realism_orders_entry2918
.type realism_orders_entry2918,@function
realism_orders_entry2918:
 /* Whole-function entry: retain every integer argument and original LR.
  * No mid-function/live SIMD state is borrowed here. */
 sub sp,sp,#80
 stp x0,x1,[sp]
 stp x2,x3,[sp,#16]
 stp x4,x5,[sp,#32]
 stp x6,x7,[sp,#48]
 str x30,[sp,#64]
 adrp x2,recruit_entry10
 add x2,x2,:lo12:recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl realism_orders_allow2918
 cbz w0,.Lorders_reject2918
 ldp x0,x1,[sp]
 ldp x2,x3,[sp,#16]
 ldp x4,x5,[sp,#32]
 ldp x6,x7,[sp,#48]
 ldr x30,[sp,#64]
 add sp,sp,#80
 b realism_orders_stock2918
.Lorders_reject2918:
 ldr x30,[sp,#64]
 add sp,sp,#80
 mov w0,wzr
 ret
.size realism_orders_entry2918,.-realism_orders_entry2918

/* Preserve the stock population calculation and all author hooks inside it.
 * All consumers (recruitment, AI and the HUD) call the same function. */
.global conquest_population_entry2925
.type conquest_population_entry2925,@function
conquest_population_entry2925:
 stp x19,x30,[sp,#-16]!
 mov x19,x0
 bl .Lpopulation_original2925
 mov w1,w0
 mov x0,x19
 ldp x19,x30,[sp],#16
 b conquest_population_capacity2925
.Lpopulation_original2925:
 str x25,[sp,#-0x50]!
 b conquest_population_continue2925
.size conquest_population_entry2925,.-conquest_population_entry2925

.global tech_reset_click_entry2925
.type tech_reset_click_entry2925,@function
tech_reset_click_entry2925:
 stp x0,x1,[sp,#-32]!
 stp x2,x30,[sp,#16]
 bl tech_handle_reset2925
 cbnz w0,.Ltech_reset_handled2925
 ldp x2,x30,[sp,#16]
 ldp x0,x1,[sp],#32
 sub sp,sp,#0x50
 b tech_reset_click_continue2925
.Ltech_reset_handled2925:
 ldp x2,x30,[sp,#16]
 ldp x0,x1,[sp],#32
 ret
.size tech_reset_click_entry2925,.-tech_reset_click_entry2925

.global overview_frame_entry2925
.type overview_frame_entry2925,@function
overview_frame_entry2925:
 /* The stock local snapshot (sp..sp+0x3f) is dead once its guard at
  * 2000e0c has passed. Keep the original viewport floats across the C call. */
 mov x1,sp
 sub sp,sp,#16
 stp s3,s4,[sp]
 mov x0,x19
 adrp x2,overview_authored_bounds2925
 add x2,x2,:lo12:overview_authored_bounds2925
 bl overview_bounds2925
 ldp s3,s4,[sp]
 add sp,sp,#16
 mov x8,sp
 ldp s0,s1,[x8,#8]
 fdiv s2,s3,s0
 fdiv s5,s4,s1
 fmax s2,s2,s5
 ldr s6,[x19,#0x84]
 fmin s2,s2,s6
 mov w12,#0x7fffff
 b overview_frame_continue2925
.size overview_frame_entry2925,.-overview_frame_entry2925
