#include "native_layout72.h"
.section .text2913,"ax"
/* Only the two stock upgrade-sheet camera calls enter here. forms165 lays
 * their offscreen cards out at density 1, but the stock callers multiply the
 * camera bounds by the screen density. Keep the 205x250 card and its camera
 * in the same coordinate system. FBO allocation retains its native 2x scale,
 * and the enclosing CImage retains the sheet density and Y flip. */
.global upgrade_projection_entry2922
upgrade_projection_entry2922:
 mov w9,#0x434d0000
 fmov s1,w9
 mov w9,#0x437a0000
 fmov s2,w9
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x0a3c
 movk x17,#0x17,lsl #16
 add x16,x16,x17
 br x16

/* The original carousel kept its center and scale in function-local static
 * variables for the life of the process. Refresh its own four values when
 * updating the visible scene, including after rotation or sheet fitting.
 * All x8..x17 / s0..s4 below are scratch before the first cell iteration.
 * Keep stock scrolling, visibility, GL texture, purchase and feedback. */
.macro carousel name, center, repeater, cache, resume
.global \name
\name:
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x10,#(\cache & 0xffff)
 movk x10,#(\cache >> 16),lsl #16
 add x10,x16,x10
 ldr x11,[x19,#\center]
 ldr x12,[x19,#\repeater]
 cbz x12,3f
 ldr s1,[x12,#0x1bc]
 fcmp s1,#0.0
 b.le 3f
 ldr s2,[x20,#0x9c]
 movi v0.4s,#0
 cbz x11,1f
 ldr q0,[x11,#0xb0]
1:
 str q0,[x10]
 ldr s0,[x10,#8]
 fcmp s0,#0.0
 b.gt 2f
 /* Before the first arrange the only valid pitch is the design width. */
 mov v0.16b,v1.16b
 str s0,[x10,#8]
 b 4f
2:
 /* +b0 is the arranged logical rectangle used by carousel hit tests.
  * +c0 is the submitted rectangle. Only the final sprite scale uses the
  * latter; multiplying the logical stride by this density breaks reflow. */
 ldr s3,[x11,#0xc8]
 fcmp s3,#0.0
 b.le 4f
 fdiv s2,s3,s0
4:
 str s2,[x10,#0x28]
 fmov s3,#10.0
 fdiv s3,s2,s3
 str s3,[x10,#0x38]
 ldr s4,[x10]
 fmov s3,#0.5
 fmadd s0,s0,s3,s4
 fcvtzs w8,s0
 str w8,[x10,#0x18]
3:
 mov x17,#(\resume & 0xffff)
 movk x17,#(\resume >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
carousel rank_carousel2925,0x330,0x340,0x94f640,0x2615e0
carousel title_carousel2925,0x348,0x380,0x94f5d0,0x25fd04
