.text
.p2align 2
.global stage_thumbnail_entry2918
.type stage_thumbnail_entry2918,%function
stage_thumbnail_entry2918:
 stp x29,x30,[sp,#-32]!
 stp x0,x1,[sp,#16]
 bl ui_base50
 mov x3,x0
 ldp x0,x1,[sp,#16]
 mov x2,x25
 bl stage_thumbnail2918
 ldp x29,x30,[sp],#32
 ret
.size stage_thumbnail_entry2918,.-stage_thumbnail_entry2918
