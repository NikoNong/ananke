#include "native_layout72.h"
.text
.macro search_base48 reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.macro search_jump48 address
 search_base48 x16,x17
 mov x17,#(\address & 0xffff)
 movk x17,#(\address >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
.global search_open_entry48
search_open_entry48:
 stp x0,x30,[sp,#-16]!
 search_base48 x1,x9
 bl search_open48
 ldp x0,x30,[sp],#16
 stp x20,x19,[sp,#-32]!
 search_jump48 0x2596ac
.global search_close_entry48
search_close_entry48:
 stp x0,x30,[sp,#-16]!
 search_base48 x1,x9
 bl search_close48
 ldp x0,x30,[sp],#16
 str x19,[sp,#-32]!
 search_jump48 0x25a484
.global search_delete_entry48
search_delete_entry48:
 stp x0,x30,[sp,#-16]!
 search_base48 x1,x9
 bl search_close48
 ldp x0,x30,[sp],#16
 str x19,[sp,#-32]!
 search_jump48 0x25a4d8
.global search_uninit_entry48
search_uninit_entry48:
 stp x0,x30,[sp,#-16]!
 search_base48 x1,x9
 bl search_close48
 ldp x0,x30,[sp],#16
 mov w0,#1
 ret
.global search_filter_entry48
search_filter_entry48:
 stp x29,x30,[sp,#-16]!
 search_base48 x16,x17
 mov x17,#0x1300
 movk x17,#0x188,lsl #16
 add x16,x16,x17
 blr x16
 mov w2,w0
 mov x0,x19
 search_base48 x1,x9
 bl search_filter48
 ldp x29,x30,[sp],#16
 ret
.global search_tick_entry48
search_tick_entry48:
 stp x0,x30,[sp,#-32]!
 str q0,[sp,#16]
 search_base48 x1,x9
 bl search_tick48
 ldr q0,[sp,#16]
 ldp x0,x30,[sp],#32
 sub sp,sp,#0x50
 search_jump48 0x259f40
.global skin_switch_entry48
skin_switch_entry48:
 stp x0,x1,[sp,#-32]!
 str x30,[sp,#16]
 search_base48 x16,x17
 mov x17,#0x17b4
 movk x17,#0x1bd,lsl #16
 add x16,x16,x17
 blr x16
 ldp x0,x1,[sp]
 search_base48 x2,x9
 bl skin_extend48
 ldr x30,[sp,#16]
 add sp,sp,#32
 ret
