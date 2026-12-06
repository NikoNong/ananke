#include "native_layout72.h"
#include "registers92.inc"
.text
/* 需求H 晋升方案 B：原版 Type 108「晋升」的升级、道具 623 追加升级和士气调用
 * （0x225acc–0x225b20）全部执行完后，在 0x225b24 进入。保存全部寄存器与 NZCV，
 * 以卡牌目标格 x21 调用国家级解除，再原样执行被替换的 cbnz w24,0x225d18。 */
.global policy_entry_promotion195
policy_entry_promotion195:
 registers_save92
 mov x0,x21
 adr x1,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x1,x1,x9
 bl policy_promotion195
 registers_restore92
 add sp,sp,#0x2c0
 cbnz w24,1f
 b policy_continue_promotion195
1:
 b policy_skip_promotion195
