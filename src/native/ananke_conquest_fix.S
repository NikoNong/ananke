#include "native_layout72.h"
.section .text147,"ax",@progbits

.macro base_cf reg,tmp
 adrp \reg,recruit_entry10
 add \reg,\reg,:lo12:recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm

.macro go_cf address
 base_cf x16,x17
 mov x17,#(\address & 0xffff)
 movk x17,#(\address >> 16),lsl #16
 add x16,x16,x17
 br x16
.endm

/* 1. ConfigMgr::GetConquerDefByIndex (0x19eb24, orig: tbnz w1, #31, 0x19eb4c)
 * Resolve by matching def->Id == (w1 + 1) across [x0+0x27b0..x0+0x27b8),
 * falling back to vector indexing when not found. Preserves all callee-saved regs. */
.global ananke_get_conquer_by_idx_fix
ananke_get_conquer_by_idx_fix:
 tbnz w1,#31,.Lgc_null
 ldr x8,[x0,#0x27b0]
 ldr x10,[x0,#0x27b8]
 add w11,w1,#1
 mov x9,x8
.Lgc_loop:
 cmp x9,x10
 b.hs .Lgc_fallback
 ldr x12,[x9],#8
 cbz x12,.Lgc_loop
 ldr w13,[x12,#0]
 cmp w13,w11
 b.ne .Lgc_loop
 mov x0,x12
 ret
.Lgc_fallback:
 sxtw x9,w1
 sub x10,x10,x8
 asr x10,x10,#3
 cmp x10,x9
 b.ls .Lgc_null
 ldr x0,[x8,x9,lsl #3]
 ret
.Lgc_null:
 mov x0,xzr
 ret

/* 2. SelectConquestScene::Open initial def lookup (0x2b2d54, orig: sub w1, w9, #1)
 * On fresh entry (from_battle==0, slot==0, conquest_id==1), select Ancient Conquest Id=101
 * via w1=100 so card 0 (BC 1185), btn_load, and preview match Id=101 cleanly. */
.global ananke_conquest_init_load_fix
ananke_conquest_init_load_fix:
 ldrb w10,[x19,#0x28a]
 cbnz w10,.Linit_default
 ldr w11,[x19,#0x294]
 cbnz w11,.Linit_default
 cmp w9,#1
 b.ne .Linit_default
 mov w1,#100
 go_cf 0x2b2d58
.Linit_default:
 sub w1,w9,#1
 go_cf 0x2b2d58

/* 3. SelectConquestScene return-from-battle restore (0x2b2c88, orig: ldr w8, [x19, #0x284])
 * Map returning conquest_id 101..110 -> carousel slots 0..9, and 1..31 -> slots 10..40,
 * keeping is_challenge=0 and setting from_battle=1. */
.global ananke_conquest_return_fix
ananke_conquest_return_fix:
 sub w9,w0,#101
 cmp w9,#9
 b.hi .Lret_chk_stock
 mov w10,#1
 str w0,[x19,#0x280]
 str w9,[x19,#0x294]
 strb w10,[x19,#0x28a]
 strb wzr,[x19,#0x288]
 go_cf 0x2b2cb4
.Lret_chk_stock:
 sub w9,w0,#1
 cmp w9,#30
 b.hi .Lret_stock
 add w9,w0,#9
 mov w10,#1
 str w0,[x19,#0x280]
 str w9,[x19,#0x294]
 strb w10,[x19,#0x28a]
 strb wzr,[x19,#0x288]
 go_cf 0x2b2cb4
.Lret_stock:
 ldr w8,[x19,#0x284]
 go_cf 0x2b2c8c

/* 4. SelectConquestScene card click slot index (0x2b2738, orig: sub w1, w8, #1)
 * Map def->Id 101..110 -> carousel slot 0..9 and normal 1..31 -> 10..40 before jumping to 0x2b2748. */
.global ananke_conquest_click_slot_fix
ananke_conquest_click_slot_fix:
 sub w10,w8,#101
 cmp w10,#9
 b.hi .Lclick_chk_stock
 mov w1,w10
 go_cf 0x2b2748
.Lclick_chk_stock:
 cbnz w9,.Lclick_orig
 sub w10,w8,#1
 cmp w10,#30
 b.hi .Lclick_orig
 add w1,w8,#9
 go_cf 0x2b2748
.Lclick_orig:
 sub w1,w8,#1
 go_cf 0x2b273c

/* 5. SelectConquestScene::Refresh ID clamp bypass (0x2b4120, orig: subs w8, w1, w8)
 * Prevent w1=101..110 from being clamped down to normal_count=41. */
.global ananke_conquest_clamp_fix
ananke_conquest_clamp_fix:
 sub w9,w1,#101
 cmp w9,#9
 b.ls .Lclamp_keep
 subs w8,w1,w8
 b.le .Lclamp_keep
 go_cf 0x2b4128
.Lclamp_keep:
 go_cf 0x2b4130

/* 6. SelectCountryScene camera coordinates guard (0x2bdba8, orig: ldrsw x8, [x19, #0x294])
 * Stock 0x6f41e0 table holds only 8 valid [x,y] int32 pairs (slots 0..7); slot 8+ contains .rodata ASCII.
 * Guard 1..7 -> stock table, and default all others (including 101..110 & 8..31) to (1200, 1600). */
.global ananke_conquest_cam_fix
ananke_conquest_cam_fix:
 ldrsw x8,[x19,#0x294]
 sub w9,w8,#1
 cmp w9,#6
 b.hi .Lcam_default
 go_cf 0x2bdbac
.Lcam_default:
 mov w9,#1200
 mov w10,#1600
 scvtf s0,w9
 scvtf s1,w10
 fmov s2,s8
 go_cf 0x2bdbc8
