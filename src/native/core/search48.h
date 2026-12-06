#include "native_layout72.h"
#ifndef TTZL_SEARCH48_H
#define TTZL_SEARCH48_H
typedef unsigned int qs_u32;
typedef unsigned long qs_uptr;
#define QS_OFFSET JL_SEARCH72
#define QS_MAGIC 0x3834534au
#define QS_VERSION 1u
#define QS_MAX 8192u
typedef struct { qs_u32 id,definition,flags; } SearchRow48;
typedef struct {
 qs_u32 magic,version,epoch,active,heartbeat,snapshot_seq,total,shown;
 qs_u32 request_seq,request_epoch,request_count,request_mode,applied_seq,result;
 qs_u32 accepted_seq,accepted_count,accepted_mode,reserved;
 qs_uptr owner;
 SearchRow48 rows[QS_MAX];
 qs_u32 requested[QS_MAX],accepted[QS_MAX],scratch[QS_MAX];
} Search48;
#endif
