/* Crownless campaign view, built on the handed-off step3 scene controller. */
#include "native_layout72.h"
.text

.equ NC_FIRST, 52
.equ NC_LAST, 58
.equ NC_HIDE, 0x10000

/* reg = 本 so 的加载基址（与 clamp101.S 相同算法）。 */
.macro nc_base reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
/* x16 = 基址 + va；va 需要 < 2^32。 */
.macro nc_addr va
 nc_base x16,x17
 mov x17,#(\va & 0xffff)
 movk x17,#((\va >> 16) & 0xffff),lsl #16
 add x16,x16,x17
.endm

/* ---- 新编战役按钮点击：参数与 0x2522a0 相同（x0 对象，x2 事件）。 ---- */
.global nc_new_click102
nc_new_click102:
 stp x0,x1,[sp,#-48]!
 stp x2,x30,[sp,#16]
 mov w0,#1
 bl nc_set_mode102
 bl nc_game102
 adr x1,nc_str_hard
 mov w2,wzr
 nc_addr 0x1768340
 blr x16                       /* CampaignViewHard = 0：新编战役总从普通列表进 */
 bl nc_game102
 adr x1,nc_str_major144
 mov w2,#22
 nc_addr 0x1768340
 blr x16                       /* 独立入口定位渡鸦归来，不能沿用原版大章节 */
 bl nc_game102
 adr x1,nc_str_active144
 mov w2,#52
 nc_addr 0x1768340
 blr x16
 bl nc_game102
 adr x1,nc_str_preview144
 mov w2,#52
 nc_addr 0x1768340
 blr x16
 bl nc_apply102
 ldp x2,x30,[sp,#16]
 ldp x0,x1,[sp],#48
 sub sp,sp,#0x170              /* 0x2522a0 的第一条指令 */
 nc_addr 0x2522a4
 br x16

/* ---- 0x2522a0：经典战役（原「战役」）点击入口。 ---- */
.global nc_classic_entry102
nc_classic_entry102:
 stp x0,x1,[sp,#-48]!
 stp x2,x30,[sp,#16]
 mov w0,wzr
 bl nc_set_mode102
 bl nc_apply102
 ldp x2,x30,[sp,#16]
 ldp x0,x1,[sp],#48
 sub sp,sp,#0x170
 nc_addr 0x2522a4
 br x16

/* ---- 0x1767c78：读表（带 CampaignJsonLoaded 闸门，只真正读一次）后按模式打位。 ---- */
.global nc_loader_entry102
nc_loader_entry102:
 stp x29,x30,[sp,#-16]!
 bl nc_loader_orig102
 bl nc_apply102
 ldp x29,x30,[sp],#16
 ret
nc_loader_orig102:
 sub sp,sp,#0x120
 nc_addr 0x1767c7c
 br x16

/* 0x1767fc8 is a DATA lookup, also called by the original scenario initializer
 * for its saved classic chapter. It must never change the selected UI mode.
 * Temporarily expose the other catalog for the lookup, then restore the view
 * on both success and failure. RC10 left the view flipped after success. */
.global nc_lookup_entry102
nc_lookup_entry102:
 stp x29,x30,[sp,#-48]!
 stp x19,x20,[sp,#16]
 str x21,[sp,#32]
 mov w19,w0
 bl nc_lookup_orig102
 cbnz x0,9f
 bl nc_get_mode102
 eor w20,w0,#1
 mov w0,w20
 bl nc_set_mode102
 bl nc_apply102
 mov w0,w19
 bl nc_lookup_orig102
 mov x21,x0
 eor w0,w20,#1
 bl nc_set_mode102
 bl nc_apply102
 mov x0,x21
9:
 ldr x21,[sp,#32]
 ldp x19,x20,[sp,#16]
 ldp x29,x30,[sp],#48
 ret
nc_lookup_orig102:
 str x30,[sp,#-0x40]!
 nc_addr 0x1767fcc
 br x16

/* ---- 小工具 ---- */
nc_game102:                     /* x0 = 0x1dcb3c()（Purgatory 取全局对象的方式） */
 nc_addr 0x1dcb3c
 br x16

nc_get_mode102:                 /* w0 = CrownlessCampaignNew（未设过时 0x1ddc9c 返回 0 = 经典） */
 stp x29,x30,[sp,#-16]!
 bl nc_game102
 adr x1,nc_str_mode
 nc_addr 0x1ddc9c
 blr x16
 cmp w0,#0
 cset w0,ne
 ldp x29,x30,[sp],#16
 ret

nc_set_mode102:                 /* CrownlessCampaignNew = w0（经 0x1768340：不存在就先建再写） */
 stp x29,x30,[sp,#-32]!
 str x19,[sp,#16]
 mov w19,w0
 bl nc_game102
 adr x1,nc_str_mode
 mov w2,w19
 nc_addr 0x1768340
 blr x16
 ldr x19,[sp,#16]
 ldp x29,x30,[sp],#32
 ret

/* 按当前模式给每一行打位/去位。行表还没读进来（指针 0）就什么都不做。幂等。 */
.global nc_apply102
nc_apply102:
 stp x29,x30,[sp,#-48]!
 stp x19,x20,[sp,#16]
 stp x21,x22,[sp,#32]
 bl nc_game102
 mov x19,x0
 cbz x19,8f
 mov x0,x19
 adr x1,nc_str_rows_lo
 nc_addr 0x1ddc9c
 blr x16
 mov w20,w0
 mov x0,x19
 adr x1,nc_str_rows_hi
 nc_addr 0x1ddc9c
 blr x16
 orr x20,x20,x0,lsl #32         /* x20 = 行表 */
 mov x0,x19
 adr x1,nc_str_rows_n
 nc_addr 0x1ddc9c
 blr x16
 mov w21,w0                     /* w21 = 行数 */
 mov x0,x19
 adr x1,nc_str_mode
 nc_addr 0x1ddc9c
 blr x16
 cmp w0,#0
 cset w22,ne                    /* w22 = 1 新编 / 0 经典 */
 cbz x20,8f
 cmp w21,#1
 b.lt 8f
 cmp w21,#4096
 b.hi 8f
1:
 ldr w8,[x20]                   /* Id */
 sub w8,w8,#NC_FIRST
 cmp w8,#(NC_LAST - NC_FIRST)
 cset w8,ls                     /* w8 = 这一行属于新编战役 */
 ldr w12,[x20]
 cmp w12,#55                /* Deliberately unassigned; preserve upstream chapters. */
 csel w8,wzr,w8,eq
 ldr w9,[x20,#4]                /* Difficulty（可能已打位） */
 and w10,w9,#~NC_HIDE
 orr w11,w9,#NC_HIDE
 cmp w8,w22
 csel w9,w10,w11,eq             /* 同类：去位；另一类：打位 */
 str w9,[x20,#4]
 add x20,x20,#0x38
 subs w21,w21,#1
 b.ne 1b
8:
 ldp x21,x22,[sp,#32]
 ldp x19,x20,[sp,#16]
 ldp x29,x30,[sp],#48
 ret

nc_str_mode:     .asciz "CrownlessCampaignNew"
nc_str_major144: .asciz "CampaignMajorId"
nc_str_active144: .asciz "CampaignActiveChapterId"
nc_str_preview144: .asciz "CampaignPreviewChapterId"
nc_str_hard:     .asciz "CampaignViewHard"
nc_str_rows_lo:  .asciz "CampaignRowsLo"
nc_str_rows_hi:  .asciz "CampaignRowsHi"
nc_str_rows_n:   .asciz "CampaignRowCount"
.balign 4

/* The stock new-game list initially registers chapter zero and one.
   Register the first Raven chapter once on first view, including existing saves.
   x23 must contain a real chapter definition before writing a progress record. */
.global raven_first_chapter105
raven_first_chapter105:
 cmp w20,#52
 b.ne 1f
 cbz x23,1f
 b raven_unlock_stock105
1:
 cmp w20,#56
 b.lt 2f
 cmp w20,#58
 b.gt 2f
 mov x0,x19
 mov w1,w20
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl raven_chapter_prerequisites143
 cbnz w0,2f
 b raven_unlock_denied143
2:
 mov x0,x21
 b raven_unlock_continue105
