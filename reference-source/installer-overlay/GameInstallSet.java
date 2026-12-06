package cn.lucian.ttzl.workbench;

import android.app.PendingIntent;
import android.content.*;
import android.content.pm.PackageInstaller;
import android.net.Uri;
import android.os.Build;
import android.widget.Toast;

import java.io.*;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.security.cert.X509Certificate;
import java.util.Properties;
import java.util.zip.ZipFile;

/** The game producer returns the base after it has verified and committed the complete signed set. */
final class GameInstallSet {
    static final String RESULT = ".GAME_SET_RESULT";
    static final String MARKER = "assets/crownless/split2930.sha256";
    static final String EXPORT_NAME = "Purgatory-Crownless.apks";
    private GameInstallSet() {}

    static SharedPreferences state(Context c) { return c.getSharedPreferences("game_set_install", Context.MODE_PRIVATE); }

    static boolean hasBoundSplit(ZipFile base) { return base.getEntry(MARKER) != null; }

    static void requireCurrent(Context c, File base) throws Exception {
        if (!GeneratedGameCache.ready(c, base)) throw new IOException("生成的安装包不完整，请重新生成或恢复安装包");
        SigningIdentity owner = SigningIdentity.open(new File(c.getFilesDir(), "identity"), false);
        GeneratedGameCache.requireOwner(base, owner.certificate);
        File split = IndependentBuild114.splitFor(base);
        if (split != null) GeneratedGameCache.requireOwner(split, owner.certificate);
    }

    static void export(MainActivity a, Uri destination, File base) throws Exception {
        requireCurrent(a, base);
        File split = IndependentBuild114.splitFor(base);
        try (OutputStream out = a.getContentResolver().openOutputStream(destination, "wt")) {
            if (out == null) throw new IOException("无法打开保存位置");
            GameApkArchive.write(out, base, split);
        }
        a.message(split == null ? "游戏 APK 已保存" : "游戏主包和内容包已保存到同一个 .apks 文件");
    }

    static void restore(MainActivity a, Uri uri, File base) throws Exception {
        SigningIdentity id = SigningIdentity.open(a.identity(), false);
        a.checkCertificate(id.certificate.getEncoded());
        File folder = base.getParentFile();
        Files.createDirectories(folder.toPath());
        clearInterrupted(folder);
        File temp = Files.createTempDirectory(folder.toPath(), "set-restore-").toFile();
        try {
            File imported = new File(temp, IndependentBuild114.FILE_NAME);
            boolean archived;
            try (InputStream in = a.getContentResolver().openInputStream(uri)) {
                if (in == null) throw new IOException("读取不到选中的安装包");
                archived = GameApkArchive.read(in, imported);
            }
            Core80.verify(imported, id.certificate);
            File split = IndependentBuild114.splitFor(imported);
            if (archived != (split != null)) throw new IOException("所选安装包与配套内容不匹配");
            if (split != null) Core80.verify(split, id.certificate);
            // Both certificates, the base's recipe and one-to-one split binding must pass before replacing anything.
            verifyRelease(new File(a.getApplicationInfo().sourceDir), imported, id.certificate);
            GeneratedGameCache.prepareActivation(a, imported);
            if (split != null) replace(split, new File(folder, split.getName()));
            replace(imported, base);
            BuildReports81.clear(a);
            GeneratedGameCache.commitPrepared(a);
            cleanupOtherSplits(folder, split == null ? null : split.getName());
            a.message("已恢复生成的安装包，可以点「安装游戏」覆盖安装");
        } finally { removeWork(temp); }
    }

    private static void verifyRelease(File installer, File base, X509Certificate owner) throws Exception {
        try (ZipFile tool = new ZipFile(installer); ZipFile game = new ZipFile(base)) {
            String prefix = "assets/independent114/";
            Properties plan = new Properties();
            try (InputStream in = tool.getInputStream(tool.getEntry(prefix + "patch.properties"))) { plan.load(in); }
            IndependentBuild114.verifyFile(game, IndependentBuild114.ENGINE, plan.getProperty("engineResult"));
            if (plan.getProperty("publisherCatalogSHA256") != null)
                IndependentBuild114.verifyFile(game, IndependentBuild114.CATALOG, plan.getProperty("publisherCatalogSHA256"));
            if ("129".equals(plan.getProperty("localIdentityVersion"))) {
                LocalRegistration129.verify(game,
                    Core80.readAll(tool.getInputStream(tool.getEntry(prefix + "guard-template.bin")), 1024*1024),
                    Core80.readAll(tool.getInputStream(tool.getEntry(prefix + "certificate-envelope.bin")), 1024), owner);
            }
        }
    }

    private static void replace(File from, File to) throws IOException {
        Files.move(from.toPath(), to.toPath(), StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
    }

    static void cleanupAfterBuild(File base) throws Exception {
        File split = IndependentBuild114.splitFor(base);
        cleanupOtherSplits(base.getParentFile(), split == null ? null : split.getName());
    }

    private static void cleanupOtherSplits(File parent, String retained) {
        File[] entries = parent.listFiles();
        if (entries == null) return;
        for (File f : entries) if (f.isFile() && !f.getName().equals(retained)
                && f.getName().matches("crownless_content-[a-f0-9]{64}[.]apk")) f.delete();
    }

    private static void removeWork(File f) {
        File[] children = f.listFiles();
        if (children != null) for (File child : children) if (child.isFile()) child.delete();
        f.delete();
    }

    static void clearInterrupted(File output) {
        File[] entries = output.listFiles();
        if (entries != null) for (File f : entries) if (f.isDirectory() && f.getName().matches("set-restore-[a-zA-Z0-9_-]+")) removeWork(f);
    }

    /** Reports completed copies only; fsync and commit remain mandatory. */
    static final class StageProgress {
        final long total;
        final Core80.Progress callback;
        long copied;
        int last = -1;
        StageProgress(long total, Core80.Progress callback) throws IOException {
            if (total <= 0 || total > 2L * GameApkArchive.APK_LIMIT) throw new IOException("安装包大小无效");
            this.total = total;
            this.callback = callback;
            report();
        }
        void wrote(int count) throws IOException {
            if (count < 0 || count > total - copied) throw new IOException("安装包长度发生变化");
            copied += count;
            report();
        }
        void report() {
            int percent = (int)(copied * 95L / total);
            if (percent == last) return;
            last = percent;
            callback.set("正在准备系统安装：" + (copied / (1024 * 1024)) + " / "
                    + ((total + 1024 * 1024 - 1) / (1024 * 1024)) + " MB", percent);
        }
        void copiedAll() throws IOException {
            if (copied != total) throw new IOException("安装包复制不完整");
            callback.set("正在提交给系统安装…",98);
        }
    }

    private static void stage(PackageInstaller.Session session, String name, File f, StageProgress progress) throws Exception {
        try (OutputStream out = session.openWrite(name, 0, f.length())) {
            GameApkArchive.copyFile(f, new FilterOutputStream(out) {
                @Override public void write(int value) throws IOException {
                    out.write(value);
                    progress.wrote(1);
                }
                @Override public void write(byte[] bytes, int offset, int count) throws IOException {
                    out.write(bytes, offset, count);
                    progress.wrote(count);
                }
            });
            session.fsync(out);
        }
    }

    static void install(MainActivity a, File base, File split) throws Exception {
        SigningIdentity owner = SigningIdentity.open(a.identity(), false);
        a.checkCertificate(owner.certificate.getEncoded());
        GeneratedGameCache.requireOwner(base, owner.certificate);
        GeneratedGameCache.requireOwner(split, owner.certificate);
        PackageInstaller manager = a.getPackageManager().getPackageInstaller();
        SharedPreferences result = state(a);
        PackageInstaller.SessionParams params = new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL);
        params.setAppPackageName(Core80.GAME);
        params.setSize(base.length() + split.length());
        if (Build.VERSION.SDK_INT >= 31) params.setRequireUserAction(PackageInstaller.SessionParams.USER_ACTION_REQUIRED);
        int sid = InstallSessions.create(a, params, result);
        boolean submitted = false;
        try (PackageInstaller.Session session = manager.openSession(sid)) {
            InstallSessions.markStaging(result, sid);
            StageProgress progress = new StageProgress(base.length() + split.length(), a::progress);
            stage(session, GameApkArchive.BASE, base, progress);
            stage(session, GameApkArchive.SPLIT, split, progress);
            progress.copiedAll();
            Intent target = new Intent(a, ContentInstallResult107.class).setAction(a.getPackageName() + RESULT).putExtra("submitted_session", sid);
            int flags = PendingIntent.FLAG_UPDATE_CURRENT;
            if (Build.VERSION.SDK_INT >= 31) flags |= PendingIntent.FLAG_MUTABLE;
            PendingIntent callback = PendingIntent.getBroadcast(a, sid, target, flags);
            session.commit(callback.getIntentSender());
            submitted = true;
            InstallSessions.markSubmitted(result, sid);
            a.progress("等待系统安装确认…",100);
        } finally {
            if (!submitted) {
                InstallSessions.abandon(a, result, sid);
            }
        }
    }

    static void result(Context c, Intent in) {
        if (!(c.getPackageName() + RESULT).equals(in.getAction())) return;
        InstallSessions.result(c, state(c), in, "Crownless 安装完成", "已取消安装", "游戏安装失败");
    }
}
