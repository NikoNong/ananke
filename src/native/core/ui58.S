#include "native_layout72.h"
.text
.align 2
.macro jump58 target
 adr x16,recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#(\target & 0xffff)
 movk x17,#(\target >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
/* The four-column XML page is 4 * 255 logical units. Only these
 * scene-local constant loads are redirected; no shared rodata is changed. */
.global roster_width_s1_58
roster_width_s1_58:
 ldr s1, .Lwidth58
 ret
.global roster_width_s0_58
roster_width_s0_58:
 ldr s0, .Lwidth58
 ret
.Lwidth58: .float 1020.0

/* Shop encoding predates the new equipment IDs. Keep these IDs intact;
 * all original consumable encodings continue through the stock decoder. */
.global shop_decode58
shop_decode58:
 ldr w8, [x1]
 mov w9, #25001
 sub w9, w8, w9
 cmp w9, #23
 b.hi 1f
 mov w9, #1
 str w9, [x2]
 ret
1:
 jump58 0x22a8d8

.global shop_buy_decode58
shop_buy_decode58:
 mov w8, #25001
 sub w8, w21, w8
 cmp w8, #23
 b.ls 1f
 mov w8, #0x2711
 jump58 0x22a57c
1:
 jump58 0x22a5a4

/* Hide purchased/absent cells instead of rebinding a fixed 20-cell grid. */
.global shop_cell_count58
shop_cell_count58:
 ldr x9,[x19,#0x2c8]
 ldr x10,[x19,#0x2c0]
 sub x9,x9,x10
 lsr x1,x9,#2
 ret


/* In 11.18.1 a consumable encodes its item and quantity as item*100+count.
 * These two indivisible equipment IDs exceed the same 10,000 threshold.
 * All other IDs resume at the original instruction in both callers. */
.global sengoku_shop_decode2926
sengoku_shop_decode2926:
 ldr w8,[x1]
 mov w9,#26018
 sub w9,w8,w9
 cmp w9,#1
 b.hi 1f
 mov w9,#1
 str w9,[x2]
 ret
1:
 jump58 0x22a8d8

.global sengoku_shop_buy2926
sengoku_shop_buy2926:
 mov w8,#26018
 sub w8,w21,w8
 cmp w8,#1
 b.ls 1f
 mov w8,#0x2711
 jump58 0x22a57c
1:
 jump58 0x22a5a4

/* x23 is the caller tag the audited stock skin-file writer carries through
 * to its fopen. Preserve the rest of the original award and persistence path. */
.global ward_stock_grant2925
.hidden ward_stock_grant2925
ward_stock_grant2925:
 stp x23,x30,[sp,#-16]!
 mov x23,x1
 mov x16,#0xb000
 movk x16,#0xaf,lsl #16
 add x16,x2,x16
 blr x16
 ldp x23,x30,[sp],#16
 ret

/* A stock equip operation otherwise accepts any defined item of the right
 * type. Reject a mismatched wielder before taking a weapon from inventory. */
.global sengoku_equip_owner2926
sengoku_equip_owner2926:
 mov w8,#26018
 sub w8,w1,w8
 cmp w8,#1
 b.hi 2f
 cbz x0,1f
 ldr x9,[x0,#0x78]
 ands x9,x9,#0x00ffffffffffffff
 b.eq 1f
 ldr w9,[x9]
 mov w10,#58018
 add w10,w10,w8
 sub w9,w9,w10
 cbz w9,2f
 cmp w9,#2
 b.eq 2f
1:
 mov w0,wzr
 ret
2:
 jump58 0x5423398
