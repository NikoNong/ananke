#include "native_layout72.h"
.text
.macro base90 reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.global crownless_skill_render_entry90
crownless_skill_render_entry90:
 stp x19,x20,[sp,#-32]!
 stp x29,x30,[sp,#16]
 mov x19,x0
 mov x20,x2
 bl crownless_skill_render_stock90
 mov x0,x19
 mov x1,x20
 base90 x2,x9
 bl crownless_skill_label90
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#32
 ret
crownless_skill_render_stock90:
 stp x22,x21,[sp,#-0x30]!
 base90 x16,x17
 mov x17,#0x4ef4
 movk x17,#0x1d,lsl #16
 add x16,x16,x17
 br x16
