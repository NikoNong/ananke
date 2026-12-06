#include "native_layout72.h"
.section .text147,"ax"
.macro base165
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
.endm
.macro sheet165 target,stock
 base165
 ldr x8,[x0]
 sub x8,x8,x16
 mov x17,#0x14f0
 movk x17,#0x8d,lsl #16
 cmp x8,x17
 b.eq \target
 mov x17,#0x08c8
 movk x17,#0x8c,lsl #16
 cmp x8,x17
 b.eq \target
 mov x17,#0x07d8
 movk x17,#0x8d,lsl #16
 cmp x8,x17
 b.eq \target
 b \stock
.endm
#include "skin_catalog_entry2926.inc"
.global form_input_entry165
form_input_entry165:
 sheet165 form_input165,form_input_stock165
.global form_input_stock165
form_input_stock165:
 base165
 mov x17,#0x58d0
 movk x17,#0x2e,lsl #16
 add x16,x16,x17
 ldrb w8,[x0,#0x154]
 br x16
.global form_draw_entry165
form_draw_entry165:
 sheet165 form_draw165,form_draw_stock165
form_draw_stock165:
 mov x17,#0x9b7c
 movk x17,#0x6f0,lsl #16
 add x16,x16,x17
 br x16
