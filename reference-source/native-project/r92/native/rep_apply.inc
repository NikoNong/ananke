/* All live conquest applications use the unified quote/commit policy.
 * Scratch applications cannot mutate a World. */
rep_apply_body:
 stp x19,x30,[sp,#-16]!
 d136_base x5,x9
 bl rep_apply_unified2934
 ldp x19,x30,[sp],#16
 ret

/* The ordinary archive dispatcher has already returned the World body
   result in x19 and retains its owning World in x20 at this call. */
.global rep_reload_legacy_entry
rep_reload_legacy_entry:
 mov x0,x20
 mov x1,x19
 b rep_reload_legacy

/* Preserve the unrelated scratch/non-conquest ABI outside the active unified
 * World. Each trampoline executes its verified displaced first instruction. */
.global rep_quote_stock2934
rep_quote_stock2934:
 mov w8,#-1
 d136_base x16,x17
 mov x17,#0xa10c
 movk x17,#0x203,lsl #16
 add x16,x16,x17
 br x16
.global rep_advance_stock2934
rep_advance_stock2934:
 cbz x0,1f
 d136_base x16,x17
 mov x17,#0x11d8
 movk x17,#0x203,lsl #16
 add x16,x16,x17
 br x16
1:
 mov w0,#-1
 ret
.global rep_apply_stock2934
rep_apply_stock2934:
 mov x8,x0
 d136_base x16,x17
 mov x17,#0xa7d0
 movk x17,#0x203,lsl #16
 add x16,x16,x17
 br x16
