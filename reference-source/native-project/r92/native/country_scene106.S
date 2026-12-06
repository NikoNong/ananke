#include "native_layout72.h"
#include "registers92.inc"
.text
.global country_scene_entry106
country_scene_entry106:
 /* SceneConquestCountry has resolved its current ConquerCountrySettings row.
  * x19 is the scene and x20 the row. Preserve the full live register file. */
 registers_save92
 mov x0,x19
 mov x1,x20
 adr x2,recruit_entry10
 mov x9,#0x4000
 movk x9,#JL_CODE_HIGH72,lsl #16
 sub x2,x2,x9
 bl country_bind106
 registers_restore92
 add sp,sp,#0x2c0
 ldr x0,[x19,#0x60]
 b country_resume106
