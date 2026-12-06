.section .text2913,"ax",%progbits
.p2align 2
.global profile_config_load_entry2918
.type profile_config_load_entry2918,%function
profile_config_load_entry2918:
 stp x29,x30,[sp,#-32]!
 stp x0,x1,[sp,#16]
 bl ui_base50
 mov x2,x0
 ldp x0,x1,[sp,#16]
 bl profile_config_load2918
 ldp x29,x30,[sp],#32
 ret
.size profile_config_load_entry2918,.-profile_config_load_entry2918
