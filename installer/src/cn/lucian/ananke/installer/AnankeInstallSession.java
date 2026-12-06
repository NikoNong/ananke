package cn.lucian.ananke.installer;

import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageInstaller;
import android.net.Uri;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.util.Locale;

/**
 * Android PackageInstaller session launcher with live write progress and ContentProvider fallback.
 */
public final class AnankeInstallSession {
    interface ProgressCallback {
        void onProgress(String text, int percent);
    }

    public static void install(Context context, File apkFile) throws IOException {
        install(context, apkFile, null);
    }

    public static void install(Context context, File apkFile, ProgressCallback cb) throws IOException {
        PackageInstaller pi = context.getPackageManager().getPackageInstaller();
        for (PackageInstaller.SessionInfo info : pi.getMySessions()) {
            try {
                pi.abandonSession(info.getSessionId());
            } catch (Exception ignored) {}
        }

        PackageInstaller.SessionParams params =
                new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL);
        params.setSize(apkFile.length());
        int sessionId = pi.createSession(params);
        try (PackageInstaller.Session session = pi.openSession(sessionId)) {
            long total = apkFile.length();
            long written = 0L;
            long lastReport = 0L;
            try (FileInputStream in = new FileInputStream(apkFile);
                 OutputStream out = session.openWrite("base.apk", 0, total)) {
                byte[] buf = new byte[1024 * 1024];
                int n;
                while ((n = in.read(buf)) != -1) {
                    out.write(buf, 0, n);
                    written += n;
                    long now = System.nanoTime();
                    if (cb != null && (written == total || now - lastReport >= 250_000_000L)) {
                        lastReport = now;
                        int pct = total > 0 ? (int) (written * 100L / total) : 0;
                        cb.onProgress(String.format(Locale.ROOT,
                                "正在准备系统安装：%.1f / %.1f MB", written / (1024d * 1024d), total / (1024d * 1024d)), pct);
                    }
                }
                session.fsync(out);
            }
            if (cb != null) {
                cb.onProgress("正在打开系统安装确认...", 100);
            }
            Intent callback = new Intent(context, AnankeInstallResultReceiver.class);
            callback.setAction(AnankeInstallResultReceiver.ACTION_INSTALL_RESULT);
            PendingIntent pending = PendingIntent.getBroadcast(
                    context,
                    sessionId,
                    callback,
                    PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_MUTABLE);
            session.commit(pending.getIntentSender());
        } catch (IOException | RuntimeException e) {
            try {
                pi.abandonSession(sessionId);
            } catch (Exception ignored) {}
            Intent fallback = new Intent(Intent.ACTION_VIEW);
            fallback.setDataAndType(
                    Uri.parse("content://cn.lucian.ananke.installer.apkprovider/" + apkFile.getName()),
                    "application/vnd.android.package-archive");
            fallback.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_ACTIVITY_NEW_TASK);
            context.startActivity(fallback);
        }
    }

    private AnankeInstallSession() {}
}
