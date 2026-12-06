#include "native_layout72.h"
#include "registers92.inc"
.text
.macro e92_base reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.global entities_recruit_entry92
entities_recruit_entry92:
 str x30,[sp,#-16]!
 e92_base x16,x17
 mov x17,#0x1114
 movk x17,#0x1f,lsl #16
 add x16,x16,x17
 blr x16
.global entities_recruit_factory_return2918
entities_recruit_factory_return2918:
 registers_save92
 mov x1,x19
 mov w2,w25
 e92_base x3,x9
 bl entities_recruit92
 registers_restore92
 add sp,sp,#0x2c0
 ldr x30,[sp],#16
 ret

.global entities_summon_entry92
entities_summon_entry92:
 str x30,[sp,#-16]!
 e92_base x16,x17
 mov x17,#0x1114
 movk x17,#0x1f,lsl #16
 add x16,x16,x17
 blr x16
 registers_save92
 ldr x1,[x20,#0x128]
 mov x2,x21
 e92_base x3,x9
 bl entities_summon92
 registers_restore92
 add sp,sp,#0x2c0
 ldr x30,[sp],#16
 ret

/* Scenario-group records allocate a fresh Army, place it, and optionally
 * construct its General before reaching this common tail. This is distinct
 * from the world/unit archive loader and the WU21 source-unit factory. */
.global entities_script_birth_entry92
entities_script_birth_entry92:
 registers_save92
 mov x0,x25
 mov x1,x23
 mov w2,wzr
 e92_base x3,x9
 bl entities_recruit92
 registers_restore92
 add sp,sp,#0x2c0
 ldr x0,[x25,#0xd8]
.global entities_script_birth_resume92
entities_script_birth_resume92:
 b entities_script_birth_continue92
