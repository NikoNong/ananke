#include "native_layout72.h"
.text
.global save_open_entry2915
save_open_entry2915:
 /* BL 0x1b0c34: the path has already passed original CFileSystem::resolve.
  * Original header is stack+0x68, World=x21/count at stack+0x64, extra=x20.
  * Atomic writer returns zero so stock cleanup runs without unchecked writes.
  * ABI preserves original LR, stack and every callee-saved register. */
 mov x3,x21
 ldr w4,[sp,#0x64]
 add x5,sp,#0x68
 mov x6,x20
 b save_open2915

.global manual_slot_write_entry2925
manual_slot_write_entry2925:
 /* The original callback has preserved its return address. Successful writes
  * resume the original notice/refresh, failed writes take the stage-4 UI path. */
 bl manual_slot_write2925
 br x0

.global manual_slot_resolve_entry2925
manual_slot_resolve_entry2925:
 /* x8 is the hidden std::string result, x0/x1 are the C++ resolver arguments. */
 stp x0,x1,[sp,#-32]!
 stp x8,x30,[sp,#16]
 mov x0,x1
 mov x1,x8
 bl manual_slot_path_fallback2925
 mov x16,x0
 ldp x8,x30,[sp,#16]
 ldp x0,x1,[sp],#32
 cbz x16,1f
 str x23,[sp,#-0x40]!
 br x16
1:
 ret

/* Exact 12.4 filename-loader boundary. The author already authenticates the
 * optional outer footer in the distinct buffer loader. Preserve the physical
 * allocation/read, and pass only that validator's successful logical length
 * to the original header and World chain. Never rewrite or blindly trim data.
 * x19=World, x20=full buffer, x21=physical length, x22=length<<32.
 */
.macro save_footer_base124
 adr x16,recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
.endm
.macro save_footer_jump124 address
 save_footer_base124
 mov x17,#(\address & 0xffff)
 movk x17,#(\address >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
.global save_file_footer_entry124
.type save_file_footer_entry124,%function
save_file_footer_entry124:
 stp x29,x30,[sp,#-32]!
 mov x29,sp
 str xzr,[sp,#16]
 cbz x20,9f
 lsr x9,x21,#31
 cbnz x9,9f
 cmp x21,#84
 b.lo 9f
 mov x0,x20
 mov x1,x21
 add x2,sp,#16
 save_footer_base124
 mov x17,#0xd5d0
 movk x17,#0x81b,lsl #16
 add x16,x16,x17
 blr x16
 cbnz w0,9f
 ldr x9,[sp,#16]
 cmp x9,x21
 b.hi 9f
 cmp x9,#84
 b.lo 9f
 mov x21,x9
 lsl x22,x9,#32
 ldp x29,x30,[sp],#32
 save_footer_jump124 0x1f4a534
9:
 ldp x29,x30,[sp],#32
 save_footer_jump124 0x1f4a54c
.size save_file_footer_entry124,.-save_file_footer_entry124
