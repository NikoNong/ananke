/* ANANKE 双轨独立王国会战读档管理（conquest<ID>.sav 时代战局档 + mcs1..6.sav 手动槽位）。 */
#ifndef ANANKE_CONQUEST_SAVES_H
#define ANANKE_CONQUEST_SAVES_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ANANKE_SAVE_MAGIC 0x4B4E4E41u /* "ANNK" */
#define ANANKE_SAVE_SCHEMA_VERSION 1u
#define ANANKE_MANUAL_SLOT_MIN 1u
#define ANANKE_MANUAL_SLOT_MAX 6u

typedef enum {
    ANANKE_SAVE_TRACK_ERA_AUTO = 1,    /* conquest<eraId>.sav */
    ANANKE_SAVE_TRACK_MANUAL_SLOT = 2, /* mcs1.sav .. mcs6.sav (仅限王国会战) */
} AnankeSaveTrack;

typedef enum {
    ANANKE_LOAD_OK = 0,
    ANANKE_LOAD_ERR_INVALID_ARG = -1,
    ANANKE_LOAD_ERR_EMPTY = -2,
    ANANKE_LOAD_ERR_IO = -3,
    ANANKE_LOAD_ERR_CORRUPT_HEADER = -4,
    ANANKE_LOAD_ERR_CORRUPT_CRC = -5,
    ANANKE_LOAD_ERR_TRACK_MISMATCH = -6,
    ANANKE_LOAD_ERR_ERA_MISMATCH = -7,
    ANANKE_LOAD_ERR_FINISHED = -8,
    ANANKE_LOAD_ERR_NAMESPACE_FORBIDDEN = -9,
} AnankeSaveStatus;

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t track;            /* AnankeSaveTrack */
    uint32_t era_id;           /* 1..31 原版时代 或 101..110 前传时代 */
    uint32_t slot_id;          /* track==ERA_AUTO 时为 0；track==MANUAL_SLOT 时为 1..6 */
    uint32_t player_country_id;/* 存档内真实的玩家国家 ID（严禁由当前选择覆盖） */
    uint32_t turn_number;
    uint32_t difficulty_tier;  /* F0xx 难度梯度 */
    uint8_t supply_enabled;
    uint8_t fog_enabled;
    uint8_t human_ai_enabled;
    uint8_t is_finished;       /* 已结算标志，为 1 时拒绝续读 */
    uint64_t timestamp_utc;
    uint32_t payload_bytes;
    uint32_t payload_crc32;
    char scenario_name[64];
    char country_name[64];
} AnankeSaveHeader;

typedef struct {
    uint8_t has_active_world;
    AnankeSaveHeader active_world;
} AnankeLiveSession;

/* 判断时代 ID 是否合法（原版 1..31 或 前传 101..110）。 */
int ananke_is_valid_conquest_era(uint32_t era_id);

/* 判断手动槽位名是否属于王国会战专属 1..6（拒绝 101..106 战役槽与 201..206 编年史槽）。 */
int ananke_parse_manual_slot_name(const char *filename, uint32_t *out_slot_id);

/* 生成规范化存档相对路径。 */
int ananke_format_era_save_name(uint32_t era_id, char *out_buf, size_t buf_size);
int ananke_format_manual_slot_name(uint32_t slot_id, char *out_buf, size_t buf_size);

/* CRC32 校验工具。 */
uint32_t ananke_crc32(const void *data, size_t len);

/* 原子写入存档（先写临时文件再替换，不损坏既有存档）。 */
AnankeSaveStatus ananke_save_write_atomic(
    const char *save_dir,
    AnankeSaveTrack track,
    uint32_t era_id,
    uint32_t slot_id,
    uint32_t player_country_id,
    uint32_t turn_number,
    uint32_t difficulty_tier,
    uint8_t supply_enabled,
    uint8_t fog_enabled,
    uint8_t human_ai_enabled,
    uint8_t is_finished,
    uint64_t timestamp_utc,
    const char *scenario_name,
    const char *country_name,
    const void *payload,
    uint32_t payload_bytes
);

/* 只读探测存档元信息（用于列表展示与删除前确认，不修改 live_session）。 */
AnankeSaveStatus ananke_save_probe(
    const char *save_dir,
    AnankeSaveTrack track,
    uint32_t era_id,
    uint32_t slot_id,
    AnankeSaveHeader *out_header
);

/* 强校验并加载到 live_session；失败时原样保留既有 live_session。 */
AnankeSaveStatus ananke_save_load(
    const char *save_dir,
    AnankeSaveTrack track,
    uint32_t expected_era_id,
    uint32_t slot_id,
    AnankeLiveSession *live_session,
    void *out_payload,
    uint32_t max_payload_bytes
);

/* 删除指定的单个存档（时代档或单个手动槽位），绝不波及其他存档。 */
AnankeSaveStatus ananke_save_delete(
    const char *save_dir,
    AnankeSaveTrack track,
    uint32_t era_id,
    uint32_t slot_id
);

/* 返回面向界面的简体中文状态文本（Raven 本地化降级兜底）。 */
const char *ananke_save_status_message_zh(AnankeSaveStatus status);

#ifdef __cplusplus
}
#endif

#endif /* ANANKE_CONQUEST_SAVES_H */
