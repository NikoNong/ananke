#include "native_layout72.h"
.section .text147,"ax",@progbits
.macro resume176 low,high
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#\low
 movk x17,#\high,lsl #16
 add x16,x16,x17
 br x16
.endm
.global claims_fill_stock176
claims_fill_stock176:
 sub sp,sp,#0x90
 resume176 0x4b44,0x16f
.global claims_detail_stock176
claims_detail_stock176:
 sub sp,sp,#0xc0
 resume176 0x52c4,0x16f
.global claims_open_stock176
claims_open_stock176:
 stp x29,x30,[sp,#-0x20]!
 resume176 0x46d4,0x16f
.global claims_apply_stock176
claims_apply_stock176:
 sub sp,sp,#0x90
 resume176 0x498c,0x16f
/* J ②：0x2b7d3c 的 BL 0x2eb5b4(标签, 文字) 改到这里；x19=兵种行，[sp,#0x20]=招兵界面对象。 */
.global lock_text_entry_J
lock_text_entry_J:
 mov x2,x19
 ldr x3,[sp,#0x20]
 b lock_text_J
