#include "native_layout72.h"
.text
.macro base_clamp101 reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
/* Replaces the first instruction of 0x206b4c (sub sp,sp,#0x50). */
.global init_clamp_entry101
init_clamp_entry101:
 stp x0,x1,[sp,#-32]!
 str x30,[sp,#16]
 mov w0,w2
 mov w1,w3
 base_clamp101 x2,x9
 bl init_clamp101
 lsr x3,x0,#32
 mov w2,w0
 ldr x30,[sp,#16]
 ldp x0,x1,[sp],#32
 sub sp,sp,#0x50
 base_clamp101 x16,x17
 mov x17,#0x6b50
 movk x17,#0x20,lsl #16
 add x16,x16,x17
 br x16
