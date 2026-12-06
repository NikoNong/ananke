#include "native_layout72.h"
.text
.macro base_ui59 reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.macro jump_ui59 address
 base_ui59 x16,x17
 mov x17,#(\address & 0xffff)
 movk x17,#(\address >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
.global luck_render_entry59
luck_render_entry59:
 stp x0,x1,[sp,#-32]!
 str x30,[sp,#16]
 bl luck_render_stock59
 ldp x0,x1,[sp]
 base_ui59 x2,x9
 bl luck_banner59
 ldr x30,[sp,#16]
 add sp,sp,#32
 ret
.global luck_render_stock59
luck_render_stock59:
 jump_ui59 0x71801c4
.global obtain_entry59
obtain_entry59:
 stp x0,x30,[sp,#-16]!
 bl obtain_stock59
 ldr x0,[sp]
 base_ui59 x1,x9
 bl obtain_layout59
 ldp x0,x30,[sp],#16
 ret
obtain_stock59:
 jump_ui59 0x1d4024
.global rank_limit_entry59
rank_limit_entry59:
 base_ui59 x1,x9
 b rank_limit59
.macro rank_gate59 name,address,upgrade
.global \name
\name:
 stp x0,x30,[sp,#-16]!
 base_ui59 x1,x9
 bl rank_allowed59
 mov w9,w0
 ldp x0,x30,[sp],#16
 cbnz w9,1f
 mov w0,wzr
 ret
1:
.if \upgrade
 sub sp,sp,#0x60
.else
 ldr x8,[x0,#0xc8]
.endif
 jump_ui59 \address
.endm
rank_gate59 rank_can_entry59,0x208054,0
rank_gate59 rank_upgrade_entry59,0x2081e0,1
