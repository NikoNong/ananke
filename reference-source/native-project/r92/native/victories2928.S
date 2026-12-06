#include "native_layout72.h"
.section .text147,"ax",@progbits
.global victory_diplomacy_entry2928
.type victory_diplomacy_entry2928,%function
victory_diplomacy_entry2928:
 mov x4,x21
 adrp x5,recruit_entry10
 add x5,x5,:lo12:recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x5,x5,x9
 b victory_diplomacy2928
