package cn.lucian.ananke.game;

import android.app.Activity;
import android.app.Application;
import android.app.Fragment;
import android.app.FragmentManager;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.os.Bundle;
import android.provider.OpenableColumns;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.InputStream;
import java.io.OutputStream;
import java.lang.reflect.Field;
import java.lang.reflect.Method;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.Locale;
import java.util.Map;

/**
 * Android SAF bridge hosted inside classes7.dex for native "本地存档" modal.
 * Zero AlertDialog, zero hardcoded /Android/data/ paths: uses system SAF document pickers directly.
 */
public final class AnankeSaveSafBridge {
    private static final int REQ_EXPORT_ZIP = 7101;
    private static final int REQ_BACKUP_THEN_IMPORT = 7102;
    private static final int REQ_PICK_IMPORT_FILE = 7103;
    private static final String FRAG_TAG = "ananke.saf.bridge7";

    private static volatile String pendingStatus = "";
    private static volatile boolean opBusy = false;

    private AnankeSaveSafBridge() {}

    static Application currentApplication() throws Exception {
        Class<?> at = Class.forName("android.app.ActivityThread");
        Method m = at.getMethod("currentApplication");
        return (Application) m.invoke(null);
    }

    static Activity currentActivity() {
        try {
            Class<?> atClass = Class.forName("android.app.ActivityThread");
            Object thread = atClass.getMethod("currentActivityThread").invoke(null);
            if (thread == null) return null;
            Field activitiesField = atClass.getDeclaredField("mActivities");
            activitiesField.setAccessible(true);
            Map<?, ?> activities = (Map<?, ?>) activitiesField.get(thread);
            if (activities == null) return null;
            Activity fallback = null;
            for (Object record : activities.values()) {
                Class<?> recClass = record.getClass();
                Field actField = recClass.getDeclaredField("activity");
                actField.setAccessible(true);
                Activity act = (Activity) actField.get(record);
                if (act == null || act.isFinishing()) continue;
                Field pausedField = recClass.getDeclaredField("paused");
                pausedField.setAccessible(true);
                if (!pausedField.getBoolean(record)) {
                    return act;
                }
                fallback = act;
            }
            return fallback;
        } catch (Throwable ignored) {
            return null;
        }
    }

    static File resolveFilesDir() {
        try {
            Activity act = currentActivity();
            if (act != null) return act.getFilesDir();
            Application app = currentApplication();
            if (app != null) return app.getFilesDir();
        } catch (Throwable ignored) {}
        return null;
    }

    public static String readSummary() {
        try {
            return AnankeSaveValidator.readSummary(resolveFilesDir());
        } catch (Throwable t) {
            return "时间：读取异常\n状态：" + t.getMessage();
        }
    }

    public static String pollStatus() {
        String s = pendingStatus;
        if (s != null && !s.isEmpty()) {
            pendingStatus = "";
            return s;
        }
        return "";
    }

    public static void startExport() {
        launchSafFlow(REQ_EXPORT_ZIP);
    }

    public static void startBackupThenImport() {
        launchSafFlow(REQ_BACKUP_THEN_IMPORT);
    }

    public static void startDirectImport() {
        launchSafFlow(REQ_PICK_IMPORT_FILE);
    }

    public static void requestRestart() {
        final Activity act = currentActivity();
        if (act == null) {
            android.os.Process.killProcess(android.os.Process.myPid());
            return;
        }
        act.runOnUiThread(() -> {
            try {
                Intent launch = act.getPackageManager().getLaunchIntentForPackage(act.getPackageName());
                if (launch != null) {
                    launch.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK);
                    act.startActivity(launch);
                }
            } catch (Throwable ignored) {}
            act.finishAffinity();
            android.os.Process.killProcess(android.os.Process.myPid());
        });
    }

    private static void launchSafFlow(final int reqCode) {
        if (opBusy) {
            pendingStatus = "ERR|当前已有存档操作正在进行，请稍候完成";
            return;
        }
        final Activity act = currentActivity();
        if (act == null) {
            pendingStatus = "ERR|未能获取当前活动窗口，无法打开系统文件选择器";
            return;
        }
        pendingStatus = "";
        opBusy = true;
        act.runOnUiThread(() -> {
            try {
                FragmentManager fm = act.getFragmentManager();
                Fragment existing = fm.findFragmentByTag(FRAG_TAG);
                SafWorkerFragment frag;
                if (existing instanceof SafWorkerFragment) {
                    frag = (SafWorkerFragment) existing;
                } else {
                    frag = new SafWorkerFragment();
                    fm.beginTransaction().add(frag, FRAG_TAG).commitAllowingStateLoss();
                    fm.executePendingTransactions();
                }
                frag.dispatchRequest(reqCode);
            } catch (Throwable t) {
                opBusy = false;
                pendingStatus = "ERR|无法拉起系统文件选择器：" + t.getMessage();
            }
        });
    }

    @SuppressWarnings("deprecation")
    public static final class SafWorkerFragment extends Fragment {
        @Override
        public void onCreate(Bundle savedInstanceState) {
            super.onCreate(savedInstanceState);
            setRetainInstance(true);
        }

        void dispatchRequest(int reqCode) {
            String ts = new SimpleDateFormat("yyyyMMdd-HHmm", Locale.US).format(new Date());
            Intent intent;
            if (reqCode == REQ_EXPORT_ZIP) {
                intent = new Intent(Intent.ACTION_CREATE_DOCUMENT);
                intent.addCategory(Intent.CATEGORY_OPENABLE);
                intent.setType("application/zip");
                intent.putExtra(Intent.EXTRA_TITLE, "ANANKE-Save-" + ts + ".zip");
            } else if (reqCode == REQ_BACKUP_THEN_IMPORT) {
                intent = new Intent(Intent.ACTION_CREATE_DOCUMENT);
                intent.addCategory(Intent.CATEGORY_OPENABLE);
                intent.setType("application/zip");
                intent.putExtra(Intent.EXTRA_TITLE, "ANANKE-Backup-" + ts + ".zip");
            } else {
                intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                intent.addCategory(Intent.CATEGORY_OPENABLE);
                intent.setType("*/*");
                intent.putExtra(Intent.EXTRA_MIME_TYPES, new String[]{
                        "application/zip", "application/json", "application/octet-stream", "*/*"
                });
            }
            startActivityForResult(intent, reqCode);
        }

        @Override
        public void onActivityResult(final int requestCode, final int resultCode, final Intent data) {
            super.onActivityResult(requestCode, resultCode, data);
            final Activity act = getActivity();
            if (resultCode != Activity.RESULT_OK || data == null || data.getData() == null) {
                opBusy = false;
                pendingStatus = "CANCEL|已取消操作，当前存档未作任何修改。";
                return;
            }
            final Uri uri = data.getData();
            final File filesDir = act != null ? act.getFilesDir() : resolveFilesDir();
            if (filesDir == null || act == null) {
                opBusy = false;
                pendingStatus = "ERR|无法定位应用私有存档目录";
                return;
            }
            new Thread(() -> handleUriResult(act, filesDir, requestCode, uri), "ananke-saf-io").start();
        }

        private void handleUriResult(Activity act, File filesDir, int requestCode, Uri uri) {
            try {
                if (requestCode == REQ_EXPORT_ZIP) {
                    ByteArrayOutputStream buf = new ByteArrayOutputStream();
                    int count = AnankeSaveValidator.exportZip(filesDir, buf);
                    try (OutputStream out = act.getContentResolver().openOutputStream(uri, "wt")) {
                        if (out == null) throw new java.io.IOException("无法写入所选导出位置");
                        out.write(buf.toByteArray());
                    }
                    opBusy = false;
                    pendingStatus = "OK_EXPORT|已提取 " + count + " 个存档文件至：" + queryName(act, uri);
                    return;
                }
                if (requestCode == REQ_BACKUP_THEN_IMPORT) {
                    ByteArrayOutputStream buf = new ByteArrayOutputStream();
                    int count = AnankeSaveValidator.exportZip(filesDir, buf);
                    try (OutputStream out = act.getContentResolver().openOutputStream(uri, "wt")) {
                        if (out == null) throw new java.io.IOException("无法写入备份路径");
                        out.write(buf.toByteArray());
                    }
                    act.runOnUiThread(() -> {
                        try {
                            dispatchRequest(REQ_PICK_IMPORT_FILE);
                        } catch (Throwable t) {
                            opBusy = false;
                            pendingStatus = "ERR|已备份(" + count + " 文件)，但打开导入选择器失败：" + t.getMessage();
                        }
                    });
                    return;
                }
                if (requestCode == REQ_PICK_IMPORT_FILE) {
                    String name = queryName(act, uri);
                    try (InputStream in = act.getContentResolver().openInputStream(uri)) {
                        if (in == null) throw new java.io.IOException("无法读取所选存档文件");
                        String summary = AnankeSaveValidator.importAtomic(filesDir, in, name);
                        opBusy = false;
                        pendingStatus = "OK_IMPORT|" + summary + "\n请点击「立即重载」生效。";
                    }
                }
            } catch (Throwable t) {
                opBusy = false;
                String msg = t.getMessage() != null ? t.getMessage() : t.getClass().getSimpleName();
                pendingStatus = "ERR|" + msg + "（原有本地存档已自动回滚保护）";
            }
        }

        private static String queryName(Activity act, Uri uri) {
            try (Cursor c = act.getContentResolver().query(uri, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) {
                if (c != null && c.moveToFirst()) {
                    String n = c.getString(0);
                    if (n != null && !n.isEmpty()) return n;
                }
            } catch (Throwable ignored) {}
            String seg = uri.getLastPathSegment();
            return seg != null ? seg : "selected_save";
        }
    }
}
