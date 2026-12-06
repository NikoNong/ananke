#include "native_layout72.h"
#if JL_MAP_ART2922 != 0xbcc0000ul
#error Update the checked map render-state address in shader_route
#endif
.text
.macro map_base
 adrp x16,recruit_entry10
 add x16,x16,:lo12:recruit_entry10
 mov x17,#0x4000
 movk x17,#JL_CODE_HIGH72,lsl #16
 sub x16,x16,x17
.endm
.macro shader_route target,stocklo,stockhi
 stp x16,x17,[sp,#-16]!
 map_base
 mov x17,#0xe004
 movk x17,#0xbcc,lsl #16
 ldr w17,[x16,x17]
 cbnz w17,1f
 mov x17,#\stocklo
 movk x17,#\stockhi,lsl #16
 add x16,x16,x17
 mov x9,x16
 ldp x16,x17,[sp],#16
 br x9
1:
 ldp x16,x17,[sp],#16
 b \target
.endm
.global map_art_shader_bind_entry2922
map_art_shader_bind_entry2922:
 /* Outside a map-art scope, retain the existing route without a C call. */
 shader_route map_art_shader_bind2922,0x4adc,0x4bd
.global map_art_shader_index_entry2922
map_art_shader_index_entry2922:
 shader_route map_art_shader_index2922,0x4b44,0x4bd
.global map_art_layer_entry2922
map_art_layer_entry2922:
 /* Exact original adapter arguments from CMap::Draw. */
 mov x6,x19
 mov x7,x8
 b map_art_layer_draw2922
#include "sea_chart2926.S.inc"
