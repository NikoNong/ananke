#include "native_layout72.h"
.text
.macro save150_jump target
 adr x16,recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#(\target & 0xffff)
 movk x17,#(\target >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm

/* Original HQ file I/O, protobuf and durability observers stay in place.
 * Only the enclosing save format changes. Old exports remain readable;
 * new files need the explicit compatibility exporter to return upstream. */
.global save150_read_size
save150_read_size:
 cmp w0,#28
 b.lt 1f
 mov w9,#0x2000000
 cmp w0,w9
 b.hi 1f
 mov x8,#0xa00000000
 save150_jump 0x17ed84
1:
 save150_jump 0x17eeb4

.global save150_read_header
save150_read_header:
 ldr w8,[x20]
 mov w9,#0x5359
 movk w9,#0x4541,lsl #16
 cmp w8,w9
 b.eq 2f
 mov w9,#0x5743
 movk w9,#0x3153,lsl #16
 cmp w8,w9
 b.ne 3f
 adr x9,save150_domain
 ldr x8,[x9]
 add x10,x20,w23,sxtw
 str x8,[x10]
 ldrh w8,[x9,#8]
 strh w8,[x10,#8]
2:
 save150_jump 0x17edec
3:
 save150_jump 0x17ee58

.global save150_write_header
save150_write_header:
 str d0,[x0]
 mov w8,#0x5743
 movk w8,#0x3153,lsl #16
 str w8,[x0]
 adr x8,save150_domain
 ldr x9,[x8]
 str x9,[x10]
 ldrh w9,[x8,#8]
 strh w9,[x10,#8]
 save150_jump 0x17efc4

.balign 8
save150_domain:
 .ascii "crownless1"
