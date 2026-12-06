#include "native_layout72.h"
.text
.macro display_base92 reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.global crownless_set_text92
crownless_set_text92:
 cbz x1,1f
 stp x29,x30,[sp,#-0x30]!
 mov x29,sp
 stp x19,x20,[sp,#0x10]
 stp x21,x22,[sp,#0x20]
 mov x19,x0
 mov x20,x1
 mov x0,x1
 display_base92 x1,x9
 mov x2,x19
 bl officer_match_label2927
 mov w21,w0
 mov x0,x20
 display_base92 x1,x9
 bl crownless_text92
 mov x1,x0
 mov x0,x19
 display_base92 x16,x17
 mov x17,#0xc2e0
 movk x17,#0x803,lsl #16
 add x16,x16,x17
 blr x16
 mov x0,x19
 mov x1,x20
 display_base92 x2,x9
 bl nameplate_bind110
 mov w1,w0
 mov x0,x19
 mov w3,w21
 display_base92 x2,x9
 bl officer_finish2927
 mov x0,x19
 mov x1,x20
 display_base92 x2,x9
 mov x3,sp
 mov x4,x24
 mov x5,x27
 bl officer_real_context2927
 mov x0,x19
 ldp x21,x22,[sp,#0x20]
 ldp x19,x20,[sp,#0x10]
 ldp x29,x30,[sp],#0x30
1:ret

.macro biography92 symbol,reg,scene
.global \symbol
\symbol:
 stp x19,x20,[sp,#-32]!
 stp x29,x30,[sp,#16]
 mov x3,\reg
.if \scene
 ldr x3,[x3,#0x288]
 cbz x3,2f
 ldr x3,[x3,#0x78]
.endif
2:
 mov x19,x0
 mov x20,x1
 mov x0,x3
 display_base92 x1,x9
 bl crownless_bio92
 cbnz x0,3f
 mov x0,x19
 mov x1,x20
 display_base92 x16,x17
 mov x17,#0xafc8
 movk x17,#0x36,lsl #16
 add x16,x16,x17
 blr x16
3:
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#32
 ret
.endm
biography92 crownless_bio_scene92,x19,1
biography92 crownless_bio_config20_92,x20,0
biography92 crownless_bio_config21_92,x21,0

/* Complete CLabel destructor. Both virtual destruction paths enter here. */
.global officer_label_destroy2927
officer_label_destroy2927:
 stp x29,x30,[sp,#-32]!
 str x0,[sp,#16]
 display_base92 x1,x9
 bl officer_label_release2927
 ldr x0,[sp,#16]
 ldp x29,x30,[sp],#32
 stp x20,x19,[sp,#-0x20]!
 display_base92 x16,x9
 mov x17,#0xb06c
 movk x17,#0x2e,lsl #16
 add x16,x16,x17
 br x16
