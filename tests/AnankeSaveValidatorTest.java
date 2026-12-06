package cn.lucian.ananke.game;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.Arrays;
import java.util.Base64;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

public final class AnankeSaveValidatorTest {
    private static byte[] buildValidHq(long magic, long version, String deviceId, byte[] extraProto) throws IOException {
        byte[] devBytes = deviceId.getBytes(StandardCharsets.UTF_8);
        ByteArrayOutputStream proto = new ByteArrayOutputStream();
        proto.write(8); // field 1 varint = 1
        proto.write(1);
        proto.write(26); // field 3 string = deviceId
        AnankeSaveValidator.writeVarint(proto, devBytes.length);
        proto.write(devBytes);
        if (extraProto != null) proto.write(extraProto);
        byte[] payload = proto.toByteArray();

        byte[] out = new byte[28 + payload.length];
        AnankeSaveValidator.putU32(out, 0, magic);
        AnankeSaveValidator.putU32(out, 4, version);
        AnankeSaveValidator.putU32(out, 8, payload.length);
        String domain = magic == AnankeSaveValidator.CROWNLESS_MAGIC ? "crownless1" : "ew6android";
        System.arraycopy(AnankeSaveValidator.md5(payload, 0, payload.length, domain), 0, out, 12, 16);
        System.arraycopy(payload, 0, out, 28, payload.length);
        AnankeSaveValidator.checkHq(out);
        return out;
    }

    private static byte[] buildValidUuidFile(String uuid) {
        byte[] u = uuid.getBytes(StandardCharsets.UTF_8);
        byte[] out = new byte[28 + u.length];
        AnankeSaveValidator.putU32(out, 0, 1L);
        AnankeSaveValidator.putU32(out, 4, u.length);
        AnankeSaveValidator.putU32(out, 8, 0L);
        System.arraycopy(AnankeSaveValidator.md5(u, 0, u.length, "androiduuid"), 0, out, 12, 16);
        System.arraycopy(u, 0, out, 28, u.length);
        return out;
    }

    private static void assertTrue(boolean cond, String msg) {
        if (!cond) throw new AssertionError(msg);
    }

    public static void main(String[] args) throws Exception {
        File tmpRoot = Files.createTempDirectory("ananke-save-test-").toFile();
        try {
            // 1. Seed initial save directory with local device UUID + existing HQ + conquest101.sav + mcs1.sav
            byte[] origHq = buildValidHq(AnankeSaveValidator.STOCK_MAGIC, 1L, "DEVICE-LOCAL-AAA", new byte[]{32, 42});
            byte[] origConq = "CONQ101_ORIG".getBytes(StandardCharsets.UTF_8);
            byte[] origMcs1 = "MCS1_ORIG".getBytes(StandardCharsets.UTF_8);
            byte[] origSidecar = "OLD_SKIN_STATS".getBytes(StandardCharsets.UTF_8);
            AnankeSaveValidator.writeFileSync(new File(tmpRoot, "uuid.sav"), buildValidUuidFile("DEVICE-LOCAL-AAA"));
            AnankeSaveValidator.writeFileSync(new File(tmpRoot, "headquarter.sav"), origHq);
            AnankeSaveValidator.writeFileSync(new File(tmpRoot, "conquest101.sav"), origConq);
            AnankeSaveValidator.writeFileSync(new File(tmpRoot, "mcs1.sav"), origMcs1);
            AnankeSaveValidator.writeFileSync(new File(tmpRoot, "skin_stats.sav"), origSidecar);

            String summary1 = AnankeSaveValidator.readSummary(tmpRoot);
            assertTrue(summary1.contains("YSAE") && summary1.contains("会战 1") && summary1.contains("手动槽 1/6"),
                    "Bad initial summary: " + summary1);

            // 2. Test exportZip -> clean archive with metadata, excludes uuid.sav
            ByteArrayOutputStream exportedZip = new ByteArrayOutputStream();
            int count = AnankeSaveValidator.exportZip(tmpRoot, exportedZip);
            assertTrue(count >= 4, "Expected >= 4 exported entries, got " + count);

            // 3. Test corrupt ZIP rejection (pre-existing save untouched)
            boolean caughtCorrupt = false;
            try {
                AnankeSaveValidator.importAtomic(tmpRoot, new ByteArrayInputStream("NOT_A_ZIP".getBytes(StandardCharsets.UTF_8)), "bad.zip");
            } catch (IOException expected) {
                caughtCorrupt = true;
            }
            assertTrue(caughtCorrupt, "Must reject invalid archive");
            assertTrue(Arrays.equals(AnankeSaveValidator.readFileBytes(new File(tmpRoot, "headquarter.sav"), 1024 * 1024), origHq),
                    "Original HQ corrupted after bad import");

            // 4. Test mid-swap fault rollback
            byte[] incomingHq = buildValidHq(AnankeSaveValidator.CROWNLESS_MAGIC, 117L, "FOREIGN-DEV-999", new byte[]{32, 99});
            ByteArrayOutputStream validZipBaos = new ByteArrayOutputStream();
            try (ZipOutputStream zos = new ZipOutputStream(validZipBaos)) {
                zos.putNextEntry(new ZipEntry("headquarter.sav"));
                zos.write(incomingHq);
                zos.closeEntry();
                zos.putNextEntry(new ZipEntry("mcs2.sav"));
                zos.write("MCS2_NEW".getBytes(StandardCharsets.UTF_8));
                zos.closeEntry();
            }
            byte[] validZipBytes = validZipBaos.toByteArray();

            AnankeSaveValidator.faultAfterMoveCountForTest = 2;
            boolean caughtFault = false;
            try {
                AnankeSaveValidator.importAtomic(tmpRoot, new ByteArrayInputStream(validZipBytes), "incoming.zip");
            } catch (IOException expected) {
                caughtFault = true;
            } finally {
                AnankeSaveValidator.faultAfterMoveCountForTest = 0;
            }
            assertTrue(caughtFault, "Must catch injected mid-swap fault");
            assertTrue(Arrays.equals(AnankeSaveValidator.readFileBytes(new File(tmpRoot, "headquarter.sav"), 1024 * 1024), origHq),
                    "Rollback failed to restore headquarter.sav!");
            assertTrue(Arrays.equals(AnankeSaveValidator.readFileBytes(new File(tmpRoot, "conquest101.sav"), 1024 * 1024), origConq),
                    "Rollback failed to restore conquest101.sav!");
            assertTrue(!new File(tmpRoot, "mcs2.sav").exists(), "Rollback failed to clean up newly added mcs2.sav!");
            assertTrue(Arrays.equals(AnankeSaveValidator.readFileBytes(new File(tmpRoot, "skin_stats.sav"), 1024 * 1024), origSidecar),
                    "Rollback failed to restore removed sidecar!");

            // 5. Test successful ZIP import + device ID retargeting + stale sidecar pruning + pre-import rollback snapshot
            String okMsg = AnankeSaveValidator.importAtomic(tmpRoot, new ByteArrayInputStream(validZipBytes), "incoming.zip");
            assertTrue(okMsg.contains("已安全导入") && okMsg.contains("CWS1"), "Unexpected import success msg: " + okMsg);
            assertTrue(AnankeSaveValidator.hasPreImportSnapshot(tmpRoot), "Expected pre-import snapshot to be saved");
            byte[] liveHqAfterZip = AnankeSaveValidator.readFileBytes(new File(tmpRoot, "headquarter.sav"), 1024 * 1024);
            AnankeSaveValidator.checkHq(liveHqAfterZip);
            int[] f3 = AnankeSaveValidator.locateField3Span(liveHqAfterZip);
            String liveDevId = new String(liveHqAfterZip, f3[2], f3[3] - f3[2], StandardCharsets.UTF_8);
            assertTrue("DEVICE-LOCAL-AAA".equals(liveDevId), "Expected retargeted device ID DEVICE-LOCAL-AAA, got " + liveDevId);
            assertTrue(!new File(tmpRoot, "skin_stats.sav").exists(), "Stale sidecar should be removed on clean import");
            assertTrue(new File(tmpRoot, "mcs2.sav").isFile(), "Imported mcs2.sav missing");

            // 5b. Test restorePreImportSnapshot restores origHq + conquest101 + sidecar AND removes newly added mcs2.sav
            String rollbackMsg = AnankeSaveValidator.restorePreImportSnapshot(tmpRoot);
            assertTrue(rollbackMsg.contains("已恢复至最近一次导入前的存档备份"), "Unexpected rollback msg: " + rollbackMsg);
            assertTrue(!AnankeSaveValidator.hasPreImportSnapshot(tmpRoot), "Snapshot should be consumed after restore");
            assertTrue(Arrays.equals(AnankeSaveValidator.readFileBytes(new File(tmpRoot, "headquarter.sav"), 1024 * 1024), origHq),
                    "Rollback failed to restore origHq");
            assertTrue(Arrays.equals(AnankeSaveValidator.readFileBytes(new File(tmpRoot, "skin_stats.sav"), 1024 * 1024), origSidecar),
                    "Rollback failed to restore origSidecar");
            assertTrue(!new File(tmpRoot, "mcs2.sav").exists(), "Rollback failed to remove mcs2.sav from undone import");

            // 5c. Test filename-agnostic raw binary headquarter.sav import (stock YSAE magic under random .bin filename)
            byte[] rawStockHq = buildValidHq(AnankeSaveValidator.STOCK_MAGIC, 117L, "FOREIGN-RAW", new byte[]{32, 77});
            String rawMsg = AnankeSaveValidator.importAtomic(tmpRoot, new ByteArrayInputStream(rawStockHq), "totally_unrelated_name.bin");
            assertTrue(rawMsg.contains("YSAE"), "Expected YSAE format label in raw binary import msg: " + rawMsg);
            assertTrue(AnankeSaveValidator.hasPreImportSnapshot(tmpRoot), "Expected snapshot before raw import");

            // 6. Test .json import + ananke_save_meta.json summary
            byte[] jsonHq = buildValidHq(AnankeSaveValidator.CROWNLESS_MAGIC, 117L, "OTHER-DEVICE", new byte[]{32, 120});
            String metaJson = "{\"format\":\"ANANKE-SAVE-META-V1\",\"campaignProgress\":\"全12章48关已解锁\",\"resources\":\"金币 9,999,999 · 勋章 99,999\",\"generalsSummary\":\"97 名将全解锁\"}";
            String saveJson = "{\n"
                    + "  \"format\": \"ANANKE-SAVE-V1\",\n"
                    + "  \"headquarterBase64\": \"" + Base64.getEncoder().encodeToString(jsonHq) + "\",\n"
                    + "  \"files\": {\n"
                    + "    \"ananke_save_meta.json\": \"" + Base64.getEncoder().encodeToString(metaJson.getBytes(StandardCharsets.UTF_8)) + "\"\n"
                    + "  }\n"
                    + "}\n";
            String jsonMsg = AnankeSaveValidator.importAtomic(tmpRoot, new ByteArrayInputStream(saveJson.getBytes(StandardCharsets.UTF_8)), "full_unlock.json");
            assertTrue(jsonMsg.contains("已安全导入"), "JSON import msg: " + jsonMsg);
            String summaryAfterJson = AnankeSaveValidator.readSummary(tmpRoot);
            assertTrue(summaryAfterJson.contains("全12章48关已解锁") && summaryAfterJson.contains("97 名将全解锁"),
                    "Meta summary missing after JSON import: " + summaryAfterJson);

            // 7. Validate external generated Full-Unlock Save ZIP if present via --verify-zip arg
            if (args.length > 0) {
                File extZip = new File(args[0]);
                File extDir = Files.createTempDirectory("ananke-ext-save-test-").toFile();
                try {
                    byte[] zbytes = Files.readAllBytes(extZip.toPath());
                    String res = AnankeSaveValidator.importAtomic(extDir, new ByteArrayInputStream(zbytes), extZip.getName());
                    String sum = AnankeSaveValidator.readSummary(extDir);
                    assertTrue(res.contains("已安全导入") && sum.contains("97"), "External save failed summary: " + sum);
                    System.out.println("PASS external save zip verified: " + extZip.getName() + " -> " + sum.replace("\n", " | "));
                } finally {
                    AnankeSaveValidator.deleteRecursive(extDir);
                }
            }

            System.out.println("PASS AnankeSaveValidatorTest: all assertions passed (YSAE/CWS1, raw binary, SAF ZIP+JSON, retargeting, fault rollback, pre-import restore)");
        } finally {
            AnankeSaveValidator.deleteRecursive(tmpRoot);
        }
    }
}
