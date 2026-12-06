#include "native_layout72.h"
.text
.macro ac92_base reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.global active_scene_entry92
active_scene_entry92:
 stp x19,x20,[sp,#-32]!
 stp x29,x30,[sp,#16]
 mov x19,x0
 bl active_scene_original92
 mov x20,x0
 mov x0,x19
 ac92_base x1,x9
 bl active_bind92
 mov x0,x20
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#32
 ret
active_scene_original92:
 str x19,[sp,#-32]!
 b active_scene_continue92
