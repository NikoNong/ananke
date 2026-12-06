#include "native_layout72.h"
.text
.macro jump157 address
 adr x16,recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#(\address & 0xffff)
 movk x17,#(\address >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
.global reward_item_stock157
reward_item_stock157:
 sub sp,sp,#0x60
 jump157 0x2ac230
.global reward_open157
reward_open157:
 stp x19,x20,[sp,#-32]!
 stp x29,x30,[sp,#16]
 mov x19,x0
 bl reward_open_stock157
 mov x20,x0
 mov x0,x19
 bl reward_prune157
 mov x0,x20
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#32
 ret
reward_open_stock157:
 sub sp,sp,#0xb0
 jump157 0x2ab894
