#include "native_layout72.h"
.text
.macro base61 reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.macro jump61 address
 base61 x16,x17
 mov x17,#(\address & 0xffff)
 movk x17,#(\address >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm
.macro binary61 name,target
.global \name
\name:
 base61 x2,x9
 b \target
.endm
binary61 roster_get_entry61,roster_get61
binary61 roster_append_entry61,roster_append61
binary61 roster_index_entry61,roster_index61
binary61 roster_contains_entry61,roster_contains61
.global roster_full_entry61
roster_full_entry61:
 base61 x1,x9
 b roster_full61
.global roster_rebuild_entry61
roster_rebuild_entry61:
 base61 x1,x9
 b roster_rebuild61
.global roster_save_world_entry61
roster_save_world_entry61:
 base61 x3,x9
 b roster_save_world61
.global roster_load_world_entry61
roster_load_world_entry61:
 base61 x5,x9
 b roster_load_world61
.global roster_clear_entry61
roster_clear_entry61:
 stp x0,x30,[sp,#-16]!
 base61 x0,x9
 bl roster_clear61
 ldp x0,x30,[sp],#16
 jump61 0x203ba1c
.global roster_ctor_entry61
roster_ctor_entry61:
 stp x0,x30,[sp,#-16]!
 base61 x1,x9
 bl roster_ctor61
 ldp x0,x30,[sp],#16
 str x23,[sp,#-64]!
 jump61 0x1fc770
.global roster_load_entry61
roster_load_entry61:
 mov x0,x19
 mov x1,x20
 base61 x2,x9
 bl roster_load61
 mov w8,w0
 jump61 0x1fd8b0
.global roster_income_entry61
roster_income_entry61:
 stp x0,x30,[sp,#-16]!
 mov x0,x20
 mov w1,w26
 base61 x2,x9
 bl roster_get61
 mov w1,w0
 ldp x0,x30,[sp],#16
 jump61 0x1fea58
.global roster_modern_entry61
roster_modern_entry61:
 mov x0,x24
 add x1,x11,#0x34
 add x9,x10,#0x1c
 ldr w2,[x9,w25,uxtw #2]
 base61 x3,x9
 bl roster_modern61
 jump61 0x184bf18
.global roster_quota_entry61
roster_quota_entry61:
 stp x0,x30,[sp,#-16]!
 mov w0,w1
 base61 x1,x9
 bl roster_quota61
 mov w1,w0
 ldp x0,x30,[sp],#16
 jump61 0x1b2918
