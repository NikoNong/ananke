#include "native_layout72.h"
#ifndef JUNLUE_SPEED_PROTOCOL
#define JUNLUE_SPEED_PROTOCOL
typedef unsigned int jl_u32;
typedef struct {
    jl_u32 magic, version, requested_percent, requested_token;
    jl_u32 applied_percent, applied_token, frames, steps;
    jl_u32 input_us, output_us, active, clock_reads, clock_ready;
    float clock_real, clock_virtual;
    jl_u32 reserved;
    jl_u32 sync_seq, sync_changed, sync_skipped, sync_failed;
    unsigned long sync_manager;
    jl_u32 sync_count, sync_config_hash, sync_poll, sync_status;
    jl_u32 sample_ready;
    struct {jl_u32 id,before,after,signature;} samples[8];
    unsigned long gate_manager;
    jl_u32 gate_count,gate_ready;
} JunlueSpeed;
#define JUNLUE_SPEED_MAGIC 0x32534c4au
#define JUNLUE_SPEED_VERSION 5u
#define JUNLUE_SPEED_OFFSET JL_SPEED72
/* r95: exactly 1, 2, 3, 4, 5, 6, 8 and 10x. Anything else (including an old
 * saved 0.5x-1.5x choice) is treated as 1x. */
static int junlue_valid_rate(jl_u32 p) {
    return p==100||p==200||p==300||p==400||p==500||p==600||p==800||p==1000;
}
/* r95: the chosen rate survives restarts. One 12-byte record in the game's own
 * save directory, opened through the engine's relative fopen:
 * {JUNLUE_SPEED_FILE_MAGIC, percent, percent^JUNLUE_SPEED_FILE_CHECK}. */
#define JUNLUE_SPEED_FILE_MAGIC 0x44505343u
#define JUNLUE_SPEED_FILE_CHECK 0x5a17c3e5u
#define JUNLUE_SPEED_LOADED 0x4c535043u
#endif
