.text
.global campaign_view_entry144
campaign_view_entry144:
 stp x19,x20,[sp,#-32]!
 stp x29,x30,[sp,#16]
 mov x19,x0
 bl campaign_view_stock144
 mov x20,x0
 mov x0,x19
 bl campaign_view144
 mov x0,x20
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#32
 ret

/* 2ad580 rebuilds the real stage cells. Its all-locked path intentionally
 * skips stage selection; only after it returns do we supply read-only art,
 * lore and rewards. No fake selection is ever visible to stock callbacks. */
.global stage_catalog_entry173
stage_catalog_entry173:
 stp x19,x20,[sp,#-32]!
 stp x29,x30,[sp,#16]
 mov x19,x0
 bl stage_catalog_stock173
 mov x20,x0
 mov x0,x19
 bl stage_catalog_preview173
 mov x0,x20
 ldp x29,x30,[sp,#16]
 ldp x19,x20,[sp],#32
 ret
.global stage_catalog_stock173
stage_catalog_stock173:
 sub sp,sp,#0xd0
 b stage_catalog_continue173
