#include "native_layout72.h"
.section .text147,"ax"
.global music_stock155
music_stock155:
 stp x29,x30,[sp,#-0x50]!
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x4004
 movk x17,#0x16e,lsl #16
 add x16,x16,x17
 br x16

.global music_original_callback165
music_original_callback165:
 stp x29,x30,[sp,#-0x20]!
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x4550
 movk x17,#0x16e,lsl #16
 add x16,x16,x17
 br x16

/* CSceneHistory Open at 0x2c8d70. Run the official form load, then lock the
 * history cue if audio/history.mp3 is present. */
.global history_open_entry155
history_open_entry155:
 stp x19,x20,[sp,#-0x20]!
 stp x29,x30,[sp,#16]
 mov x19,x0
 bl history_open_stock155
 mov x20,x0
 ldr x0,[x19,#8]
 mov w1,#1
 bl music_history_theme155
 mov x0,x20
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#0x20
 ret
.global history_open_stock155
history_open_stock155:
 str x21,[sp,#-0x30]!
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x8d74
 movk x17,#0x2c,lsl #16
 add x16,x16,x17
 br x16

/* CSceneHistory destructor at 0x2c8734. Restore the previous cue before the
 * scene (and its owner) is torn down. Idempotent if the player already took over. */
.global history_close_entry155
history_close_entry155:
 stp x29,x30,[sp,#-0x20]!
 str x0,[sp,#16]
 ldr x0,[x0,#8]
 mov w1,wzr
 bl music_history_theme155
 ldr x0,[sp,#16]
 ldp x29,x30,[sp],#0x20
 b history_close_stock155
.global history_close_stock155
history_close_stock155:
 str x19,[sp,#-0x20]!
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x8738
 movk x17,#0x2c,lsl #16
 add x16,x16,x17
 br x16

/* CSceneMain Open at 0x254108. Drop the KB/history theme lock first so the
 * official begin.mp3 play (0x254320) is not swallowed. Covers left-back,
 * system back and official close whenever they re-open SceneMain. */
.global main_open_entry155
main_open_entry155:
 stp x29,x30,[sp,#-0x20]!
 str x0,[sp,#16]
 ldr x0,[x0,#8]
 bl music_menu_restore155
 ldr x0,[sp,#16]
 ldp x29,x30,[sp],#0x20
 b main_open_stock155
.global main_open_stock155
main_open_stock155:
 stp d11,d10,[sp,#8]
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x410c
 movk x17,#0x25,lsl #16
 add x16,x16,x17
 br x16
