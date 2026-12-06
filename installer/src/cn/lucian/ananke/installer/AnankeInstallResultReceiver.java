package cn.lucian.ananke.installer;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageInstaller;

/**
 * Receives Android PackageInstaller session commit callbacks asynchronously and relays status
 * both to SharedPreferences/diagnostics and to MainActivity if open.
 */
public final class AnankeInstallResultReceiver extends BroadcastReceiver {
    static final String ACTION_INSTALL_RESULT = "cn.lucian.ananke.installer.INSTALL_STATUS";
    static final String PREFS_NAME = "ananke_install_state";

    @Override
    public void onReceive(Context context, Intent intent) {
        if (intent == null || !ACTION_INSTALL_RESULT.equals(intent.getAction())) {
            return;
        }
        int status = intent.getIntExtra(PackageInstaller.EXTRA_STATUS, PackageInstaller.STATUS_FAILURE);
        String msg = intent.getStringExtra(PackageInstaller.EXTRA_STATUS_MESSAGE);

        if (status == PackageInstaller.STATUS_PENDING_USER_ACTION) {
            Intent confirm = intent.getParcelableExtra(Intent.EXTRA_INTENT);
            if (confirm != null) {
                confirm.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
                try {
                    context.startActivity(confirm);
                } catch (Throwable t) {
                    saveResult(context, "未能拉起系统安装确认页面：" + t.getMessage());
                }
            }
            return;
        }

        String playerText;
        if (status == PackageInstaller.STATUS_SUCCESS) {
            playerText = "系统安装成功！现在可以点击「启动游戏」打开 ANANKE。";
        } else {
            playerText = formatInstallError(status, msg);
        }
        AnankeDiagnostics.recordInstallStatus(context, "status=" + status + " msg=" + (msg == null ? "" : msg));
        saveResult(context, playerText);

        Intent forward = new Intent(context, MainActivity.class);
        forward.setAction(ACTION_INSTALL_RESULT);
        forward.putExtra("resolved_message", playerText);
        forward.putExtra(PackageInstaller.EXTRA_STATUS, status);
        forward.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_SINGLE_TOP);
        try {
            context.startActivity(forward);
        } catch (Throwable ignored) {}
    }

    private static void saveResult(Context ctx, String text) {
        ctx.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE)
                .edit()
                .putString("result", text)
                .apply();
    }

    static String formatInstallError(int status, String rawMsg) {
        String detail = rawMsg == null ? "" : rawMsg;
        if (detail.contains("INSTALL_FAILED_UPDATE_INCOMPATIBLE") || detail.contains("SIGNATURES")) {
            return "安装失败：手机里已安装的 ANANKE 签名不一致。\n"
                    + "如果之前换过安装包签名，请先到「存档管理 -> 恢复更新签名」导入之前的备份；或先卸载旧版 ANANKE 再安装。";
        }
        if (detail.contains("INSTALL_FAILED_INSUFFICIENT_STORAGE")) {
            return "安装失败：手机剩余存储空间不足，请至少清理出 6 GB 可用空间后重试安装。";
        }
        if (status == PackageInstaller.STATUS_FAILURE_ABORTED) {
            return "已取消安装，游戏未改动。";
        }
        return "安装未完成（状态码 " + status + "）：" + (detail.isEmpty() ? "请重试或导出运行诊断" : detail);
    }
}
