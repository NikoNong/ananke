package cn.lucian.ananke.game;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import java.io.File;
import java.io.InputStream;
import java.io.OutputStream;

/**
 * Transparent fallback Activity hosted in :ananke_savebridge for devices (Honor/Huawei/Xiaomi/OPPO/vivo)
 * whose background association-start restrictions block ContentProvider-only binding from ANANKE Installer.
 */
public final class AnankeSaveBridgeActivity extends Activity {
    private static final String MSG_DENIED = "只有官方 ANANKE Installer 可以使用此存档通道";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        if (!AnankeSaveBridgeProvider.isCallerTrustedPackage(this, getCallingPackage())) {
            finishWithResult(false, false, false, MSG_DENIED);
            return;
        }
        final Intent intent = getIntent();
        final String op = intent != null ? intent.getStringExtra("op") : null;
        final Uri dataUri = intent != null ? intent.getData() : null;

        new Thread(() -> executeOp(op, dataUri), "ananke-save-bridge-act").start();
    }

    private void executeOp(String op, Uri dataUri) {
        try {
            synchronized (AnankeSaveBridgeProvider.LOCK) {
                File saveDir = AnankeSaveBridgeProvider.resolveSaveDir(this);
                if ("status".equals(op)) {
                    boolean hasSave = new File(saveDir, AnankeSaveValidator.HQ).isFile();
                    boolean hasRollback = AnankeSaveValidator.hasPreImportSnapshot(saveDir);
                    finishWithResult(true, hasSave, hasRollback, AnankeSaveValidator.readSummary(saveDir));
                    return;
                }
                if ("import".equals(op)) {
                    if (dataUri == null) {
                        finishWithResult(false, false, false, "未传入待导入存档地址");
                        return;
                    }
                    AnankeSaveBridgeProvider.stopGameProcesses(this);
                    try (InputStream in = getContentResolver().openInputStream(dataUri)) {
                        if (in == null) {
                            finishWithResult(false, false, false, "无法读取 Installer 传递的存档数据");
                            return;
                        }
                        String msg = AnankeSaveValidator.importAtomic(saveDir, in, "bridge_import");
                        finishWithResult(true, true, AnankeSaveValidator.hasPreImportSnapshot(saveDir), msg);
                    }
                    return;
                }
                if ("export".equals(op)) {
                    if (dataUri == null) {
                        finishWithResult(false, false, false, "未传入导出目标地址");
                        return;
                    }
                    try (OutputStream out = getContentResolver().openOutputStream(dataUri, "wt")) {
                        if (out == null) {
                            finishWithResult(false, false, false, "无法写入所选导出位置");
                            return;
                        }
                        int count = AnankeSaveValidator.exportZip(saveDir, out);
                        finishWithResult(true, true, AnankeSaveValidator.hasPreImportSnapshot(saveDir),
                                "OK:" + count);
                    }
                    return;
                }
                if ("restore".equals(op)) {
                    AnankeSaveBridgeProvider.stopGameProcesses(this);
                    String msg = AnankeSaveValidator.restorePreImportSnapshot(saveDir);
                    finishWithResult(true, true, AnankeSaveValidator.hasPreImportSnapshot(saveDir), msg);
                    return;
                }
                finishWithResult(false, false, false, "未知存档通道操作：" + op);
            }
        } catch (Throwable t) {
            String msg = t.getMessage() != null ? t.getMessage() : t.getClass().getSimpleName();
            finishWithResult(false, false, false, msg);
        }
    }

    private void finishWithResult(final boolean ok, final boolean hasSave, final boolean hasRollback, final String msg) {
        runOnUiThread(() -> {
            Intent res = new Intent();
            res.putExtra("ok", ok);
            res.putExtra("hasSave", hasSave);
            res.putExtra("hasRollback", hasRollback);
            res.putExtra("message", msg);
            setResult(RESULT_OK, res);
            finish();
        });
    }
}
