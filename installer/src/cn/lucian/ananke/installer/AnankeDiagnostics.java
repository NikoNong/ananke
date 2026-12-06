package cn.lucian.ananke.installer;

import android.content.Context;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.ProviderInfo;
import android.content.pm.Signature;
import android.os.Build;
import android.os.StatFs;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.io.PrintWriter;
import java.io.StringWriter;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

/**
 * Safe build/install/save-channel diagnostics recorder & ZIP exporter (excludes keys, passwords, and save data).
 */
final class AnankeDiagnostics {
    private static final int MAX_LOG_BYTES = 256 * 1024;

    private AnankeDiagnostics() {}

    static File dir(Context ctx) {
        File d = new File(ctx.getFilesDir(), "diagnostics");
        if (!d.exists()) {
            d.mkdirs();
        }
        return d;
    }

    static File buildErrorFile(Context ctx) {
        return new File(dir(ctx), "last-build-error.txt");
    }

    static File channelErrorFile(Context ctx) {
        return new File(dir(ctx), "last-channel-error.txt");
    }

    static File installStatusFile(Context ctx) {
        return new File(dir(ctx), "last-install-status.txt");
    }

    static File eventsFile(Context ctx) {
        return new File(dir(ctx), "events.log");
    }

    static synchronized void appendEvent(Context ctx, String line) {
        try {
            File f = eventsFile(ctx);
            if (f.isFile() && f.length() > MAX_LOG_BYTES) {
                f.delete();
            }
            String ts = new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.ROOT).format(new Date());
            String entry = ts + "  " + line + "\n";
            try (FileOutputStream fos = new FileOutputStream(f, true)) {
                fos.write(entry.getBytes(StandardCharsets.UTF_8));
            }
        } catch (Throwable ignored) {}
    }

    static synchronized void recordBuildError(Context ctx, Throwable e) {
        writeTrace(buildErrorFile(ctx), e);
        appendEvent(ctx, "BUILD_ERR: " + summaryMessage(e));
    }

    static synchronized void clearBuildError(Context ctx) {
        buildErrorFile(ctx).delete();
        appendEvent(ctx, "BUILD_OK");
    }

    static synchronized void recordChannelError(Context ctx, Throwable e) {
        writeTrace(channelErrorFile(ctx), e);
        appendEvent(ctx, "CHANNEL_ERR: " + summaryMessage(e));
    }

    static synchronized void recordInstallStatus(Context ctx, String line) {
        try (FileOutputStream fos = new FileOutputStream(installStatusFile(ctx))) {
            fos.write((line + "\n").getBytes(StandardCharsets.UTF_8));
        } catch (Throwable ignored) {}
        appendEvent(ctx, "INSTALL: " + line);
    }

    private static void writeTrace(File target, Throwable e) {
        StringWriter sw = new StringWriter();
        sw.write("TimeUTC=" + new SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ss'Z'", Locale.US).format(new Date()) + "\n");
        e.printStackTrace(new PrintWriter(sw));
        try (FileOutputStream fos = new FileOutputStream(target)) {
            fos.write(sw.toString().getBytes(StandardCharsets.UTF_8));
        } catch (Throwable ignored) {}
    }

    static synchronized void exportZip(Context ctx, OutputStream out) throws IOException {
        try (ZipOutputStream zos = new ZipOutputStream(out)) {
            zos.putNextEntry(new ZipEntry("summary.txt"));
            zos.write(buildSummary(ctx).getBytes(StandardCharsets.UTF_8));
            zos.closeEntry();

            for (File f : new File[] {
                    buildErrorFile(ctx), channelErrorFile(ctx), installStatusFile(ctx), eventsFile(ctx)
            }) {
                if (f.isFile()) {
                    zos.putNextEntry(new ZipEntry("logs/" + f.getName()));
                    zos.write(readBounded(f, MAX_LOG_BYTES));
                    zos.closeEntry();
                }
            }
            zos.finish();
        }
    }

    @SuppressWarnings("deprecation")
    private static String buildSummary(Context ctx) {
        StringBuilder sb = new StringBuilder();
        sb.append("ANANKE Installer Run Diagnostics\n");
        sb.append("================================\n");
        sb.append("InstallerVersion: ").append(BaselineRegistry.INSTALLER_VERSION_DISPLAY).append('\n');
        sb.append("InstallerPackage: ").append(ctx.getPackageName()).append('\n');
        sb.append("InstallerCertSHA256: ").append(packageCertSha256(ctx, ctx.getPackageName())).append('\n');
        sb.append("Device: ").append(Build.MANUFACTURER).append(' ').append(Build.MODEL)
                .append(" (Android ").append(Build.VERSION.RELEASE).append(" / SDK ").append(Build.VERSION.SDK_INT).append(")\n");
        try {
            long freeBytes = new StatFs(ctx.getFilesDir().getPath()).getAvailableBytes();
            sb.append(String.format(Locale.ROOT, "FreeSpaceBytes: %d (%.2f GiB)\n", freeBytes, freeBytes / (1024d * 1024d * 1024d)));
        } catch (Throwable ignored) {}

        sb.append("ActiveSigningCertSHA256: ");
        try {
            AnankeSigningIdentity id = AnankeSigningIdentity.open(
                    new File(ctx.getFilesDir(), "identity"),
                    new File(ctx.getFilesDir(), "ananke-local-signer.p12"),
                    false);
            sb.append(id.certSha256Hex()).append('\n');
        } catch (Throwable t) {
            sb.append("none/uninitialized\n");
        }

        File cachedApk = AnankeGameCache.gameApkFile(ctx);
        sb.append("CachedGameApkExists: ").append(cachedApk.isFile())
                .append(" bytes=").append(cachedApk.isFile() ? cachedApk.length() : 0L)
                .append(" cacheReady=").append(AnankeGameCache.hasValidReceiptFile(ctx, cachedApk)).append('\n');

        PackageInfo gameInfo = queryPkg(ctx, BaselineRegistry.TARGET_GAME_PACKAGE);
        if (gameInfo == null) {
            sb.append("InstalledGame: not installed\n");
        } else {
            long vc = Build.VERSION.SDK_INT >= 28 ? gameInfo.getLongVersionCode() : gameInfo.versionCode;
            boolean hasBridge = false;
            if (gameInfo.providers != null) {
                for (ProviderInfo p : gameInfo.providers) {
                    if (p != null && BaselineRegistry.SAVE_BRIDGE_AUTHORITY.equals(p.authority)) {
                        hasBridge = true;
                        break;
                    }
                }
            }
            sb.append("InstalledGame: versionName=").append(gameInfo.versionName)
                    .append(" versionCode=").append(vc)
                    .append(" certSHA256=").append(packageCertSha256(ctx, BaselineRegistry.TARGET_GAME_PACKAGE))
                    .append(" saveBridge=").append(hasBridge).append('\n');
        }
        PackageInfo stockInfo = queryPkg(ctx, BaselineRegistry.STOCK_PURGATORY_PACKAGE);
        sb.append("InstalledStockPurgatory: ").append(stockInfo != null ? ("versionName=" + stockInfo.versionName) : "not installed").append('\n');
        return sb.toString();
    }

    @SuppressWarnings("deprecation")
    private static PackageInfo queryPkg(Context ctx, String pkg) {
        try {
            return ctx.getPackageManager().getPackageInfo(pkg, PackageManager.GET_PROVIDERS);
        } catch (Throwable ignored) {
            return null;
        }
    }

    @SuppressWarnings("deprecation")
    private static String packageCertSha256(Context ctx, String pkg) {
        try {
            int flags = Build.VERSION.SDK_INT >= 28
                    ? PackageManager.GET_SIGNING_CERTIFICATES
                    : PackageManager.GET_SIGNATURES;
            PackageInfo pi = ctx.getPackageManager().getPackageInfo(pkg, flags);
            Signature[] sigs = Build.VERSION.SDK_INT >= 28
                    ? (pi.signingInfo == null ? null : pi.signingInfo.getApkContentsSigners())
                    : pi.signatures;
            if (sigs == null || sigs.length == 0) return "none";
            return AnankeCertBinder.toHexLower(MessageDigest.getInstance("SHA-256").digest(sigs[0].toByteArray()));
        } catch (Throwable ignored) {
            return "unavailable";
        }
    }

    private static byte[] readBounded(File f, int maxBytes) throws IOException {
        try (FileInputStream fis = new FileInputStream(f);
             ByteArrayOutputStream baos = new ByteArrayOutputStream()) {
            byte[] buf = new byte[16384];
            int n;
            while ((n = fis.read(buf)) != -1 && baos.size() < maxBytes) {
                baos.write(buf, 0, Math.min(n, maxBytes - baos.size()));
            }
            return baos.toByteArray();
        }
    }

    static String summaryMessage(Throwable e) {
        if (e == null) return "未知错误";
        String msg = e.getMessage();
        return (msg != null && !msg.isEmpty()) ? msg : e.getClass().getSimpleName();
    }

    static String playerMessage(Throwable e) {
        if (e == null) return "操作失败";
        for (Throwable t = e; t != null; t = t.getCause()) {
            String m = t.getMessage();
            if (m != null && (m.contains("ENOSPC") || m.contains("No space left on device"))) {
                return "手机剩余存储空间不足（请至少清理出 11.5 GB 可用空间后重试）。";
            }
        }
        return summaryMessage(e);
    }
}
