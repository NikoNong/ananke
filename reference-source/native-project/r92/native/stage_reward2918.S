#include "native_layout72.h"
.text
.macro sr2918_base reg,tmp
 adrp \reg,recruit_entry10
 add \reg,\reg,:lo12:recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.global stage_reward_entry2918
stage_reward_entry2918:
 sr2918_base x4,x16
 b stage_reward_complete2918
.global stage_reward_original2918
stage_reward_original2918:
 sr2918_base x16,x17
 mov x17,#0x018c
 movk x17,#0x7fa,lsl #16
 add x16,x16,x17
 br x16
.global stage_reward_gate_entry2918
stage_reward_gate_entry2918:
 mov x3,x30
 sr2918_base x2,x16
 b stage_reward_gate2918
.global stage_reward_gate_original2918
stage_reward_gate_original2918:
 stp x29,x30,[sp,#-0x60]!
 sr2918_base x16,x17
 mov x17,#0x0704
 movk x17,#0x177,lsl #16
 add x16,x16,x17
 br x16

/* The original validated diplomacy score transaction returns -1 / 0 / 1.
 * Its current-country pointer and actual score remain in x22 and w21.
 * [fp-0x48] holds the validated raw Kernel, followed by the World. */
.global diplomacy_grade_entry
diplomacy_grade_entry:
 ldp x1,x2,[x29,#-0x48]
 mov x3,x22
 mov w4,w21
 sr2918_base x5,x16
 bl diplomacy_grade_record
 strb wzr,[x24,#0x920]
 sr2918_base x16,x17
 mov x17,#0x6348
 movk x17,#0x207,lsl #16
 add x16,x16,x17
 br x16

/* Both original callers consume NZCV immediately and have saved LR.
 * The outer caller retains its stage row in x8. Validate the four source
 * stage/equipment/percentage triples before entering the stock helper. */
.macro unique_gear_check value, cfg
 cmp \value,#6
 b.eq 9f
 cmp \value,#1
 b.ne 9f
 ldr w9,[\cfg]
 mov w10,#27401
 sub w9,w9,w10
 mov w11,#26012
 cbz w9,1f
 mov w11,#26014
 cmp w9,#1
 b.eq 1f
 mov w11,#26011
 cmp w9,#2
 b.eq 1f
 mov w11,#26013
 cmp w9,#10
 b.ne 9f
1:
 ldp x9,x10,[\cfg,#0x1b0]
 cmp x9,#0
 b.eq 8f
 tst x9,#3
 b.ne 9f
 sub x10,x10,x9
 cmp x10,#12
 b.ne 9f
 ldr w10,[x9]
 cmp w10,w11
 b.ne 9f
 ldp w10,w11,[x9,#4]
 cmp w10,#100
 b.ne 9f
 cmn w11,#100
 b 9f
8:
 cmp x9,#1
9:
 ret
.endm
.global unique_gear_outer_entry
unique_gear_outer_entry:
 unique_gear_check w9,x8
.global unique_gear_inner_entry
unique_gear_inner_entry:
 unique_gear_check w8,x23

.global unique_gear_chance_entry
unique_gear_chance_entry:
 stp x29,x30,[sp,#-16]!
 mov x29,sp
 mov x0,x8
 mov x1,x9
 mov x2,x10
 mov w3,w22
 mov w4,w21
 sr2918_base x5,x16
 bl unique_gear_chance
 mov x8,x0
 ldp x29,x30,[sp],#16
 ret

.global unique_gear_alt_entry
unique_gear_alt_entry:
 stp x9,x30,[sp,#-16]!
 mov x0,x23
 bl unique_gear_alternates
 mov x8,x0
 mov x10,x1
 ldp x9,x30,[sp],#16
 ret

/* The stock history helper expects equipment Type 1. The four validated
 * campaign triples above use ordinary, equippable Type 0 equipment. */
.global unique_gear_kind_entry
unique_gear_kind_entry:
 cmp w9,#1
 b.eq 1f
 cbnz w9,1f
 ldr w10,[x23,#0x44]
 cmp w10,#1
1:
 ret

/* Android's raw fsync returns -EINTR when interrupted. Keep the original
 * descriptor, retry only that error, and return all permanent failures. */
.global result_sync_retry_entry
result_sync_retry_entry:
 str x0,[sp,#-16]!
 mov x8,#82
1:
 ldr x0,[sp]
 svc #0
 cmn x0,#4
 b.eq 1b
 add sp,sp,#16
 ret
