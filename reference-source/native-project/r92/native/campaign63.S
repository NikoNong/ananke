#include "native_layout72.h"
.text
.macro base63 reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.macro jump63 address
 base63 x16,x17
 mov x17,#(\address & 0xffff)
 movk x17,#(\address >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
.global campaign_dispatch63
campaign_dispatch63:
 mov w8,#0x69a0
 movk w8,#0x8000,lsl #16
 cmp w3,w8
 b.ne campaign_stock63
 base63 x3,x9
 b campaign_native63
campaign_stock63:
 /* Original form/General replacement dispatch, including its exact sentinel. */
 jump63 0x2000344
.global campaign_save_entry63
campaign_save_entry63:
 base63 x3,x9
 b campaign_save63
.global campaign_load_entry63
campaign_load_entry63:
 base63 x5,x9
 b campaign_load63
.global campaign_clear_entry63
campaign_clear_entry63:
 stp x0,x30,[sp,#-16]!
 base63 x0,x9
 bl campaign_clear63
 ldp x0,x30,[sp],#16
 b roster_clear_entry61
