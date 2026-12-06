#include "native_layout72.h"
#include "registers92.inc"
.text
.macro f5_base reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
/* Front-jump the occupation BL at 0x1f17f4 → 0x1c5a0c. Call the original
 * event trigger first, then apply the Mod5 capture bounty to the new owner.
 * x2 = previous owner, x3 = new owner (tile+0x120 after the transfer). */
.global faction_ops_capture_entry291305
faction_ops_capture_entry291305:
 stp x2,x3,[sp,#-32]!
 str x30,[sp,#16]
 f5_base x16,x17
 mov x17,#0x5a0c
 movk x17,#0x1c,lsl #16
 add x16,x16,x17
 blr x16
 registers_save92
 ldr x0,[sp,#0x2c0+8]
 ldr x1,[sp,#0x2c0]
 f5_base x2,x9
 bl faction_ops_on_capture
 registers_restore92
 add sp,sp,#0x2c0
 ldr x30,[sp,#16]
 add sp,sp,#32
 ret
/* Natural army entry, 0x1f175c BL 0x1f1bfc (28010094). The separate
 * event-only hook above stays intact. Keep all original live registers and
 * preserve the original owner setter/ten ownership-store observers. */
.global faction_natural_capture_entry2913
faction_natural_capture_entry2913:
 stp xzr,x30,[sp,#-16]!
 registers_save92
 mov x0,x19
 mov x1,x21
 mov x2,x22
 f5_base x3,x9
 bl faction_capture_prepare2913
 str x0,[sp,#0x2c0]
 registers_restore92
 add sp,sp,#0x2c0
 f5_base x16,x17
 mov x17,#0x9128
 movk x17,#0x7c6,lsl #16
 add x16,x16,x17
 blr x16
 registers_save92
 ldr w0,[sp,#0x2c0]
 f5_base x1,x9
 bl faction_capture_finish2913
 registers_restore92
 add sp,sp,#0x2c0
 ldr x30,[sp,#8]
 add sp,sp,#16
 ret
