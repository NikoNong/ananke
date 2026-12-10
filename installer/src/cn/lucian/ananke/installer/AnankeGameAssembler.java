package cn.lucian.ananke.installer;

import com.android.apksig.ApkSigner;
import com.android.apksig.ApkVerifier;
import com.android.apksig.internal.util.ChainedDataSource;
import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.RandomAccessFile;
import java.security.MessageDigest;
import java.security.PrivateKey;
import java.security.cert.X509Certificate;
import java.util.Arrays;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.Properties;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;
import java.util.zip.ZipInputStream;

/**
 * Shared ANANKE APK synthesis engine used by both the Android app and the host CLI builder.
 */
public final class AnankeGameAssembler {
    public static final String ENGINE_PATH = "lib/arm64-v8a/libeuropean-war-6w.so";
    private static final String PAYLOAD_DIR = "assets/payload/";
    private static final int MIB = 1024 * 1024;

    public interface ProgressListener {
        void onStage(InstallProgressState.Stage stage, int done, int total, String message);
    }

    public static void assemble(
            File stockApkFile,
            File installerApkFile,
            File scratchDir,
            File outputApkFile,
            PrivateKey signingKey,
            X509Certificate signingCert,
            ProgressListener listener) throws Exception {
        if (!scratchDir.exists() && !scratchDir.mkdirs()) {
            throw new IOException("Failed to create scratch dir: " + scratchDir);
        }
        File outParent = outputApkFile.getCanonicalFile().getParentFile();
        if (outParent != null && !outParent.exists() && !outParent.mkdirs()) {
            throw new IOException("Failed to create output dir: " + outParent);
        }

        report(listener, InstallProgressState.Stage.VERIFYING_STOCK, 0, 1, "正在核验 Purgatory 12.9 原版 APK...");
        Properties plan = new Properties();
        try (ZipFile toolZip = new ZipFile(installerApkFile);
             ZipFile stockZip = new ZipFile(stockApkFile)) {
            try (InputStream in = openEntry(toolZip, PAYLOAD_DIR + "patch.properties")) {
                plan.load(in);
            }
            verifyStockIdentity(stockApkFile, plan);

            report(listener, InstallProgressState.Stage.UNPACKING_ASSETS, 1, 4, "正在重构 ARM64 原生引擎 libeuropean-war-6w.so...");
            verifyEntrySha(toolZip, PAYLOAD_DIR + "overlay.zip", plan.getProperty("overlay"));
            verifyEntrySha(toolZip, PAYLOAD_DIR + "content.zip", plan.getProperty("content"));
            verifyEntrySha(toolZip, PAYLOAD_DIR + "game.delta", plan.getProperty("delta"));
            verifyEntrySha(toolZip, PAYLOAD_DIR + "original-guard-template.bin", plan.getProperty("guardTemplate"));
            verifyEntrySha(toolZip, PAYLOAD_DIR + "certificate-envelope.bin", plan.getProperty("certificateEnvelope"));

            byte[] engineBytes = reconstructEngine(stockZip, toolZip, plan);
            byte[] stockIndex = readLimited(openEntry(stockZip, AnankeCertBinder.INDEX), 32 * MIB);
            byte[] guardTemplate = readLimited(openEntry(toolZip, PAYLOAD_DIR + "original-guard-template.bin"), 4 * MIB);
            byte[] certEnvelope = readLimited(openEntry(toolZip, PAYLOAD_DIR + "certificate-envelope.bin"), 4096);

            AnankeCertBinder.RuntimeIndex runtimeIndex = new AnankeCertBinder.RuntimeIndex(stockIndex);

            File tempTail = File.createTempFile("ananke-patch-", ".tmp", scratchDir);
            File tempSigned = File.createTempFile("ananke-signed-", ".apk", outParent);
            try {
                try (RandomAccessFile stockRaf = new RandomAccessFile(stockApkFile, "r");
                     RandomAccessFile tailRaf = new RandomAccessFile(tempTail, "rw")) {
                    AnankeZipAlignWriter.StockArchive stockArchive =
                            AnankeZipAlignWriter.parseStockArchive(stockRaf.getChannel());

                    Map<String, byte[]> directory = new LinkedHashMap<>();

                    writePatchEntry(tailRaf, directory, runtimeIndex, ENGINE_PATH, engineBytes, false);

                    report(listener, InstallProgressState.Stage.APPLYING_OVERLAY, 2, 4, "正在合入 12.9 EW6GRD1 加密数据与清单...");
                    streamPayloadArchive(toolZip, stockZip, PAYLOAD_DIR + "overlay.zip", tailRaf, directory, runtimeIndex);
                    streamPayloadArchive(toolZip, stockZip, PAYLOAD_DIR + "content.zip", tailRaf, directory, runtimeIndex);

                    // Ensure all untouched native libraries (libew6buff.so, libgreenbox.so) are 16 KiB aligned
                    for (java.util.Enumeration<? extends ZipEntry> it = stockZip.entries(); it.hasMoreElements();) {
                        ZipEntry stockLib = it.nextElement();
                        String libName = stockLib.getName();
                        if (!stockLib.isDirectory()
                                && libName.startsWith("lib/")
                                && libName.endsWith(".so")
                                && !directory.containsKey(libName)
                                && !AnankeCertBinder.GUARD.equals(libName)) {
                            byte[] soBytes = readLimited(stockZip.getInputStream(stockLib), 32 * MIB);
                            writeRawEntry(tailRaf, directory, libName, soBytes, false);
                        }
                    }

                    report(listener, InstallProgressState.Stage.APPLYING_OVERLAY, 3, 4, "正在重绑 PUF82 设备索引与签名证书链...");
                    Map<String, byte[]> bound = runtimeIndex.bind(guardTemplate, certEnvelope, signingKey, signingCert);
                    for (Map.Entry<String, byte[]> item : bound.entrySet()) {
                        String path = item.getKey();
                        ZipEntry stockEntry = stockZip.getEntry(path);
                        boolean compress = stockEntry != null
                                ? stockEntry.getMethod() == ZipEntry.DEFLATED
                                : false;
                        writeRawEntry(tailRaf, directory, path, item.getValue(), compress);
                    }

                    long patchBytes = tailRaf.getFilePointer();
                    AnankeZipAlignWriter.StockSections kept = new AnankeZipAlignWriter.StockSections(
                            tailRaf, patchBytes, stockRaf, stockArchive, directory.keySet());
                    ChainedDataSource chained = AnankeZipAlignWriter.finishAndChain(
                            tailRaf, patchBytes, Collections.list(Collections.enumeration(directory.values())), kept);

                    report(listener, InstallProgressState.Stage.SIGNING_PACKAGE, 4, 4, "正在执行 APK v1+v2+v3 签名与 16KB 页对齐...");
                    ApkSigner.SignerConfig signerConfig = new ApkSigner.SignerConfig.Builder(
                            "ananke", signingKey, Collections.singletonList(signingCert)).build();
                    new ApkSigner.Builder(Collections.singletonList(signerConfig))
                            .setInputApk(chained)
                            .setOutputApk(tempSigned)
                            .setMinSdkVersion(21)
                            .setV1SigningEnabled(true)
                            .setV2SigningEnabled(true)
                            .setV3SigningEnabled(true)
                            .setV4SigningEnabled(false)
                            .setAlignmentPreserved(true)
                            .setLibraryPageAlignmentBytes(16384)
                            .setOtherSignersSignaturesPreserved(false)
                            .build()
                            .sign();
                }

                ApkVerifier.Result vr = new ApkVerifier.Builder(tempSigned)
                        .setMinCheckedPlatformVersion(21)
                        .build()
                        .verify();
                if (!vr.isVerified()
                        || !vr.isVerifiedUsingV1Scheme()
                        || !vr.isVerifiedUsingV2Scheme()
                        || !vr.isVerifiedUsingV3Scheme()
                        || vr.getSignerCertificates().size() != 1
                        || !Arrays.equals(vr.getSignerCertificates().get(0).getEncoded(), signingCert.getEncoded())) {
                    throw new IOException("Output APK v1+v2+v3 verification failed: verified="
                            + vr.isVerified() + " v1=" + vr.isVerifiedUsingV1Scheme()
                            + " v2=" + vr.isVerifiedUsingV2Scheme() + " v3=" + vr.isVerifiedUsingV3Scheme()
                            + " errors=" + vr.getErrors());
                }

                verifyPostPackPatch02Pairing(tempSigned);

                if (outputApkFile.exists() && !outputApkFile.delete()) {
                    throw new IOException("Cannot overwrite output APK: " + outputApkFile);
                }
                if (!tempSigned.renameTo(outputApkFile)) {
                    copyFile(tempSigned, outputApkFile);
                }
                report(listener, InstallProgressState.Stage.READY_TO_INSTALL, 4, 4, "ANANKE 安装包合成并验签完成。");
            } finally {
                tempTail.delete();
                if (tempSigned.exists()) {
                    tempSigned.delete();
                }
            }
        }
    }

    private static void verifyStockIdentity(File stockApk, Properties plan) throws Exception {
        long expectedBytes = Long.parseLong(plan.getProperty("originalBytes"));
        String expectedSha = plan.getProperty("original");
        if (stockApk.length() != expectedBytes) {
            throw new IOException("Stock APK size mismatch: got " + stockApk.length() + ", expected " + expectedBytes);
        }
        String gotSha = sha256File(stockApk);
        if (!expectedSha.equalsIgnoreCase(gotSha)) {
            throw new IOException("Stock APK SHA-256 mismatch: got " + gotSha + ", expected " + expectedSha);
        }
    }

    private static byte[] reconstructEngine(ZipFile stockZip, ZipFile toolZip, Properties plan) throws Exception {
        int finalSize = Integer.parseInt(plan.getProperty("engineBytes"));
        ZipEntry entry = stockZip.getEntry(ENGINE_PATH);
        if (entry == null || entry.getSize() > finalSize || finalSize > 96 * MIB) {
            throw new IOException("Stock native engine bounds mismatch");
        }
        int stockLen = (int) entry.getSize();
        byte[] result = new byte[finalSize];
        try (DataInputStream in = new DataInputStream(openEntry(stockZip, ENGINE_PATH))) {
            in.readFully(result, 0, stockLen);
            if (in.read() != -1) {
                throw new IOException("Unexpected trailing engine bytes");
            }
        }
        MessageDigest md = MessageDigest.getInstance("SHA-256");
        md.update(result, 0, stockLen);
        if (!plan.getProperty("engineBase").equalsIgnoreCase(AnankeCertBinder.toHexLower(md.digest()))) {
            throw new IOException("Stock libeuropean-war-6w.so SHA-256 mismatch");
        }
        byte[] delta = readLimited(openEntry(toolZip, PAYLOAD_DIR + "game.delta"), 48 * MIB);
        long last = 0L;
        for (int cursor = 0; cursor < delta.length;) {
            if (delta.length - cursor < 8) {
                throw new IOException("Truncated engine delta chunk");
            }
            long offset = AnankeCertBinder.u32(delta, cursor);
            long size = AnankeCertBinder.u32(delta, cursor + 4);
            cursor += 8;
            if (size <= 0 || offset < last || offset + size > finalSize || size > delta.length - cursor) {
                throw new IOException("Engine delta chunk out of range");
            }
            int off = (int) offset;
            int sz = (int) size;
            for (int i = 0; i < sz; i++) {
                result[off + i] ^= delta[cursor + i];
            }
            cursor += sz;
            last = offset + size;
        }
        String builtSha = sha256Bytes(result);
        if (!plan.getProperty("engineResult").equalsIgnoreCase(builtSha)) {
            throw new IOException("Reconstructed engine SHA-256 mismatch: " + builtSha);
        }
        return result;
    }

    private static void streamPayloadArchive(
            ZipFile toolZip,
            ZipFile stockZip,
            String payloadEntry,
            RandomAccessFile tailRaf,
            Map<String, byte[]> directory,
            AnankeCertBinder.RuntimeIndex runtimeIndex) throws IOException {
        try (ZipInputStream zis = new ZipInputStream(openEntry(toolZip, payloadEntry))) {
            byte[] buf = new byte[32768];
            for (ZipEntry item; (item = zis.getNextEntry()) != null;) {
                if (item.isDirectory()) {
                    continue;
                }
                String path = item.getName();
                if (path.startsWith("/") || path.contains("..") || path.contains("\\")) {
                    throw new IOException("Unsafe payload entry path: " + path);
                }
                ByteArrayOutputStream baos = new ByteArrayOutputStream();
                int n;
                while ((n = zis.read(buf)) != -1) {
                    if (baos.size() + n > 256 * MIB) {
                        throw new IOException("Entry exceeds 256 MiB budget: " + path);
                    }
                    baos.write(buf, 0, n);
                }
                byte[] data = baos.toByteArray();
                ZipEntry stockEntry = stockZip.getEntry(path);
                boolean compress = stockEntry != null
                        ? stockEntry.getMethod() == ZipEntry.DEFLATED
                        : (item.getMethod() == ZipEntry.DEFLATED);
                writePatchEntry(tailRaf, directory, runtimeIndex, path, data, compress);
            }
        }
    }

    private static void verifyPostPackPatch02Pairing(File signedApkFile) throws IOException {
        try (ZipFile zf = new ZipFile(signedApkFile)) {
            byte[] so = readLimited(openEntry(zf, ENGINE_PATH), 64 * MIB);
            int uvOff = 0x0191D4EC;
            if (so.length < uvOff + 4) {
                throw new IOException("Post-pack gate: libeuropean-war-6w.so truncated before 0x191d4ec");
            }
            byte[] houses = readLimited(openEntry(zf, "assets/ew7_visuals/towns/houses.png"), 32 * MIB);
            if (houses.length < 24
                    || (houses[0] & 0xff) != 0x89 || houses[1] != 'P' || houses[2] != 'N' || houses[3] != 'G'
                    || houses[12] != 'I' || houses[13] != 'H' || houses[14] != 'D' || houses[15] != 'R') {
                throw new IOException("Post-pack gate: invalid PNG header on assets/ew7_visuals/towns/houses.png");
            }
            int w = ((houses[16] & 0xff) << 24) | ((houses[17] & 0xff) << 16) | ((houses[18] & 0xff) << 8) | (houses[19] & 0xff);
            int h = ((houses[20] & 0xff) << 24) | ((houses[21] & 0xff) << 16) | ((houses[22] & 0xff) << 8) | (houses[23] & 0xff);
            ZipEntry tvEntry = zf.getEntry("assets/json/ew7_visuals/TownVisualSettings.json");
            if (tvEntry == null || tvEntry.getSize() <= 0) {
                throw new IOException("Post-pack gate: missing assets/json/ew7_visuals/TownVisualSettings.json in APK");
            }
            int b0 = so[uvOff] & 0xff;
            int b1 = so[uvOff + 1] & 0xff;
            int b2 = so[uvOff + 2] & 0xff;
            int b3 = so[uvOff + 3] & 0xff;
            if (b0 == 0x08 && b1 == 0x40 && b2 == 0xa7 && b3 == 0x52) {
                if (w != 2048 || h != 2048) {
                    throw new IOException("Post-pack gate FAIL (N1.3.1): Patch-02 UV=1/2048 paired with " + w + "x" + h + " houses.png");
                }
            } else if (b0 == 0x08 && b1 == 0x50 && b2 == 0xa7 && b3 == 0x52) {
                if (w != 1024 || h != 1024) {
                    throw new IOException("Post-pack gate FAIL (N1.3.1): Stock UV=1/1024 paired with " + w + "x" + h + " houses.png");
                }
            } else {
                throw new IOException("Post-pack gate FAIL: unexpected bytes at 0x191d4ec in libeuropean-war-6w.so");
            }
        }
    }

    private static void writePatchEntry(
            RandomAccessFile tailRaf,
            Map<String, byte[]> directory,
            AnankeCertBinder.RuntimeIndex runtimeIndex,
            String path,
            byte[] data,
            boolean compress) throws IOException {
        writeRawEntry(tailRaf, directory, path, data, compress);
        runtimeIndex.record(path, data);
    }

    private static void writeRawEntry(
            RandomAccessFile tailRaf,
            Map<String, byte[]> directory,
            String path,
            byte[] data,
            boolean compress) throws IOException {
        if (directory.containsKey(path)) {
            throw new IOException("Duplicate patched entry: " + path);
        }
        byte[] cd = AnankeZipAlignWriter.appendEntry(tailRaf, path, data, compress);
        directory.put(path, cd);
    }

    private static void verifyEntrySha(ZipFile zip, String name, String expected) throws Exception {
        if (expected == null || expected.isEmpty()) {
            throw new IOException("Missing expected SHA-256 in patch.properties for " + name);
        }
        MessageDigest md = MessageDigest.getInstance("SHA-256");
        byte[] buf = new byte[65536];
        try (InputStream in = openEntry(zip, name)) {
            int n;
            while ((n = in.read(buf)) != -1) {
                md.update(buf, 0, n);
            }
        }
        String actual = AnankeCertBinder.toHexLower(md.digest());
        if (!expected.equalsIgnoreCase(actual)) {
            throw new IOException("Payload SHA-256 mismatch for " + name);
        }
    }

    private static InputStream openEntry(ZipFile zip, String name) throws IOException {
        ZipEntry e = zip.getEntry(name);
        if (e == null || e.isDirectory()) {
            throw new IOException("Missing archive entry: " + name);
        }
        return zip.getInputStream(e);
    }

    private static byte[] readLimited(InputStream in, int maxBytes) throws IOException {
        try (InputStream stream = in; ByteArrayOutputStream out = new ByteArrayOutputStream()) {
            byte[] buf = new byte[65536];
            int n;
            while ((n = stream.read(buf)) != -1) {
                if (out.size() + n > maxBytes) {
                    throw new IOException("Stream exceeds read limit");
                }
                out.write(buf, 0, n);
            }
            return out.toByteArray();
        }
    }

    private static String sha256Bytes(byte[] data) throws Exception {
        return AnankeCertBinder.toHexLower(MessageDigest.getInstance("SHA-256").digest(data));
    }

    public static String sha256File(File f) throws Exception {
        MessageDigest md = MessageDigest.getInstance("SHA-256");
        byte[] buf = new byte[MIB];
        try (FileInputStream in = new FileInputStream(f)) {
            int n;
            while ((n = in.read(buf)) != -1) {
                md.update(buf, 0, n);
            }
        }
        return AnankeCertBinder.toHexLower(md.digest());
    }

    private static void copyFile(File src, File dst) throws IOException {
        byte[] buf = new byte[MIB];
        try (FileInputStream in = new FileInputStream(src);
             java.io.FileOutputStream out = new java.io.FileOutputStream(dst)) {
            int n;
            while ((n = in.read(buf)) != -1) {
                out.write(buf, 0, n);
            }
        }
    }

    private static void report(
            ProgressListener listener, InstallProgressState.Stage stage, int done, int total, String message) {
        if (listener != null) {
            listener.onStage(stage, done, total, message);
        }
    }

    private AnankeGameAssembler() {}
}
