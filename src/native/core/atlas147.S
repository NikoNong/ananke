#include "native_layout72.h"
.section .text147,"ax"
.macro base reg,tmp
 adrp \reg,recruit_entry10
 add \reg,\reg,:lo12:recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.macro go address
 base x16,x17
 mov x17,#(\address & 0xffff)
 movk x17,#(\address >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
.macro after name,address,first,callback,old=0
.global \name
\name:
 stp x19,x20,[sp,#-32]!
 stp x29,x30,[sp,#16]
 mov x19,x0
 bl \name\()_stock
 mov x20,x0
 mov x0,x19
 base x1,x9
 bl \callback
 mov x0,x20
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#32
 ret
\name\()_stock:
 .if \old
 go \old
 .else
 .inst \first
 go (\address+4)
 .endif
.endm
after atlas_open_entry147,0x2b2be0,0,atlas_open147,0x7180620
after atlas_resume_entry147,0x2b3a70,0,atlas_open147,0x7180690
.global atlas_restore_entry147
atlas_restore_entry147:
 stp x29,x30,[sp,#-16]!
 mov x0,x19
 base x1,x9
 bl atlas_restore_id147
 ldp x29,x30,[sp],#16
 ldr x0,[x19,#0x60]
 go 0x2b2cb8
after country_open_entry147,0x2bda18,0xd10183ff,country_open147
after country_tick_entry147,0x2bd63c,0xd10103ff,country_update147
after country_layout_entry147,0x2bdcb4,0xd10343ff,country_layout147
.global atlas_enter_entry147
atlas_enter_entry147:
 stp x0,x1,[sp,#-48]!
 stp x2,x30,[sp,#16]
 mov x0,x2
 base x1,x9
 bl atlas_capture147
 ldp x2,x30,[sp,#16]
 ldp x0,x1,[sp],#48
 go 0x71806c0
.global atlas_card_entry147
.global atlas_texture_entry147
atlas_texture_entry147:
 base x2,x9
 b atlas_texture147
atlas_card_entry147:
 /* Only after the original texture setter; preserve all live stock locals. */
 stp x29,x30,[sp,#-16]!
 mov x0,x25
 mov x1,x19
 mov w2,w24
 base x3,x9
 bl atlas_card147
 ldp x29,x30,[sp],#16
 ldr x8,[x21]
 go 0x2b3c14
.global atlas_select_entry147
atlas_select_entry147:
 mov x0,x19
 mov w1,w20
 base x2,x9
 bl atlas_selected147
 add x22,x19,#0x290
 add x26,x19,#0x294
 go 0x2b40d8
/* This narrow dispatch opt-in affects only the newly redrawn portrait.
 * Every unrelated stock thumbnail retains its existing lightweight path. */
.global portrait_small_entry147
portrait_small_entry147:
 stp x0,x1,[sp,#-160]!
 stp x2,x3,[sp,#16]
 stp x4,x5,[sp,#32]
 stp x6,x30,[sp,#48]
 stp q0,q1,[sp,#64]
 stp q2,q3,[sp,#96]
 stp q4,q5,[sp,#128]
 /* q6 is live, preserve it in a separate aligned slot. */
 str q6,[sp,#-16]!
 movz x9,#0xb294
 movk x9,#0x50ad,lsl #16
 movk x9,#0xe167,lsl #32
 movk x9,#0x41fc,lsl #48
 cmp x27,x9
 csel x2,x28,xzr,eq
 base x1,x9
 bl portrait_small147
 mov w15,w0
 ldr q6,[sp],#16
 ldp q0,q1,[sp,#64]
 ldp q2,q3,[sp,#96]
 ldp q4,q5,[sp,#128]
 ldp x6,x30,[sp,#48]
 ldp x4,x5,[sp,#32]
 ldp x2,x3,[sp,#16]
 ldp x0,x1,[sp],#160
 cbz w15,1f
 go 0x1eff058
1: go 0x5428afc

/* CSprite's textured CImage draw is a tail call. Carry the drawing widget
 * through that call using two preserved registers, only for plausible detail
 * IDs. Its padded socket is authenticated in portrait_small147. No global
 * rendering state, object lifetime extension, or cross-thread pointer exists. */
.global portrait_detail_image2925
portrait_detail_image2925:
 ldrb w9,[x19,#0xd0]
 tbnz w9,#0,1f                    /* heap-backed C++ string */
 cmp w9,#32                       /* inline length of "wardrobe_preview" */
 b.ne 3f
 ldrb w9,[x19,#0xd1]
 cmp w9,#119                      /* w */
 b.ne 2f
 ldrb w9,[x19,#0xda]
 cmp w9,#112                      /* p in wardrobe_preview */
 b.eq 1f
 b 2f
3: cmp w9,#22                       /* inline length of "img_general" */
 b.ne 2f
 ldrb w9,[x19,#0xd1]
 cmp w9,#105
 b.ne 2f
1:
 stp x27,x28,[sp,#-16]!
 movz x27,#0xb294
 movk x27,#0x50ad,lsl #16
 movk x27,#0xe167,lsl #32
 movk x27,#0x41fc,lsl #48
 mov x28,x19
 base x16,x17
 movz x17,#0xffb4
 movk x17,#0x3c,lsl #16
 add x16,x16,x17
 blr x16
 ldp x27,x28,[sp],#16
 ldp x29,x30,[sp,#0x10]
 ldr x19,[sp],#0x20
 ret
2:
 ldp x29,x30,[sp,#0x10]
 go 0x2ead58
