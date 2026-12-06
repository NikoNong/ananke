/* Original SceneConquest map-input prologues, resumed after our guard. */
#include "native_layout72.h"
.section .text2913,"ax"
.macro country_resume2915 low
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#\low
 movk x17,#0x2b,lsl #16
 add x16,x16,x17
 br x16
.endm
.global country_down_stock2915
country_down_stock2915:
 stp d9,d8,[sp,#-0x40]!
 country_resume2915 0xe308
.global country_move_stock2915
country_move_stock2915:
 sub sp,sp,#0x60
 country_resume2915 0xe3fc
.global country_up_stock2915
country_up_stock2915:
 sub sp,sp,#0x190
 country_resume2915 0xe6b0
.global country_wheel_stock2915
country_wheel_stock2915:
 sub sp,sp,#0x40
 country_resume2915 0xe1d8
.global country_wheel_secondary_stock2915
country_wheel_secondary_stock2915:
 sub sp,sp,#0x40
 country_resume2915 0xe270
