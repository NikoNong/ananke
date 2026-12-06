#include "native_layout72.h"
.section .text147,"ax",@progbits
.global ai_technology_entry2922
ai_technology_entry2922:
 adrp x2,recruit_entry10
 add x2,x2,:lo12:recruit_entry10
 mov x16,#0x4000
 movk x16,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x16
 b ai_technology2922_scheduled
