/* Experimental guard for the existing positive building-count refusal.
 * The original code has initialized its empty local list before this site.
 * Positive country+0x144 -> original false/empty-list cleanup path.
 * All other states -> displaced instruction and original planner.
 * No cross-turn storage, random call or decision rule is introduced.
 */
#include "native_layout72.h"
.section .text147,"ax"
.global ai_build_queue167
ai_build_queue167:
 ldr w8,[x0,#0x144]
 cmp w8,#0
 b.le 1f
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x0530
 movk x17,#0x24,lsl #16
 add x16,x16,x17
 br x16
1:
 ldr x22,[x0,#0x58]
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x04d8
 movk x17,#0x24,lsl #16
 add x16,x16,x17
 br x16
