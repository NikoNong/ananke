#include "native_layout72.h"
.text
.macro base67 reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.macro jump67 address
 base67 x16,x17
 mov x17,#(\address & 0xffff)
 movk x17,#(\address >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
.macro cap67 name,ui,resume
.global \name
\name:
 stp x0,x1,[sp,#-160]!
 stp x2,x3,[sp,#16]
 stp x4,x5,[sp,#32]
 stp x6,x7,[sp,#48]
 stp x8,x9,[sp,#64]
 stp x10,x11,[sp,#80]
 stp x12,x13,[sp,#96]
 stp x14,x15,[sp,#112]
 stp x16,x17,[sp,#128]
 str x30,[sp,#144]
.if \ui
 ldr x0,[x20,#0x270]
 mov x1,x25
.else
 mov x0,x20
 mov x1,x22
.endif
 bl skill_ceiling67
 str w0,[sp,#152]
 ldp x2,x3,[sp,#16]
 ldp x4,x5,[sp,#32]
 ldp x6,x7,[sp,#48]
 ldp x8,x9,[sp,#64]
 ldp x10,x11,[sp,#80]
 ldp x12,x13,[sp,#96]
 ldp x14,x15,[sp,#112]
 ldp x16,x17,[sp,#128]
 ldr x30,[sp,#144]
 ldr w8,[sp,#152]
 ldp x0,x1,[sp],#160
 jump67 \resume
.endm
cap67 skill_ui_cap_entry67,1,0x262280
cap67 skill_paid_cap_entry67,0,0x207ab0
.global skill_requirement_entry67
skill_requirement_entry67:
 stp x29,x30,[sp,#-16]!
 ldr x2,[x20,#0x270]
 mov x3,x25
 base67 x4,x9
 bl skill_requirement67
 ldp x29,x30,[sp],#16
 ret
.global skill_requirement_name_entry67
skill_requirement_name_entry67:
 /* The original 1a0bc4 discards the required rank and substitutes the
  * current rank. Preserve w1's computed requirement and only add Nation. */
 mov w0,w1
 mov w1,wzr
 ldr x9,[x20,#0x270]
 cbz x9,1f
 ldr x9,[x9,#0x78]
 cbz x9,1f
 ldr w1,[x9,#0xf8]
1:
 jump67 0x1a0bdc
