package cn.lucian.ttzl.workbench;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;

public final class ContentInstallResult107 extends BroadcastReceiver {
    @Override public void onReceive(Context context, Intent intent) {
        if ((context.getPackageName() + GameInstallSet.RESULT).equals(intent.getAction())) {
            GameInstallSet.result(context, intent);
        } else if ((context.getPackageName() + ".CONTENT_RESULT").equals(intent.getAction())) {
            InstallSessions.result(context, ContentUpdate107.state(context), intent,
                "游戏内容已更新", "已取消安装", "游戏内容安装失败");
        }
    }
}
