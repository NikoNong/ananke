#include "native_layout72.h"
.text
.global raven_routes_condition_entry139
raven_routes_condition_entry139:
 stp x0,x1,[sp,#-32]!
 stp x29,x30,[sp,#16]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl raven_routes_condition139
 cmn w0,#1
 b.eq 1f
 ldp x29,x30,[sp,#16]
 add sp,sp,#32
 ret
1:
 ldp x29,x30,[sp,#16]
 ldp x0,x1,[sp],#32
 sub sp,sp,#0x40
 b raven_routes_condition_continue139
