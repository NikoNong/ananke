.section .text147,"ax"
.global loading_open_entry149
loading_open_entry149:
 b loading_open149
.global loading_tick_entry149
loading_tick_entry149:
 b loading_tick149
#include "native_layout72.h"
.macro go149 address
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#(\address & 0xffff)
 movk x17,#(\address >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
.global texture_entry149
texture_entry149:
 b texture_load149
.global texture_stock149
texture_stock149:
 sub sp,sp,#0xb0
 go149 0x1739f8
.macro clear149 name,resume,first
.global \name
\name:
 stp x0,x30,[sp,#-16]!
 bl texture_clear149
 ldp x0,x30,[sp],#16
 .inst \first
 go149 \resume
.endm
clear149 texture_shutdown149,0x1732e8,0xf81c0ff7
clear149 texture_destruct149,0x1730f0,0xf81c0ff7
