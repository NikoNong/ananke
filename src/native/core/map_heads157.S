#include "native_layout72.h"
.text
.global map_head_entry157
map_head_entry157:
 stp x19,x20,[sp,#-32]!
 stp x29,x30,[sp,#16]
 mov x19,x0
 mov w20,w1
 bl map_head157
 cbnz w0,1f
 mov x0,x19
 mov w1,w20
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#32
 b map_head_stock157
1:
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#32
 ret
.global map_head_stock157
map_head_stock157:
 sub sp,sp,#0xc0
 adr x16,recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x0934
 movk x17,#0x630,lsl #16
 add x16,x16,x17
 br x16
