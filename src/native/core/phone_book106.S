#include "native_layout72.h"
.text
.global book_edges_entry106
book_edges_entry106:
 /* Group lookup just returned. The next stock call still takes this same group. */
 stp x0,x30,[sp,#-16]!
 mov x1,x19
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl fit_book_edges106
 ldp x0,x30,[sp],#16
 adrp x1,book_strings106
 b book_resume106
