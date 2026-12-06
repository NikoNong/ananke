#include "native_layout72.h"
.section .text147,"ax",@progbits
.macro base176 reg,tmp
 adrp \reg,recruit_entry10
 add \reg,\reg,:lo12:recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.global collection_status176
collection_status176:
 stp x29,x30,[sp,#-0x20]!
 stp x19,x20,[sp,#0x10]
 mov x29,sp
 mov x19,x0
 bl collection_status_stock176
 mov x0,x19
 bl collection_after176
 ldp x19,x20,[sp,#0x10]
 ldp x29,x30,[sp],#0x20
 ret
.global collection_status_stock176
collection_status_stock176:
 stp x29,x30,[sp,#-0xe0]!
 base176 x16,x17
 mov x17,#0x2404
 movk x17,#0xa0,lsl #16
 add x16,x16,x17
 br x16
