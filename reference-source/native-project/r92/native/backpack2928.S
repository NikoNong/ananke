#include "native_layout72.h"
.section .text147,"ax",@progbits
.macro loadbase reg
 adrp \reg,recruit_entry10
 add \reg,\reg,:lo12:recruit_entry10
 mov x15,#0x4000
 movk x15,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,x15
.endm
.macro resume at
 loadbase x16
 mov x17,#(\at & 0xffff)
 movk x17,#(\at >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
.global backpack_bank_end2928
backpack_bank_end2928:
 mov x0,x19
 loadbase x1
 bl backpack_bank2928
 ldp x29,x30,[sp,#0x90]
 resume 0x293f88
.global backpack_bank_selected2928
backpack_bank_selected2928:
 mov x0,x19
 mov w1,#0
 loadbase x2
 bl backpack_select2928
 ldp x29,x30,[sp,#0x90]
 resume 0x294698
.global backpack_bank_empty2928
backpack_bank_empty2928:
 ldr w8,[x19,#0x284]
 cbz w8,1f
 ldr x0,[x19,#0x288]
 resume 0x2944dc
1: resume 0x2944fc
.global backpack_mount_before2928
backpack_mount_before2928:
 mov x0,x19
 loadbase x1
 bl backpack_mount_filter2928
 ldr x0,[x19,#0x2b8]
 ldr x8,[x19,#0x290]
 resume 0x294df8
.global backpack_mount_end2928
backpack_mount_end2928:
 mov x0,x19
 loadbase x1
 bl backpack_mount_done2928
 ldp x29,x30,[sp,#0x80]
 resume 0x295018
.global backpack_mount_selected2928
backpack_mount_selected2928:
 stp x0,x8,[sp,#-0x10]!
 mov x0,x20
 mov w1,#1
 loadbase x2
 bl backpack_select2928
 ldp x0,x8,[sp],#0x10
 ldp x29,x30,[sp,#0x50]
 resume 0x295274
.global backpack_sale_open2928
backpack_sale_open2928:
 mov x23,x0
 mov x0,x19
 mov w1,#0
 loadbase x2
 bl backpack_sale_guard2928
 cbz w0,1f
 mov x0,x23
 ldr x8,[x19,#0x288]
 resume 0x2935d0
1: resume 0x293804
.global backpack_sale_confirm2928
backpack_sale_confirm2928:
 mov x0,x19
 mov w1,#1
 loadbase x2
 bl backpack_sale_guard2928
 cbz w0,1f
 ldr x0,[x19,#0x288]
 resume 0x293928
1:resume 0x293978

.global backpack_mount_click2928
backpack_mount_click2928:
 mov x19,x2
 mov x20,x0
 mov x0,x2
 loadbase x1
 bl backpack_mount_action2928
 cbz w0,1f
 mov x0,x20
 mov x2,x19
 ldr w1,[x2,#0x280]
 resume 0x2949b4
1:ldp x29,x30,[sp,#0x10]
 ldp x20,x19,[sp],#0x20
 ret
