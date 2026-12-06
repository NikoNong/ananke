#include "native_layout72.h"
.text
.global detail_layout_entry146
detail_layout_entry146:
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 b detail_layout146
.global detail_badge_size_entry146
detail_badge_size_entry146:
 /* Stock binder retains the tier in w19 at its checked size call. */
 mov w2,w19
 adr x1,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x1,x1,x9
 b detail_badge_size146
.global detail_layout_stock146
detail_layout_stock146:
 cbz x0,1f
 adr x9,recruit_entry10
 mov x10,#0x4000
 movk x10,#JL_CODE_HIGH72,lsl #16
 sub x9,x9,x10
 mov x10,#0x678
 movk x10,#0x544,lsl #16
 add x9,x9,x10
 br x9
1: ret
.global card_fit_entry146
card_fit_entry146:
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 b card_fit146
