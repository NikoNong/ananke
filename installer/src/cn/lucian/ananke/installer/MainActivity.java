package cn.lucian.ananke.installer;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.ProviderInfo;
import android.content.pm.Signature;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.DeadObjectException;
import android.os.Handler;
import android.os.Looper;
import android.os.StatFs;
import android.provider.DocumentsContract;
import android.provider.Settings;
import android.util.Base64;
import android.util.Log;
import android.view.WindowManager;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.lang.ref.WeakReference;
import java.security.MessageDigest;
import java.security.SecureRandom;
import java.text.SimpleDateFormat;
import java.util.Arrays;
import java.util.Date;
import java.util.Locale;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicBoolean;

/**
 * ANANKE Installer 主界面：
 * 1. 「生成游戏」Tab：原包 Purgatory 12.5 校验与合成、安装游戏、SAF 另存整包、启动游戏、导出运行诊断。
 * 2. 「存档管理」Tab：内容识别（不依赖文件名）跨版导入导出与导入前 SAF 自选路径备份、一键回滚导入前存档、
 *    更新签名加解密备份恢复、恢复已保存安装包。
 */
public final class MainActivity extends Activity {
    private static final ExecutorService WORK = Executors.newSingleThreadExecutor();
    private static final AtomicBoolean BUSY = new AtomicBoolean(false);
    private static final Handler MAIN = new Handler(Looper.getMainLooper());
    private static volatile WeakReference<MainActivity> CURRENT = new WeakReference<>(null);
    private static volatile String taskMessage;
    private static volatile int taskProgress = -1;

    private static final int REQ_PICK_STOCK_APK = 4010;
    private static final int REQ_SAVE_APK = 4011;
    private static final int REQ_ALLOW_INSTALL = 4012;
    private static final int REQ_SAVE_DIAGNOSTIC = 4013;
    private static final int REQ_PICK_IMPORT_SAVE = 4020;
    private static final int REQ_BACKUP_BEFORE_IMPORT = 4021;
    private static final int REQ_EXPORT_GAME = 4022;
    private static final int REQ_ORIGINAL_TREE = 4023;
    private static final int REQ_SAVE_ORIGINAL_COPY = 4024;
    private static final int REQ_BRIDGE_ACTIVITY = 4025;
    private static final int REQ_SAVE_KEY_PASSWORD = 4030;
    private static final int REQ_SAVE_KEY_FILE = 4031;
    private static final int REQ_PICK_KEY_FILE = 4032;
    private static final int REQ_PICK_KEY_PASSWORD = 4033;
    private static final int REQ_RESTORE_GAME_APK = 4040;

    private static final String EXPORT_ANANKE_NAME = "ew6_savegame_ANANKE.zip";
    private static final String EXPORT_PURGATORY_NAME = "ew6_savegame_Purgatory.zip";
    private static final String ORIGINAL_FILES_DOC_ID =
            "primary:Android/data/" + BaselineRegistry.STOCK_PURGATORY_PACKAGE + "/files";

    private static final String BLOCKED_GUIDANCE =
            "手机系统拦截了后台关联启动，Installer 无法自动拉起 ANANKE 存档通道（无需先启动游戏）。请在手机设置中允许 ANANKE「关联启动」与「自启动」后再试：\n"
                    + "· 荣耀 / 华为：设置 → 应用和服务 → 应用启动管理 → ANANKE → 改为手动管理，打开「关联启动」「允许自启动」「允许后台活动」\n"
                    + "· 小米 / 红米：设置 → 应用设置 → 应用管理 → ANANKE → 打开「自启动」，省电策略选「无限制」\n"
                    + "· OPPO / 一加 / realme、vivo / iQOO：应用管理 → ANANKE → 允许「自启动」与「关联启动」\n"
                    + "· 三星：设置 → 电池 → 后台使用限制 → 将 ANANKE 移出「深度睡眠应用」\n"
                    + "也可直接在 ANANKE 游戏主界面右下角「本地存档」弹窗中导入或导出存档。";

    private static final String CHANNEL_DENIED_GUIDANCE =
            "无法访问 ANANKE 存档通道，原有存档未做任何改动：\n"
                    + "· 若当前 ANANKE 安装包并非由官方 ANANKE Installer 签发，请先打开 ANANKE → 本地存档 → 提取存档，通过系统文件选择器把存档保存出来；\n"
                    + "· 再回到「生成游戏」页面重新生成并安装 ANANKE，之后即可在此页面自由导入和备份。";

    private interface UiWork {
        void run(MainActivity a);
    }

    private interface TaskWork {
        void run() throws Exception;
    }

    private interface BridgeCall {
        String run() throws Exception;
    }

    private AnankeToolUi ui;
    private volatile boolean gameReady;

    // Transient SAF workflow state retained across document-picker steps in the same Activity instance
    private byte[] pendingImportZipBytes;
    private Uri pendingImportSourceUri;
    private String pendingImportFormatLabel;
    private int pendingImportFileCount;
    private byte[] pendingBackupSaveZipBytes;
    private byte[] keyExportBytes;
    private byte[] passwordExportBytes;
    private byte[] keyImportBytes;

    private static void currentUi(UiWork work) {
        MAIN.post(() -> {
            MainActivity a = CURRENT.get();
            if (a != null && !a.isDestroyed() && !a.isFinishing()) {
                try {
                    work.run(a);
                } catch (Exception e) {
                    a.message(AnankeDiagnostics.playerMessage(e));
                }
            }
        });
    }

    private void ownerUi(Runnable r) {
        MAIN.post(() -> {
            if (CURRENT.get() != this || isDestroyed() || isFinishing()) {
                message("界面已重新创建，请重新点选刚才的操作继续。");
                return;
            }
            try {
                r.run();
            } catch (Exception e) {
                message(AnankeDiagnostics.playerMessage(e));
            }
        });
    }

    File identityDir() {
        return new File(getFilesDir(), "identity");
    }

    File legacyP12File() {
        return new File(getFilesDir(), "ananke-local-signer.p12");
    }

    File cachedGameApk() {
        return AnankeGameCache.gameApkFile(this);
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().setStatusBarColor(AnankeToolUi.HEADER_BG);
        getWindow().setNavigationBarColor(AnankeToolUi.CARD_BG);

        ui = new AnankeToolUi(this, this::handleAction);
        setContentView(ui.root);
        if (savedInstanceState != null) {
            ui.select(savedInstanceState.getBoolean("backupTab", false));
        }
        CURRENT = new WeakReference<>(this);
        syncTaskUi();
        refreshReady();
        consumePendingInstallResult();
        handleCallbackIntent(getIntent());
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        handleCallbackIntent(intent);
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (ui == null) return;
        CURRENT = new WeakReference<>(this);
        syncTaskUi();
        refreshReady();
        consumePendingInstallResult();
    }

    @Override
    protected void onDestroy() {
        if (CURRENT.get() == this) {
            CURRENT = new WeakReference<>(null);
        }
        super.onDestroy();
    }

    @Override
    protected void onSaveInstanceState(Bundle outState) {
        if (ui != null) {
            outState.putBoolean("backupTab", ui.backupSelected);
        }
        super.onSaveInstanceState(outState);
    }

    private void consumePendingInstallResult() {
        SharedPreferences prefs = getSharedPreferences(AnankeInstallResultReceiver.PREFS_NAME, MODE_PRIVATE);
        String msg = prefs.getString("result", null);
        if (msg != null) {
            prefs.edit().remove("result").apply();
            message(msg);
        }
    }

    private void handleCallbackIntent(Intent intent) {
        if (intent == null || !AnankeInstallResultReceiver.ACTION_INSTALL_RESULT.equals(intent.getAction())) {
            return;
        }
        String resolved = intent.getStringExtra("resolved_message");
        if (resolved != null && !resolved.isEmpty()) {
            message(resolved);
        }
        refreshReady();
    }

    private void syncTaskUi() {
        setBusy(BUSY.get());
        if (taskProgress >= 0) {
            ui.progress(taskMessage == null ? "" : taskMessage, taskProgress);
        }
        if (taskMessage != null && !taskMessage.isEmpty()) {
            ui.message(taskMessage);
        }
    }

    private void setBusy(boolean busy) {
        ui.busy(busy);
        if (busy) {
            getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        } else {
            getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        }
    }

    private void message(String msg) {
        taskMessage = msg;
        currentUi(a -> a.ui.message(msg));
    }

    private void progress(String text, int percent) {
        taskMessage = text;
        taskProgress = percent;
        currentUi(a -> a.ui.progress(text, percent));
    }

    private void refreshReady() {
        if (BUSY.get()) {
            ui.ready(false);
            return;
        }
        WORK.execute(() -> {
            boolean ready = AnankeGameCache.isReady(MainActivity.this, cachedGameApk());
            currentUi(a -> {
                if (!BUSY.get()) {
                    a.gameReady = ready;
                    a.ui.ready(ready);
                }
            });
        });
    }

    private void runTask(TaskWork job) {
        if (!BUSY.compareAndSet(false, true)) {
            return;
        }
        setBusy(true);
        WORK.execute(() -> {
            try {
                job.run();
            } catch (Throwable e) {
                message(AnankeDiagnostics.playerMessage(e));
            } finally {
                BUSY.set(false);
                currentUi(a -> {
                    a.setBusy(false);
                    a.refreshReady();
                });
            }
        });
    }

    private void handleAction(String cmd) {
        if (BUSY.get()) return;
        try {
            switch (cmd) {
                case "build":
                    openDocument(REQ_PICK_STOCK_APK, "*/*");
                    break;
                case "install":
                    startInstallFlow();
                    break;
                case "save":
                    startSaveApkFlow();
                    break;
                case "launch":
                    launchInstalledGame();
                    break;
                case "diagnostics":
                    String ts = new SimpleDateFormat("yyyyMMdd_HHmmss", Locale.ROOT).format(new Date());
                    createDocument(REQ_SAVE_DIAGNOSTIC, "application/zip", "ANANKE_运行诊断_" + ts + ".zip");
                    break;
                case "importGame":
                    if (bridgeReady()) {
                        openDocument(REQ_PICK_IMPORT_SAVE, "*/*");
                    }
                    break;
                case "exportGame":
                    chooseExportSource();
                    break;
                case "restoreGame":
                    if (bridgeReady()) {
                        confirmAndRestorePreImportSave();
                    }
                    break;
                case "backupKey":
                    startBackupSigningKey();
                    break;
                case "restoreKey":
                    openDocument(REQ_PICK_KEY_FILE, "*/*");
                    break;
                case "restoreGameApk":
                    openDocument(REQ_RESTORE_GAME_APK, "*/*");
                    break;
                default:
                    break;
            }
        } catch (Throwable e) {
            message(AnankeDiagnostics.playerMessage(e));
        }
    }

    private void openDocument(int requestCode, String mime) {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType(mime);
        startActivityForResult(intent, requestCode);
    }

    private void createDocument(int requestCode, String mime, String fileName) {
        Intent intent = new Intent(Intent.ACTION_CREATE_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType(mime);
        intent.putExtra(Intent.EXTRA_TITLE, fileName);
        startActivityForResult(intent, requestCode);
    }

    @SuppressWarnings("deprecation")
    private PackageInfo queryPackageWithCerts(String pkg) {
        try {
            int flags = Build.VERSION.SDK_INT >= 28
                    ? PackageManager.GET_SIGNING_CERTIFICATES
                    : PackageManager.GET_SIGNATURES;
            return getPackageManager().getPackageInfo(pkg, flags);
        } catch (PackageManager.NameNotFoundException e) {
            return null;
        }
    }

    @SuppressWarnings("deprecation")
    private void verifyCertMatchesInstalledGame(byte[] certDer) throws Exception {
        PackageInfo p = queryPackageWithCerts(BaselineRegistry.TARGET_GAME_PACKAGE);
        if (p == null) {
            return;
        }
        Signature[] sigs = Build.VERSION.SDK_INT >= 28
                ? (p.signingInfo == null ? null : p.signingInfo.getApkContentsSigners())
                : p.signatures;
        if (sigs == null || sigs.length != 1 || !Arrays.equals(sigs[0].toByteArray(), certDer)) {
            throw new IOException("更新签名与手机里已安装的 ANANKE 不一致。请先点击「恢复更新签名」导入之前的备份，或先卸载已安装的 ANANKE 后再试。");
        }
    }

    private AnankeSigningIdentity loadSigningIdentity() throws Exception {
        boolean allowCreate = queryPackageWithCerts(BaselineRegistry.TARGET_GAME_PACKAGE) == null;
        AnankeSigningIdentity id = AnankeSigningIdentity.open(identityDir(), legacyP12File(), allowCreate);
        verifyCertMatchesInstalledGame(id.certDerBytes);
        return id;
    }

    // ---- Tab 0: Generate / Install / Save / Launch / Diagnostics ----

    private void generateFromStockUri(Uri uri) throws Exception {
        File cachedStock = new File(getCacheDir(), "selected-stock-input.tmp");
        try {
            gameReady = false;
            currentUi(a -> a.ui.ready(false));

            progress("正在检查签名与存储空间...", 2);
            AnankeSigningIdentity id = loadSigningIdentity();
            PackageInfo installed = queryPackageWithCerts(BaselineRegistry.TARGET_GAME_PACKAGE);
            if (installed != null) {
                long vc = Build.VERSION.SDK_INT >= 28 ? installed.getLongVersionCode() : installed.versionCode;
                if (vc > BaselineRegistry.TARGET_GAME_VERSION_CODE) {
                    throw new IOException("手机里已安装的 ANANKE 版本比当前 Installer 更高，请安装新版 ANANKE Installer。");
                }
            }

            File distDir = AnankeGameCache.distDir(this);
            if (!distDir.exists() && !distDir.mkdirs()) {
                throw new IOException("无法创建输出目录");
            }
            AnankeGameCache.clearInterrupted(this);

            long availBytes = new StatFs(distDir.getPath()).getAvailableBytes();
            if (availBytes < BaselineRegistry.REQUIRED_FREE_BYTES) {
                throw new IOException(String.format(Locale.ROOT,
                        "可用空间不足（当前剩余 %.2f GB，至少需要 11.5 GB 可用空间）。请清理存储后重试。",
                        availBytes / (1024d * 1024d * 1024d)));
            }

            long expectedStockTotal = BaselineRegistry.PURGATORY_12_9.expectedBytes;
            MessageDigest md = MessageDigest.getInstance("SHA-256");
            long copied = 0L;
            long lastReport = 0L;
            progress("正在读取并校验 Purgatory 12.9 原版安装包...", 3);
            try (InputStream in = getContentResolver().openInputStream(uri);
                 FileOutputStream out = new FileOutputStream(cachedStock)) {
                if (in == null) {
                    throw new IOException("无法打开所选原版安装包，请更换文件路径重试。");
                }
                byte[] buf = new byte[1024 * 1024];
                int n;
                while ((n = in.read(buf)) != -1) {
                    md.update(buf, 0, n);
                    out.write(buf, 0, n);
                    copied += n;
                    if (copied > BaselineRegistry.PURGATORY_12_9.expectedBytes + 64L * 1024L * 1024L) {
                        throw new IOException("所选文件体积超出 Purgatory 12.9 原包上限，已终止读取。");
                    }
                    long now = System.nanoTime();
                    if (now - lastReport >= 250_000_000L) {
                        lastReport = now;
                        int pct = 3 + (int) Math.min(22L, copied * 22L / expectedStockTotal);
                        progress(String.format(Locale.ROOT,
                                "正在读取原版安装包：%.1f / %.1f MB",
                                copied / (1024d * 1024d), expectedStockTotal / (1024d * 1024d)), pct);
                    }
                }
                out.getFD().sync();
            }

            String sha = AnankeCertBinder.toHexLower(md.digest());
            BaselineRegistry.BaselineSpec matched = BaselineRegistry.matchBySizeAndSha(copied, sha);
            if (matched == null) {
                throw new IOException(String.format(Locale.ROOT,
                        "原版安装包校验未通过（实际 %d 字节）。请确保选择未经修改的原版 Purgatory 12.9（ttzl12.9.apk，2,662,805,461 字节），严禁选旧版或改包产物。",
                        copied));
            }
            if (!matched.isPrimary) {
                throw new IOException("检测到旧版 Purgatory 历史参照包（" + matched.label + "），当前 ANANKE 仅对接主生产基底 Purgatory 12.9，请换选 ttzl12.9.apk。");
            }

            File outputApk = cachedGameApk();
            File installerApk = new File(getApplicationInfo().sourceDir);
            AnankeGameAssembler.assemble(
                    cachedStock,
                    installerApk,
                    getCacheDir(),
                    outputApk,
                    id.privateKey,
                    id.certificate,
                    (stage, done, totalSteps, msg) -> {
                        int mappedPct = Math.min(98, 25 + (stage.percent * 73) / 100);
                        progress(msg != null ? msg : stage.messageZh, mappedPct);
                    });

            AnankeSigningIdentity.recordVersion(identityDir(), BaselineRegistry.TARGET_GAME_VERSION_CODE);
            AnankeGameCache.activate(this, outputApk, id);
            AnankeDiagnostics.clearBuildError(this);
            progress("生成完成！可点击「安装游戏」立即安装，或点击「保存游戏 APK」留存整包。", 100);
        } catch (Exception e) {
            AnankeDiagnostics.recordBuildError(this, e);
            throw e;
        } finally {
            cachedStock.delete();
        }
    }

    private void startInstallFlow() {
        File apk = cachedGameApk();
        if (!gameReady) {
            runTask(() -> {
                if (!AnankeGameCache.isReady(MainActivity.this, apk)) {
                    throw new IOException("请先用当前版 ANANKE Installer 生成或恢复游戏安装包");
                }
                currentUi(a -> a.startInstallFlow());
            });
            return;
        }
        if (!getPackageManager().canRequestPackageInstalls()) {
            Intent permIntent = new Intent(
                    Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                    Uri.parse("package:" + getPackageName()));
            startActivityForResult(permIntent, REQ_ALLOW_INSTALL);
            return;
        }
        runTask(() -> {
            if (!AnankeGameCache.isReady(MainActivity.this, apk)) {
                throw new IOException("缓存的 ANANKE 安装包已过期或签名已变更，请重新生成或恢复。");
            }
            AnankeInstallSession.install(MainActivity.this, apk, (text, pct) -> progress(text, pct));
            message("已提交系统安装请求，请在弹出的系统界面点击「安装」。");
        });
    }

    private void startSaveApkFlow() {
        File apk = cachedGameApk();
        runTask(() -> {
            if (!AnankeGameCache.isReady(MainActivity.this, apk)) {
                throw new IOException("当前没有可用的 ANANKE 安装包，请先生成或恢复安装包。");
            }
            ownerUi(() -> createDocument(
                    REQ_SAVE_APK,
                    "application/vnd.android.package-archive",
                    "ANANKE-" + BaselineRegistry.INSTALLER_VERSION_DISPLAY + ".apk"));
        });
    }

    private void launchInstalledGame() {
        Intent launch = getPackageManager().getLaunchIntentForPackage(BaselineRegistry.TARGET_GAME_PACKAGE);
        if (launch == null) {
            message("手机里还没安装 ANANKE，请先完成上方的生成并点击「安装游戏」。");
            return;
        }
        startActivity(launch);
    }

    // ---- Tab 1: Cross-App SaveBridge + Pre-Import SAF Backup + One-Click Rollback ----

    private boolean bridgeReady() {
        PackageInfo p;
        try {
            p = getPackageManager().getPackageInfo(BaselineRegistry.TARGET_GAME_PACKAGE, PackageManager.GET_PROVIDERS);
        } catch (PackageManager.NameNotFoundException e) {
            p = null;
        }
        if (p == null) {
            message("手机里还没有安装 ANANKE，请先到「生成游戏」页面生成并安装。");
            return false;
        }
        boolean hasBridge = false;
        if (p.providers != null) {
            for (ProviderInfo info : p.providers) {
                if (info != null && BaselineRegistry.SAVE_BRIDGE_AUTHORITY.equals(info.authority)) {
                    hasBridge = true;
                    break;
                }
            }
        }
        long vc = Build.VERSION.SDK_INT >= 28 ? p.getLongVersionCode() : p.versionCode;
        if (vc < BaselineRegistry.TARGET_GAME_VERSION_CODE || !hasBridge) {
            message("当前安装的 ANANKE 版本暂不支持应用外存档桥接，请用本版 Installer 重新生成并覆盖安装（原有存档不会丢失）。");
            return false;
        }
        return true;
    }

    private static Uri bridgeUri(String path) {
        return Uri.parse("content://" + BaselineRegistry.SAVE_BRIDGE_AUTHORITY + "/" + path);
    }

    private static final class BridgeSilent extends IOException {
        BridgeSilent() {
            super("ANANKE 存档通道暂时无响应，请重试");
        }
    }

    private static boolean isBridgeUnreachable(Throwable e) {
        for (Throwable t = e; t != null; t = t.getCause()) {
            String m = t.getMessage() == null ? "" : t.getMessage();
            if (t instanceof DeadObjectException
                    || t instanceof BridgeSilent
                    || (t instanceof FileNotFoundException && m.contains("No content provider"))
                    || (t instanceof IllegalArgumentException
                    && (m.contains("Unknown authority") || m.contains("Unknown URI") || m.contains("No content provider")))) {
                return true;
            }
        }
        return false;
    }

    private IOException handleBridgeDenied(SecurityException e) {
        Log.w("ANANKE", "Save channel refused: " + e.getMessage(), e);
        AnankeDiagnostics.recordChannelError(this, e);
        return new IOException(CHANNEL_DENIED_GUIDANCE, e);
    }

    private String callBridgeMethod(String method) throws Exception {
        Bundle b;
        try {
            b = getContentResolver().call(bridgeUri(""), method, null, null);
        } catch (SecurityException se) {
            throw handleBridgeDenied(se);
        }
        if (b == null) {
            throw new BridgeSilent();
        }
        String text = b.getString("message", "");
        if (b.getBoolean("ok", false)) {
            return text;
        }
        throw new IOException(text.isEmpty() ? "操作未能完成" : text);
    }

    private String retryProviderCall(BridgeCall call) throws Exception {
        Exception last = null;
        for (int attempt = 0; attempt < 3; attempt++) {
            try {
                return call.run();
            } catch (Exception e) {
                last = e;
                if (!isBridgeUnreachable(e)) {
                    throw e;
                }
                Thread.sleep((attempt + 1) * 700L);
            }
        }
        Log.w("ANANKE", "Save provider unreachable after retries, falling back to transparent activity", last);
        return null;
    }

    private void invokeBridgeWithFallback(String op, Uri activityDataUri, int grantFlags, BridgeCall providerCall) throws Exception {
        String providerRes = retryProviderCall(providerCall);
        if (providerRes != null) {
            message(providerRes);
            return;
        }
        ownerUi(() -> launchBridgeFallbackActivity(op, activityDataUri, grantFlags));
    }

    private void launchBridgeFallbackActivity(String op, Uri dataUri, int grantFlags) {
        try {
            Intent i = new Intent();
            i.setClassName(BaselineRegistry.TARGET_GAME_PACKAGE, BaselineRegistry.SAVE_BRIDGE_ACTIVITY);
            i.putExtra("op", op);
            if (dataUri != null) {
                i.setData(dataUri);
                i.addFlags(grantFlags);
            }
            startActivityForResult(i, REQ_BRIDGE_ACTIVITY);
            ui.message("正在通过安全桥接通道处理存档...");
        } catch (Exception e) {
            ui.message(BLOCKED_GUIDANCE);
        }
    }

    private void handlePickedImportFile(Uri uri) throws Exception {
        message("正在按文件内容识别存档格式...");
        byte[] raw = readAllBounded(uri, 128L * 1024L * 1024L);
        AnankeSaveInspect.InspectResult inspected = AnankeSaveInspect.inspect(raw);
        pendingImportZipBytes = inspected.normalizedZipBytes;
        pendingImportSourceUri = uri;
        pendingImportFormatLabel = inspected.formatLabelZh;
        pendingImportFileCount = inspected.fileCount;

        ownerUi(this::showBackupBeforeImportDialog);
    }

    private void showBackupBeforeImportDialog() {
        if (pendingImportZipBytes == null) {
            message("待导入的存档缓存已失效，请重新点击「导入游戏存档」选择文件。");
            return;
        }
        String ts = new SimpleDateFormat("yyyyMMdd_HHmmss", Locale.ROOT).format(new Date());
        new AlertDialog.Builder(this)
                .setTitle("导入前备份当前存档")
                .setMessage("已通过文件内容校验：\n"
                        + "· 识别格式：" + pendingImportFormatLabel + "\n"
                        + "· 包含条目：" + pendingImportFileCount + " 个文件（核心总部及关联存档完整）\n\n"
                        + "导入会先备份您手机里现有的 ANANKE 存档以便日后「恢复导入前的存档」；\n"
                        + "建议同时点击下方「选择路径备份并导入」，通过系统文件选择器把当前存档另存到您指定的目录。")
                .setPositiveButton("选择路径备份并导入", (d, w) ->
                        createDocument(REQ_BACKUP_BEFORE_IMPORT, "application/zip", "ANANKE_导入前备份_" + ts + ".zip"))
                .setNeutralButton("直接导入（保留内置回滚）", (d, w) ->
                        runTask(this::executePendingImportToAnanke))
                .setNegativeButton("取消", (d, w) -> clearPendingImport())
                .show();
    }

    private void clearPendingImport() {
        pendingImportZipBytes = null;
        pendingImportSourceUri = null;
        pendingImportFormatLabel = null;
        pendingImportFileCount = 0;
    }

    private void backupLiveSaveThenImport(Uri backupDstUri) throws Exception {
        byte[] importPayload = pendingImportZipBytes;
        if (importPayload == null) {
            throw new IOException("待导入存档已失效，请重新选择存档文件。");
        }
        message("正在将当前 ANANKE 存档备份至所选路径...");
        String backupNotice;
        try {
            String exportResult = retryProviderCall(() -> exportFromBridgeToUri(backupDstUri));
            if (exportResult != null) {
                backupNotice = "已将导入前存档外置备份至所选位置。\n";
            } else {
                // Provider unreachable via background call; inform user and proceed with in-game internal snapshot
                backupNotice = "由于系统限制未能后台导出外置副本（游戏内部仍已保留「恢复导入前的存档」快照）。\n";
            }
        } catch (IOException e) {
            String em = e.getMessage() == null ? "" : e.getMessage();
            if (em.contains("headquarter.sav") || em.contains("尚未生成")) {
                backupNotice = "当前游戏尚未生成本地存档（无需外置备份），已直接执行导入。\n";
            } else {
                throw e;
            }
        }

        message("正在安全导入 " + pendingImportFormatLabel + "...");
        final byte[] zipToWrite = importPayload;
        final Uri fallbackUri = pendingImportSourceUri;
        final String prefixNote = backupNotice;
        clearPendingImport();

        invokeBridgeWithFallback("import", fallbackUri, Intent.FLAG_GRANT_READ_URI_PERMISSION, () -> {
            try (OutputStream out = getContentResolver().openOutputStream(bridgeUri("incoming"), "wt")) {
                if (out == null) throw new BridgeSilent();
                out.write(zipToWrite);
                out.flush();
            } catch (SecurityException se) {
                throw handleBridgeDenied(se);
            }
            return prefixNote + callBridgeMethod("import");
        });
    }

    private void executePendingImportToAnanke() throws Exception {
        byte[] zipToWrite = pendingImportZipBytes;
        Uri fallbackUri = pendingImportSourceUri;
        String label = pendingImportFormatLabel;
        if (zipToWrite == null) {
            throw new IOException("待导入存档已失效，请重新选择存档文件。");
        }
        clearPendingImport();
        message("正在安全导入 " + label + "...");
        invokeBridgeWithFallback("import", fallbackUri, Intent.FLAG_GRANT_READ_URI_PERMISSION, () -> {
            try (OutputStream out = getContentResolver().openOutputStream(bridgeUri("incoming"), "wt")) {
                if (out == null) throw new BridgeSilent();
                out.write(zipToWrite);
                out.flush();
            } catch (SecurityException se) {
                throw handleBridgeDenied(se);
            }
            return callBridgeMethod("import");
        });
    }

    private String exportFromBridgeToUri(Uri dstUri) throws Exception {
        try (InputStream in = getContentResolver().openInputStream(bridgeUri("export"))) {
            if (in == null) {
                throw new BridgeSilent();
            }
            try (OutputStream out = getContentResolver().openOutputStream(dstUri, "wt")) {
                if (out == null) {
                    throw new IOException("无法写入所选导出位置，请更换目录重试。");
                }
                byte[] buf = new byte[65536];
                int n;
                while ((n = in.read(buf)) != -1) {
                    out.write(buf, 0, n);
                }
                out.flush();
            }
            return "已导出 ANANKE 存档至：" + EXPORT_ANANKE_NAME;
        } catch (SecurityException se) {
            throw handleBridgeDenied(se);
        }
    }

    private void chooseExportSource() {
        String[] choices = new String[] {
                "导出 ANANKE 存档（" + EXPORT_ANANKE_NAME + "）",
                "从原版 Purgatory 12.9 提取存档（" + EXPORT_PURGATORY_NAME + "）"
        };
        new AlertDialog.Builder(this)
                .setTitle("选择导出哪个游戏的存档")
                .setItems(choices, (d, which) -> {
                    if (which == 0) {
                        if (bridgeReady()) {
                            createDocument(REQ_EXPORT_GAME, "application/zip", EXPORT_ANANKE_NAME);
                        }
                    } else {
                        showStockExportDialog();
                    }
                })
                .setNegativeButton("取消", null)
                .show();
    }

    private void showStockExportDialog() {
        new AlertDialog.Builder(this)
                .setTitle("从原版 Purgatory 12.9 提取存档")
                .setMessage("请先在原版 Purgatory 主界面进入「本地存档 -> 存档管理 -> 导出」，原版会把存档生成到：\n"
                        + "Android/data/" + BaselineRegistry.STOCK_PURGATORY_PACKAGE + "/files/ew6_savegame.zip\n\n"
                        + "若点击下方「授权目录并提取」时手机系统（如 Android 14+ / 荣耀等）不允许访问 Android/data，请使用系统文件管理器将该文件复制到「下载」文件夹，之后直接点击上方的「导入游戏存档」选取该文件即可（不依赖文件名，按文件内容自动识别互通）。")
                .setPositiveButton("授权目录并提取", (d, w) -> openStockFilesTree())
                .setNegativeButton("关闭", null)
                .show();
    }

    private void openStockFilesTree() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE)
                .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
        i.putExtra(DocumentsContract.EXTRA_INITIAL_URI,
                DocumentsContract.buildDocumentUri("com.android.externalstorage.documents", ORIGINAL_FILES_DOC_ID));
        try {
            startActivityForResult(i, REQ_ORIGINAL_TREE);
        } catch (Exception e) {
            message("当前系统限制访问 Android/data，请用系统文件管理把原版导出的 ew6_savegame.zip 复制到「下载」后直接点「导入游戏存档」。");
        }
    }

    private void handleStockTreeUri(Uri treeUri) throws Exception {
        try {
            getContentResolver().takePersistableUriPermission(treeUri, Intent.FLAG_GRANT_READ_URI_PERMISSION);
        } catch (Exception ignored) {}
        String docId = DocumentsContract.getTreeDocumentId(treeUri);
        String targetFiles;
        if (("primary:Android/data/" + BaselineRegistry.STOCK_PURGATORY_PACKAGE).equals(docId)) {
            targetFiles = ORIGINAL_FILES_DOC_ID;
        } else if (ORIGINAL_FILES_DOC_ID.equals(docId)) {
            targetFiles = docId;
        } else {
            throw new IOException("选择的不是原版 Purgatory 的 files 目录，请授权 Android/data/"
                    + BaselineRegistry.STOCK_PURGATORY_PACKAGE + "/files。");
        }
        Uri saveUri = DocumentsContract.buildDocumentUriUsingTree(treeUri, targetFiles + "/ew6_savegame.zip");
        byte[] raw;
        try {
            raw = readAllBounded(saveUri, 128L * 1024L * 1024L);
        } catch (FileNotFoundException fnf) {
            throw new IOException("原版目录里还没有导出的 ew6_savegame.zip。请先打开原版 Purgatory 点击一次「本地存档 -> 导出」，再回来提取。");
        }
        AnankeSaveInspect.InspectResult res = AnankeSaveInspect.inspect(raw);
        pendingBackupSaveZipBytes = res.normalizedZipBytes;
        ownerUi(() -> createDocument(REQ_SAVE_ORIGINAL_COPY, "application/zip", EXPORT_PURGATORY_NAME));
    }

    private void confirmAndRestorePreImportSave() {
        new AlertDialog.Builder(this)
                .setTitle("恢复导入前的存档")
                .setMessage("系统将先关闭正在运行的 ANANKE，把当前存档留存一份快照，然后一键回滚到最近一次「导入游戏存档」之前的本地存档。")
                .setPositiveButton("确定恢复", (d, w) -> runTask(() ->
                        invokeBridgeWithFallback("restore", null, 0, () -> callBridgeMethod("restore"))))
                .setNegativeButton("取消", null)
                .show();
    }

    // ---- Tab 1: Signing Key Backup / Restore & Saved APK Restore ----

    private void startBackupSigningKey() {
        runTask(() -> {
            AnankeSigningIdentity id = loadSigningIdentity();
            byte[] random = new byte[32];
            new SecureRandom().nextBytes(random);
            char[] pw = Base64.encodeToString(random, Base64.URL_SAFE | Base64.NO_PADDING | Base64.NO_WRAP).toCharArray();
            try {
                keyExportBytes = id.backup(pw);
                passwordExportBytes = new String(pw).getBytes("UTF-8");
                ownerUi(() -> {
                    message("第 1/2 步：请先保存签名备份密码文本（与签名文件缺一不可）。");
                    createDocument(REQ_SAVE_KEY_PASSWORD, "text/plain", "ANANKE_更新签名密码.txt");
                });
            } finally {
                Arrays.fill(pw, '\0');
                Arrays.fill(random, (byte) 0);
            }
        });
    }

    private void finishRestoreSigningKey(Uri passwordUri) throws Exception {
        byte[] blob = keyImportBytes;
        keyImportBytes = null;
        if (blob == null) {
            throw new IOException("签名备份选择状态已失效，请重新点击「恢复更新签名」。");
        }
        byte[] pwBytes = readAllBounded(passwordUri, 4096);
        String text = new String(pwBytes, "UTF-8");
        if (text.startsWith("\ufeff")) text = text.substring(1);
        if (text.endsWith("\r\n")) text = text.substring(0, text.length() - 2);
        else if (text.endsWith("\n")) text = text.substring(0, text.length() - 1);
        if (text.indexOf('\n') >= 0 || text.indexOf('\r') >= 0 || text.length() < 8 || text.length() > 1024) {
            throw new IOException("这不是有效的 ANANKE 更新签名密码文件（ANANKE_更新签名密码.txt）。");
        }
        char[] password = text.toCharArray();
        try {
            AnankeSigningIdentity.Restored restored = AnankeSigningIdentity.decodeBackup(blob, password);
            verifyCertMatchesInstalledGame(restored.certDerBytes);
            AnankeSigningIdentity.installBackup(identityDir(), restored);
            AnankeGameCache.invalidate(this);
            currentUi(a -> {
                a.gameReady = false;
                a.ui.ready(false);
            });
            message("更新签名已恢复！如需直接安装此前保存的 APK，请点击「恢复已保存的安装包」；或切回「生成游戏」重新生成。");
        } finally {
            Arrays.fill(password, '\0');
            Arrays.fill(pwBytes, (byte) 0);
        }
    }

    private void restoreSavedGameApkFromUri(Uri apkUri) throws Exception {
        AnankeSigningIdentity id = loadSigningIdentity();
        String msg = AnankeGameCache.restoreSavedApk(
                this,
                apkUri,
                cachedGameApk(),
                id,
                (txt, pct) -> message(txt));
        message(msg);
    }

    // ---- SAF ActivityResult Router ----

    @Override
    protected void onActivityResult(int req, int resultCode, Intent data) {
        super.onActivityResult(req, resultCode, data);
        if (req == REQ_ALLOW_INSTALL) {
            if (getPackageManager().canRequestPackageInstalls()) {
                startInstallFlow();
            } else {
                message("需要开启「允许安装来自此来源的应用」权限才能安装生成的 ANANKE。");
            }
            return;
        }
        if (req == REQ_BRIDGE_ACTIVITY) {
            if (data == null || !data.hasExtra("ok")) {
                message(BLOCKED_GUIDANCE);
                return;
            }
            String text = data.getStringExtra("message");
            boolean ok = data.getBooleanExtra("ok", false);
            if (ok && text != null && text.startsWith("OK:")) {
                message("已通过安全桥接通道导出 ANANKE 存档（" + text.substring(3) + " 个文件）至：" + EXPORT_ANANKE_NAME);
                return;
            }
            if (!ok && text != null && text.contains("只有官方 ANANKE Installer")) {
                handleBridgeDenied(new SecurityException("AnankeSaveBridgeActivity: " + text));
                message(CHANNEL_DENIED_GUIDANCE);
                return;
            }
            message(text != null && !text.isEmpty() ? text : "存档通道操作已结束。");
            return;
        }
        if (resultCode != RESULT_OK || data == null || data.getData() == null) {
            if (req == REQ_BACKUP_BEFORE_IMPORT) {
                clearPendingImport();
                message("已取消备份与导入，本地存档未做任何改动。");
            } else if (req == REQ_SAVE_KEY_PASSWORD || req == REQ_SAVE_KEY_FILE) {
                if (passwordExportBytes != null) Arrays.fill(passwordExportBytes, (byte) 0);
                passwordExportBytes = null;
                keyExportBytes = null;
            } else if (req == REQ_PICK_KEY_PASSWORD) {
                keyImportBytes = null;
            } else if (req == REQ_SAVE_ORIGINAL_COPY) {
                pendingBackupSaveZipBytes = null;
            }
            return;
        }

        final Uri uri = data.getData();
        switch (req) {
            case REQ_PICK_STOCK_APK:
                runTask(() -> generateFromStockUri(uri));
                break;
            case REQ_SAVE_APK:
                runTask(() -> {
                    AnankeGameCache.exportApk(MainActivity.this, uri, cachedGameApk(), (t, p) -> progress(t, p));
                    message("已保存 ANANKE 游戏安装包。换机或卸载重装后，可结合「更新签名备份」直接「恢复已保存的安装包」。");
                });
                break;
            case REQ_SAVE_DIAGNOSTIC:
                runTask(() -> {
                    try (OutputStream out = getContentResolver().openOutputStream(uri, "wt")) {
                        if (out == null) throw new IOException("无法写入所选路径");
                        AnankeDiagnostics.exportZip(MainActivity.this, out);
                    }
                    message("已导出运行诊断报告压缩包。");
                });
                break;
            case REQ_PICK_IMPORT_SAVE:
                runTask(() -> handlePickedImportFile(uri));
                break;
            case REQ_BACKUP_BEFORE_IMPORT:
                runTask(() -> backupLiveSaveThenImport(uri));
                break;
            case REQ_EXPORT_GAME:
                runTask(() -> invokeBridgeWithFallback(
                        "export",
                        uri,
                        Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_WRITE_URI_PERMISSION,
                        () -> exportFromBridgeToUri(uri)));
                break;
            case REQ_ORIGINAL_TREE:
                runTask(() -> handleStockTreeUri(uri));
                break;
            case REQ_SAVE_ORIGINAL_COPY:
                runTask(() -> {
                    byte[] z = pendingBackupSaveZipBytes;
                    pendingBackupSaveZipBytes = null;
                    if (z == null) throw new IOException("待保存的原版存档数据已失效，请重新提取。");
                    writeBytesToUri(uri, z);
                    message("已另存原版存档为 " + EXPORT_PURGATORY_NAME + "，现在可以点「导入游戏存档」导进 ANANKE。");
                });
                break;
            case REQ_SAVE_KEY_PASSWORD:
                runTask(() -> {
                    byte[] pw = passwordExportBytes;
                    passwordExportBytes = null;
                    if (pw == null || keyExportBytes == null) {
                        throw new IOException("签名备份状态已失效，请重新点击「备份更新签名」。");
                    }
                    try {
                        writeBytesToUri(uri, pw);
                    } finally {
                        Arrays.fill(pw, (byte) 0);
                    }
                    ownerUi(() -> {
                        message("第 2/2 步：已保存密码文本，请再选择保存签名加密备份文件。");
                        createDocument(REQ_SAVE_KEY_FILE, "application/octet-stream", "ANANKE_更新签名备份.anankekey");
                    });
                });
                break;
            case REQ_SAVE_KEY_FILE:
                runTask(() -> {
                    byte[] k = keyExportBytes;
                    keyExportBytes = null;
                    if (k == null) throw new IOException("签名备份数据已失效，请重新点「备份更新签名」。");
                    writeBytesToUri(uri, k);
                    message("更新签名已完整备份（请妥善同时保管密码文件与 .anankekey 文件）。");
                });
                break;
            case REQ_PICK_KEY_FILE:
                runTask(() -> {
                    keyImportBytes = readAllBounded(uri, 65536);
                    ownerUi(() -> {
                        message("第 2/2 步：请再选择对应的签名备份密码文件（ANANKE_更新签名密码.txt）。");
                        openDocument(REQ_PICK_KEY_PASSWORD, "*/*");
                    });
                });
                break;
            case REQ_PICK_KEY_PASSWORD:
                runTask(() -> finishRestoreSigningKey(uri));
                break;
            case REQ_RESTORE_GAME_APK:
                runTask(() -> restoreSavedGameApkFromUri(uri));
                break;
            default:
                break;
        }
    }

    private byte[] readAllBounded(Uri uri, long maxBytes) throws IOException {
        try (InputStream in = getContentResolver().openInputStream(uri)) {
            if (in == null) {
                throw new IOException("打不开所选文件，请更换位置或重新授权后重试。");
            }
            ByteArrayOutputStream baos = new ByteArrayOutputStream();
            byte[] buf = new byte[32768];
            int n;
            while ((n = in.read(buf)) != -1) {
                if (baos.size() + n > maxBytes) {
                    throw new IOException("所选文件过大，超出安全限制");
                }
                baos.write(buf, 0, n);
            }
            return baos.toByteArray();
        }
    }

    private void writeBytesToUri(Uri uri, byte[] data) throws IOException {
        try (OutputStream out = getContentResolver().openOutputStream(uri, "wt")) {
            if (out == null) {
                throw new IOException("无法写入所选保存路径");
            }
            out.write(data);
            out.flush();
        }
    }
}
