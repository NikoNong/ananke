package cn.lucian.ananke.installer;

/**
 * ANANKE 安装器分阶段数字进度追踪（保留原安装器稳定性与精确数字进度反馈）。
 */
public final class InstallProgressState {
    public enum Stage {
        IDLE(0, "等待选择原版 Purgatory 12.5 安装包"),
        VERIFYING_STOCK(15, "正在校验原版安装包 SHA-256 指纹与结构"),
        UNPACKING_ASSETS(40, "正在提取保留资源并剔除已取消旧模块"),
        APPLYING_OVERLAY(68, "正在合入 ANANKE 前传数据与五比例安全布局"),
        SIGNING_PACKAGE(88, "正在封装并签发独立应用 cn.lucian.ananke.game"),
        READY_TO_INSTALL(100, "构建完成，准备调起系统安装 ANANKE 1.0.0");

        public final int percent;
        public final String messageZh;

        Stage(int percent, String messageZh) {
            this.percent = percent;
            this.messageZh = messageZh;
        }
    }

    private Stage stage = Stage.IDLE;
    private int currentBytesProcessed;
    private int totalEntries;

    public synchronized void update(Stage newStage, int processed, int total) {
        this.stage = newStage;
        this.currentBytesProcessed = processed;
        this.totalEntries = total;
    }

    public synchronized String formatSummaryZh() {
        if (totalEntries > 0) {
            return String.format("%d%% · %s (%d/%d)", stage.percent, stage.messageZh, currentBytesProcessed, totalEntries);
        }
        return String.format("%d%% · %s", stage.percent, stage.messageZh);
    }

    public synchronized int getPercent() {
        return stage.percent;
    }
}
