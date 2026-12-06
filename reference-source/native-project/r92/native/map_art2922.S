#include "native_layout72.h"
.text
.global map_art_labels_entry2922
map_art_labels_entry2922:
 stp x19,x30,[sp,#-16]!
 mov x19,x0
 bl map_art_labels2922
 cbz w0,1f
 ldp x19,x30,[sp],#16
 ret
1:
 mov x0,x19
 ldp x19,x30,[sp],#16
 b map_art_labels_stock2922
.global map_art_labels_stock2922
map_art_labels_stock2922:
 sub sp,sp,#0x50
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
 mov x17,#0x02b8
 movk x17,#0x1d,lsl #16
 add x16,x16,x17
 br x16

/* Original top-layer FX age/prune completes before this checked site.
 * Match AreaManager::Draw's 0.5 army visibility threshold. Hidden effects
 * still expire against the original clock; no queue, unit or save writes.
 * Camera-less / unordered zoom keeps the original fallback semantics.
 */
.global map_art_fx_zoom_entry2923
map_art_fx_zoom_entry2923:
 ldr x8,[x21,#0x28]
 ands x8,x8,#0x00ffffffffffffff
 b.eq 2f
 ldr s0,[x8,#0x30]
 fmov s1,#0.5
 fcmp s0,s1
 b.mi 3f
 b 4f
2:
 fmov s0,#1.0
4:
 mov x17,#0x076c
 b 5f
3:
 mov x17,#0x0724
5:
 movk x17,#0x580,lsl #16
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 sub x16,x16,#0x4,lsl #12
 mov x8,#JL_CODE_HIGH72
 lsl x8,x8,#16
 sub x16,x16,x8
 add x16,x16,x17
 br x16
