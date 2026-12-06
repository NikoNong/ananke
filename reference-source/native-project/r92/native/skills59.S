#include "native_layout72.h"
.text
.macro base59 reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.macro jump59 address
 base59 x16,x17
 mov x17,#(\address & 0xffff)
 movk x17,#(\address >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
.macro count59 name,resume
.global \name
\name:
 stp x0,x30,[sp,#-16]!
 mov x0,x8
 bl skill_slots59
 mov w1,w0
 ldp x0,x30,[sp],#16
 jump59 \resume
.endm
count59 upgrade_count59,0x261f14
count59 reset_count59,0x29e33c
/* Preview generals need their signature before the repeater count is read.
 * This path only prepares the in-memory list; it never recruits or saves. */
.global detail_count59
detail_count59:
 stp x0,x30,[sp,#-32]!
 str x8,[sp,#16]
 mov x0,x8
 base59 x1,x9
 bl skills_present144
 ldr x0,[sp,#16]
 bl skill_slots59
 mov w1,w0
 ldp x0,x30,[sp],#32
 jump59 0x2c5444
.global skin_save_entry59
skin_save_entry59:
 stp x0,x1,[sp,#-32]!
 str x30,[sp,#16]
 base59 x2,x9
 bl skin_save59
 mov w9,w0
 ldp x0,x1,[sp]
 ldr x30,[sp,#16]
 add sp,sp,#32
 cbz w9,1f
 ret
1:
 sub sp,sp,#0x70
 jump59 0x1bd17b8
.global skin_apply_entry59
.macro preserve74
 sub sp,sp,#688
 stp x0,x1,[sp,#0]
 stp x2,x3,[sp,#16]
 stp x4,x5,[sp,#32]
 stp x6,x7,[sp,#48]
 stp x8,x9,[sp,#64]
 stp x10,x11,[sp,#80]
 stp x12,x13,[sp,#96]
 stp x14,x15,[sp,#112]
 stp x16,x17,[sp,#128]
 stp x18,x30,[sp,#144]
 mrs x9,nzcv
 str x9,[sp,#160]
 stp q0,q1,[sp,#176]
 stp q2,q3,[sp,#208]
 stp q4,q5,[sp,#240]
 stp q6,q7,[sp,#272]
 stp q8,q9,[sp,#304]
 stp q10,q11,[sp,#336]
 stp q12,q13,[sp,#368]
 stp q14,q15,[sp,#400]
 stp q16,q17,[sp,#432]
 stp q18,q19,[sp,#464]
 stp q20,q21,[sp,#496]
 stp q22,q23,[sp,#528]
 stp q24,q25,[sp,#560]
 stp q26,q27,[sp,#592]
 stp q28,q29,[sp,#624]
 stp q30,q31,[sp,#656]
.endm
.macro restore74
 ldp q0,q1,[sp,#176]
 ldp q2,q3,[sp,#208]
 ldp q4,q5,[sp,#240]
 ldp q6,q7,[sp,#272]
 ldp q8,q9,[sp,#304]
 ldp q10,q11,[sp,#336]
 ldp q12,q13,[sp,#368]
 ldp q14,q15,[sp,#400]
 ldp q16,q17,[sp,#432]
 ldp q18,q19,[sp,#464]
 ldp q20,q21,[sp,#496]
 ldp q22,q23,[sp,#528]
 ldp q24,q25,[sp,#560]
 ldp q26,q27,[sp,#592]
 ldp q28,q29,[sp,#624]
 ldp q30,q31,[sp,#656]
 ldr x9,[sp,#160]
 msr nzcv,x9
 ldp x0,x1,[sp,#0]
 ldp x2,x3,[sp,#16]
 ldp x4,x5,[sp,#32]
 ldp x6,x7,[sp,#48]
 ldp x8,x9,[sp,#64]
 ldp x10,x11,[sp,#80]
 ldp x12,x13,[sp,#96]
 ldp x14,x15,[sp,#112]
 ldp x16,x17,[sp,#128]
 ldp x18,x30,[sp,#144]
 add sp,sp,#688
.endm
skin_apply_entry59:
 cmp x21,#0x28
 b.ls 1f
 mov x0,x19
 mov x1,x27
 mov w2,w24
 base59 x3,x9
 bl skin_apply59
 jump59 0x1bd172c
1:
 preserve74
 mov x0,x19
 mov x1,x27
 mov w2,w24
 base59 x3,x9
 bl skin_apply59
 cbz w0,2f
 restore74
 jump59 0x1bd172c
2:
 restore74
 jump59 0x1bd14dc
