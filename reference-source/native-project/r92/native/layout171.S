#include "native_layout72.h"
#include "registers92.inc"
.section .text147,"ax"
.macro base171
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
.endm
/* No observer stack frame remains while the native virtual method executes.
 * Its LR is the same return address as the replaced BLR instruction. */
.global widget_arrange_call171
widget_arrange_call171:
 registers_save92
 mov w2,#3
 bl widget_trace171
 registers_restore92
 add sp,sp,#0x2c0
 br x8
.global widget_arrange_hidden171
widget_arrange_hidden171:
 registers_save92
 mov x1,x20
 mov w2,#5
 bl widget_trace171
 registers_restore92
 add sp,sp,#0x2c0
 br x8
.global widget_arrange_done171
widget_arrange_done171:
 registers_save92
 mov x0,x19
 mov x1,x20
 mov w2,#4
 bl widget_trace171
 registers_restore92
 add sp,sp,#0x2c0
 base171
 mov x17,#0x6384
 movk x17,#0x2e,lsl #16
 add x16,x16,x17
 ldr x8,[x21,#0x28]
 br x16
