/* Branches replace only the first ADRP of three original PLT entries. The
 * original GOT targets, caller LR, arguments, x18 and stack remain unchanged.
 * These are observers, never handlers that swallow or recover from a fault. */
#include "native_layout72.h"
#include "registers92.inc"
.section .text147,"ax"

.macro base171 reg,tmp
 adrp \reg,recruit_entry10
 add \reg,\reg,:lo12:recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm

.macro termination171 kind,slot
 registers_save92
 mov w0,#\kind
 ldr x1,[sp,#0x98]
 .if \kind == 2
  ldr x2,[sp]
 .else
  mov x2,xzr
 .endif
 base171 x3,x9
 bl abort_record171
 registers_restore92
 add sp,sp,#0x2c0
 /* Reconstruct the original PLT's exact x16/x17 state, then tail-call. */
 base171 x16,x17
 mov x17,#(\slot & 0xffff)
 movk x17,#(\slot >> 16),lsl #16
 add x16,x16,x17
 ldr x17,[x16]
 br x17
.endm

.global abort_entry171
.type abort_entry171,%function
abort_entry171:
 termination171 1,0x8eb198
.size abort_entry171,.-abort_entry171

.global abort_message_entry171
.type abort_message_entry171,%function
abort_message_entry171:
 termination171 2,0x8f13e0
.size abort_message_entry171,.-abort_message_entry171

.global stack_fail_entry171
.type stack_fail_entry171,%function
stack_fail_entry171:
 termination171 3,0x8ee350
.size stack_fail_entry171,.-stack_fail_entry171
