/* Generated from audited instructions; no address/pointer table. */
#include "native_layout72.h"
#include "registers92.inc"
.text
.global life_entry_owner_1f0b70
life_entry_owner_1f0b70:
 registers_save92
 ldr x0,[sp,#64]
 ldr x1,[sp,#8]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_owner92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xf9001501
.global life_resume_owner_1f0b70
life_resume_owner_1f0b70:
 b life_continue_owner_1f0b70
.global life_entry_owner_1f1d78
life_entry_owner_1f1d78:
 registers_save92
 ldr x0,[sp,#64]
 mov x1,x20
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_owner92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xf9001514
.global life_resume_owner_1f1d78
life_resume_owner_1f1d78:
 b life_continue_owner_1f1d78
.global life_entry_owner_1f1d8c
life_entry_owner_1f1d8c:
 registers_save92
 ldr x0,[sp,#0]
 mov x1,x20
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_owner92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xf9001414
.global life_resume_owner_1f1d8c
life_resume_owner_1f1d8c:
 b life_continue_owner_1f1d8c
.global life_entry_owner_1f1dc8
life_entry_owner_1f1dc8:
 registers_save92
 ldr x0,[sp,#64]
 mov x1,x20
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_owner92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xf9001514
.global life_resume_owner_1f1dc8
life_resume_owner_1f1dc8:
 b life_continue_owner_1f1dc8
.global life_entry_owner_1f1de4
life_entry_owner_1f1de4:
 registers_save92
 ldr x0,[sp,#64]
 mov x1,x20
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_owner92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xf9001514
.global life_resume_owner_1f1de4
life_resume_owner_1f1de4:
 b life_continue_owner_1f1de4
.global life_entry_owner_1f1e64
life_entry_owner_1f1e64:
 registers_save92
 ldr x0,[sp,#64]
 ldr x1,[sp,#72]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_owner92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xf9001509
.global life_resume_owner_1f1e64
life_resume_owner_1f1e64:
 b life_continue_owner_1f1e64
.global life_entry_owner_1f1edc
life_entry_owner_1f1edc:
 registers_save92
 ldr x0,[sp,#72]
 ldr x1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_owner92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xf9001528
.global life_resume_owner_1f1edc
life_resume_owner_1f1edc:
 b life_continue_owner_1f1edc
.global life_entry_owner_1f1f30
life_entry_owner_1f1f30:
 registers_save92
 ldr x0,[sp,#64]
 ldr x1,[sp,#72]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_owner92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xf9001509
.global life_resume_owner_1f1f30
life_resume_owner_1f1f30:
 b life_continue_owner_1f1f30
.global life_entry_owner_1f2434
life_entry_owner_1f2434:
 registers_save92
 ldr x0,[sp,#64]
 mov x1,xzr
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_owner92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xf900151f
.global life_resume_owner_1f2434
life_resume_owner_1f2434:
 b life_continue_owner_1f2434
.global life_entry_owner_1f4590
life_entry_owner_1f4590:
 registers_save92
 ldr x0,[sp,#64]
 mov x1,xzr
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_owner92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xf900151f
.global life_resume_owner_1f4590
life_resume_owner_1f4590:
 b life_continue_owner_1f4590
.global life_entry_health_1f5044
life_entry_health_1f5044:
 registers_save92
 mov x0,x19
 ldr w1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0x2908d268
.global life_resume_health_1f5044
life_resume_health_1f5044:
 b life_continue_health_1f5044
.global life_entry_health_1f5050
life_entry_health_1f5050:
 registers_save92
 mov x0,x19
 mov w1,w20
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004674
.global life_resume_health_1f5050
life_resume_health_1f5050:
 b life_continue_health_1f5050
.global life_entry_health_1f63e0
life_entry_health_1f63e0:
 registers_save92
 ldr x0,[sp,#0]
 ldr w1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004408
.global life_resume_health_1f63e0
life_resume_health_1f63e0:
 b life_continue_health_1f63e0
.global life_entry_health_1f6450
life_entry_health_1f6450:
 registers_save92
 mov x0,x19
 mov w1,wzr
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb900467f
.global life_resume_health_1f6450
life_resume_health_1f6450:
 b life_continue_health_1f6450
.global life_entry_health_1f6524
life_entry_health_1f6524:
 registers_save92
 ldr x0,[sp,#0]
 ldr w1,[sp,#80]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb900440a
.global life_resume_health_1f6524
life_resume_health_1f6524:
 b life_continue_health_1f6524
.global life_entry_health_1f65e0
life_entry_health_1f65e0:
 registers_save92
 ldr x0,[sp,#0]
 ldr w1,[sp,#80]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb900440a
.global life_resume_health_1f65e0
life_resume_health_1f65e0:
 b life_continue_health_1f65e0
.global life_entry_health_1f6674
life_entry_health_1f6674:
 registers_save92
 ldr x0,[sp,#0]
 ldr w1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004408
.global life_resume_health_1f6674
life_resume_health_1f6674:
 b life_continue_health_1f6674
.global life_entry_health_1f6700
life_entry_health_1f6700:
 registers_save92
 ldr x0,[sp,#0]
 ldr w1,[sp,#80]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb900440a
.global life_resume_health_1f6700
life_resume_health_1f6700:
 b life_continue_health_1f6700
.global life_entry_health_1f6784
life_entry_health_1f6784:
 registers_save92
 ldr x0,[sp,#0]
 ldr w1,[sp,#72]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004409
.global life_resume_health_1f6784
life_resume_health_1f6784:
 b life_continue_health_1f6784
.global life_entry_health_1f8974
life_entry_health_1f8974:
 registers_save92
 mov x0,x19
 ldr w1,[sp,#80]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb900466a
.global life_resume_health_1f8974
life_resume_health_1f8974:
 b life_continue_health_1f8974
.global life_entry_owner_1fe840
life_entry_owner_1fe840:
 registers_save92
 ldr x0,[sp,#64]
 mov x1,x22
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_owner92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xf9001516
.global life_resume_owner_1fe840
life_resume_owner_1fe840:
 b life_continue_owner_1fe840
.global life_entry_health_1761294
life_entry_health_1761294:
 registers_save92
 mov x0,x20
 ldr w1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004688
.global life_resume_health_1761294
life_resume_health_1761294:
 b life_continue_health_1761294
.global life_entry_health_1761514
life_entry_health_1761514:
 registers_save92
 mov x0,x22
 ldr w1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb90046c8
.global life_resume_health_1761514
life_resume_health_1761514:
 b life_continue_health_1761514
.global life_entry_health_17615bc
life_entry_health_17615bc:
 registers_save92
 mov x0,x22
 mov w1,w23
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb90046d7
.global life_resume_health_17615bc
life_resume_health_17615bc:
 b life_continue_health_17615bc
.global life_entry_health_1762da8
life_entry_health_1762da8:
 registers_save92
 mov x0,x20
 ldr w1,[sp,#0]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004680
.global life_resume_health_1762da8
life_resume_health_1762da8:
 b life_continue_health_1762da8
.global life_entry_health_184bdbc
life_entry_health_184bdbc:
 registers_save92
 mov x0,x19
 mov w1,w20
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004674
.global life_resume_health_184bdbc
life_resume_health_184bdbc:
 b life_continue_health_184bdbc
.global life_entry_health_184bfb4
life_entry_health_184bfb4:
 registers_save92
 mov x0,x19
 mov w1,w20
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004674
.global life_resume_health_184bfb4
life_resume_health_184bfb4:
 b life_continue_health_184bfb4
.global life_entry_health_5360ad4
life_entry_health_5360ad4:
 registers_save92
 mov x0,x19
 ldr w1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004668
.global life_resume_health_5360ad4
life_resume_health_5360ad4:
 b life_continue_health_5360ad4
.global life_entry_health_538021c
life_entry_health_538021c:
 registers_save92
 mov x0,x19
 ldr w1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004668
.global life_resume_health_538021c
life_resume_health_538021c:
 b life_continue_health_538021c
.global life_entry_health_53a021c
life_entry_health_53a021c:
 registers_save92
 mov x0,x19
 ldr w1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004668
.global life_resume_health_53a021c
life_resume_health_53a021c:
 b life_continue_health_53a021c
.global life_entry_health_53c021c
life_entry_health_53c021c:
 registers_save92
 mov x0,x19
 ldr w1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004668
.global life_resume_health_53c021c
life_resume_health_53c021c:
 b life_continue_health_53c021c
.global life_entry_health_53e021c
life_entry_health_53e021c:
 registers_save92
 mov x0,x19
 ldr w1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004668
.global life_resume_health_53e021c
life_resume_health_53e021c:
 b life_continue_health_53e021c
.global life_entry_health_540021c
life_entry_health_540021c:
 registers_save92
 mov x0,x19
 ldr w1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004668
.global life_resume_health_540021c
life_resume_health_540021c:
 b life_continue_health_540021c
.global life_entry_health_542021c
life_entry_health_542021c:
 registers_save92
 mov x0,x19
 ldr w1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004668
.global life_resume_health_542021c
life_resume_health_542021c:
 b life_continue_health_542021c
.global life_entry_health_620039c
life_entry_health_620039c:
 registers_save92
 ldr x0,[sp,#0]
 ldr w1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004408
.global life_resume_health_620039c
life_resume_health_620039c:
 b life_continue_health_620039c
.global life_entry_health_6f03d40
life_entry_health_6f03d40:
 registers_save92
 mov x0,x19
 ldr w1,[sp,#64]
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl history_health92
 registers_restore92
 add sp,sp,#0x2c0
 .inst 0xb9004668
.global life_resume_health_6f03d40
life_resume_health_6f03d40:
 b life_continue_health_6f03d40
