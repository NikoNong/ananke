#include "native_layout72.h"
.text
.macro fq2913_base reg,tmp
 adrp \reg,recruit_entry10
 add \reg,\reg,:lo12:recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm

/* Existing AI recruit candidate's BL240f34, originally2012fc(Country,id,tile).
 * Tail-call C with the unchanged original arguments plus the image base. */
.global ai_development_candidate2934_entry
ai_development_candidate2934_entry:
 fq2913_base x3,x16
 b ai_development_candidate2934

/* Full original author quotation stays at 0x1c13300. Only its public entry
 * 0x1fc56c is redirected; its private 0x1c13200 trampoline is untouched. */
.global faction_quote_entry2913
faction_quote_entry2913:
 fq2913_base x2,x16
 b faction_quote_cost2913

.global faction_buy_entry2913
faction_buy_entry2913:
 fq2913_base x4,x16
 b faction_quote_buy2913
.global faction_buy_original2913
faction_buy_original2913:
 str x25,[sp,#-0x50]!
 fq2913_base x16,x17
 mov x17,#0x30e4
 movk x17,#0x20,lsl #16
 add x16,x16,x17
 br x16

/* This replaces only Init's first draw BL, after all nine rates were copied. */
.global faction_trade_init_entry2913
faction_trade_init_entry2913:
 fq2913_base x1,x16
 b faction_trade_init2913

.global faction_trade_add_entry2913
faction_trade_add_entry2913:
 fq2913_base x3,x16
 b faction_trade_add2913
.global faction_trade_add_original2913
faction_trade_add_original2913:
 sub sp,sp,#0x40
 fq2913_base x16,x17
 mov x17,#0xc35c
 movk x17,#0x28,lsl #16
 add x16,x16,x17
 br x16

.global faction_trade_sub_entry2913
faction_trade_sub_entry2913:
 fq2913_base x3,x16
 b faction_trade_sub2913
.global faction_trade_sub_original2913
faction_trade_sub_original2913:
 sub sp,sp,#0x40
 fq2913_base x16,x17
 mov x17,#0xc538
 movk x17,#0x28,lsl #16
 add x16,x16,x17
 br x16

.global faction_trade_commit_entry2913
faction_trade_commit_entry2913:
 fq2913_base x1,x16
 b faction_trade_commit2913
.global faction_trade_commit_original2913
faction_trade_commit_original2913:
 str x19,[sp,#-0x20]!
 fq2913_base x16,x17
 mov x17,#0xc74c
 movk x17,#0x28,lsl #16
 add x16,x16,x17
 br x16
