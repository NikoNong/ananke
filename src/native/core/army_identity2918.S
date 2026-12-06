#include "native_layout72.h"
.text
.macro army2918_base reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.global army_identity_lookup_entry2918
army_identity_lookup_entry2918:
 mov x4,sp
 mov x3,x30
 army2918_base x2,x16
 b army_identity_lookup2918
.global army_identity_original2918
army_identity_original2918:
 ldr x8,[x0,#0x1df0]
 army2918_base x16,x17
 mov x17,#0x7630
 movk x17,#0x19,lsl #16
 add x16,x16,x17
 br x16
.global army_identity_available_entry2918
army_identity_available_entry2918:
 mov x5,x30
 army2918_base x4,x16
 b army_identity_available2918
.global army_identity_available_original2918
army_identity_available_original2918:
 str x23,[sp,#-0x40]!
 army2918_base x16,x17
 mov x17,#0x1c80
 movk x17,#0x20,lsl #16
 add x16,x16,x17
 br x16
