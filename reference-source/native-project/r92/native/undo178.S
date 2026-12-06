/* undo178：撤回移动守卫的原版入口。地址见 undo178.c / build_native92.py。 */
#include "native_layout72.h"
#include "registers92.inc"
.text
.macro u178_base reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.macro u178_jump off_lo,off_hi
 u178_base x16,x17
 mov x17,#\off_lo
 movk x17,#\off_hi,lsl #16
 add x16,x16,x17
 br x16
.endm

/* 0x1bc5a8 Map::BeginUndo(map,src) 首条 f70f1cf8 str x23,[sp,#-0x40]! */
.global undo_begin_entry178
undo_begin_entry178:
 registers_save92
 u178_base x2,x9
 bl undo_begin178
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xf81c0ff7
 u178_jump 0xc5ac,0x1b

/* 0x1bc758 Map::SetUndoDst(map,dst) 首条 013401b9 str w1,[x0,#0x134]，随后 ret */
.global undo_dst_entry178
undo_dst_entry178:
 .inst 0xb9013401
 registers_save92
 u178_base x2,x9
 bl undo_moved178
 registers_restore92
 add sp,sp,#0x2c0
 ret

/* 0x1bc760 Map::Undo(map) 首条 f657bda9 stp x22,x21,[sp,#-0x30]! —— 整个函数改由守卫调用 */
.global undo_run_entry178
undo_run_entry178:
 u178_base x1,x9
 b undo_run178

/* 守卫内调用的原版 Undo：执行被替换的首条，再跳回 0x1bc764。 */
.global undo_original178
undo_original178:
 .inst 0xa9bd57f6
 u178_jump 0xc764,0x1b

/* 0x1e8bdc / 0x1e9b38：选中变化时的 bl Map::ClearUndo(map) */
.global undo_select_entry178
undo_select_entry178:
 u178_base x1,x9
 b undo_select_clear178
