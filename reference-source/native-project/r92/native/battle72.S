#include "native_layout72.h"
.text
.macro b72_base reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.macro b72_jump address
 b72_base x16,x17
 mov x17,#(\address & 0xffff)
 movk x17,#(\address >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
.macro b72_save
 sub sp,sp,#0x2c0
 stp x0,x1,[sp]
 stp x2,x3,[sp,#0x10]
 stp x4,x5,[sp,#0x20]
 stp x6,x7,[sp,#0x30]
 stp x8,x9,[sp,#0x40]
 stp x10,x11,[sp,#0x50]
 stp x12,x13,[sp,#0x60]
 stp x14,x15,[sp,#0x70]
 stp x16,x17,[sp,#0x80]
 stp x18,x30,[sp,#0x90]
 mrs x8,nzcv
 str x8,[sp,#0xa0]
 mrs x8,fpsr
 str w8,[sp,#0xa8]
 mrs x8,fpcr
 str w8,[sp,#0xac]
 stp q0,q1,[sp,#0xb0]
 stp q2,q3,[sp,#0xd0]
 stp q4,q5,[sp,#0xf0]
 stp q6,q7,[sp,#0x110]
 stp q8,q9,[sp,#0x130]
 stp q10,q11,[sp,#0x150]
 stp q12,q13,[sp,#0x170]
 stp q14,q15,[sp,#0x190]
 stp q16,q17,[sp,#0x1b0]
 stp q18,q19,[sp,#0x1d0]
 stp q20,q21,[sp,#0x1f0]
 stp q22,q23,[sp,#0x210]
 stp q24,q25,[sp,#0x230]
 stp q26,q27,[sp,#0x250]
 stp q28,q29,[sp,#0x270]
 stp q30,q31,[sp,#0x290]
.endm
.macro b72_restore
 ldp q0,q1,[sp,#0xb0]
 ldp q2,q3,[sp,#0xd0]
 ldp q4,q5,[sp,#0xf0]
 ldp q6,q7,[sp,#0x110]
 ldp q8,q9,[sp,#0x130]
 ldp q10,q11,[sp,#0x150]
 ldp q12,q13,[sp,#0x170]
 ldp q14,q15,[sp,#0x190]
 ldp q16,q17,[sp,#0x1b0]
 ldp q18,q19,[sp,#0x1d0]
 ldp q20,q21,[sp,#0x1f0]
 ldp q22,q23,[sp,#0x210]
 ldp q24,q25,[sp,#0x230]
 ldp q26,q27,[sp,#0x250]
 ldp q28,q29,[sp,#0x270]
 ldp q30,q31,[sp,#0x290]
 ldr w8,[sp,#0xa8]
 msr fpsr,x8
 ldr w8,[sp,#0xac]
 msr fpcr,x8
 ldr x8,[sp,#0xa0]
 msr nzcv,x8
 ldp x0,x1,[sp]
 ldp x2,x3,[sp,#0x10]
 ldp x4,x5,[sp,#0x20]
 ldp x6,x7,[sp,#0x30]
 ldp x8,x9,[sp,#0x40]
 ldp x10,x11,[sp,#0x50]
 ldp x12,x13,[sp,#0x60]
 ldp x14,x15,[sp,#0x70]
 ldp x16,x17,[sp,#0x80]
 ldp x18,x30,[sp,#0x90]
.endm
.global battle_begin_entry72
battle_begin_entry72:
 b72_save
 b72_base x1,x9
 bl actions_normal_battle_allowed92
 cbnz w0,1f
 b72_restore
 add sp,sp,#0x2c0
 ret
1:
 ldr x0,[sp]
 b72_base x1,x9
 bl battle_begin72
 b72_restore
 add sp,sp,#0x2c0
 b72_jump 0x17d0600
.macro b72_packet name,phase,resume
.global \name
\name:
 b72_save
 mov w0,w20
 .if \phase == 0
 mov x1,x25
 .else
 ldr x1,[sp,#0x2d0]
 .endif
 ldr x2,[sp]
 mov w3,#\phase
 b72_base x4,x9
 bl battle_damage72
 str w0,[sp,#0x2b0]
 b72_restore
 ldr w20,[sp,#0x2b0]
 mov w1,w20
 add sp,sp,#0x2c0
 b72_jump \resume
.endm
b72_packet battle_primary_entry72,0,0x24eb38
b72_packet battle_counter_entry72,1,0x24edd8
