#include "native_layout72.h"
#include "registers92.inc"
.text
.macro story_base reg,tmp
 adr \reg,recruit_entry10
 mov \tmp,#0x4000
 movk \tmp,#JL_CODE_HIGH72,lsl #16
 sub \reg,\reg,\tmp
.endm
.global raven_story_outcome_entry137
raven_story_outcome_entry137:
 story_base x3,x9
 b raven_story_outcome137
.global raven_story_drain_entry137
raven_story_drain_entry137:
 story_base x1,x9
 b raven_story_drain137
.global raven_story_drain_stock137
raven_story_drain_stock137:
 str x21,[sp,#-0x30]!
 b raven_story_drain_continue137
.global raven_story_turn_entry137
raven_story_turn_entry137:
 registers_save92
 story_base x1,x9
 bl raven_story_turn137
 registers_restore92
 add sp,sp,#0x2c0
 str x23,[sp,#-0x40]!
 b raven_story_turn_continue137
