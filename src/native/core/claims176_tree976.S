/* J5：科技树列不满 5 格时的越界读夹取（内联读取点）。说明见 claims176_tree976.c。
 * 这些桩由原函数中间的 BL 进入（原函数已在序言保存 x30），只改写各自的输出寄存器，
 * 其余通用寄存器原样保留；不碰浮点/SIMD 寄存器；各点之后的指令不依赖 NZCV。 */
#include "native_layout72.h"
.section .text147,"ax",@progbits

/* x0=科技树(可带标记位) x1=列(0/1) x2=级下标(有符号)
 * -> x0=该格里存的行指针（与原版读到的值相同）；下标不在该列范围内返回 0。只改 x0-x4。 */
.global tree_cell_core_J
tree_cell_core_J:
 and x0,x0,#0x00ffffffffffffff
 cbz x0,9f
 mov x3,#0x18
 madd x0,x1,x3,x0
 ldp x3,x4,[x0]
 and x3,x3,#0x00ffffffffffffff
 and x4,x4,#0x00ffffffffffffff
 cbz x3,9f
 subs x4,x4,x3
 b.lo 9f
 asr x4,x4,#3
 tbnz x2,#63,9f
 cmp x2,x4
 b.hs 9f
 ldr x0,[x3,x2,lsl #3]
 ret
9: mov x0,xzr
 ret

.macro save5
 stp x0,x1,[sp,#-0x30]!
 stp x2,x3,[sp,#0x10]
 stp x4,x30,[sp,#0x20]
.endm
.macro load5
 ldp x4,x30,[sp,#0x20]
 ldp x2,x3,[sp,#0x10]
 ldp x0,x1,[sp],#0x30
.endm
.macro none_row reg
 adrp \reg,none_row_J
 add \reg,\reg,:lo12:none_row_J
.endm

/* 0x28e834（科技界面标题：正在研究的是否第 1 列那格）：x9=树 x21=已完成级数 -> x9=第 1 列该格；
 * 越界给「对不上格」的空行（Id=INT_MIN，与任何科技都不相等）。0x28e830 改为 NOP。 */
.global tree_s4_J
tree_s4_J:
 save5
 mov x0,x9
 mov x1,#0
 mov x2,x21
 bl tree_cell_core_J
 cbnz x0,1f
 none_row x0
1: mov x9,x0
 load5
 ret

/* 0x28ec78（科技界面：下一级能否开始，取这一级的条件值 +0x50）：x8=树 w9=级下标 -> x8。
 * 第 1 列越界时取同级第 2 列那格（与 J4 读档「移到同级另一列」一致）；两列都没有给空行（+0x50=INT_MAX，条件永不满足）。 */
.global tree_s5_J
tree_s5_J:
 save5
 mov x0,x8
 mov x1,#0
 sxtw x2,w9
 bl tree_cell_core_J
 cbnz x0,1f
 mov x0,x8
 mov x1,#1
 sxtw x2,w9
 bl tree_cell_core_J
 cbnz x0,1f
 none_row x0
1: mov x8,x0
 load5
 ret

/* 0x2ba084（主界面科技提示：下一级的条件值）：x9=树 x8=已完成级数 -> x8，规则同 tree_s5_J。 */
.global tree_s7_J
tree_s7_J:
 save5
 mov x0,x9
 mov x1,#0
 mov x2,x8
 bl tree_cell_core_J
 cbnz x0,1f
 mov x0,x9
 mov x1,#1
 mov x2,x8
 bl tree_cell_core_J
 cbnz x0,1f
 none_row x0
1: mov x8,x0
 load5
 ret

/* 0x28ed8c / 0x28edbc（科技界面每一级的两格）：x8=树 x26=(级-1)*8 -> x2=该格；越界给 0，
 * 随后的 BL 0x28eef4 改到 tech_cell_render_J（x2=0 时隐藏该格）。0x28ed88 / 0x28edb8 改为 NOP。 */
.global tree_s6a_J
tree_s6a_J:
 stp x0,x1,[sp,#-0x30]!
 stp x3,x4,[sp,#0x10]
 str x30,[sp,#0x20]
 mov x0,x8
 mov x1,#0
 asr x2,x26,#3
 bl tree_cell_core_J
 mov x2,x0
 ldr x30,[sp,#0x20]
 ldp x3,x4,[sp,#0x10]
 ldp x0,x1,[sp],#0x30
 ret
.global tree_s6b_J
tree_s6b_J:
 stp x0,x1,[sp,#-0x30]!
 stp x3,x4,[sp,#0x10]
 str x30,[sp,#0x20]
 mov x0,x8
 mov x1,#1
 asr x2,x26,#3
 bl tree_cell_core_J
 mov x2,x0
 ldr x30,[sp,#0x20]
 ldp x3,x4,[sp,#0x10]
 ldp x0,x1,[sp],#0x30
 ret
