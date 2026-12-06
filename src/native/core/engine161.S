.section .text147,"ax"
#include "native_layout72.h"
.macro go161 address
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
.global map_texture_guard161
map_texture_guard161:
 cbz x0,1f
 str x0,[x23]
 go161 0x1e1b68
1:
 /* The original author's alternate texture loader has already run. Its
  * non-owner path also needs a null check before reading texture dimensions. */
 mov x0,x20
 ldr w1,[sp,#0x1c]
 mov w2,w22
 stp x29,x30,[sp,#-16]!
 bl map_failure161
 ldp x29,x30,[sp],#16
 /* Original failure cleanup restores texture scale, TLS and all saved regs. */
 go161 0x189c970
.global manager_stock161
manager_stock161:
 .inst 0xfc1b0fe8
 go161 0x1eaf70
