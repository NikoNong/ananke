#include "native_layout72.h"
#include "registers92.inc"
.text
.global harbor_skipped_entry136
harbor_skipped_entry136:
 /* Preserve the caller's LR around the original map cleanup. Its arguments
  * (Map, country index) and return value are passed through unchanged. */
 stp x19,x30,[sp,#-16]!
 adr x16,recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x4000
 movk x17,#0x177,lsl #16
 add x16,x16,x17
 blr x16
 registers_save92
 mov x0,x19
 adr x1,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x1,x1,x9
 bl harbor_virtual_slot136
 registers_restore92
 add sp,sp,#0x2c0
 ldp x19,x30,[sp],#16
 ret
