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

/**
 * Android PackageInstaller session launcher for installing the synthesized ANANKE APK.
 */
public final class AnankeInstallSession {
    public static void install(Context context, File apkFile) throws IOException {
        PackageInstaller pi = context.getPackageManager().getPackageInstaller();
        PackageInstaller.SessionParams params =
                new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL);
        params.setSize(apkFile.length());
        int sessionId = pi.createSession(params);
        try (PackageInstaller.Session session = pi.openSession(sessionId)) {
            try (FileInputStream in = new FileInputStream(apkFile);
                 OutputStream out = session.openWrite("base.apk", 0, apkFile.length())) {
                byte[] buf = new byte[262144];
                int n;
                while ((n = in.read(buf)) != -1) {
                    out.write(buf, 0, n);
                }
                session.fsync(out);
            }
            Intent callback = new Intent(context, MainActivity.class);
            callback.setAction("cn.lucian.ananke.installer.INSTALL_STATUS");
            PendingIntent pending = PendingIntent.getActivity(
                    context,
                    sessionId,
                    callback,
                    PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_MUTABLE);
            session.commit(pending.getIntentSender());
        } catch (IOException | RuntimeException e) {
            try {
                pi.abandonSession(sessionId);
            } catch (Exception ignored) {
            }
            // Fallback to provider-backed package installer intent if PackageInstaller session fails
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
