/* Adopt the stock toggle's saved-register layout so its complete persistence
 * and General reconciliation run unchanged at 0xaeb0b8. The checked caller
 * already matched the recruited General, skin owner, slot and wear predicate. */
.global wardrobe_stock_toggle2926
wardrobe_stock_toggle2926:
 stp x29,x30,[sp,#-0xb0]!
 mov x29,sp
 stp x19,x20,[sp,#0x10]
 stp x21,x22,[sp,#0x20]
 stp x23,x24,[sp,#0x30]
 stp x25,x26,[sp,#0x40]
 stp x27,x28,[sp,#0x50]
 mov w19,w0
 mov x23,x1
 ldr x20,[x2,#16]
 ldr w21,[x20,w19,uxtw #2]
 ldr x26,[x2,#32]
 ldrb w28,[x26,w19,uxtw]
 mov x16,#0xb0b8
 movk x16,#0xae,lsl #16
 add x16,x3,x16
 br x16

/* After persistence, a gallery click redraws its own panel. The standard
 * per-general scene still uses its original selector and original epilogue. */
.global wardrobe_refresh_guard2926
wardrobe_refresh_guard2926:
 ldr x8,[x23]
 adr x9,wardrobe_stock_toggle2926
 cmp x8,x9
 base165
 b.eq 1f
 mov x8,#0xe000
 movk x8,#0x9b,lsl #16
 add x8,x16,x8
 mov x17,#0xb104
 b 2f
1:
 mov x17,#0xb110
2:
 movk x17,#0xae,lsl #16
 add x16,x16,x17
 br x16

/* ad3000 preserves the skin controller in x23 while opening its resolved
 * path. A stock caller keeps its normal file and a gallery caller stages it. */
.global wardrobe_open_entry2926
wardrobe_open_entry2926:
 mov x2,x23
 base165
 mov x3,x16
 b wardrobe_open_file2926
