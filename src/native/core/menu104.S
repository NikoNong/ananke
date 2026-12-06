#include "native_layout72.h"
#include "registers92.inc"
.text
/* Arrange only the named main form when its actual rectangle changes. Every
 * other widget follows the original virtual dispatch without saving a frame. */
.global menu_layout_entry135
menu_layout_entry135:
 ldrb w16,[x0,#0xd0]
 cmp w16,#18
 b.ne .Lmenu_layout_stock135
 ldur x16,[x0,#0xd1]
 mov x17,#0x6f66
 movk x17,#0x6d72,lsl #16
 movk x17,#0x6d5f,lsl #32
 movk x17,#0x6961,lsl #48
 cmp x16,x17
 b.ne .Lmenu_layout_stock135
 ldurh w16,[x0,#0xd9]
 cmp w16,#0x6e
 b.ne .Lmenu_layout_stock135
 registers_save92
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl menu_layout135
 registers_restore92
 add sp,sp,#0x2c0
.Lmenu_layout_stock135:
 ldr x8,[x0]
 and w2,w2,#1
 ldr x3,[x8,#0xd0]
 br x3

.global menu_scene_entry104
menu_scene_entry104:
 stp x19,x20,[sp,#-32]!
 stp x29,x30,[sp,#16]
 mov x19,x0
 bl menu_scene_stock104
 mov x20,x0
 adr x1,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x1,x1,x9
 mov x0,x19
 bl menu_fit104
 mov x0,x20
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#32
 ret
menu_scene_stock104:
 str d12,[sp,#-96]!
 adr x16,recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x4108
 movk x17,#0x25,lsl #16
 add x16,x16,x17
 br x16

/* Append the binding while the upstream menu constructor still owns x19. */
.global menu_constructor104
menu_constructor104:
 mov x0,x19
 bl menu_register104
 ldp x29,x30,[sp,#16]
 adr x16,recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x2254
 movk x17,#0x25,lsl #16
 add x16,x16,x17
 br x16

/* OnShow's notification and following account/new-game logic stay upstream. */
.global menu_entrance_entry145
menu_entrance_entry145:
 registers_save92
 mov x0,x19
 adr x1,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x1,x1,x9
 bl menu_enter145
 registers_restore92
 add sp,sp,#0x2c0
 adr x16,recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x3340
 movk x17,#0x25,lsl #16
 add x16,x16,x17
 br x16
