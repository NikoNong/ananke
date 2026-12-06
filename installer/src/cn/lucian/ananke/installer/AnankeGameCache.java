package cn.lucian.ananke.installer;

import android.content.Context;
import android.net.Uri;
import android.os.StatFs;
import com.android.apksig.ApkVerifier;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.Locale;
import java.util.Properties;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;

/**
 * Generated/restored ANANKE APK cache manager with cryptographic SHA-256 receipts binding
 * the Installer payload, signing identity certificate, and synthesized game APK.
 */
final class AnankeGameCache {
    interface ProgressCallback {
        void onProgress(String text, int percent);
    }

    static final String GAME_FILE_NAME = "ANANKE-1.0.0.apk";
    private static final String RECEIPT_NAME = "generated-game.receipt";
    private static final long MIN_RESTORE_FREE_BYTES = 4_000_000_000L;

    private AnankeGameCache() {}

    static File distDir(Context ctx) {
        return new File(ctx.getFilesDir(), "ananke_dist");
    }

    static File gameApkFile(Context ctx) {
        return new File(distDir(ctx), GAME_FILE_NAME);
    }

    static File receiptFile(Context ctx) {
        return new File(distDir(ctx), RECEIPT_NAME);
    }

    static boolean hasValidReceiptFile(Context ctx, File apkFile) {
        return apkFile.isFile() && receiptFile(ctx).isFile();
    }

    static void activate(Context ctx, File apkFile, AnankeSigningIdentity id) throws Exception {
        Properties receipt = new Properties();
        receipt.setProperty("installerSha256", AnankeGameAssembler.sha256File(new File(ctx.getApplicationInfo().sourceDir)));
        receipt.setProperty("installerVersionCode", Integer.toString(BaselineRegistry.TARGET_GAME_VERSION_CODE));
        receipt.setProperty("gameApkBytes", Long.toString(apkFile.length()));
        receipt.setProperty("gameApkSha256", AnankeGameAssembler.sha256File(apkFile));
        receipt.setProperty("signerCertSha256", id.certSha256Hex());

        File rf = receiptFile(ctx);
        File tmp = new File(rf.getParentFile(), RECEIPT_NAME + ".tmp." + System.nanoTime());
        try (FileOutputStream fos = new FileOutputStream(tmp)) {
            receipt.store(fos, "ANANKE generated APK receipt");
            fos.getFD().sync();
        }
        if (rf.exists()) rf.delete();
        if (!tmp.renameTo(rf)) {
            throw new IOException("无法写入安装包校验记录");
        }
    }

    static boolean isReady(Context ctx, File apkFile) {
        File rf = receiptFile(ctx);
        if (!apkFile.isFile() || !rf.isFile()) {
            return false;
        }
        try {
            Properties p = new Properties();
            try (FileInputStream fis = new FileInputStream(rf)) {
                p.load(fis);
            }
            long expectedBytes = Long.parseLong(p.getProperty("gameApkBytes", "-1"));
            if (apkFile.length() != expectedBytes) {
                return false;
            }
            String currentInstSha = AnankeGameAssembler.sha256File(new File(ctx.getApplicationInfo().sourceDir));
            if (!currentInstSha.equalsIgnoreCase(p.getProperty("installerSha256", ""))) {
                return false;
            }
            AnankeSigningIdentity id = AnankeSigningIdentity.open(
                    new File(ctx.getFilesDir(), "identity"),
                    new File(ctx.getFilesDir(), "ananke-local-signer.p12"),
                    false);
            if (!id.certSha256Hex().equalsIgnoreCase(p.getProperty("signerCertSha256", ""))) {
                return false;
            }
            return true;
        } catch (Throwable ignored) {
            return false;
        }
    }

    static void invalidate(Context ctx) {
        receiptFile(ctx).delete();
    }

    static void clearInterrupted(Context ctx) {
        File dir = distDir(ctx);
        File[] leftovers = dir.listFiles((d, name) -> name.endsWith(".tmp") || name.startsWith("ananke-signed-") || name.startsWith("restore-"));
        if (leftovers != null) {
            for (File f : leftovers) {
                f.delete();
            }
        }
    }

    static void exportApk(Context ctx, Uri dstUri, File srcApk, ProgressCallback cb) throws Exception {
        if (!isReady(ctx, srcApk)) {
            throw new IOException("请先使用当前版本 Installer 重新生成或恢复游戏安装包");
        }
        long total = srcApk.length();
        long copied = 0L;
        long lastReport = 0L;
        try (FileInputStream in = new FileInputStream(srcApk);
             OutputStream out = ctx.getContentResolver().openOutputStream(dstUri, "wt")) {
            if (out == null) {
                throw new IOException("无法写入所选路径，请更换保存位置重试");
            }
            byte[] buf = new byte[1024 * 1024];
            int n;
            while ((n = in.read(buf)) != -1) {
                out.write(buf, 0, n);
                copied += n;
                long now = System.nanoTime();
                if (cb != null && (copied == total || now - lastReport >= 250_000_000L)) {
                    lastReport = now;
                    int pct = total > 0 ? (int) (copied * 100L / total) : 0;
                    cb.onProgress(String.format(Locale.ROOT,
                            "正在保存游戏 APK：%.1f / %.1f MB", copied / (1024d * 1024d), total / (1024d * 1024d)), pct);
                }
            }
            out.flush();
        }
    }

    static String restoreSavedApk(
            Context ctx, Uri srcUri, File dstApk, AnankeSigningIdentity id, ProgressCallback cb) throws Exception {
        File dir = distDir(ctx);
        if (!dir.exists() && !dir.mkdirs()) {
            throw new IOException("无法创建缓存目录");
        }
        clearInterrupted(ctx);
        long avail = new StatFs(dir.getPath()).getAvailableBytes();
        if (avail < MIN_RESTORE_FREE_BYTES) {
            throw new IOException(String.format(Locale.ROOT,
                    "手机可用空间不足（当前 %.2f GB，恢复安装包至少需要 4.0 GB）", avail / (1024d * 1024d * 1024d)));
        }

        File tmp = new File(dir, "restore-" + System.nanoTime() + ".tmp");
        try {
            long copied = 0L;
            long lastReport = 0L;
            try (InputStream in = ctx.getContentResolver().openInputStream(srcUri);
                 FileOutputStream out = new FileOutputStream(tmp)) {
                if (in == null) {
                    throw new IOException("打不开所选安装包，请换一个文件重试");
                }
                byte[] buf = new byte[1024 * 1024];
                int n;
                while ((n = in.read(buf)) != -1) {
                    out.write(buf, 0, n);
                    copied += n;
                    long now = System.nanoTime();
                    if (cb != null && now - lastReport >= 250_000_000L) {
                        lastReport = now;
                        cb.onProgress(String.format(Locale.ROOT,
                                "正在读取已保存的安装包：%.1f MB...", copied / (1024d * 1024d)), 25);
                    }
                }
                out.getFD().sync();
            }

            if (cb != null) {
                cb.onProgress("正在校验安装包签名与引擎版本...", 75);
            }
            ApkVerifier.Result vr = new ApkVerifier.Builder(tmp)
                    .setMinCheckedPlatformVersion(21)
                    .build()
                    .verify();
            if (!vr.isVerified()
                    || !vr.isVerifiedUsingV1Scheme()
                    || !vr.isVerifiedUsingV2Scheme()
                    || !vr.isVerifiedUsingV3Scheme()
                    || vr.getSignerCertificates().size() != 1) {
                throw new IOException("所选文件不是完整签名的 v1+v2+v3 ANANKE 安装包");
            }
            if (!Arrays.equals(vr.getSignerCertificates().get(0).getEncoded(), id.certDerBytes)) {
                throw new IOException("这个安装包的签名和当前「更新签名」不一致。若之前恢复过旧版或换过签名，请先用那份签名的备份，或重新生成游戏。");
            }

            Properties expectedPlan = new Properties();
            try (ZipFile instZip = new ZipFile(ctx.getApplicationInfo().sourceDir);
                 InputStream propIn = instZip.getInputStream(instZip.getEntry("assets/payload/patch.properties"))) {
                expectedPlan.load(propIn);
            }
            try (ZipFile candidateZip = new ZipFile(tmp)) {
                ZipEntry eng = candidateZip.getEntry(AnankeGameAssembler.ENGINE_PATH);
                ZipEntry man = candidateZip.getEntry("AndroidManifest.xml");
                ZipEntry gidx = candidateZip.getEntry(AnankeCertBinder.INDEX);
                ZipEntry rec = candidateZip.getEntry(AnankeCertBinder.RECORD);
                if (eng == null || man == null || gidx == null || rec == null) {
                    throw new IOException("这个安装包缺少 ANANKE 核心引擎或校验组件，请选 ANANKE 游戏安装包");
                }
                String engSha = sha256Entry(candidateZip, eng);
                if (!expectedPlan.getProperty("engineResult", "").equalsIgnoreCase(engSha)) {
                    throw new IOException("这个安装包不是当前版本的 ANANKE 构建（引擎指纹不匹配），请重新选择原版 Purgatory 12.5 生成");
                }
                String manSha = sha256Entry(candidateZip, man);
                if (!expectedPlan.getProperty("manifest", "").equalsIgnoreCase(manSha)) {
                    throw new IOException("这个安装包的清单版本与当前 Installer 不匹配，请重新生成游戏");
                }
            }

            if (dstApk.exists() && !dstApk.delete()) {
                throw new IOException("无法替换现有安装包缓存");
            }
            if (!tmp.renameTo(dstApk)) {
                throw new IOException("无法提交恢复的安装包");
            }
            activate(ctx, dstApk, id);
            if (cb != null) {
                cb.onProgress("已恢复已保存的安装包，可立即安装。", 100);
            }
            return String.format(Locale.ROOT,
                    "已校验并恢复 ANANKE 安装包（%.2f GB），签名与核心引擎完全匹配，切回「生成游戏」点击「安装游戏」即可安装。",
                    dstApk.length() / (1024d * 1024d * 1024d));
        } finally {
            if (tmp.exists()) {
                tmp.delete();
            }
        }
    }

    private static String sha256Entry(ZipFile zf, ZipEntry e) throws Exception {
        MessageDigest md = MessageDigest.getInstance("SHA-256");
        byte[] buf = new byte[262144];
        try (InputStream in = zf.getInputStream(e)) {
            int n;
            while ((n = in.read(buf)) != -1) {
                md.update(buf, 0, n);
            }
        }
        return AnankeCertBinder.toHexLower(md.digest());
    }
}
