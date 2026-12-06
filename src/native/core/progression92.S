#include "native_layout72.h"
.text
.align 2
.global crownless_rank_image_entry92
crownless_rank_image_entry92:
 adr x2,recruit_entry10
 mov x16,#0x4000
 movk x16,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x16
 b crownless_rank_image92
