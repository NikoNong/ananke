.global sea_atlas_entry2926
sea_atlas_entry2926:
 /* Both SD/HD loaders converge here after formatting the actual filename.
  * x20, w21 and d8..11 are callee-saved by the original loader. */
 ldr w1,[sp,#0x1c]
 mov x0,x20
 mov w2,w21
 fmov s0,s8
 fmov s1,s9
 fmov s2,s11
 fmov s3,s10
 stp x29,x30,[sp,#-16]!
 bl sea_atlas_record2926
 ldp x29,x30,[sp],#16
 add x8,sp,#0x58
 ret
.global sea_wave_entry2926
sea_wave_entry2926:
 /* Sole call site for the masked sea's stock ABGR color. Preserve every
  * position, UV and time argument consumed by the original quad producer. */
 sub sp,sp,#112
 stp x0,x30,[sp,#0]
 stp d0,d1,[sp,#16]
 stp d2,d3,[sp,#32]
 stp d4,d5,[sp,#48]
 stp d6,d7,[sp,#64]
 mov x0,x21
 mov w1,w8
 bl sea_wave_strength2926
 mov w9,#0xffffff
 orr w1,w9,w0,lsl #24
 ldp d6,d7,[sp,#64]
 ldp d4,d5,[sp,#48]
 ldp d2,d3,[sp,#32]
 ldp d0,d1,[sp,#16]
 ldp x0,x30,[sp,#0]
 add sp,sp,#112
 ret
