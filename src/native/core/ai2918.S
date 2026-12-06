#include "native_layout72.h"
.text
.macro ai2918_base reg,tmp
 adrp \reg,recruit_entry10
 add \reg,\reg,:lo12:recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm

/* Exact ActionAI call-site wrapper, retaining the complete existing author
 * wrapper at 0x23b350. Its normal early returns all return through this end. */
.global ai2918_plan_entry
ai2918_plan_entry:
 stp x19,x20,[sp,#-64]!
 stp x21,x22,[sp,#16]
 stp x23,x24,[sp,#32]
 stp x29,x30,[sp,#48]
 mov x19,x0
 mov x20,x1
 mov w21,w2
 ai2918_base x2,x9
 bl ai2918_plan_begin
 mov w22,w0
 mov x0,x19
 mov x1,x20
 mov w2,w21
 bl ai2918_plan_original
 mov w23,w0
 mov w0,w22
 ai2918_base x1,x9
 bl ai2918_plan_end
 mov w0,w23
 ldp x29,x30,[sp,#48]
 ldp x23,x24,[sp,#32]
 ldp x21,x22,[sp,#16]
 ldp x19,x20,[sp],#64
 ret

.global ai2918_attack_entry
ai2918_attack_entry:
 /* Ordinary difficulty has no active scope. Reach the original stack
  * prologue without saving vectors or calling the adjustment. */
 stp x16,x17,[sp,#-16]!
 ai2918_base x16,x17
 mov x17,#(JL_AI2918 & 0xffff)
 movk x17,#(JL_AI2918 >> 16),lsl #16
 add x16,x16,x17
 ldr w17,[x16,#20]
 cmp w17,#1
 b.eq .Lai2918_attack_active
 ldp x16,x17,[sp],#16
 b ai2918_attack_original
.Lai2918_attack_active:
 ldp x16,x17,[sp],#16
 stp x19,x20,[sp,#-64]!
 stp x21,x22,[sp,#16]
 stp x23,x24,[sp,#32]
 stp x29,x30,[sp,#48]
 mov x19,x0
 mov w20,w1
 mov w21,w2
 mov w22,w3
 bl ai2918_attack_original
 mov w4,w0
 mov x0,x19
 mov w1,w20
 mov w2,w21
 mov w3,w22
 ai2918_base x5,x9
 bl ai2918_attack_score
 ldp x29,x30,[sp,#48]
 ldp x23,x24,[sp,#32]
 ldp x21,x22,[sp,#16]
 ldp x19,x20,[sp],#64
 ret
.global ai2918_attack_original
ai2918_attack_original:
 sub sp,sp,#0x80
 b ai2918_attack_continue

/* Mid-function empty-tile scoring. Preserve every caller-saved integer and
 * SIMD register, FP control/status, and the exact original stack pointer.
 * Only W8 is replaced. Replayed CMP supplies the original following CSELs. */
.global ai2918_move_entry
ai2918_move_entry:
 stp x16,x17,[sp,#-16]!
 ai2918_base x16,x17
 mov x17,#(JL_AI2918 & 0xffff)
 movk x17,#(JL_AI2918 >> 16),lsl #16
 add x16,x16,x17
 ldr w17,[x16,#20]
 cmp w17,#1
 b.eq .Lai2918_move_active
 ldp x16,x17,[sp],#16
 cmp w28,w8
 b ai2918_move_continue
.Lai2918_move_active:
 ldp x16,x17,[sp],#16
 sub sp,sp,#0x2b0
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
 stp q0,q1,[sp,#0xa0]
 stp q2,q3,[sp,#0xc0]
 stp q4,q5,[sp,#0xe0]
 stp q6,q7,[sp,#0x100]
 stp q8,q9,[sp,#0x120]
 stp q10,q11,[sp,#0x140]
 stp q12,q13,[sp,#0x160]
 stp q14,q15,[sp,#0x180]
 stp q16,q17,[sp,#0x1a0]
 stp q18,q19,[sp,#0x1c0]
 stp q20,q21,[sp,#0x1e0]
 stp q22,q23,[sp,#0x200]
 stp q24,q25,[sp,#0x220]
 stp q26,q27,[sp,#0x240]
 stp q28,q29,[sp,#0x260]
 stp q30,q31,[sp,#0x280]
 mrs x16,fpsr
 str w16,[sp,#0x2a0]
 mrs x16,fpcr
 str w16,[sp,#0x2a4]
 ldr x0,[sp,#0x2c8] /* original SP+0x18: planner */
 ldr x1,[sp,#0x2e0] /* original SP+0x30: source area */
 mov x2,x26
 mov w3,w8
 ai2918_base x4,x9
 bl ai2918_move_score
 str w0,[sp,#0x2a8]
 ldr w16,[sp,#0x2a0]
 msr fpsr,x16
 ldr w16,[sp,#0x2a4]
 msr fpcr,x16
 ldp q0,q1,[sp,#0xa0]
 ldp q2,q3,[sp,#0xc0]
 ldp q4,q5,[sp,#0xe0]
 ldp q6,q7,[sp,#0x100]
 ldp q8,q9,[sp,#0x120]
 ldp q10,q11,[sp,#0x140]
 ldp q12,q13,[sp,#0x160]
 ldp q14,q15,[sp,#0x180]
 ldp q16,q17,[sp,#0x1a0]
 ldp q18,q19,[sp,#0x1c0]
 ldp q20,q21,[sp,#0x1e0]
 ldp q22,q23,[sp,#0x200]
 ldp q24,q25,[sp,#0x220]
 ldp q26,q27,[sp,#0x240]
 ldp q28,q29,[sp,#0x260]
 ldp q30,q31,[sp,#0x280]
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
 ldr w8,[sp,#0x2a8]
 add sp,sp,#0x2b0
 cmp w28,w8
 b ai2918_move_continue

/* Unit intelligence getters. The ordinary path replays the exact original
 * leaf load. Only the current Realistic AI callback uses the shared vision
 * predicate; player rendering has its own explicit observer. */
.global ai2918_army_entry
ai2918_army_entry:
 stp x16,x17,[sp,#-16]!
 ai2918_base x16,x17
 mov x17,#(JL_AI2918 & 0xffff)
 movk x17,#(JL_AI2918 >> 16),lsl #16
 add x16,x16,x17
 ldr w17,[x16,#20]
 cmp w17,#1
 b.ne .Lai2918_army_original
 ldr w17,[x16,#8]
 cmp w17,#3
 b.eq .Lai2918_army_visible
.Lai2918_army_original:
 ldp x16,x17,[sp],#16
 ldr x0,[x0,#0x128]
 ret
.Lai2918_army_visible:
 ldp x16,x17,[sp],#16
 stp x29,x30,[sp,#-16]!
 mov x1,x30
 ai2918_base x2,x9
 bl ai2918_get_army
 ldp x29,x30,[sp],#16
 ret

.global ai2918_garrison_entry
ai2918_garrison_entry:
 stp x16,x17,[sp,#-16]!
 ai2918_base x16,x17
 mov x17,#(JL_AI2918 & 0xffff)
 movk x17,#(JL_AI2918 >> 16),lsl #16
 add x16,x16,x17
 ldr w17,[x16,#20]
 cmp w17,#1
 b.ne .Lai2918_garrison_original
 ldr w17,[x16,#8]
 cmp w17,#3
 b.eq .Lai2918_garrison_visible
.Lai2918_garrison_original:
 ldp x16,x17,[sp],#16
 ldr x8,[x0,#0xe8]
 b ai2918_garrison_continue
.Lai2918_garrison_visible:
 ldp x16,x17,[sp],#16
 stp x29,x30,[sp,#-16]!
 mov x1,x30
 ai2918_base x2,x9
 bl ai2918_get_garrison
 ldp x29,x30,[sp],#16
 ret

/* Preserve the entire author's attackable-target collector. The original
 * prologue is replayed once, then the resulting vector is filtered equally
 * for the human observer and AI. */
.global ai2918_targets_entry
ai2918_targets_entry:
 stp x19,x20,[sp,#-48]!
 stp x21,x22,[sp,#16]
 stp x29,x30,[sp,#32]
 mov x19,x0
 mov w20,w1
 mov x21,x2
 bl ai2918_targets_original
 mov x22,x0
 mov x0,x19
 mov w1,w20
 mov x2,x21
 ai2918_base x3,x9
 bl ai2918_filter_targets
 mov x0,x22
 ldp x29,x30,[sp,#32]
 ldp x21,x22,[sp,#16]
 ldp x19,x20,[sp],#48
 ret
.global ai2918_targets_original
ai2918_targets_original:
 stp x30,x25,[sp,#-64]!
 b ai2918_targets_continue
