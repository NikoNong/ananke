#include "native_layout72.h"
#include "registers92.inc"
.text
/* Resume each original resource setter AFTER its observer and resource store.
 * Rebuild exactly its 0x20-byte frame, preserving its native UI conditions
 * and notification dispatch. All batched costs and flags are already final. */
.global actions_notify_resource92
actions_notify_resource92:
 cmp w1,#2
 b.hi 1f
 str x19,[sp,#-0x20]!
 stp x29,x30,[sp,#0x10]
 add x29,sp,#0x10
 ldr x8,[x0,#0x3c0]
 mov w19,w2
 mov x16,#0xcf04
 movk x16,#0x1f,lsl #16
 mov x17,#0x60
 madd x16,x1,x17,x16
 add x16,x3,x16
 br x16
1: ret
/* Execute the displaced store first and preserve every register at these
 * internal boundaries. Linker-resolved direct branches avoid clobbering
 * x16/x17 merely to resume the original instruction stream. */
.macro a92_enforce army,name
 registers_save92
 .ifc \army,x8
 ldr x0,[sp,#0x40]
 .else
 mov x0,\army
 .endif
 adr x1,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x1,x1,x9
 bl actions_enforce92
 registers_restore92
 add sp,sp,#0x2c0
.global actions_resume_\name
 actions_resume_\name:
 b actions_continue_\name
.endm
.global actions_guard_movement_refill92
actions_guard_movement_refill92:
 str w0, [x19, #0x4c]
 a92_enforce x19,movement_refill92
.global actions_guard_movement_set92
actions_guard_movement_set92:
 str w1, [x0, #0x4c]
 a92_enforce x0,movement_set92
.global actions_guard_movement_conditional92
actions_guard_movement_conditional92:
 str w0, [x19, #0x4c]
 a92_enforce x19,movement_conditional92
.global actions_guard_movement_percent92
actions_guard_movement_percent92:
 stp w8, w9, [x0, #0x4c]
 a92_enforce x0,movement_percent92
.global actions_guard_turn_movement92
actions_guard_turn_movement92:
 str w0, [x19, #0x4c]
 a92_enforce x19,turn_movement92
.global actions_guard_turn_flags92
actions_guard_turn_flags92:
 strh wzr, [x19, #0xa4]
 a92_enforce x19,turn_flags92
.global actions_guard_area_active92
actions_guard_area_active92:
 strb w8, [x19, #0xa4]
 a92_enforce x19,area_active92
.global actions_guard_status_active92
actions_guard_status_active92:
 strb wzr, [x0, #0xa4]
 a92_enforce x0,status_active92
.global actions_guard_move_active92
actions_guard_move_active92:
 strb wzr, [x20, #0xa4]
 a92_enforce x20,move_active92
.global actions_guard_battle_reactivate92
actions_guard_battle_reactivate92:
 strb wzr, [x0, #0xa4]
 a92_enforce x0,battle_reactivate92
.global actions_guard_owner_active92
actions_guard_owner_active92:
 strb w26, [x8, #0xa4]
 a92_enforce x8,owner_active92
.global actions_guard_quota_active92
actions_guard_quota_active92:
 strb wzr,[x19,#0xa4]
 a92_enforce x19,quota_active92
.global actions_guard_owner_flags92
actions_guard_owner_flags92:
 strh wzr,[x8,#0xa4]
 a92_enforce x8,owner_flags92
