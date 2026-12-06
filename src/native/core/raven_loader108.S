.text
.macro table symbol,index
.global raven_parse_\symbol
raven_parse_\symbol:
    mov w3,#\index
    b raven_json108
.endm
table achievement108,0
table buff108,1
table campaign108,2
table majors108,3
table equipment108,5
table general108,6
table skill108,8
table stage108,9
table portrait108,12
table military114,13
table nobility114,14
.global raven_parse_named108
raven_parse_named108:
    mov x3,x20
    b raven_named108
.global raven_parse_cover108
raven_parse_cover108:
    ldr x3,[sp,#0x40]
    b raven_cover108
.global raven_maps108
raven_maps108:
    mov w2,#10
    b raven_xml_read108
.global raven_dialogues108
raven_dialogues108:
    mov w2,#11
    b raven_xml_read108
.global raven_load_language109
raven_load_language109:
    b raven_language109
.global raven_begin_atlases109
raven_begin_atlases109:
    cbnz x27, 1f
    stp x0,x30,[sp,#-16]!
    mov x0,x19
    bl raven_register_atlases109
    ldp x0,x30,[sp],#16
1:  b raven_file_manager109
