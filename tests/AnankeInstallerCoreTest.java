package cn.lucian.ananke.installer;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.security.KeyPair;
import java.security.KeyPairGenerator;
import java.security.MessageDigest;
import java.security.SecureRandom;
import java.util.Arrays;
import java.util.Base64;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

/**
 * Host JVM unit test suite verifying ANANKE Installer's signing keypair backup/restore
 * encryption (AnankeSigningIdentity) and filename-agnostic save inspection (AnankeSaveInspect).
 */
public final class AnankeInstallerCoreTest {
    private static void assertTrue(boolean cond, String msg) {
        if (!cond) {
            throw new AssertionError(msg);
        }
    }

    private static byte[] buildHq(long magic, long version, String devId) throws IOException {
        byte[] d = devId.getBytes(StandardCharsets.UTF_8);
        ByteArrayOutputStream proto = new ByteArrayOutputStream();
        proto.write(8);
        proto.write(1);
        proto.write(26);
        proto.write(d.length);
        proto.write(d);
        byte[] payload = proto.toByteArray();

        byte[] out = new byte[28 + payload.length];
        out[0] = (byte) (magic & 0xff);
        out[1] = (byte) ((magic >>> 8) & 0xff);
        out[2] = (byte) ((magic >>> 16) & 0xff);
        out[3] = (byte) ((magic >>> 24) & 0xff);
        out[4] = (byte) (version & 0xff);
        out[5] = (byte) ((version >>> 8) & 0xff);
        out[6] = (byte) ((version >>> 16) & 0xff);
        out[7] = (byte) ((version >>> 24) & 0xff);
        out[8] = (byte) (payload.length & 0xff);
        out[9] = (byte) ((payload.length >>> 8) & 0xff);
        out[10] = (byte) ((payload.length >>> 16) & 0xff);
        out[11] = (byte) ((payload.length >>> 24) & 0xff);

        try {
            MessageDigest md = MessageDigest.getInstance("MD5");
            md.update(payload);
            byte[] domain = magic == AnankeSaveInspect.ANANKE_CWS_MAGIC
                    ? new byte[]{0x63, 0x72, 0x6f, 0x77, 0x6e, 0x6c, 0x65, 0x73, 0x73, 0x31}
                    : "ew6android".getBytes(StandardCharsets.US_ASCII);
            md.update(domain);
            System.arraycopy(md.digest(), 0, out, 12, 16);
        } catch (Exception e) {
            throw new IOException(e);
        }
        System.arraycopy(payload, 0, out, 28, payload.length);
        AnankeSaveInspect.checkHq(out);
        return out;
    }

    public static void main(String[] args) throws Exception {
        File tmpDir = Files.createTempDirectory("ananke-installer-core-test-").toFile();
        try {
            // 1. Create signing identity + encrypted backup round-trip + wrong-password rejection
            File idDir = new File(tmpDir, "identity");
            AnankeSigningIdentity created = AnankeSigningIdentity.open(idDir, null, true);
            String certHex = created.certSha256Hex();
            assertTrue(certHex.length() == 64, "Invalid cert SHA-256 hex length");

            char[] password = "Test_Ananke_Password_2026!".toCharArray();
            byte[] backupBlob = created.backup(password);
            assertTrue(backupBlob.length > 64 && new String(backupBlob, 0, 8, StandardCharsets.US_ASCII).equals("ANANKKEY"),
                    "Missing ANANKKEY backup header");

            boolean wrongPwRejected = false;
            try {
                AnankeSigningIdentity.decodeBackup(backupBlob, "WrongPassword123".toCharArray());
            } catch (IOException expected) {
                wrongPwRejected = true;
            }
            assertTrue(wrongPwRejected, "Wrong backup password must fail GCM authentication");

            byte[] tampered = backupBlob.clone();
            tampered[tampered.length - 5] ^= 0x55;
            boolean tamperRejected = false;
            try {
                AnankeSigningIdentity.decodeBackup(tampered, password);
            } catch (IOException expected) {
                tamperRejected = true;
            }
            assertTrue(tamperRejected, "Tampered ciphertext must fail GCM authentication");

            AnankeSigningIdentity.Restored restored = AnankeSigningIdentity.decodeBackup(backupBlob, password);
            assertTrue(Arrays.equals(restored.certDerBytes, created.certDerBytes), "Restored cert bytes mismatch");
            assertTrue(Arrays.equals(restored.pkcs8Bytes, created.pkcs8Bytes), "Restored private key bytes mismatch");

            File idDir2 = new File(tmpDir, "identity_restored");
            AnankeSigningIdentity.installBackup(idDir2, restored);
            AnankeSigningIdentity reopened = AnankeSigningIdentity.open(idDir2, null, false);
            assertTrue(reopened.certSha256Hex().equals(certHex), "Reopened cert digest mismatch");

            // 2. Test legacy p12 migration
            File legacyP12 = new File(tmpDir, "ananke-local-signer.p12");
            AnankeCertBinder.SignerIdentity p12Signer = AnankeCertBinder.loadOrCreateLocalSigner(legacyP12);
            String p12Hex = AnankeCertBinder.toHexLower(MessageDigest.getInstance("SHA-256").digest(p12Signer.certificate.getEncoded()));
            File idDirMigrated = new File(tmpDir, "identity_migrated");
            AnankeSigningIdentity migrated = AnankeSigningIdentity.open(idDirMigrated, legacyP12, false);
            assertTrue(migrated.certSha256Hex().equals(p12Hex), "Legacy p12 migration changed certificate!");

            // 3. Test filename-agnostic save inspection (YSAE raw, CWS1 raw, ZIP, JSON, bad bytes)
            byte[] rawYsae = buildHq(AnankeSaveInspect.STOCK_MAGIC, 117L, "PURGATORY-DEV");
            AnankeSaveInspect.InspectResult r1 = AnankeSaveInspect.inspect(rawYsae);
            assertTrue(r1.isStockYSAE && !r1.isAnankeCWS1 && r1.fileCount == 1, "Failed YSAE raw inspect");

            byte[] rawCws = buildHq(AnankeSaveInspect.ANANKE_CWS_MAGIC, 117L, "ANANKE-DEV");
            AnankeSaveInspect.InspectResult r2 = AnankeSaveInspect.inspect(rawCws);
            assertTrue(r2.isAnankeCWS1 && !r2.isStockYSAE && r2.fileCount == 1, "Failed CWS1 raw inspect");

            ByteArrayOutputStream zipBuf = new ByteArrayOutputStream();
            try (ZipOutputStream zos = new ZipOutputStream(zipBuf)) {
                zos.putNextEntry(new ZipEntry("headquarter.sav"));
                zos.write(rawYsae);
                zos.closeEntry();
                zos.putNextEntry(new ZipEntry("conquest1.sav"));
                zos.write("STOCK_CONQ1".getBytes(StandardCharsets.UTF_8));
                zos.closeEntry();
            }
            AnankeSaveInspect.InspectResult r3 = AnankeSaveInspect.inspect(zipBuf.toByteArray());
            assertTrue(r3.isStockYSAE && r3.fileCount == 2, "Failed YSAE ZIP inspect");

            String jsonSave = "{\"format\":\"ANANKE-SAVE-V1\",\"headquarterBase64\":\""
                    + Base64.getEncoder().encodeToString(rawCws)
                    + "\",\"files\":{\"mcs1.sav\":\""
                    + Base64.getEncoder().encodeToString("MCS1".getBytes(StandardCharsets.UTF_8)) + "\"}}";
            AnankeSaveInspect.InspectResult r4 = AnankeSaveInspect.inspect(jsonSave.getBytes(StandardCharsets.UTF_8));
            assertTrue(r4.isAnankeCWS1 && r4.fileCount == 2, "Failed CWS1 JSON inspect");

            boolean badRejected = false;
            try {
                AnankeSaveInspect.inspect("NOT_A_VALID_SAVE_12345".getBytes(StandardCharsets.UTF_8));
            } catch (IOException expected) {
                badRejected = true;
            }
            assertTrue(badRejected, "Corrupt save file must be rejected");

            // Avoid unused import warning for KeyPair/KeyPairGenerator/SecureRandom
            KeyPairGenerator kpg = KeyPairGenerator.getInstance("RSA");
            kpg.initialize(2048, new SecureRandom());
            KeyPair unusedPair = kpg.generateKeyPair();
            assertTrue(unusedPair.getPublic() != null, "KeyPair sanity check");

            System.out.println("PASS AnankeInstallerCoreTest: signing backup/restore + legacy migration + content save inspection verified");
        } finally {
            deleteRec(tmpDir);
        }
    }

    private static void deleteRec(File f) {
        if (f == null || !f.exists()) return;
        File[] list = f.listFiles();
        if (list != null) {
            for (File c : list) deleteRec(c);
        }
        f.delete();
    }
}
