#include "native_layout72.h"
#include "registers92.inc"
.text
/* Read both arguments from the saved frame or callee-saved registers before
 * replacing x0/x1. The original store still executes exactly once. */
.macro history_site92 name,army,area,armyreg,areareg
.global history_entry_\name
history_entry_\name:
 registers_save92
 .if \army < 19
 ldr x0,[sp,#(\army*8)]
 .else
 mov x0,\armyreg
 .endif
 .if \area < 19
 ldr x1,[sp,#(\area*8)]
 .else
 mov x1,\areareg
 .endif
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_move92
 registers_restore92
 add sp,sp,#0x2c0
 str \areareg,[\armyreg,#0xd0]
 /* Observation needs the published area backlink. Preserve the complete
  * original register/FP state just as the pre-store lifecycle call does. */
 registers_save92
 .if \army < 19
 ldr x0,[sp,#(\army*8)]
 .else
 mov x0,\armyreg
 .endif
 .if \area < 19
 ldr x1,[sp,#(\area*8)]
 .else
 mov x1,\areareg
 .endif
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl vision2918_observe_move
 registers_restore92
 add sp,sp,#0x2c0
.global history_resume_\name
history_resume_\name:
 b history_continue_\name
.endm
history_site92 place92,8,19,x8,x19
history_site92 recruit_place92,8,19,x8,x19
history_site92 move92,8,19,x8,x19
history_site92 batch_relocate92,23,8,x23,x8
history_site92 relocate92,21,22,x21,x22
history_site92 swap_first92,20,21,x20,x21
history_site92 swap_second92,19,22,x19,x22
