#include "native_layout72.h"
.text
.global recruit_entry10
.type recruit_entry10,%function
recruit_entry10:
  stp x29,x30,[sp,#-32]!
  stp x19,x20,[sp,#16]
  mov x29,sp
  mov x0,x21
  mov w1,w20
  mov x2,x19
  adrp x3,recruit_entry10
  add x3,x3,:lo12:recruit_entry10
  mov x4,#0x4000
  movk x4,#JL_CODE_HIGH72,lsl #16
  sub x3,x3,x4
  bl profile10
  ldp x19,x20,[sp,#16]
  ldp x29,x30,[sp],#32
  ldr x0,[x19]
  adrp x16,recruit_entry10
  add x16,x16,:lo12:recruit_entry10
  mov x17,#0x4000
  movk x17,#JL_CODE_HIGH72,lsl #16
  sub x16,x16,x17
  mov x17,#0x9398
  movk x17,#0x1c,lsl #16
  add x16,x16,x17
  br x16
.size recruit_entry10,.-recruit_entry10

.global quota_entry10
.type quota_entry10,%function
quota_entry10:
  sub sp,sp,#704
  stp x0,x1,[sp,#0]
  stp x2,x3,[sp,#16]
  stp x4,x5,[sp,#32]
  stp x6,x7,[sp,#48]
  stp x8,x9,[sp,#64]
  stp x10,x11,[sp,#80]
  stp x12,x13,[sp,#96]
  stp x14,x15,[sp,#112]
  stp x16,x17,[sp,#128]
  str x30,[sp,#144]
  mrs x9,nzcv
  str x9,[sp,#152]
  str x18,[sp,#168]
  add x10,sp,#192
  stp q0,q1,[x10,#0]
  stp q2,q3,[x10,#32]
  stp q4,q5,[x10,#64]
  stp q6,q7,[x10,#96]
  stp q8,q9,[x10,#128]
  stp q10,q11,[x10,#160]
  stp q12,q13,[x10,#192]
  stp q14,q15,[x10,#224]
  stp q16,q17,[x10,#256]
  stp q18,q19,[x10,#288]
  stp q20,q21,[x10,#320]
  stp q22,q23,[x10,#352]
  stp q24,q25,[x10,#384]
  stp q26,q27,[x10,#416]
  stp q28,q29,[x10,#448]
  stp q30,q31,[x10,#480]
  ldr w0,[x22,#0x12c]
  adrp x1,recruit_entry10
  add x1,x1,:lo12:recruit_entry10
  mov x9,#0x4000
  movk x9,#JL_CODE_HIGH72,lsl #16
  sub x1,x1,x9
  bl quota10
  str w0,[sp,#160]
  add x10,sp,#192
  ldp q0,q1,[x10,#0]
  ldp q2,q3,[x10,#32]
  ldp q4,q5,[x10,#64]
  ldp q6,q7,[x10,#96]
  ldp q8,q9,[x10,#128]
  ldp q10,q11,[x10,#160]
  ldp q12,q13,[x10,#192]
  ldp q14,q15,[x10,#224]
  ldp q16,q17,[x10,#256]
  ldp q18,q19,[x10,#288]
  ldp q20,q21,[x10,#320]
  ldp q22,q23,[x10,#352]
  ldp q24,q25,[x10,#384]
  ldp q26,q27,[x10,#416]
  ldp q28,q29,[x10,#448]
  ldp q30,q31,[x10,#480]
  ldp x0,x1,[sp,#0]
  ldp x2,x3,[sp,#16]
  ldp x4,x5,[sp,#32]
  ldp x6,x7,[sp,#48]
  ldr x9,[sp,#72]
  ldp x10,x11,[sp,#80]
  ldp x12,x13,[sp,#96]
  ldp x14,x15,[sp,#112]
  ldp x16,x17,[sp,#128]
  ldr x30,[sp,#144]
  ldr x18,[sp,#168]
  ldr x8,[sp,#152]
  msr nzcv,x8
  ldr w8,[sp,#160]
  add sp,sp,#704
  ret
.size quota_entry10,.-quota_entry10

.global speed_tick_entry
.type speed_tick_entry,%function
speed_tick_entry:
  adr x1,recruit_entry10
  mov x9,#0x4000
  movk x9,#JL_CODE_HIGH72,lsl #16
  sub x1,x1,x9
  b speed_tick

.global real_frame_seconds
.type real_frame_seconds,%function
real_frame_seconds:
  // Convert milliseconds to seconds at this call site only.
  ldr s0, speed_seconds_per_ms
  fmul s0,s1,s0
  ret
speed_seconds_per_ms:
  .float 0.001

.global animation_clock_entry
.type animation_clock_entry,%function
animation_clock_entry:
  fmul s0,s0,s1
  adr x0,recruit_entry10
  mov x9,#0x4000
  movk x9,#JL_CODE_HIGH72,lsl #16
  sub x0,x0,x9
  b animation_clock

.macro module_base29 reg,tmp
  adr \reg,recruit_entry10
  mov \tmp,#0x4000
  movk \tmp,#JL_CODE_HIGH72,lsl #16
  sub \reg,\reg,\tmp
.endm

.global skill_arrow_entry29
.type skill_arrow_entry29,%function
skill_arrow_entry29:
  // The icon renderer already saved LR and x19..x22 in its aligned frame.
  mov x0,x19
  bl can_upgrade29
  mov w1,w0
  mov x0,x20
  module_base29 x16,x17
  mov x17,#0x5020
  movk x17,#0x1d,lsl #16
  add x16,x16,x17
  br x16

.global skill_detail_entry29
.type skill_detail_entry29,%function
skill_detail_entry29:
  stp x0,x30,[sp,#-16]!
  ldr x1,[x20,#0x290]
  bl detail_can_upgrade29
  mov w9,w0
  ldp x0,x30,[sp],#16
  module_base29 x16,x17
  cbnz w9,1f
  mov x17,#0x2420
  movk x17,#0x26,lsl #16
  add x16,x16,x17
  br x16
1:
  ldr w8,[x0,#0x28]
  ldr w7,[x0,#0x80]
  mov x17,#0x20b4
  movk x17,#0x26,lsl #16
  add x16,x16,x17
  br x16

.global skill_level_text_entry29
.type skill_level_text_entry29,%function
skill_level_text_entry29:
  mov x0,x20
  module_base29 x1,x9
  b skill_level_text29

.global crash_handler_entry35
.type crash_handler_entry35,%function
crash_handler_entry35:
  adr x3,recruit_entry10
  mov x9,#0x4000
  movk x9,#JL_CODE_HIGH72,lsl #16
  sub x3,x3,x9
  b crash_record35
.size crash_handler_entry35,.-crash_handler_entry35

.global skill_click_entry35
.type skill_click_entry35,%function
skill_click_entry35:
  stp x29,x30,[sp,#-16]!
  module_base29 x16,x17
  mov x17,#0x73c8
  movk x17,#0x20,lsl #16
  add x16,x16,x17
  blr x16
  ldp x29,x30,[sp],#16
  cbz x0,1f
  ret
1:
  ldr x0,[x19,#0x318]
  mov w1,wzr
  module_base29 x16,x17
  mov x17,#0x5740
  movk x17,#0x2e,lsl #16
  add x16,x16,x17
  blr x16
  ldp x29,x30,[sp,#0x20]
  ldp x20,x19,[sp,#0x10]
  ldr x21,[sp],#0x30
  ret
.size skill_click_entry35,.-skill_click_entry35

.global save_entry35
.type save_entry35,%function
save_entry35:
  // 2.3.5: replaces "bl 0x1c855c" at 0x218e5c (Headquarters save ->
  // GeneralManager save). x0=manager, x1=save root; x2=library base.
  adr x2,recruit_entry10
  mov x17,#0x4000
  movk x17,#JL_CODE_HIGH72,lsl #16
  sub x2,x2,x17
  b save_manager35
.size save_entry35,.-save_entry35
