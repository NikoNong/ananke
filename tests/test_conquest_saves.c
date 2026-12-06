/* ANANKE 双轨独立王国会战读档自动化单元测试。 */
#include "ananke_conquest_saves.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static void run_tests(const char *tmp_dir) {
    char payload_a[] = "WORLD_STATE_ERA101_COUNTRY2001_TURN5";
    char payload_b[] = "WORLD_STATE_MANUAL_SLOT3_ERA106_TURN12";
    char read_buf[256];

    /* 1. 验证命名空间隔离：禁止 101-106 与 201-206 混入王国会战手动槽 */
    uint32_t parsed_slot = 0;
    assert(ananke_parse_manual_slot_name("mcs1.sav", &parsed_slot) == 1 && parsed_slot == 1);
    assert(ananke_parse_manual_slot_name("mcs6.sav", &parsed_slot) == 1 && parsed_slot == 6);
    assert(ananke_parse_manual_slot_name("mcs101.sav", &parsed_slot) == 0);
    assert(ananke_parse_manual_slot_name("mcs201.sav", &parsed_slot) == 0);
    assert(ananke_save_probe(tmp_dir, ANANKE_SAVE_TRACK_MANUAL_SLOT, 101, 101, NULL) == ANANKE_LOAD_ERR_NAMESPACE_FORBIDDEN);

    /* 2. 验证前传时代战局存档 conquest101.sav 写入与读取，保持存档内真实玩家国家不被当前点选国家覆盖 */
    assert(ananke_save_write_atomic(
        tmp_dir, ANANKE_SAVE_TRACK_ERA_AUTO,
        101u, 0u, 2001u, 5u, 2u, 1u, 1u, 1u, 0u, 1796600000ULL,
        "BC 1185 青铜落日：爱琴与安纳托利亚", "迈锡尼联军",
        payload_a, (uint32_t)sizeof(payload_a)
    ) == ANANKE_LOAD_OK);

    /* 3. 验证手动槽位 mcs3.sav 写入与读取，且与 conquest101.sav 完全独立 */
    assert(ananke_save_write_atomic(
        tmp_dir, ANANKE_SAVE_TRACK_MANUAL_SLOT,
        106u, 3u, 2038u, 12u, 3u, 1u, 1u, 1u, 0u, 1796600100ULL,
        "BC 218 地中海霸权：第二次布匿战争", "罗马共和国",
        payload_b, (uint32_t)sizeof(payload_b)
    ) == ANANKE_LOAD_OK);

    AnankeLiveSession session;
    memset(&session, 0, sizeof(session));
    memset(read_buf, 0, sizeof(read_buf));

    /* 模拟：当前页面选了别国 2099，点「继续存档」读 conquest101.sav，必须恢复存档内真实国家 2001 */
    assert(ananke_save_load(
        tmp_dir, ANANKE_SAVE_TRACK_ERA_AUTO, 101u, 0u,
        &session, read_buf, sizeof(read_buf)
    ) == ANANKE_LOAD_OK);
    assert(session.has_active_world == 1);
    assert(session.active_world.era_id == 101u);
    assert(session.active_world.player_country_id == 2001u);
    assert(session.active_world.turn_number == 5u);
    assert(session.active_world.supply_enabled == 1u && session.active_world.fog_enabled == 1u && session.active_world.human_ai_enabled == 1u);
    assert(strcmp(read_buf, payload_a) == 0);

    /* 4. 空槽保护：读取空的 mcs2.sav，绝不能覆写当前 live_session (2001) */
    assert(ananke_save_load(
        tmp_dir, ANANKE_SAVE_TRACK_MANUAL_SLOT, 0u, 2u,
        &session, read_buf, sizeof(read_buf)
    ) == ANANKE_LOAD_ERR_EMPTY);
    assert(session.active_world.player_country_id == 2001u);

    /* 5. 读取手动槽位 mcs3.sav 成功 */
    memset(read_buf, 0, sizeof(read_buf));
    assert(ananke_save_load(
        tmp_dir, ANANKE_SAVE_TRACK_MANUAL_SLOT, 0u, 3u,
        &session, read_buf, sizeof(read_buf)
    ) == ANANKE_LOAD_OK);
    assert(session.active_world.era_id == 106u);
    assert(session.active_world.player_country_id == 2038u);
    assert(strcmp(read_buf, payload_b) == 0);

    /* 6. 损坏文件保护：篡改 mcs4.sav 字节后读取应报 CORRUPT_CRC 且保留 live_session (2038) */
    assert(ananke_save_write_atomic(
        tmp_dir, ANANKE_SAVE_TRACK_MANUAL_SLOT,
        102u, 4u, 2015u, 3u, 1u, 1u, 0u, 1u, 0u, 1796600200ULL,
        "BC 550 列国争锋", "阿契美尼德波斯",
        payload_a, (uint32_t)sizeof(payload_a)
    ) == ANANKE_LOAD_OK);
    char corrupt_path[512];
    snprintf(corrupt_path, sizeof(corrupt_path), "%s/mcs4.sav", tmp_dir);
    FILE *fp = fopen(corrupt_path, "r+b");
    assert(fp != NULL);
    fseek(fp, -2, SEEK_END);
    fputc('X', fp);
    fclose(fp);
    assert(ananke_save_load(
        tmp_dir, ANANKE_SAVE_TRACK_MANUAL_SLOT, 0u, 4u,
        &session, read_buf, sizeof(read_buf)
    ) == ANANKE_LOAD_ERR_CORRUPT_CRC);
    assert(session.active_world.player_country_id == 2038u);

    /* 7. 已结算战局保护：is_finished=1 必须拒绝读取，但 probe 可见信息 */
    assert(ananke_save_write_atomic(
        tmp_dir, ANANKE_SAVE_TRACK_ERA_AUTO,
        110u, 0u, 2080u, 99u, 3u, 1u, 1u, 1u, 1u, 1796600300ULL,
        "AD 395 东西分治", "西罗马帝国",
        payload_a, (uint32_t)sizeof(payload_a)
    ) == ANANKE_LOAD_OK);
    AnankeSaveHeader fin_hdr;
    assert(ananke_save_probe(tmp_dir, ANANKE_SAVE_TRACK_ERA_AUTO, 110u, 0u, &fin_hdr) == ANANKE_LOAD_OK);
    assert(fin_hdr.is_finished == 1u);
    assert(ananke_save_load(
        tmp_dir, ANANKE_SAVE_TRACK_ERA_AUTO, 110u, 0u,
        &session, read_buf, sizeof(read_buf)
    ) == ANANKE_LOAD_ERR_FINISHED);
    assert(session.active_world.player_country_id == 2038u);

    /* 8. 时代不匹配保护：把 conquest101.sav 复制为 conquest102.sav 后用 expected_era_id=102 读取必须报 ERA_MISMATCH */
    {
        char src_p[512], dst_p[512];
        snprintf(src_p, sizeof(src_p), "%s/conquest101.sav", tmp_dir);
        snprintf(dst_p, sizeof(dst_p), "%s/conquest102.sav", tmp_dir);
        FILE *fsrc = fopen(src_p, "rb");
        FILE *fdst = fopen(dst_p, "wb");
        assert(fsrc && fdst);
        int ch;
        while ((ch = fgetc(fsrc)) != EOF) fputc(ch, fdst);
        fclose(fsrc);
        fclose(fdst);
        assert(ananke_save_load(
            tmp_dir, ANANKE_SAVE_TRACK_ERA_AUTO, 102u, 0u,
            &session, read_buf, sizeof(read_buf)
        ) == ANANKE_LOAD_ERR_ERA_MISMATCH);
        assert(session.active_world.player_country_id == 2038u);
        remove(dst_p);
    }

    /* 9. 单槽删除隔离性：删除 mcs4.sav，不得波及 mcs3.sav 与 conquest101.sav */
    assert(ananke_save_delete(tmp_dir, ANANKE_SAVE_TRACK_MANUAL_SLOT, 0u, 4u) == ANANKE_LOAD_OK);
    assert(ananke_save_probe(tmp_dir, ANANKE_SAVE_TRACK_MANUAL_SLOT, 0u, 4u, NULL) == ANANKE_LOAD_ERR_EMPTY);
    assert(ananke_save_probe(tmp_dir, ANANKE_SAVE_TRACK_MANUAL_SLOT, 0u, 3u, NULL) == ANANKE_LOAD_OK);
    assert(ananke_save_probe(tmp_dir, ANANKE_SAVE_TRACK_ERA_AUTO, 101u, 0u, NULL) == ANANKE_LOAD_OK);

    printf("ALL 9 DUAL-TRACK CONQUEST SAVE TESTS PASSED\n");
}

int main(void) {
    char tmp_dir[] = "build/tests/save_sandbox";
    mkdir("build", 0755);
    mkdir("build/tests", 0755);
    mkdir(tmp_dir, 0755);
    run_tests(tmp_dir);
    return 0;
}
