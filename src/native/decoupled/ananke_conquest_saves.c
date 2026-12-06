/* ANANKE 双轨独立王国会战读档实现：严格分离时代战局档与 6 个手动槽位，带原子写入、CRC32 与防破坏保护。 */
#include "ananke_conquest_saves.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void safe_copy_str(char *dst, size_t dst_cap, const char *src) {
    if (!dst || dst_cap == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t i = 0;
    while (i + 1 < dst_cap && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

int ananke_is_valid_conquest_era(uint32_t era_id) {
    return (era_id >= 1u && era_id <= 31u) || (era_id >= 101u && era_id <= 110u);
}

int ananke_parse_manual_slot_name(const char *filename, uint32_t *out_slot_id) {
    if (!filename) return 0;
    const char *base = strrchr(filename, '/');
    base = base ? base + 1 : filename;
    if (strncmp(base, "mcs", 3) != 0) return 0;
    const char *p = base + 3;
    if (p[0] < '1' || p[0] > '6') return 0;
    if (strcmp(p + 1, ".sav") != 0) return 0;
    if (out_slot_id) *out_slot_id = (uint32_t)(p[0] - '0');
    return 1;
}

int ananke_format_era_save_name(uint32_t era_id, char *out_buf, size_t buf_size) {
    if (!ananke_is_valid_conquest_era(era_id) || !out_buf || buf_size < 20) return 0;
    int n = snprintf(out_buf, buf_size, "conquest%u.sav", era_id);
    return n > 0 && (size_t)n < buf_size;
}

int ananke_format_manual_slot_name(uint32_t slot_id, char *out_buf, size_t buf_size) {
    if (slot_id < ANANKE_MANUAL_SLOT_MIN || slot_id > ANANKE_MANUAL_SLOT_MAX || !out_buf || buf_size < 12) {
        return 0;
    }
    int n = snprintf(out_buf, buf_size, "mcs%u.sav", slot_id);
    return n > 0 && (size_t)n < buf_size;
}

uint32_t ananke_crc32(const void *data, size_t len) {
    const uint8_t *bytes = (const uint8_t *)data;
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        crc ^= bytes[i];
        for (int b = 0; b < 8; b++) {
            uint32_t mask = (uint32_t)-(int)(crc & 1u);
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

static AnankeSaveStatus resolve_path(
    const char *save_dir,
    AnankeSaveTrack track,
    uint32_t era_id,
    uint32_t slot_id,
    char *out_path,
    size_t out_cap
) {
    if (!save_dir || !save_dir[0] || !out_path || out_cap < 32) {
        return ANANKE_LOAD_ERR_INVALID_ARG;
    }
    char filename[64];
    if (track == ANANKE_SAVE_TRACK_ERA_AUTO) {
        if (!ananke_format_era_save_name(era_id, filename, sizeof(filename))) {
            return ANANKE_LOAD_ERR_INVALID_ARG;
        }
    } else if (track == ANANKE_SAVE_TRACK_MANUAL_SLOT) {
        if (slot_id >= 101u) {
            /* 显式拒绝战役 101-106 与编年史 201-206 命名空间混入 */
            return ANANKE_LOAD_ERR_NAMESPACE_FORBIDDEN;
        }
        if (!ananke_format_manual_slot_name(slot_id, filename, sizeof(filename))) {
            return ANANKE_LOAD_ERR_NAMESPACE_FORBIDDEN;
        }
    } else {
        return ANANKE_LOAD_ERR_INVALID_ARG;
    }

    size_t dlen = strlen(save_dir);
    int need_slash = (save_dir[dlen - 1] != '/');
    int n = snprintf(out_path, out_cap, "%s%s%s", save_dir, need_slash ? "/" : "", filename);
    if (n <= 0 || (size_t)n >= out_cap) return ANANKE_LOAD_ERR_INVALID_ARG;
    return ANANKE_LOAD_OK;
}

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
) {
    if (!ananke_is_valid_conquest_era(era_id)) return ANANKE_LOAD_ERR_INVALID_ARG;
    if (payload_bytes > 0 && !payload) return ANANKE_LOAD_ERR_INVALID_ARG;

    char target_path[512];
    AnankeSaveStatus st = resolve_path(save_dir, track, era_id, slot_id, target_path, sizeof(target_path));
    if (st != ANANKE_LOAD_OK) return st;

    char tmp_path[540];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", target_path);

    AnankeSaveHeader hdr;
    memset(&hdr, 0, sizeof(hdr));
    hdr.magic = ANANKE_SAVE_MAGIC;
    hdr.version = ANANKE_SAVE_SCHEMA_VERSION;
    hdr.track = (uint32_t)track;
    hdr.era_id = era_id;
    hdr.slot_id = (track == ANANKE_SAVE_TRACK_MANUAL_SLOT) ? slot_id : 0u;
    hdr.player_country_id = player_country_id;
    hdr.turn_number = turn_number;
    hdr.difficulty_tier = difficulty_tier;
    hdr.supply_enabled = supply_enabled ? 1u : 0u;
    hdr.fog_enabled = fog_enabled ? 1u : 0u;
    hdr.human_ai_enabled = human_ai_enabled ? 1u : 0u;
    hdr.is_finished = is_finished ? 1u : 0u;
    hdr.timestamp_utc = timestamp_utc;
    hdr.payload_bytes = payload_bytes;
    hdr.payload_crc32 = payload_bytes ? ananke_crc32(payload, payload_bytes) : 0u;
    safe_copy_str(hdr.scenario_name, sizeof(hdr.scenario_name), scenario_name);
    safe_copy_str(hdr.country_name, sizeof(hdr.country_name), country_name);

    FILE *fp = fopen(tmp_path, "wb");
    if (!fp) return ANANKE_LOAD_ERR_IO;

    size_t w1 = fwrite(&hdr, 1, sizeof(hdr), fp);
    size_t w2 = payload_bytes ? fwrite(payload, 1, payload_bytes, fp) : 0;
    int ferr = ferror(fp);
    int fflush_rc = fflush(fp);
    int close_rc = fclose(fp);

    if (w1 != sizeof(hdr) || w2 != payload_bytes || ferr || fflush_rc != 0 || close_rc != 0) {
        remove(tmp_path);
        return ANANKE_LOAD_ERR_IO;
    }
    if (rename(tmp_path, target_path) != 0) {
        remove(tmp_path);
        return ANANKE_LOAD_ERR_IO;
    }
    return ANANKE_LOAD_OK;
}

static AnankeSaveStatus read_and_validate(
    const char *target_path,
    AnankeSaveTrack expected_track,
    uint32_t expected_era_id,
    uint32_t expected_slot_id,
    AnankeSaveHeader *out_header,
    void *out_payload,
    uint32_t max_payload_bytes,
    int check_finished
) {
    FILE *fp = fopen(target_path, "rb");
    if (!fp) {
        return (errno == ENOENT) ? ANANKE_LOAD_ERR_EMPTY : ANANKE_LOAD_ERR_IO;
    }

    AnankeSaveHeader hdr;
    size_t r1 = fread(&hdr, 1, sizeof(hdr), fp);
    if (r1 != sizeof(hdr)) {
        fclose(fp);
        return ANANKE_LOAD_ERR_CORRUPT_HEADER;
    }
    if (hdr.magic != ANANKE_SAVE_MAGIC || hdr.version != ANANKE_SAVE_SCHEMA_VERSION) {
        fclose(fp);
        return ANANKE_LOAD_ERR_CORRUPT_HEADER;
    }
    if (hdr.track != (uint32_t)expected_track) {
        fclose(fp);
        return ANANKE_LOAD_ERR_TRACK_MISMATCH;
    }
    if (!ananke_is_valid_conquest_era(hdr.era_id)) {
        fclose(fp);
        return ANANKE_LOAD_ERR_CORRUPT_HEADER;
    }
    if (expected_track == ANANKE_SAVE_TRACK_ERA_AUTO && expected_era_id != 0 && hdr.era_id != expected_era_id) {
        fclose(fp);
        return ANANKE_LOAD_ERR_ERA_MISMATCH;
    }
    if (expected_track == ANANKE_SAVE_TRACK_MANUAL_SLOT && hdr.slot_id != expected_slot_id) {
        fclose(fp);
        return ANANKE_LOAD_ERR_TRACK_MISMATCH;
    }
    if (hdr.payload_bytes > 16u * 1024u * 1024u) {
        fclose(fp);
        return ANANKE_LOAD_ERR_CORRUPT_HEADER;
    }

    uint8_t *buf = NULL;
    if (hdr.payload_bytes > 0) {
        buf = (uint8_t *)malloc(hdr.payload_bytes);
        if (!buf) {
            fclose(fp);
            return ANANKE_LOAD_ERR_IO;
        }
        size_t r2 = fread(buf, 1, hdr.payload_bytes, fp);
        if (r2 != hdr.payload_bytes) {
            free(buf);
            fclose(fp);
            return ANANKE_LOAD_ERR_CORRUPT_CRC;
        }
        uint32_t actual_crc = ananke_crc32(buf, hdr.payload_bytes);
        if (actual_crc != hdr.payload_crc32) {
            free(buf);
            fclose(fp);
            return ANANKE_LOAD_ERR_CORRUPT_CRC;
        }
    }
    /* 确认无多余截尾垃圾字节（严格尺寸验证） */
    int extra = fgetc(fp);
    fclose(fp);
    if (extra != EOF) {
        free(buf);
        return ANANKE_LOAD_ERR_CORRUPT_CRC;
    }

    if (out_header) {
        *out_header = hdr;
    }
    if (check_finished && hdr.is_finished) {
        free(buf);
        return ANANKE_LOAD_ERR_FINISHED;
    }
    if (out_payload && hdr.payload_bytes > 0) {
        if (hdr.payload_bytes > max_payload_bytes) {
            free(buf);
            return ANANKE_LOAD_ERR_INVALID_ARG;
        }
        memcpy(out_payload, buf, hdr.payload_bytes);
    }
    free(buf);
    return ANANKE_LOAD_OK;
}

AnankeSaveStatus ananke_save_probe(
    const char *save_dir,
    AnankeSaveTrack track,
    uint32_t era_id,
    uint32_t slot_id,
    AnankeSaveHeader *out_header
) {
    char target_path[512];
    AnankeSaveStatus st = resolve_path(save_dir, track, era_id, slot_id, target_path, sizeof(target_path));
    if (st != ANANKE_LOAD_OK) return st;
    return read_and_validate(target_path, track, era_id, slot_id, out_header, NULL, 0, 0);
}

AnankeSaveStatus ananke_save_load(
    const char *save_dir,
    AnankeSaveTrack track,
    uint32_t expected_era_id,
    uint32_t slot_id,
    AnankeLiveSession *live_session,
    void *out_payload,
    uint32_t max_payload_bytes
) {
    if (!live_session) return ANANKE_LOAD_ERR_INVALID_ARG;
    char target_path[512];
    uint32_t era_arg = (track == ANANKE_SAVE_TRACK_ERA_AUTO) ? expected_era_id : 1u;
    AnankeSaveStatus st = resolve_path(save_dir, track, era_arg, slot_id, target_path, sizeof(target_path));
    if (st != ANANKE_LOAD_OK) return st;

    /* 关键保护：在临时结构体上先完成完整校验，失败绝不触碰 live_session */
    AnankeSaveHeader candidate;
    st = read_and_validate(
        target_path,
        track,
        (track == ANANKE_SAVE_TRACK_ERA_AUTO) ? expected_era_id : 0u,
        slot_id,
        &candidate,
        out_payload,
        max_payload_bytes,
        1
    );
    if (st != ANANKE_LOAD_OK) return st;

    live_session->has_active_world = 1u;
    live_session->active_world = candidate;
    return ANANKE_LOAD_OK;
}

AnankeSaveStatus ananke_save_delete(
    const char *save_dir,
    AnankeSaveTrack track,
    uint32_t era_id,
    uint32_t slot_id
) {
    char target_path[512];
    AnankeSaveStatus st = resolve_path(save_dir, track, era_id, slot_id, target_path, sizeof(target_path));
    if (st != ANANKE_LOAD_OK) return st;
    if (remove(target_path) != 0) {
        return (errno == ENOENT) ? ANANKE_LOAD_ERR_EMPTY : ANANKE_LOAD_ERR_IO;
    }
    return ANANKE_LOAD_OK;
}

const char *ananke_save_status_message_zh(AnankeSaveStatus status) {
    switch (status) {
        case ANANKE_LOAD_OK: return "读取存档成功。";
        case ANANKE_LOAD_ERR_EMPTY: return "该槽位或时代暂无存档。";
        case ANANKE_LOAD_ERR_CORRUPT_HEADER:
        case ANANKE_LOAD_ERR_CORRUPT_CRC: return "存档校验失败或已损坏，已保留当前战局不被覆盖。";
        case ANANKE_LOAD_ERR_TRACK_MISMATCH: return "存档类别不匹配（禁止时代档与手动槽位串用）。";
        case ANANKE_LOAD_ERR_ERA_MISMATCH: return "存档时代标识与目标时代不一致，已取消加载。";
        case ANANKE_LOAD_ERR_FINISHED: return "该战局已结算结束，无法继续读取。";
        case ANANKE_LOAD_ERR_NAMESPACE_FORBIDDEN: return "非法槽位编号（禁止混入战役101-106或编年史201-206）。";
        default: return "存档操作参数无效或 I/O 失败。";
    }
}
