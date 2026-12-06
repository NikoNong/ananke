#include "native_layout72.h"
.section .text2913,"ax",@progbits
.macro rv2918_base reg,tmp
 adrp \reg,recruit_entry10
 add \reg,\reg,:lo12:recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm


/* Ordinary worlds retain the exact original path without a C call or SIMD
 * save. This is only a negative fast path; Realistic still validates the live
 * world/receipt/network mode in C before applying any information filter. */
.macro rv2918_fast original
 sub sp,sp,#32
 stp x16,x17,[sp]
 mrs x16,nzcv
 str x16,[sp,#16]
 rv2918_base x16,x17
 mov x17,#(JL_DIFFICULTY2918 & 0xffff)
 movk x17,#(JL_DIFFICULTY2918 >> 16),lsl #16
 add x16,x16,x17
 ldr w17,[x16,#24]
 cbz w17,.Lrv_fast_original\@
 ldr w17,[x16,#28]
 cmp w17,#3
 b.ne .Lrv_fast_original\@
 ldr x16,[sp,#16]
 msr nzcv,x16
 ldp x16,x17,[sp]
 add sp,sp,#32
 b .Lrv_fast_full\@
.Lrv_fast_original\@:
 ldr x16,[sp,#16]
 msr nzcv,x16
 ldp x16,x17,[sp]
 add sp,sp,#32
 b \original
.Lrv_fast_full\@:
.endm

/* Mid-function sites retain every live caller register and FP state. */
.macro rv2918_save
 sub sp,sp,#0x2c0
 stp x0,x1,[sp,#0]
 stp x2,x3,[sp,#16]
 stp x4,x5,[sp,#32]
 stp x6,x7,[sp,#48]
 stp x8,x9,[sp,#64]
 stp x10,x11,[sp,#80]
 stp x12,x13,[sp,#96]
 stp x14,x15,[sp,#112]
 stp x16,x17,[sp,#128]
 stp x18,x30,[sp,#0x90]
 stp q0,q1,[sp,#160]
 stp q2,q3,[sp,#192]
 stp q4,q5,[sp,#224]
 stp q6,q7,[sp,#256]
 stp q8,q9,[sp,#288]
 stp q10,q11,[sp,#320]
 stp q12,q13,[sp,#352]
 stp q14,q15,[sp,#384]
 stp q16,q17,[sp,#416]
 stp q18,q19,[sp,#448]
 stp q20,q21,[sp,#480]
 stp q22,q23,[sp,#512]
 stp q24,q25,[sp,#544]
 stp q26,q27,[sp,#576]
 stp q28,q29,[sp,#608]
 stp q30,q31,[sp,#640]
 mrs x9,nzcv
 mrs x10,fpcr
 mrs x11,fpsr
 str x9,[sp,#0x2a0]
 str x10,[sp,#0x2a8]
 str x11,[sp,#0x2b0]
.endm
.macro rv2918_restore
 ldr x9,[sp,#0x2a0]
 ldr x10,[sp,#0x2a8]
 ldr x11,[sp,#0x2b0]
 msr nzcv,x9
 msr fpcr,x10
 msr fpsr,x11
 ldp q0,q1,[sp,#160]
 ldp q2,q3,[sp,#192]
 ldp q4,q5,[sp,#224]
 ldp q6,q7,[sp,#256]
 ldp q8,q9,[sp,#288]
 ldp q10,q11,[sp,#320]
 ldp q12,q13,[sp,#352]
 ldp q14,q15,[sp,#384]
 ldp q16,q17,[sp,#416]
 ldp q18,q19,[sp,#448]
 ldp q20,q21,[sp,#480]
 ldp q22,q23,[sp,#512]
 ldp q24,q25,[sp,#544]
 ldp q26,q27,[sp,#576]
 ldp q28,q29,[sp,#608]
 ldp q30,q31,[sp,#640]
 ldp x0,x1,[sp,#0]
 ldp x2,x3,[sp,#16]
 ldp x4,x5,[sp,#32]
 ldp x6,x7,[sp,#48]
 ldp x8,x9,[sp,#64]
 ldp x10,x11,[sp,#80]
 ldp x12,x13,[sp,#96]
 ldp x14,x15,[sp,#112]
 ldp x16,x17,[sp,#128]
 ldp x18,x30,[sp,#0x90]
 add sp,sp,#0x2c0
.endm
.global rv_ui_draw_entry2918
rv_ui_draw_entry2918:
 rv2918_fast .Lrv_draw_original
 rv2918_save
 rv2918_base x1,x9
 bl realism_visibility_ui_army2918
 cbz w0,.Lrv_draw_hidden
 rv2918_restore
.Lrv_draw_original:
 sub sp,sp,#0x60
 b rv_ui_draw_continue2918
.Lrv_draw_hidden:
 rv2918_restore
 ret

.global rv_ui_effect_entry2918
rv_ui_effect_entry2918:
 rv2918_fast .Lrv_effect_original
 rv2918_save
 rv2918_base x1,x9
 bl realism_visibility_ui_army2918
 cbz w0,.Lrv_effect_hidden
 rv2918_restore
.Lrv_effect_original:
 ldr x0,[x0,#0x118]
 b rv_ui_effect_continue2918
.Lrv_effect_hidden:
 rv2918_restore
 ret

.global rv_ui_garrison_entry2918
rv_ui_garrison_entry2918:
 rv2918_fast .Lrv_garrison_original
 rv2918_save
 rv2918_base x1,x9
 bl realism_visibility_ui_army2918
 cbz w0,.Lrv_garrison_hidden
 rv2918_restore
.Lrv_garrison_original:
 ldr x0,[x0,#0xf0]
 b rv_ui_garrison_continue2918
.Lrv_garrison_hidden:
 rv2918_restore
 ret

.global rv_ui_city_entry2918
rv_ui_city_entry2918:
 rv2918_fast .Lrv_city_original
 rv2918_save
 rv2918_base x1,x9
 bl realism_visibility_ui_city2918
 cbz w0,.Lrv_city_hidden
 rv2918_restore
.Lrv_city_original:
 sub sp,sp,#0x90
 b rv_ui_city_continue2918
.Lrv_city_hidden:
 rv2918_restore
 ret

.global rv_ui_getarmy_entry2918
rv_ui_getarmy_entry2918:
 rv2918_fast .Lrv_getarmy_original
 rv2918_save
 rv2918_base x1,x9
 bl realism_visibility_ui_getarmy2918
 str x0,[sp]
 rv2918_restore
 ret

.Lrv_getarmy_original:
 ldr x0,[x0,#0x128]
 ret

.global rv_ui_moving_entry2918
rv_ui_moving_entry2918:
 rv2918_fast .Lrv_moving_original
 rv2918_save
 mov x0,x20
 rv2918_base x1,x9
 bl realism_visibility_ui_area2918
 cbz w0,.Lrv_moving_hidden
 rv2918_restore
.Lrv_moving_original:
 ldr x21,[x20,#0x140]
 b rv_ui_moving_continue2918
.Lrv_moving_hidden:
 rv2918_restore
 b rv_ui_moving_skip2918

.global rv_ui_panel_entry2918
rv_ui_panel_entry2918:
 rv2918_fast .Lrv_panel_original
 rv2918_save
 rv2918_base x2,x9
 bl realism_visibility_ui_panel2918
 sxtw x0,w0
 str x0,[sp,#8]
 rv2918_restore
.Lrv_panel_original:
 str d8,[sp,#-0x70]!
 b rv_ui_panel_continue2918

.global rv_ui_click_entry2918
rv_ui_click_entry2918:
 /* The faction modal applies to every difficulty; the C fast path is cheap. */
 rv2918_save
 rv2918_base x2,x9
 bl realism_visibility_ui_click2918
 cbz w0,.Lrv_click_hidden
 cmp w0,#1
 b.eq .Lrv_click_restore
 sub w0,w0,#2
 str x0,[sp,#8]
.Lrv_click_restore:
 rv2918_restore
.Lrv_click_original:
 b rv_ui_click_original2918
.Lrv_click_hidden:
 rv2918_restore
 ret
