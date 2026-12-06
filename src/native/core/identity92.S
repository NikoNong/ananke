#include "native_layout72.h"
#include "registers92.inc"
.text
.macro i92_base reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.macro i92_jump target
 i92_base x16,x17
 mov x17,#(\target & 0xffff)
 movk x17,#(\target >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
.global identity_ctor_entry92
identity_ctor_entry92:
 registers_save92
 i92_base x1,x9
 bl identity_forget92
 registers_restore92
 add sp,sp,#0x2c0
 stp x24,x23,[sp,#-0x40]!
 i92_jump 0x2067b0
.global identity_dtor_entry92
identity_dtor_entry92:
 registers_save92
 i92_base x1,x9
 bl identity_forget92
 registers_restore92
 add sp,sp,#0x2c0
 i92_jump 0x8038738
.global identity_save_entry92
identity_save_entry92:
 registers_save92
 ldr x0,[x25]
 mov x1,x22
 i92_base x2,x9
 bl identity_write92
 ldr x0,[x25]
 mov x1,x22
 bl skills_filter98
 ldr x0,[x25]
 i92_base x1,x9
 bl skills_pos_save98
 registers_restore92
 add sp,sp,#0x2c0
 ldr x8,[sp,#8]
 i92_jump 0x1c8a44
.global identity_load_entry92
identity_load_entry92:
 registers_save92
 ldr x0,[sp,#0x2d8]
 mov x1,x26
 i92_base x2,x9
 bl identity_read92
 ldr x0,[sp,#0x2d8]
 i92_base x1,x9
 bl skills_load98
 registers_restore92
 add sp,sp,#0x2c0
 ldr x27,[sp,#0x28]
 i92_jump 0x1c7f28
.global identity_army_ctor_entry92
identity_army_ctor_entry92:
 registers_save92
 i92_base x1,x9
 bl identity_forget92
 registers_restore92
 add sp,sp,#0x2c0
 i92_jump 0x17c5a00
.global identity_army_dtor_entry92
identity_army_dtor_entry92:
 registers_save92
 i92_base x1,x9
 bl identity_forget92
 registers_restore92
 add sp,sp,#0x2c0
 i92_jump 0x17c5c00
.macro hq_phase92 name,phase
.global \name
\name:
 registers_save92
 add x1,sp,#0x2c0
 mov w2,#\phase
 i92_base x3,x9
 bl identity_hq_phase92
 registers_restore92
 add sp,sp,#0x2c0
 i92_jump 0x17e998
.endm
hq_phase92 identity_hq_primary_entry92,1
hq_phase92 identity_hq_backup_entry92,2
.global identity_hq_io_entry92
identity_hq_io_entry92:
 registers_save92
 i92_base x4,x9
 bl identity_hq_io92
 registers_restore92
 add sp,sp,#0x2c0
 i92_jump 0x207646c
.global identity_hq_end_entry92
identity_hq_end_entry92:
 registers_save92
 add x0,sp,#0x2c0
 i92_base x1,x9
 bl identity_hq_end92
 registers_restore92
 add sp,sp,#0x2c0
 ldr x8,[x20,#0x28]
 i92_jump 0x17f9c8
