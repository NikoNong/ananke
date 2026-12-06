#include "native_layout72.h"
.text
.global raven_reward_entry142
raven_reward_entry142:
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 b ember_reward_select142
.section .text147,"ax",@progbits
ember_reward_select142:
 mov w9, #0x4ff0
 movk w9,#1,lsl #16
 sub w9,w1,w9
 cmp w9,#4
 b.hi raven_reward_claim142
 cmp w9,#3
 b.eq raven_reward_claim142
 b ember_reward_dispatch142

/* Initial begin() may itself be a tagged end() for an empty container.
 * These sites consume only equality, but preserve full canonical CMP flags
 * and both scratch registers. Original enclosing functions save LR. */
.macro achievement_compare2936 name,left,right
.global \name
\name:
 stp x8,x9,[sp,#-16]!
 and x8,\left,#0x00ffffffffffffff
 and x9,\right,#0x00ffffffffffffff
 cmp x8,x9
 ldp x8,x9,[sp],#16
 ret
.endm
achievement_compare2936 achievement_cmp_refresh2936,x21,x20
achievement_compare2936 achievement_cmp_update2936,x0,x23
achievement_compare2936 achievement_cmp_chapter2936,x24,x25
achievement_compare2936 achievement_cmp_storage2936,x22,x23

/* Save serialization and the type-list builder both keep node/end in
 * x23/x22. Their original row serialization/vector insertion stays intact. */
.global achievement_step_x23_2936
achievement_step_x23_2936:
 stp x29,x30,[sp,#-32]!
 stp x0,x1,[sp,#16]
 mov x0,x23
 mov x1,x22
 bl achievement_next2936
 mov x23,x0
 ldp x0,x1,[sp,#16]
 ldp x29,x30,[sp],#32
 ret

/* Append to raven_reward142.S, after achievement_compare2936 is defined.
 * Stage::Save owns five outer trees and one nested first-win set.
 * Serialize the original values in the original order; only successor and
 * initial end checks canonicalize Android heap tags. */
.section .text147,"ax",@progbits
achievement_compare2936 stage_cmp_x24_x23_2936,x24,x23
achievement_compare2936 stage_cmp_x23_x24_2936,x23,x24
achievement_compare2936 stage_cmp_x22_x24_2936,x22,x24
achievement_compare2936 stage_cmp_x25_x26_2936,x25,x26

.macro stage_step2936 name,node,end
.global \name
\name:
 stp x29,x30,[sp,#-32]!
 stp x0,x1,[sp,#16]
 mov x0,\node
 mov x1,\end
 bl achievement_next2936
 mov \node,x0
 ldp x0,x1,[sp,#16]
 ldp x29,x30,[sp],#32
 ret
.endm
stage_step2936 stage_step_x24_x23_2936,x24,x23
stage_step2936 stage_step_x24_x22_2936,x24,x22
stage_step2936 stage_step_x26_x25_2936,x26,x25

/* Stage::Load invokes Clear before rebuilding the progress trees. */
achievement_compare2936 stage_cmp_x21_x22_2936,x21,x22
stage_step2936 stage_step_x22_x21_2936,x22,x21

/* The aggregation and grade queries consume the same saved progress. */
achievement_compare2936 stage_cmp_x8_x23_2936,x8,x23
achievement_compare2936 stage_cmp_x23_x25_2936,x23,x25
achievement_compare2936 stage_cmp_x21_x23_2936,x21,x23
stage_step2936 stage_step_x25_x23_2936,x25,x23
stage_step2936 stage_step_x23_x21_2936,x23,x21
