#include "native_layout72.h"
.text
.global recommend_scene_entry92
recommend_scene_entry92:
 stp x19,x20,[sp,#-32]!
 stp x29,x30,[sp,#16]
 mov x19,x0
 bl recommend_scene_stock92
 mov x20,x0
 adr x1,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x1,x1,x9
 mov x0,x19
 bl recommend_bind92
 mov x0,x20
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#32
 ret
recommend_scene_stock92:
 /* Original SceneSelectGeneral::Init, including all current event bindings. */
 stp x20,x19,[sp,#-32]!
 adr x16,recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x9328
 movk x17,#0x25,lsl #16
 add x16,x16,x17
 br x16

/* Post-release CButton::OnEvent press, before it emits the original packet. */
.global drawer_stock_click2925
drawer_stock_click2925:
 stp x29,x30,[sp,#-16]!
 mov x0,x19
 adr x1,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x1,x1,x9
 bl drawer_close_controls2925
 ldp x29,x30,[sp],#16
 add x1,sp,#8
 adr x16,recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x21d8
 movk x17,#0x2e,lsl #16
 add x16,x16,x17
 br x16
