package cn.lucian.ananke.installer;

import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageInstaller;
import android.database.Cursor;
import android.graphics.Color;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Bundle;
import android.provider.OpenableColumns;
import android.util.Base64;
import android.view.Gravity;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.TextView;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;
import java.util.zip.ZipOutputStream;
import org.json.JSONObject;

/**
 * ANANKE Installer 主界面：读取只读原版 Purgatory 12.5 APK，校验基底指纹，构建独立游戏包 cn.lucian.ananke.game，
 * 并支持通过系统 SAF 校验/转换独立全解锁测试档 (.zip / .json)。
 */
public final class MainActivity extends Activity {
    private static final int REQ_PICK_STOCK_APK = 4001;
    private static final int REQ_PICK_TEST_SAVE = 4002;
    private static final int REQ_SAVE_TEST_SAVE_COPY = 4003;

    private final InstallProgressState progressState = new InstallProgressState();
    private TextView statusView;
    private TextView logView;
    private ProgressBar progressBar;
    private Button pickButton;
    private Button saveToolButton;
    private volatile byte[] validatedTestSaveZipBytes;
    private volatile String validatedTestSaveName = "ANANKE-Full-Unlock-Test-Save.zip";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(Color.parseColor("#14120F"));
        root.setPadding(48, 56, 48, 48);

        TextView title = new TextView(this);
        title.setText("ANANKE Installer");
        title.setTextSize(28f);
        title.setTypeface(Typeface.SERIF, Typeface.BOLD);
        title.setTextColor(Color.parseColor("#E4C78D"));
        title.setGravity(Gravity.CENTER_HORIZONTAL);
        root.addView(title);

        TextView subtitle = new TextView(this);
        subtitle.setText(
            "目标游戏：" + BaselineRegistry.TARGET_GAME_DISPLAY_NAME + " v" + BaselineRegistry.TARGET_GAME_VERSION
                + "\n目标包名：" + BaselineRegistry.TARGET_GAME_PACKAGE
                + "\n主生产基底：" + BaselineRegistry.PURGATORY_12_5.label
        );
        subtitle.setTextSize(13f);
        subtitle.setTextColor(Color.parseColor("#CBBFA8"));
        subtitle.setPadding(0, 16, 0, 24);
        root.addView(subtitle);

        progressBar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        progressBar.setMax(100);
        progressBar.setProgress(0);
        root.addView(progressBar);

        statusView = new TextView(this);
        statusView.setText(progressState.formatSummaryZh());
        statusView.setTextSize(15f);
        statusView.setTextColor(Color.parseColor("#F4ECE1"));
        statusView.setPadding(0, 16, 0, 20);
        root.addView(statusView);

        pickButton = new Button(this);
        pickButton.setText("选择原版 Purgatory 12.5 安装包并合成安装");
        pickButton.setBackgroundColor(Color.parseColor("#E4C78D"));
        pickButton.setTextColor(Color.parseColor("#18140E"));
        pickButton.setTypeface(Typeface.DEFAULT_BOLD);
        pickButton.setOnClickListener(v -> openStockPicker());
        root.addView(pickButton);

        LinearLayout spacer = new LinearLayout(this);
        spacer.setMinimumHeight(20);
        root.addView(spacer);

        saveToolButton = new Button(this);
        saveToolButton.setText("检验 / 转换全解锁测试档 (.zip / .json)");
        saveToolButton.setBackgroundColor(Color.parseColor("#1B1712"));
        saveToolButton.setTextColor(Color.parseColor("#E4C78D"));
        saveToolButton.setOnClickListener(v -> openTestSavePicker());
        root.addView(saveToolButton);

        ScrollView scroll = new ScrollView(this);
        logView = new TextView(this);
        logView.setText("就绪。仅支持精确核验的原版 Purgatory 12.5 只读输入（严禁使用旧版生成包）。全解锁测试档不在正式安装包内绑定，可在游戏主界面「本地存档」或此处校验导出。\n");
        logView.setTextSize(12f);
        logView.setTextColor(Color.parseColor("#A89E8B"));
        logView.setPadding(0, 24, 0, 0);
        scroll.addView(logView);
        root.addView(scroll);

        setContentView(root);
        handleInstallCallback(getIntent());
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        handleInstallCallback(intent);
    }

    private void handleInstallCallback(Intent intent) {
        if (intent == null || !"cn.lucian.ananke.installer.INSTALL_STATUS".equals(intent.getAction())) {
            return;
        }
        int status = intent.getIntExtra(PackageInstaller.EXTRA_STATUS, PackageInstaller.STATUS_FAILURE);
        if (status == PackageInstaller.STATUS_PENDING_USER_ACTION) {
            Intent confirm = intent.getParcelableExtra(Intent.EXTRA_INTENT);
            if (confirm != null) {
                startActivity(confirm);
            }
        } else if (status == PackageInstaller.STATUS_SUCCESS) {
            postLog("系统安装成功！现在可以在桌面启动 ANANKE。");
        } else {
            String msg = intent.getStringExtra(PackageInstaller.EXTRA_STATUS_MESSAGE);
            postLog("安装状态返回 (" + status + "): " + (msg == null ? "" : msg));
        }
    }

    private void openStockPicker() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        startActivityForResult(intent, REQ_PICK_STOCK_APK);
    }

    private void openTestSavePicker() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        startActivityForResult(intent, REQ_PICK_TEST_SAVE);
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (resultCode != RESULT_OK || data == null || data.getData() == null) {
            return;
        }
        final Uri pickedUri = data.getData();
        if (requestCode == REQ_PICK_STOCK_APK) {
            pickButton.setEnabled(false);
            saveToolButton.setEnabled(false);
            new Thread(() -> buildAndInstallFromUri(pickedUri)).start();
        } else if (requestCode == REQ_PICK_TEST_SAVE) {
            saveToolButton.setEnabled(false);
            new Thread(() -> validateAndStageTestSave(pickedUri)).start();
        } else if (requestCode == REQ_SAVE_TEST_SAVE_COPY) {
            new Thread(() -> writeStagedTestSaveCopy(pickedUri)).start();
        }
    }

    private void validateAndStageTestSave(Uri uri) {
        try {
            String displayName = queryDisplayName(uri);
            ByteArrayOutputStream baos = new ByteArrayOutputStream();
            try (InputStream in = getContentResolver().openInputStream(uri)) {
                if (in == null) {
                    postLog("无法打开所选存档流。");
                    return;
                }
                byte[] buf = new byte[32768];
                int n;
                long total = 0L;
                while ((n = in.read(buf)) != -1) {
                    total += n;
                    if (total > 128L * 1024L * 1024L) {
                        throw new IllegalStateException("存档超出 128 MiB 限制");
                    }
                    baos.write(buf, 0, n);
                }
            }
            byte[] raw = baos.toByteArray();
            byte[] normalizedZip = validateAndNormalizeSave(raw, displayName);
            validatedTestSaveZipBytes = normalizedZip;
            validatedTestSaveName = displayName.endsWith(".zip")
                    ? displayName
                    : "ANANKE-Validated-Save.zip";
            postLog("测试存档校验通过（魔数 / 版本 / MD5 完整无损）：" + displayName + " (" + normalizedZip.length + " bytes)。即将通过系统路径选择器保存标准副本（可直接在游戏内「本地存档 -> 导入存档」选用）。");
            runOnUiThread(() -> {
                Intent createIntent = new Intent(Intent.ACTION_CREATE_DOCUMENT);
                createIntent.addCategory(Intent.CATEGORY_OPENABLE);
                createIntent.setType("application/zip");
                createIntent.putExtra(Intent.EXTRA_TITLE, validatedTestSaveName);
                startActivityForResult(createIntent, REQ_SAVE_TEST_SAVE_COPY);
            });
        } catch (Exception e) {
            postLog("测试存档校验失败：" + e.getMessage());
        } finally {
            runOnUiThread(() -> saveToolButton.setEnabled(true));
        }
    }

    private void writeStagedTestSaveCopy(Uri outUri) {
        byte[] data = validatedTestSaveZipBytes;
        if (data == null) return;
        try (OutputStream out = getContentResolver().openOutputStream(outUri, "wt")) {
            if (out == null) throw new IllegalStateException("无法写入目标路径");
            out.write(data);
            postLog("标准存档副本已写入系统所选路径。请进入 ANANKE 主菜单点击右下角圆形存档钮导入使用。");
        } catch (Exception e) {
            postLog("保存存档副本失败：" + e.getMessage());
        }
    }

    private static byte[] validateAndNormalizeSave(byte[] raw, String name) throws Exception {
        if (raw.length < 4) throw new IllegalArgumentException("文件过短");
        int i = 0;
        while (i < raw.length && Character.isWhitespace(raw[i] & 0xFF)) i++;
        if (i < raw.length && raw[i] == '{') {
            JSONObject obj = new JSONObject(new String(raw, StandardCharsets.UTF_8));
            byte[] hq = Base64.decode(obj.getString("headquarterBase64"), Base64.DEFAULT);
            checkHqBytes(hq);
            ByteArrayOutputStream zout = new ByteArrayOutputStream();
            try (ZipOutputStream zos = new ZipOutputStream(zout)) {
                zos.putNextEntry(new ZipEntry("headquarter.sav"));
                zos.write(hq);
                zos.closeEntry();
                if (obj.has("files")) {
                    JSONObject files = obj.getJSONObject("files");
                    java.util.Iterator<String> it = files.keys();
                    while (it.hasNext()) {
                        String k = it.next();
                        if (!"headquarter.sav".equals(k) && !k.contains("..") && !k.startsWith("/")) {
                            zos.putNextEntry(new ZipEntry(k));
                            zos.write(Base64.decode(files.getString(k), Base64.DEFAULT));
                            zos.closeEntry();
                        }
                    }
                }
            }
            return zout.toByteArray();
        }
        // ZIP input
        byte[] hqFound = null;
        try (ZipInputStream zis = new ZipInputStream(new ByteArrayInputStream(raw))) {
            ZipEntry e;
            while ((e = zis.getNextEntry()) != null) {
                if (!e.isDirectory() && "headquarter.sav".equals(e.getName())) {
                    ByteArrayOutputStream hqBuf = new ByteArrayOutputStream();
                    byte[] b = new byte[16384];
                    int r;
                    while ((r = zis.read(b)) != -1) hqBuf.write(b, 0, r);
                    hqFound = hqBuf.toByteArray();
                }
            }
        }
        if (hqFound == null) throw new IllegalArgumentException("压缩包中缺少 headquarter.sav: " + name);
        checkHqBytes(hqFound);
        return raw;
    }

    private static void checkHqBytes(byte[] hq) throws Exception {
        if (hq.length < 28) throw new IllegalArgumentException("headquarter.sav 长度无效");
        long magic = (hq[0] & 0xFFL) | ((hq[1] & 0xFFL) << 8) | ((hq[2] & 0xFFL) << 16) | ((hq[3] & 0xFFL) << 24);
        if (magic != 0x45415359L && magic != 0x31535743L) {
            throw new IllegalArgumentException("非法的总部存档魔数");
        }
        long ver = (hq[4] & 0xFFL) | ((hq[5] & 0xFFL) << 8) | ((hq[6] & 0xFFL) << 16) | ((hq[7] & 0xFFL) << 24);
        if (ver != 1L && ver != 115L && ver != 117L) {
            throw new IllegalArgumentException("不兼容的存档版本: " + ver);
        }
        long len = (hq[8] & 0xFFL) | ((hq[9] & 0xFFL) << 8) | ((hq[10] & 0xFFL) << 16) | ((hq[11] & 0xFFL) << 24);
        if (len != hq.length - 28L) {
            throw new IllegalArgumentException("headquarter.sav 长度不匹配");
        }
        MessageDigest md = MessageDigest.getInstance("MD5");
        md.update(hq, 28, hq.length - 28);
        md.update((magic == 0x31535743L ? "crownless1" : "ew6android").getBytes(StandardCharsets.US_ASCII));
        if (!Arrays.equals(md.digest(), Arrays.copyOfRange(hq, 12, 28))) {
            throw new IllegalArgumentException("MD5 校验未通过");
        }
    }

    private String queryDisplayName(Uri uri) {
        try (Cursor c = getContentResolver().query(uri, new String[]{OpenableColumns.DISPLAY_NAME}, null, null, null)) {
            if (c != null && c.moveToFirst()) {
                String n = c.getString(0);
                if (n != null && !n.isEmpty()) return n;
            }
        } catch (Throwable ignored) {}
        String last = uri.getLastPathSegment();
        return last != null ? last : "selected_save";
    }

    private void buildAndInstallFromUri(Uri uri) {
        File cachedStock = new File(getCacheDir(), "selected-stock-input.tmp");
        try {
            updateUi(InstallProgressState.Stage.VERIFYING_STOCK, 0, 1, "正在拷贝并计算原版 APK SHA-256 指纹...");
            MessageDigest md = MessageDigest.getInstance("SHA-256");
            long total = 0L;
            try (InputStream in = getContentResolver().openInputStream(uri);
                 FileOutputStream out = new FileOutputStream(cachedStock)) {
                if (in == null) {
                    postLog("无法打开所选原版 APK 输入流。");
                    return;
                }
                byte[] buf = new byte[1024 * 1024];
                int n;
                while ((n = in.read(buf)) != -1) {
                    md.update(buf, 0, n);
                    out.write(buf, 0, n);
                    total += n;
                }
            }
            String sha = AnankeCertBinder.toHexLower(md.digest());
            BaselineRegistry.BaselineSpec matched = BaselineRegistry.matchBySizeAndSha(total, sha);
            if (matched == null) {
                postLog("校验失败：所选文件 (" + total + " bytes, sha256=" + sha + ") 不是精确原版 Purgatory 12.5/12.4，已拒绝继续。");
                return;
            }
            if (!matched.isPrimary) {
                postLog("检测到 12.4 回退参照包，但当前 ANANKE 安装载荷绑定主基底 Purgatory 12.5 ("
                        + BaselineRegistry.PURGATORY_12_5.expectedBytes + " bytes)，请选择 12.5 原包。");
                return;
            }
            postLog("核验通过：" + matched.label + " (" + total + " bytes)");

            File distDir = new File(getFilesDir(), "ananke_dist");
            if (!distDir.exists()) {
                distDir.mkdirs();
            }
            File outputApk = new File(distDir, "ANANKE-1.0.0.apk");
            File installerApk = new File(getApplicationInfo().sourceDir);
            File p12File = new File(getFilesDir(), "ananke-local-signer.p12");
            AnankeCertBinder.SignerIdentity signer = AnankeCertBinder.loadOrCreateLocalSigner(p12File);

            AnankeGameAssembler.assemble(
                    cachedStock,
                    installerApk,
                    getCacheDir(),
                    outputApk,
                    signer.privateKey,
                    signer.certificate,
                    new AnankeGameAssembler.ProgressListener() {
                        @Override
                        public void onStage(InstallProgressState.Stage stage, int done, int totalSteps, String message) {
                            updateUi(stage, done, totalSteps, message);
                        }
                    });

            postLog("正在调起 Android 系统安装器安装 ANANKE (" + outputApk.length() + " bytes)...");
            AnankeInstallSession.install(this, outputApk);
        } catch (Exception e) {
            postLog("合成异常：" + e.getMessage());
        } finally {
            cachedStock.delete();
            runOnUiThread(() -> {
                pickButton.setEnabled(true);
                saveToolButton.setEnabled(true);
            });
        }
    }

    private void updateUi(InstallProgressState.Stage stage, int done, int total, String line) {
        progressState.update(stage, done, total);
        runOnUiThread(() -> {
            progressBar.setProgress(progressState.getPercent());
            statusView.setText(progressState.formatSummaryZh());
            if (line != null) {
                logView.append(line + "\n");
            }
        });
    }

    private void postLog(String msg) {
        runOnUiThread(() -> logView.append(msg + "\n"));
    }
}
