#include "native_layout72.h"
.text
.macro growth_base reg,tmp
 adrp \reg,recruit_entry10
 add \reg,\reg,:lo12:recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
/* Replay only the replaced entry instruction, then resume original code. */
.global equipment_growth_uid_original2937
equipment_growth_uid_original2937:
 stp x30,x19,[sp,#-0x10]!
 growth_base x16,x17
 mov x17,#0x6444
 movk x17,#0x803,lsl #16
 add x16,x16,x17
 br x16
.global equipment_growth_worn_original2937
equipment_growth_worn_original2937:
 stp x30,x25,[sp,#-0x40]!
 growth_base x16,x17
 mov x17,#0x82ec
 movk x17,#0x803,lsl #16
 add x16,x16,x17
 br x16
