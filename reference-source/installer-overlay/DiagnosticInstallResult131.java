package cn.lucian.ttzl.workbench;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;

public final class DiagnosticInstallResult131 extends BroadcastReceiver {
    @Override public void onReceive(Context context, Intent intent) {
        if (!(context.getPackageName() + ".DIAGNOSTIC_RESULT").equals(intent.getAction())) return;
        InstallSessions.result(context, DiagnosticsUpdate131.state(context), intent,
            "诊断入口已更新，请再点「导出运行诊断」", "已取消诊断更新", "诊断更新未完成，请重试");
    }
}
