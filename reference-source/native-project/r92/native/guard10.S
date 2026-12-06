.text
.global dual_verify10
.type dual_verify10,%function
dual_verify10:
 stp x29,x30,[sp,#-48]!
 mov x29,sp
 stp x0,x2,[sp,#16]
 str x3,[sp,#32]
 bl original_ed25519
 cbz w0,1f
 ldp x0,x2,[sp,#16]
 ldr x3,[sp,#32]
 adr x1,new_resource_public10
 bl original_ed25519
1:
 ldp x29,x30,[sp],#48
 ret
.align 2
new_resource_public10:
 .byte 139,27,255,152,167,39,96,88,169,229,190,136,109,36,140,163,23,67,181,144,116,15,152,89,99,35,38,114,102,255,251,239
