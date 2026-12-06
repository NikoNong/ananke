/* Q (perf): per-frame bookkeeping shared by speed_tick (native10.c) and
 * gui_layout165 (forms165.c). It lives in the otherwise unused gap
 * JL_SPEED72+0x400..+0x800: Ext35 is exactly 0x300 bytes at +0x100 and
 * Bond35 starts at +0x800. Process memory only: never saved, never read by
 * Java, no gameplay value. */
#ifndef PERF_Q_H
#define PERF_Q_H
#include "native_layout72.h"
#define PERF_Q_OFFSET (JL_SPEED72+0x400ul)
#define PERF_Q_MAGIC 0x51667250u /* "PrfQ" */
typedef struct {
 unsigned magic;
 unsigned skip_layout; /* 1 while a non-final speed sub-step runs: its trailing GUI layout is skipped once */
 unsigned layouts, skipped; /* diagnostics only */
 unsigned substep, substeps; /* 1..substeps while the original update runs; zero outside speed_tick */
 unsigned ui_refreshes, ui_coalesced; /* read-only presentation work, not simulation */
} PerfQ;
_Static_assert(sizeof(PerfQ)<=0x40,"PerfQ must end before TraceQ at +0x40");
static inline PerfQ *perf_q(unsigned long base){
 PerfQ *q=(PerfQ*)(base+PERF_Q_OFFSET);
 if(q->magic!=PERF_Q_MAGIC){q->magic=PERF_Q_MAGIC;q->skip_layout=0;q->layouts=0;q->skipped=0;q->substep=0;q->substeps=0;q->ui_refreshes=0;q->ui_coalesced=0;}
 return q;
}
/* This flag is independent of skip_layout, which the GUI consumes/reset.
 * Callers outside the speed loop always refresh, as do all 1x frames. */
static inline int perf_ui_refresh2922(unsigned long base){
 PerfQ*q=perf_q(base);
 if(q->substep&&q->substep<q->substeps){q->ui_coalesced++;return 0;}
 q->ui_refreshes++;return 1;
}
/* Q-e: layout171 speed-click summary state (counts only, no pointers).
 * Lives right after PerfQ in the same reserved gap. */
#define TRACE_Q_OFFSET (PERF_Q_OFFSET+0x40ul)
#define TRACE_Q_MAGIC 0x51373154u /* "T17Q" */
typedef struct {
 unsigned magic;
 unsigned summary;   /* 1: this arm writes the bounded summary, not per-widget records */
 unsigned count[3];  /* widget events this pass: phase 3, 4, 5 */
 unsigned suppressed;/* widget events this pass that were counted but not written */
} TraceQ;
_Static_assert(0x40+sizeof(TraceQ)<=0x400,"TraceQ must stay inside JL_SPEED72+0x400..+0x800");
static inline TraceQ *trace_q(unsigned long base){
 TraceQ *t=(TraceQ*)(base+TRACE_Q_OFFSET);
 if(t->magic!=TRACE_Q_MAGIC){t->magic=TRACE_Q_MAGIC;t->summary=0;t->count[0]=t->count[1]=t->count[2]=0;t->suppressed=0;}
 return t;
}
#endif
