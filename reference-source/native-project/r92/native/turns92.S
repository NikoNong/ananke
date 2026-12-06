#include "native_layout72.h"
.text
.macro t92_base reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
/* These three BL sites pass country in x0 and keep world in x19. The
 * original callees take no other arguments. x19..x29 stay AAPCS-preserved. */
.macro t92_boundary name,phase,target
.global \name
\name:
 stp x0,x30,[sp,#-32]!
 mov x1,x19
 mov w2,#\phase
 t92_base x3,x9
 bl turns_enter92
 ldr x0,[sp]
 t92_base x16,x17
 mov x17,#(\target & 0xffff)
 movk x17,#(\target >> 16),lsl #16
 add x16,x16,x17
 blr x16
 str x0,[sp,#16]
 ldr x0,[sp]
 .if \phase == 1
 mov w1,#2
 .else
 mov w1,#0
 .endif
 t92_base x2,x9
 bl turns_leave92
 ldr x0,[sp,#16]
 ldr x30,[sp,#8]
 add sp,sp,#32
 ret
.endm
t92_boundary turns_begin_entry92,1,0x81311dc
t92_boundary turns_end_entry92,3,0x204714

/* Rebind only btn_end. Keep the authored normal handler and both confirmation branches. */
.global turn_timing_register2930
turn_timing_register2930:
 adrp x3,turn_timing_button2930
 add x3,x3,:lo12:turn_timing_button2930
 t92_base x16,x17
 mov x17,#0x5ba0
 movk x17,#0x1e,lsl #16
 add x16,x16,x17
 br x16
turn_timing_button2930:
 stp x0,x1,[sp,#-32]!
 stp x2,x30,[sp,#16]
 mov x0,x2
 t92_base x1,x9
 bl turn_timing_pressed2930
 ldp x2,x30,[sp,#16]
 ldp x0,x1,[sp],#32
 t92_base x16,x17
 mov x17,#0xeb3c
 movk x17,#0x26,lsl #16
 add x16,x16,x17
 br x16

.macro tt_commit2930 name,target
.global \name
\name:
 stp x0,x30,[sp,#-16]!
 t92_base x1,x9
 bl turn_timing_commit2930
 ldp x0,x30,[sp],#16
 t92_base x16,x17
 mov x17,#(\target & 0xffff)
 movk x17,#(\target >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
tt_commit2930 turn_timing_world2930,0x1ea538
tt_commit2930 turn_timing_local2930,0x1ea4c8
