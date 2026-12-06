package cn.lucian.ananke.game;

import android.app.ActivityManager;
import android.content.ContentProvider;
import android.content.ContentValues;
import android.content.Context;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.content.pm.SigningInfo;
import android.database.Cursor;
import android.net.Uri;
import android.os.Binder;
import android.os.Build;
import android.os.Bundle;
import android.os.ParcelFileDescriptor;
import android.os.Process;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.security.MessageDigest;
import java.util.List;
import java.util.Locale;

/**
 * Isolated save transfer ContentProvider hosted in :ananke_savebridge.
 * Allows official ANANKE Installer (or same-signed packages) to inspect, backup, export, import,
 * and roll back ANANKE / Purgatory saves safely across Android 8-15 scoped storage boundaries.
 */
public final class AnankeSaveBridgeProvider extends ContentProvider {
    public static final String AUTHORITY = "cn.lucian.ananke.game.savebridge";
    public static final String INSTALLER_PACKAGE = "cn.lucian.ananke.installer";
    public static final String INSTALLER_CERT_SHA256 =
            "bf3ccdb52dfd62f084c82d55690aa3fac7f4712cf45f2690e2284432c8609729";

    static final Object LOCK = new Object();

    @Override
    public boolean onCreate() {
        return true;
    }

    @Override
    public Cursor query(Uri uri, String[] projection, String selection, String[] selectionArgs, String sortOrder) {
        admit();
        return null;
    }

    @Override
    public String getType(Uri uri) {
        admit();
        return "application/octet-stream";
    }

    @Override
    public Uri insert(Uri uri, ContentValues values) {
        admit();
        throw new UnsupportedOperationException("Insert not supported");
    }

    @Override
    public int delete(Uri uri, String selection, String[] selectionArgs) {
        admit();
        throw new UnsupportedOperationException("Delete not supported");
    }

    @Override
    public int update(Uri uri, ContentValues values, String selection, String[] selectionArgs) {
        admit();
        throw new UnsupportedOperationException("Update not supported");
    }

    private void admit() {
        Context ctx = getContext();
        if (ctx == null) {
            throw new SecurityException("ANANKE save channel: context unavailable");
        }
        int callingUid = Binder.getCallingUid();
        if (callingUid == Process.myUid()) {
            return;
        }
        PackageManager pm = ctx.getPackageManager();
        if (pm.checkSignatures(callingUid, Process.myUid()) == PackageManager.SIGNATURE_MATCH) {
            return;
        }
        String[] pkgs = pm.getPackagesForUid(callingUid);
        if (pkgs != null) {
            for (String pkg : pkgs) {
                if (INSTALLER_PACKAGE.equals(pkg) && isOfficialInstaller(pm, pkg)) {
                    return;
                }
            }
        }
        throw new SecurityException("ANANKE save channel: caller not allowed (uid=" + callingUid + ")");
    }

    static boolean isCallerTrustedPackage(Context ctx, String callerPkg) {
        if (ctx == null || callerPkg == null || callerPkg.isEmpty()) {
            return false;
        }
        if (ctx.getPackageName().equals(callerPkg)) {
            return true;
        }
        PackageManager pm = ctx.getPackageManager();
        if (pm.checkSignatures(ctx.getPackageName(), callerPkg) == PackageManager.SIGNATURE_MATCH) {
            return true;
        }
        return INSTALLER_PACKAGE.equals(callerPkg) && isOfficialInstaller(pm, callerPkg);
    }

    @SuppressWarnings("deprecation")
    static boolean isOfficialInstaller(PackageManager pm, String pkg) {
        try {
            Signature[] sigs;
            if (Build.VERSION.SDK_INT >= 28) {
                SigningInfo si = pm.getPackageInfo(pkg, PackageManager.GET_SIGNING_CERTIFICATES).signingInfo;
                if (si == null || si.hasMultipleSigners()) {
                    return false;
                }
                sigs = si.getApkContentsSigners();
            } else {
                sigs = pm.getPackageInfo(pkg, PackageManager.GET_SIGNATURES).signatures;
            }
            if (sigs == null || sigs.length != 1) {
                return false;
            }
            byte[] dig = MessageDigest.getInstance("SHA-256").digest(sigs[0].toByteArray());
            return INSTALLER_CERT_SHA256.equals(toHexLower(dig));
        } catch (Throwable ignored) {
            return false;
        }
    }

    private static String toHexLower(byte[] bytes) {
        StringBuilder sb = new StringBuilder(bytes.length * 2);
        for (byte b : bytes) {
            sb.append(String.format(Locale.ROOT, "%02x", b & 0xff));
        }
        return sb.toString();
    }

    static File bridgeWorkDir(Context ctx) {
        File dir = new File(ctx.getFilesDir(), AnankeSaveValidator.BRIDGE_WORK_DIR);
        if (!dir.exists()) {
            dir.mkdirs();
        }
        return dir;
    }

    static File incomingFile(Context ctx) {
        return new File(bridgeWorkDir(ctx), "incoming.bin");
    }

    static File resolveSaveDir(Context ctx) {
        String dataDirStr = ctx.getApplicationInfo() != null ? ctx.getApplicationInfo().dataDir : null;
        File dataDir = dataDirStr != null ? new File(dataDirStr) : null;
        return AnankeSaveValidator.resolveGameSaveDir(ctx.getFilesDir(), dataDir, ctx.getExternalFilesDir(null));
    }

    static void stopGameProcesses(Context ctx) throws IOException {
        ActivityManager am = (ActivityManager) ctx.getSystemService(Context.ACTIVITY_SERVICE);
        if (am == null) {
            return;
        }
        int myPid = Process.myPid();
        int myUid = Process.myUid();
        for (int attempt = 0; attempt < 15; attempt++) {
            boolean foundOther = false;
            List<ActivityManager.RunningAppProcessInfo> procs = am.getRunningAppProcesses();
            if (procs != null) {
                for (ActivityManager.RunningAppProcessInfo info : procs) {
                    if (info.uid == myUid && info.pid != myPid) {
                        Process.killProcess(info.pid);
                        foundOther = true;
                    }
                }
            }
            if (!foundOther) {
                return;
            }
            try {
                Thread.sleep(100L);
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
                break;
            }
        }
        throw new IOException("未能关闭正在运行的 ANANKE 游戏进程，请先从最近任务划掉 ANANKE 后再试。");
    }

    @Override
    public ParcelFileDescriptor openFile(Uri uri, String mode) throws FileNotFoundException {
        admit();
        Context ctx = getContext();
        if (ctx == null || uri == null || mode == null) {
            throw new FileNotFoundException("Invalid bridge openFile request");
        }
        long idToken = Binder.clearCallingIdentity();
        try {
            String path = uri.getLastPathSegment();
            if ("incoming".equals(path) && (mode.contains("w"))) {
                File f = incomingFile(ctx);
                if (f.exists()) {
                    f.delete();
                }
                return ParcelFileDescriptor.open(
                        f,
                        ParcelFileDescriptor.MODE_CREATE
                                | ParcelFileDescriptor.MODE_TRUNCATE
                                | ParcelFileDescriptor.MODE_WRITE_ONLY);
            }
            if ("export".equals(path) && "r".equals(mode)) {
                synchronized (LOCK) {
                    File saveDir = resolveSaveDir(ctx);
                    File exportTarget = new File(bridgeWorkDir(ctx), "export.zip");
                    File tmp = new File(bridgeWorkDir(ctx), "export-" + System.nanoTime() + ".tmp");
                    try (FileOutputStream fos = new FileOutputStream(tmp)) {
                        AnankeSaveValidator.exportZip(saveDir, fos);
                        fos.getFD().sync();
                    } catch (IOException e) {
                        tmp.delete();
                        FileNotFoundException fnf = new FileNotFoundException(e.getMessage());
                        fnf.initCause(e);
                        throw fnf;
                    }
                    if (exportTarget.exists()) {
                        exportTarget.delete();
                    }
                    if (!tmp.renameTo(exportTarget)) {
                        tmp.delete();
                        throw new FileNotFoundException("无法生成导出压缩包");
                    }
                    return ParcelFileDescriptor.open(exportTarget, ParcelFileDescriptor.MODE_READ_ONLY);
                }
            }
            throw new FileNotFoundException("Unknown save bridge path or mode: " + path + " (" + mode + ")");
        } finally {
            Binder.restoreCallingIdentity(idToken);
        }
    }

    @Override
    public Bundle call(String method, String arg, Bundle extras) {
        admit();
        Context ctx = getContext();
        Bundle result = new Bundle();
        if (ctx == null) {
            result.putBoolean("ok", false);
            result.putString("message", "游戏上下文不可用");
            return result;
        }
        long idToken = Binder.clearCallingIdentity();
        try {
            synchronized (LOCK) {
                File saveDir = resolveSaveDir(ctx);
                if ("status".equals(method)) {
                    boolean hasSave = new File(saveDir, AnankeSaveValidator.HQ).isFile();
                    boolean hasRollback = AnankeSaveValidator.hasPreImportSnapshot(saveDir);
                    result.putBoolean("ok", true);
                    result.putBoolean("hasSave", hasSave);
                    result.putBoolean("hasRollback", hasRollback);
                    result.putString("message", AnankeSaveValidator.readSummary(saveDir));
                    return result;
                }
                if ("import".equals(method)) {
                    File incoming = incomingFile(ctx);
                    try {
                        if (!incoming.isFile()) {
                            throw new IOException("未收到待导入的存档数据，请重新选择存档。");
                        }
                        stopGameProcesses(ctx);
                        try (FileInputStream fis = new FileInputStream(incoming)) {
                            String msg = AnankeSaveValidator.importAtomic(saveDir, fis, "incoming");
                            result.putBoolean("ok", true);
                            result.putString("message", msg);
                        }
                    } finally {
                        incoming.delete();
                    }
                    return result;
                }
                if ("restore".equals(method)) {
                    stopGameProcesses(ctx);
                    String msg = AnankeSaveValidator.restorePreImportSnapshot(saveDir);
                    result.putBoolean("ok", true);
                    result.putString("message", msg);
                    return result;
                }
                throw new IOException("不支持的存档桥接操作 (" + method + ")，请将 ANANKE 与 Installer 更新至同一版本。");
            }
        } catch (Throwable t) {
            result.putBoolean("ok", false);
            result.putString("message", t.getMessage() != null ? t.getMessage() : t.getClass().getSimpleName());
            return result;
        } finally {
            Binder.restoreCallingIdentity(idToken);
        }
    }
}
