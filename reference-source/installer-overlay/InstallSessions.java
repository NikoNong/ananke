package cn.lucian.ttzl.workbench;

import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageInstaller;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.view.View;
import android.widget.Toast;
import java.io.IOException;
import java.lang.ref.WeakReference;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Map;
import java.util.Set;
import java.util.WeakHashMap;

/** Owns staging, pending system confirmation and terminal install results across windows. */
final class InstallSessions {
    private static final String[] PREFS = {
        "game_set_install", "content_install107", "diagnostics_update131"
    };
    private static final Set<Integer> LIVE = new HashSet<>();
    private static final Set<Integer> FINISHED = new HashSet<>();
    private static final Map<Integer, Intent> CONFIRM = new HashMap<>();
    private static final Map<MainActivity, Boolean> RESUMED = new WeakHashMap<>();
    private static final Handler MAIN = new Handler(Looper.getMainLooper());
    private static WeakReference<MainActivity> foreground = new WeakReference<>(null);
    private static boolean watching;

    private InstallSessions() {}

    private static boolean ours(Context context, PackageInstaller.SessionInfo info) {
        return info != null && Core80.GAME.equals(info.getAppPackageName())
            && context.getPackageName().equals(info.getInstallerPackageName());
    }

    private static boolean unsubmitted(PackageInstaller.SessionInfo info) {
        try {
            return !info.isSealed() && (Build.VERSION.SDK_INT < 29 || !info.isCommitted());
        } catch (RuntimeException | NoSuchMethodError unavailable) {
            return false;
        }
    }

    private static SharedPreferences prefs(Context c, String name) {
        return c.getSharedPreferences(name, Context.MODE_PRIVATE);
    }

    private static SharedPreferences recorded(Context c, int id) {
        for (String name : PREFS) {
            SharedPreferences p = prefs(c, name);
            if (p.getInt("session", -1) == id) return p;
        }
        return null;
    }

    private static boolean finished(Context c, int id) {
        if (FINISHED.contains(id)) return true;
        for (String name : PREFS) {
            SharedPreferences p = prefs(c, name);
            if (p.getInt("finished_session", -1) == id && p.getInt("session", -1) != id) return true;
        }
        return false;
    }

    private static PackageInstaller.SessionInfo pending(Context c) {
        PackageInstaller.SessionInfo idle = null;
        for (PackageInstaller.SessionInfo info : c.getPackageManager().getPackageInstaller().getMySessions()) {
            if (!ours(c, info) || finished(c, info.getSessionId())) continue;
            // Multiple old sessions may exist; never resume an idle one beside an active install.
            if (LIVE.contains(info.getSessionId()) || info.isActive()) return info;
            if (idle == null) idle = info;
        }
        return idle;
    }

    private static void clearAll(Context context, int id) {
        for (String name : PREFS) clear(prefs(context, name), id);
    }

    static synchronized void clear(SharedPreferences prefs, int id) {
        LIVE.remove(id);
        CONFIRM.remove(id);
        if (prefs.getInt("session", -1) == id)
            prefs.edit().remove("session").remove("phase").remove("confirmation")
                .remove("confirmation_launched").commit();
    }

    /** PackageInstaller callbacks also cover a lost/delayed result broadcast. */
    private static synchronized void watch(Context context) {
        if (watching) return;
        final Context c = context.getApplicationContext();
        c.getPackageManager().getPackageInstaller().registerSessionCallback(
            new PackageInstaller.SessionCallback() {
                @Override public void onCreated(int id) {}
                @Override public void onBadgingChanged(int id) {}
                @Override public void onProgressChanged(int id, float value) { changed(c, id); }
                @Override public void onActiveChanged(int id, boolean active) { changed(c, id); }
                @Override public void onFinished(int id, boolean success) {
                    synchronized (InstallSessions.class) {
                        SharedPreferences p = recorded(c, id);
                        if (p == null) return;
                        finish(p, id, success ? "安装完成" : "安装未完成，可以重试", true);
                    }
                    MainActivity.currentUi(a -> { if (!MainActivity.BUSY.get()) deliverResult(c); });
                    refresh();
                }
            }, MAIN);
        watching = true;
    }

    private static void changed(Context c, int id) {
        synchronized (InstallSessions.class) {
            if (recorded(c, id) == null) return;
        }
        refresh();
    }

    private static void refresh() {
        MainActivity.currentUi(a -> { if (!MainActivity.BUSY.get()) { decorate(a); a.refreshReady(); } });
    }

    static synchronized void reconcile(Context context) throws IOException {
        watch(context);
        PackageInstaller manager = context.getPackageManager().getPackageInstaller();
        for (PackageInstaller.SessionInfo info : manager.getMySessions()) {
            int id = info.getSessionId();
            if (!ours(context, info) || LIVE.contains(id) || !unsubmitted(info)) continue;
            // Only an orphan which was never submitted may be discarded. An inactive sealed
            // session can be waiting for confirmation, so inactivity/time alone is not failure.
            try { manager.abandonSession(id); }
            catch (SecurityException | IllegalStateException | IllegalArgumentException failure) {
                if (manager.getSessionInfo(id) != null)
                    throw new IOException("上次安装暂时无法清理，请稍后重试", failure);
            }
            clearAll(context, id);
        }
        for (String name : PREFS) {
            SharedPreferences p = prefs(context, name);
            int id = p.getInt("session", -1);
            if (id >= 0 && !LIVE.contains(id) && manager.getSessionInfo(id) == null)
                finish(p, id, "上次安装已结束，可以重新安装", true);
        }
    }

    static synchronized int create(Context context, PackageInstaller.SessionParams params,
                                   SharedPreferences prefs) throws IOException {
        reconcile(context);
        PackageInstaller manager = context.getPackageManager().getPackageInstaller();
        for (PackageInstaller.SessionInfo info : manager.getMySessions()) {
            if (ours(context, info) && !finished(context, info.getSessionId())) throw new IOException(info.isActive()
                ? "Android 正在安装游戏，请等待系统完成"
                : "安装还在等待系统确认，请点「继续安装」");
        }
        int id = manager.createSession(params);
        LIVE.add(id);
        FINISHED.remove(id);
        try {
            if (!prefs.edit().putInt("session", id).putString("phase", "created")
                    .remove("result").remove("finished_session").remove("provisional_result")
                    .remove("confirmation").remove("confirmation_launched").commit())
                throw new IOException("无法记录游戏安装状态");
            return id;
        } catch (IOException | RuntimeException failure) {
            abandon(context, prefs, id);
            throw failure;
        }
    }

    static synchronized void markStaging(SharedPreferences prefs, int id) throws IOException {
        if (prefs.getInt("session", -1) != id
                || !prefs.edit().putString("phase", "staging").commit())
            throw new IOException("无法记录游戏安装状态");
    }

    static synchronized void markSubmitted(SharedPreferences prefs, int id) {
        LIVE.remove(id);
        // The pending/terminal callback can arrive before commit() returns. Do not overwrite it.
        if (prefs.getInt("session", -1) == id && !"confirmation".equals(prefs.getString("phase", "")))
            prefs.edit().putString("phase", "submitted").commit();
    }

    static synchronized void abandon(Context context, SharedPreferences prefs, int id) {
        LIVE.remove(id);
        PackageInstaller manager = context.getPackageManager().getPackageInstaller();
        PackageInstaller.SessionInfo info = manager.getSessionInfo(id);
        if (info == null) { clear(prefs, id); return; }
        if (!ours(context, info) || !unsubmitted(info)) return;
        try { manager.abandonSession(id); }
        catch (SecurityException | IllegalStateException | IllegalArgumentException ignored) {
            if (manager.getSessionInfo(id) != null) return;
        }
        clear(prefs, id);
    }

    private static boolean finish(SharedPreferences p, int id, String text, boolean provisional) {
        int current = p.getInt("session", -1);
        boolean replaceFallback = current < 0 && p.getInt("finished_session", -1) == id
                && p.getBoolean("provisional_result", false) && !provisional;
        if (current != id && !replaceFallback) return false;
        clear(p, id);
        FINISHED.add(id);
        p.edit().putInt("finished_session", id).putBoolean("provisional_result", provisional)
            .putString("result", text).commit();
        return true;
    }

    static void result(Context c, SharedPreferences p, Intent in,
                       String success, String canceled, String failure) {
        int id = in.getIntExtra("submitted_session", -1);
        if (id < 0 || id != in.getIntExtra(PackageInstaller.EXTRA_SESSION_ID, id)) return;
        int status = in.getIntExtra(PackageInstaller.EXTRA_STATUS, PackageInstaller.STATUS_FAILURE);
        String text;
        synchronized (InstallSessions.class) {
            if (status == PackageInstaller.STATUS_PENDING_USER_ACTION) {
                if (p.getInt("session", -1) != id) return;
                Intent confirm = in.getParcelableExtra(Intent.EXTRA_INTENT);
                SharedPreferences.Editor edit = p.edit().putString("phase", "confirmation")
                    .putBoolean("confirmation_launched", false);
                // Keep the original extras (including any vendor Parcelables/Binder objects).
                // Intent.toUri loses those; after process death request a fresh system callback.
                edit.remove("confirmation");
                if (confirm != null) CONFIRM.put(id, new Intent(confirm));
                else CONFIRM.remove(id);
                edit.commit();
                LIVE.remove(id);
                MainActivity a = foreground.get();
                if (a != null && !a.isDestroyed()) launchConfirmation(a, p, id);
                refresh();
                return;
            }
            text = status == PackageInstaller.STATUS_SUCCESS ? success
                : status == PackageInstaller.STATUS_FAILURE_ABORTED ? canceled
                : failure + "（" + status + "）";
            if (!finish(p, id, text, false)) return;
        }
        Toast.makeText(c, text, Toast.LENGTH_LONG).show();
        MainActivity.currentUi(a -> { if (!MainActivity.BUSY.get()) a.message(text); });
        refresh();
    }

    /** Use the live foreground Activity; background receiver launches may be silently blocked. */
    private static boolean launchConfirmation(MainActivity a, SharedPreferences p, int id) {
        if (foreground.get() != a || a.isDestroyed()) return false;
        Intent confirm = CONFIRM.get(id);
        if (confirm == null) return false;
        try {
            p.edit().putBoolean("confirmation_launched", true).commit();
            a.startActivity(new Intent(confirm));
            a.message("等待 Android 安装确认；返回后可点「继续安装」重新打开");
            return true;
        } catch (android.content.ActivityNotFoundException | SecurityException failure) {
            p.edit().putBoolean("confirmation_launched", false).commit();
            a.message("系统确认窗口暂时未打开，请点「继续安装」重试");
            return false;
        }
    }

    static synchronized boolean hasPending(Context c) {
        try {
            return pending(c) != null;
        } catch (RuntimeException ignored) {
            for (String name : PREFS) if (prefs(c, name).getInt("session", -1) >= 0) return true;
        }
        return false;
    }

    /** Explicit retry resumes the same inactive sealed session instead of staging another APK. */
    static synchronized boolean resumeExisting(MainActivity a) throws IOException {
        if (RESUMED.containsKey(a)) foreground = new WeakReference<>(a);
        reconcile(a);
        PackageInstaller manager = a.getPackageManager().getPackageInstaller();
        PackageInstaller.SessionInfo info = pending(a);
        if (info != null) {
            int id = info.getSessionId();
            if (LIVE.contains(id) || info.isActive()) {
                a.message("Android 正在安装游戏，请等待系统完成");
                return true;
            }
            SharedPreferences p = recorded(a, id);
            if (p == null) {
                p = prefs(a, PREFS[0]);
                if (!p.edit().putInt("session", id).putString("phase", "submitted").commit())
                    throw new IOException("无法恢复游戏安装状态");
            }
            final SharedPreferences pending = p;
            if (CONFIRM.containsKey(id)) {
                MAIN.post(() -> {
                    synchronized (InstallSessions.class) {
                        MainActivity current = foreground.get();
                        PackageInstaller.SessionInfo latest = manager.getSessionInfo(id);
                        if (current != null && ours(current, latest) && !latest.isActive()
                                && pending.getInt("session", -1) == id)
                            launchConfirmation(current, pending, id);
                    }
                });
                return true;
            }
            // After process death (and on older releases), ask Android for a fresh confirmation
            // including all vendor extras. Retry only a known sealed/committed, inactive session.
            boolean submitted;
            try { submitted = info.isSealed() || (Build.VERSION.SDK_INT >= 29 && info.isCommitted()); }
            catch (RuntimeException | NoSuchMethodError unknown) { submitted = false; }
            if (!submitted) { a.message("系统暂时无法确认安装状态，请稍后重试"); return true; }
            String action = a.getPackageName() + GameInstallSet.RESULT;
            Class<?> receiver = ContentInstallResult107.class;
            if (p == prefs(a, PREFS[1])) action = a.getPackageName() + ".CONTENT_RESULT";
            if (p == prefs(a, PREFS[2])) { action = a.getPackageName() + ".DIAGNOSTIC_RESULT"; receiver = DiagnosticInstallResult131.class; }
            Intent target = new Intent(a, receiver).setAction(action).putExtra("submitted_session", id);
            int flags = PendingIntent.FLAG_UPDATE_CURRENT;
            if (Build.VERSION.SDK_INT >= 31) flags |= PendingIntent.FLAG_MUTABLE;
            try (PackageInstaller.Session session = manager.openSession(id)) {
                session.commit(PendingIntent.getBroadcast(a, id, target, flags).getIntentSender());
                markSubmitted(p, id);
                a.message("正在恢复 Android 安装确认…");
            } catch (IOException | RuntimeException failure) {
                if (manager.getSessionInfo(id) == null) { clear(p, id); return false; }
                throw new IOException("系统安装尚未结束，请返回安装窗口继续", failure);
            }
            return true;
        }
        return false;
    }

    static synchronized void resumed(MainActivity a) {
        RESUMED.put(a, true);
        foreground = new WeakReference<>(a);
        MainActivity.WORK.execute(() -> {
            try { reconcile(a); }
            catch (Exception failure) { a.message(a.error(failure)); }
            MAIN.post(() -> {
                synchronized (InstallSessions.class) {
                    MainActivity current = foreground.get();
                    if (current == null || current.isDestroyed() || MainActivity.BUSY.get()) return;
                    deliverResult(current);
                    decorate(current);
                    for (String name : PREFS) {
                        SharedPreferences p = prefs(current, name);
                        int id = p.getInt("session", -1);
                        if (id < 0) continue;
                        PackageInstaller.SessionInfo info = current.getPackageManager().getPackageInstaller().getSessionInfo(id);
                        if (ours(current, info) && !info.isActive()
                                && "confirmation".equals(p.getString("phase", ""))
                                && !p.getBoolean("confirmation_launched", false)) {
                            launchConfirmation(current, p, id);
                            break;
                        }
                    }
                }
            });
        });
    }

    private static void deliverResult(Context c) {
        for (String name : PREFS) {
            SharedPreferences p = prefs(c, name);
            String text = p.getString("result", null);
            if (text != null) {
                p.edit().remove("result").apply();
                MainActivity.currentUi(a -> { if (!MainActivity.BUSY.get()) a.message(text); });
            }
        }
    }

    static synchronized void paused(MainActivity a) {
        RESUMED.remove(a);
        if (foreground.get() == a) {
            foreground = new WeakReference<>(null);
            for (MainActivity visible : RESUMED.keySet()) {
                if (!visible.isDestroyed()) { foreground = new WeakReference<>(visible); break; }
            }
        }
    }

    /** UI is derived from Android's live state; it is not a persisted in-progress boolean. */
    static synchronized void decorate(MainActivity a) {
        if (MainActivity.BUSY.get()) return;
        a.ui.install.setText("安装游戏");
        a.ui.install.setEnabled(true);
        try {
            PackageInstaller.SessionInfo info = pending(a);
            if (info != null) {
                boolean active = LIVE.contains(info.getSessionId()) || info.isActive();
                a.ui.install.setVisibility(View.VISIBLE);
                a.ui.install.setText(active ? "系统正在安装…" : "继续安装");
                a.ui.install.setEnabled(!active);
                if (active) a.progress("Android 正在安装游戏，请等待系统完成", Math.min(99, Math.max(0, (int)(info.getProgress() * 100))));
                else a.message("安装等待系统确认，点「继续安装」可重新打开");
                return;
            }
        } catch (RuntimeException ignored) { /* A later resume can refresh a restarting service. */ }
    }
}
