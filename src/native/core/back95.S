#include "native_layout72.h"
.text
/* Kernel back-key path, at the scene's virtual OnBack (+0x88) tail call.
 * Entered with x20 = current scene, x19 = kernel and the original frame
 * (x20/x19 at [sp], x29/x30 at [sp,#16]) still in place. */
.global crownless_back_entry95
crownless_back_entry95:
 stp x29,x30,[sp,#-16]!
 mov x0,x20
 mov x1,x19
 bl crownless_back95
 ldp x29,x30,[sp],#16
 cbz w0,1f
 ldp x29,x30,[sp,#16]
 mov w0,#1
 ldp x20,x19,[sp],#32
 ret
1:
 ldr x8,[x20]
 ldp x29,x30,[sp,#16]
 mov x0,x20
 mov x1,x19
 ldr x2,[x8,#0x88]
 ldp x20,x19,[sp],#32
 br x2
