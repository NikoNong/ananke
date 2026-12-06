#include "native_layout72.h"
.section .text147,"ax",@progbits
.global stage_preview_entry148
stage_preview_entry148:
 stp x19,x30,[sp,#-32]!
 bl stage_reward_query148
 str x0,[sp,#16]
 mov x0,x19
 adrp x1,recruit_entry10
 add x1,x1,:lo12:recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x1,x1,x9
 bl stage_preview148
 ldr x0,[sp,#16]
 ldp x19,x30,[sp],#32
 ret
/* These four migrated stage prizes are first-clear equipment. Leave all
 * other upstream random rewards and settlement/grant code unchanged. */
.global stage_first_gear148
stage_first_gear148:
 ldr w8,[x26]
 mov w9,#27401
 cmp w8,w9
 b.eq 1f
 mov w9,#27402
 cmp w8,w9
 b.eq 1f
 mov w9,#27403
 cmp w8,w9
 b.eq 1f
 mov w9,#27411
 cmp w8,w9
 b.eq 1f
 b stage_random_original148
1:
 ldr w8,[x23,#4]
 cbz w8,2f
 b stage_random_skip148
2:
 b stage_random_original148
