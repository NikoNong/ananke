#include "native_layout72.h"
.text
.global starter_items_entry2922
starter_items_entry2922:
 adrp x4,recruit_entry10
 add x4,x4,:lo12:recruit_entry10
 mov x16,#0x4000
 movk x16,#JL_CODE_HIGH72,lsl #16
 sub x4,x4,x16
 b starter_items2922
