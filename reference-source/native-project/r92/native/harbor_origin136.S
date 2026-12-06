#include "native_layout72.h"
#include "registers92.inc"
.text
.macro h136_base reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.global harbor_general_entry136
harbor_general_entry136:
 /* Three audited call sites assign an original General to Army x0.
  * Invalidate the outgoing character before replacement; freeze the incoming
  * character only after the original constructor/backlink is complete. */
 stp x19,x30,[sp,#-16]!
 mov x19,x0
 registers_save92
 h136_base x1,x9
 bl harbor_source136
 registers_restore92
 add sp,sp,#0x2c0
 h136_base x16,x17
 mov x17,#0x61b4
 movk x17,#0x1f,lsl #16
 add x16,x16,x17
 blr x16
 registers_save92
 mov x0,x19
 h136_base x1,x9
 bl harbor_freeze_origin136
 registers_restore92
 add sp,sp,#0x2c0
 ldp x19,x30,[sp],#16
 ret

.global harbor_army_init136
harbor_army_init136:
 /* Reinitializing an already tracked Army interrupts its prior stay even if
  * the original initializer later restores the same troop/owner. A new Army
  * has no registered character yet and this observation is inert. */
 registers_save92
 h136_base x1,x9
 bl harbor_source136
 registers_restore92
 add sp,sp,#0x2c0
 str x1,[x0,#8]
 b harbor_army_init_continue136
