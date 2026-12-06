/* Membership table SHA256: af59311ae7961bf1aa072b9f9d50f4c88d92e45a980e9eae77ada959c6a99f2c */
/* The original fresh-World player branch at 0x1afecc has already matched
 * PlayerCountryID. New frontier corps intentionally stay neutral as AI, but
 * their menu Camp=5 (already active third side) cannot activate a human whose
 * BTL team is still zero: stock then counts no enemies and ends the game.
 *
 * Only the exact new era/corps/template and 0/5 human combination is presented
 * to the author's existing 0x1c6324 as its pending Camp=6. The original code
 * performs 6 -> 5, team=3, WarRound=0 and every later relation update itself.
 * Other players, all AI and original BTL/selection rows are untouched.
 * This call replaces only FMOV w8,s0; no victory/settlement flags are cleared.
 */
#include "native_layout72.h"
.section .text147,"ax",@progbits
.global frontier_player_camp_entry2928
.type frontier_player_camp_entry2928,%function
frontier_player_camp_entry2928:
 /* A real new-game player supersedes any prior disk-load provenance. */
 stp x9,x10,[sp,#-32]!
 stp x11,x12,[sp,#16]
 adrp x9,recruit_entry10
 add x9,x9,:lo12:recruit_entry10
 mov x10,#0x4000
 movk x10,#JL_CODE_HIGH72,lsl #16
 sub x9,x9,x10
 adrp x11,frontier_player_state_offset2928
 ldr w12,[x11,:lo12:frontier_player_state_offset2928]
 add x12,x12,x9
 stp xzr,xzr,[x12]
 str xzr,[x12,#16]
 ldp x11,x12,[sp,#16]
 ldp x9,x10,[sp],#32
 fmov w8,s0
 b frontier_player_classify2928
.size frontier_player_camp_entry2928,.-frontier_player_camp_entry2928

.type frontier_player_classify2928,%function
frontier_player_classify2928:
 cmp w8,#5
 b.ne 9f
 stp x9,x10,[sp,#-32]!
 stp x11,x12,[sp,#16]
 ldr w9,[x19,#0x1f4]
 cmp w9,#2
 b.ne 8f
 ldrb w9,[x19,#0x219]
 cbnz w9,8f
 ldrb w9,[x19,#0x254]
 cbnz w9,8f
 ldrb w9,[x19,#0x255]
 cbnz w9,8f
 ldr w9,[x27,#0x20]
 cbnz w9,8f
 ldrb w9,[x27,#0x138]
 cbnz w9,8f
 ldr x9,[x27,#8]
 and x9,x9,#0x00ffffffffffffff
 cbz x9,8f
 ldr w9,[x9]
 lsl x9,x9,#16
 ldr w10,[x19,#0x1f8]
 orr x9,x9,x10,lsl #32
 ldr w10,[x27]
 orr x9,x9,x10
 adrp x11,frontier_player_keys2928
 add x11,x11,:lo12:frontier_player_keys2928
 mov w10,#FRONTIER_PLAYER_COUNT2928
1:
 ldr x12,[x11],#8
 cmp x9,x12
 b.eq 2f
 subs w10,w10,#1
 b.ne 1b
 b 8f
2:
 mov w8,#6
8:
 ldp x11,x12,[sp,#16]
 ldp x9,x10,[sp],#32
9:
 ret
.size frontier_player_classify2928,.-frontier_player_classify2928

/* Restore only a known previously added human which was saved before the
 * broken zero-team opening had ended. This is after the complete original
 * country reader, before the original World Init rebuilds country relation
 * caches (0x1b24fc..0x1b2544). The saved input, round, wallet, camp, ownership,
 * treaties and all end flags remain unchanged. Correct and ended saves take
 * the original path byte for byte; no completed match is revived.
 */
.global frontier_player_restore_entry2928
.type frontier_player_restore_entry2928,%function
frontier_player_restore_entry2928:
 stp x29,x30,[sp,#-16]!
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0xd714
 movk x17,#0x1f,lsl #16
 add x16,x16,x17
 blr x16
 stp x8,x30,[sp,#-16]!
 /* Only the current validated, unfinished disk load can migrate a legacy
  * country. The World's temporary zero end flag is not sufficient. */
 stp x9,x10,[sp,#-32]!
 stp x11,x12,[sp,#16]
 adrp x9,recruit_entry10
 add x9,x9,:lo12:recruit_entry10
 mov x10,#0x4000
 movk x10,#JL_CODE_HIGH72,lsl #16
 sub x9,x9,x10
 adrp x11,frontier_player_state_offset2928
 ldr w12,[x11,:lo12:frontier_player_state_offset2928]
 add x12,x12,x9
 ldr x9,[x12]
 and x10,x19,#0x00ffffffffffffff
 cmp x9,x10
 b.ne 4f
 ldr w9,[x12,#20]
 tbz w9,#0,4f
 ldp x11,x12,[sp,#16]
 ldp x9,x10,[sp],#32
 ldr w8,[x27,#0x34]
 cbnz w8,3f
 ldr w8,[x27,#0x30]
 cmp w8,#5
 b.ne 3f
 bl frontier_player_classify2928
 cmp w8,#6
 b.ne 3f
 mov w8,#3
 str w8,[x27,#0x20]
 b 3f
4:
 ldp x11,x12,[sp,#16]
 ldp x9,x10,[sp],#32
3:
 ldp x8,x30,[sp],#16
 ldp x29,x30,[sp],#16
 ret
.size frontier_player_restore_entry2928,.-frontier_player_restore_entry2928

.section .rodata147,"a",@progbits
#include "frontier_players2928.inc"
