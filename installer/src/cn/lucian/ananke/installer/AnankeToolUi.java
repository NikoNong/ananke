package cn.lucian.ananke.installer;

import android.app.Activity;
import android.content.res.ColorStateList;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.view.View;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.TextView;
import java.util.ArrayList;
import java.util.List;

/**
 * ANANKE Installer dual-Tab warm-parchment card UI:
 * - Dark brown top bar (#381d16) displaying ANANKE Installer & current version
 * - Warm parchment page (#f6f1e8) with centered responsive 720dp white rounded cards
 * - Crimson primary actions (#8c2d20) & warm beige secondary actions (#eee5d8)
 * - Bottom dual-Tab navigation bar: [生成游戏] | [存档管理]
 */
final class AnankeToolUi {
    interface Actions {
        void run(String name);
    }

    static final int HEADER_BG = 0xff381d16;
    static final int TITLE_TEXT = 0xfff7edce;
    static final int VERSION_TEXT = 0xffdfc9a8;
    static final int PAPER_BG = 0xfff6f1e8;
    static final int CARD_BG = 0xffffffff;
    static final int CARD_BORDER = 0xffe4d9ca;
    static final int INK = 0xff36271f;
    static final int MUTED = 0xff75685a;
    static final int ACCENT = 0xff8c2d20;
    static final int BEIGE = 0xffeee5d8;
    static final int BEIGE_BORDER = 0xffdfd3c3;

    final Activity a;
    final Actions action;
    final LinearLayout root;
    final ScrollView buildPage;
    final ScrollView backupPage;
    final TextView status;
    final TextView backupStatus;
    final ProgressBar progress;
    final Button install;
    final Button save;
    final Button buildTab;
    final Button backupTab;
    final View buildIndicator;
    final View backupIndicator;
    final List<Button> controls = new ArrayList<>();
    boolean backupSelected;

    AnankeToolUi(Activity a, Actions action) {
        this.a = a;
        this.action = action;

        root = column();
        root.setFitsSystemWindows(true);
        root.setBackgroundColor(PAPER_BG);

        // Top dark-brown brand bar
        LinearLayout header = band(LinearLayout.VERTICAL, 20, 14, 14);
        header.setBackgroundColor(HEADER_BG);
        TextView title = text("ANANKE Installer", 19, true);
        title.setTextColor(TITLE_TEXT);
        header.addView(title);
        TextView version = text(BaselineRegistry.INSTALLER_VERSION_DISPLAY + " · 基于 Purgatory 12.5", 12, false);
        version.setTextColor(VERSION_TEXT);
        version.setPadding(0, dp(4), 0, 0);
        header.addView(version);
        root.addView(header);

        // Main scrollable content frame holding Tab 0 & Tab 1
        FrameLayout content = new FrameLayout(a);
        root.addView(content, new LinearLayout.LayoutParams(-1, 0, 1));

        // === Tab 0: 生成游戏 ===
        LinearLayout buildBody = body();
        buildPage = scroll(buildBody, 0x00a00101);
        content.addView(buildPage, new FrameLayout.LayoutParams(-1, -1));

        LinearLayout genCard = card(buildBody, "生成游戏");
        genCard.addView(note("选择 Purgatory 12.5 版本安装包（ttzl12.5_sign.apk.1）· 至少预留 11.5 GB 可用空间"));
        button(genCard, "选择原包并生成", "build", true);

        progress = new ProgressBar(a, null, android.R.attr.progressBarStyleHorizontal);
        progress.setMax(100);
        progress.setProgressTintList(ColorStateList.valueOf(ACCENT));
        progress.setVisibility(View.GONE);
        LinearLayout.LayoutParams progLp = new LinearLayout.LayoutParams(-1, dp(6));
        progLp.topMargin = dp(8);
        genCard.addView(progress, progLp);

        status = note("就绪。仅读取精确原版 Purgatory 12.5 安装包，本地合成并签发独立包 cn.lucian.ananke.game。");
        status.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
        genCard.addView(status);

        install = button(genCard, "安装游戏", "install", true);
        save = button(genCard, "保存游戏 APK", "save", false);
        ready(false);

        LinearLayout gameCard = card(buildBody, "游戏");
        gameCard.addView(note("启动已安装的 ANANKE，或导出构建、签名与存档通道运行诊断包以便排查问题。"));
        button(gameCard, "启动游戏", "launch", false);
        button(gameCard, "导出运行诊断", "diagnostics", false);

        // === Tab 1: 存档管理 ===
        LinearLayout backupBody = body();
        backupPage = scroll(backupBody, 0x00a00102);
        content.addView(backupPage, new FrameLayout.LayoutParams(-1, -1));

        LinearLayout savesCard = card(backupBody, "存档管理");
        button(savesCard, "导入游戏存档", "importGame", true);
        button(savesCard, "导出游戏存档", "exportGame", false);
        button(savesCard, "恢复导入前的存档", "restoreGame", false);
        savesCard.addView(note(
                "支持 ANANKE 与原版 Purgatory 存档按文件内容识别互通（不依赖文件名，zip / json / headquarter.sav 均可）。"
                        + "导入前会通过系统文件选择器由您自选路径备份当前存档，亦可随时一键回滚至导入前备份。"));
        backupStatus = note("");
        backupStatus.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
        savesCard.addView(backupStatus);

        LinearLayout signingCard = card(backupBody, "更新签名");
        signingCard.addView(note("卸载或重装 ANANKE Installer 前请先备份更新签名，避免更换签名后无法直接覆盖更新游戏。"));
        button(signingCard, "备份更新签名", "backupKey", false);
        button(signingCard, "恢复更新签名", "restoreKey", false);

        LinearLayout packageCard = card(backupBody, "安装包");
        packageCard.addView(note("直接读取此前通过「保存游戏 APK」留存的 ANANKE 安装包并校验签名与引擎指纹后直接安装，无需重复合成。"));
        button(packageCard, "恢复已保存的安装包", "restoreGameApk", false);

        // Bottom divider + dual-Tab navigation bar
        View divider = new View(a);
        divider.setBackgroundColor(CARD_BORDER);
        root.addView(divider, new LinearLayout.LayoutParams(-1, dp(1)));

        LinearLayout navBand = band(LinearLayout.HORIZONTAL, 8, 2, 4);
        navBand.setBackgroundColor(CARD_BG);
        buildIndicator = new View(a);
        backupIndicator = new View(a);
        buildTab = navTab(navBand, "生成游戏", false, buildIndicator);
        backupTab = navTab(navBand, "存档管理", true, backupIndicator);
        root.addView(navBand);

        select(false);
    }

    int dp(int n) {
        return Math.round(n * a.getResources().getDisplayMetrics().density);
    }

    LinearLayout column() {
        LinearLayout l = new LinearLayout(a);
        l.setOrientation(LinearLayout.VERTICAL);
        return l;
    }

    LinearLayout band(int orientation, int minSide, int top, int bottom) {
        LinearLayout band = new LinearLayout(a) {
            @Override
            protected void onMeasure(int widthSpec, int heightSpec) {
                int side = Math.max(dp(minSide), (MeasureSpec.getSize(widthSpec) - dp(720)) / 2);
                if (getPaddingLeft() != side) {
                    setPadding(side, dp(top), side, dp(bottom));
                }
                super.onMeasure(widthSpec, heightSpec);
            }
        };
        band.setOrientation(orientation);
        return band;
    }

    LinearLayout body() {
        return band(LinearLayout.VERTICAL, 16, 4, 18);
    }

    ScrollView scroll(LinearLayout body, int viewId) {
        ScrollView s = new ScrollView(a);
        s.setId(viewId);
        s.setFillViewport(true);
        s.addView(body);
        return s;
    }

    TextView text(String value, int size, boolean bold) {
        TextView t = new TextView(a);
        t.setText(value);
        t.setTextSize(size);
        t.setTextColor(INK);
        t.setLineSpacing(dp(2), 1f);
        if (bold) {
            t.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        }
        return t;
    }

    TextView note(String value) {
        TextView t = text(value, 13, false);
        t.setTextColor(MUTED);
        t.setPadding(0, dp(6), 0, dp(6));
        return t;
    }

    GradientDrawable bg(int color, int stroke) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(color);
        d.setCornerRadius(dp(14));
        if (stroke != 0) {
            d.setStroke(dp(1), stroke);
        }
        return d;
    }

    LinearLayout card(LinearLayout parent, String title) {
        LinearLayout l = column();
        l.setPadding(dp(16), dp(15), dp(16), dp(12));
        l.setBackground(bg(CARD_BG, CARD_BORDER));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, -2);
        lp.topMargin = dp(14);
        parent.addView(l, lp);
        l.addView(text(title, 18, true));
        return l;
    }

    Button button(LinearLayout parent, String title, String command, boolean primary) {
        Button b = new Button(a);
        b.setText(title);
        b.setAllCaps(false);
        b.setTextSize(15);
        b.setTypeface(Typeface.DEFAULT, primary ? Typeface.BOLD : Typeface.NORMAL);
        b.setTextColor(primary ? 0xffffffff : INK);
        b.setBackground(bg(primary ? ACCENT : BEIGE, primary ? 0 : BEIGE_BORDER));
        b.setStateListAnimator(null);
        b.setMinHeight(dp(48));
        b.setPadding(dp(12), dp(9), dp(12), dp(9));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(-1, -2);
        lp.topMargin = dp(8);
        lp.bottomMargin = dp(4);
        parent.addView(b, lp);
        b.setOnClickListener(v -> action.run(command));
        controls.add(b);
        return b;
    }

    Button navTab(LinearLayout parent, String title, boolean backup, View indicator) {
        LinearLayout col = column();
        indicator.setBackgroundColor(ACCENT);
        LinearLayout.LayoutParams indLp = new LinearLayout.LayoutParams(dp(44), dp(3));
        indLp.gravity = android.view.Gravity.CENTER_HORIZONTAL;
        col.addView(indicator, indLp);

        Button b = new Button(a);
        b.setText(title);
        b.setTextSize(14);
        b.setAllCaps(false);
        b.setBackgroundColor(0);
        b.setStateListAnimator(null);
        b.setMinHeight(dp(46));
        col.addView(b, new LinearLayout.LayoutParams(-1, -2));
        b.setOnClickListener(v -> select(backup));

        parent.addView(col, new LinearLayout.LayoutParams(0, -2, 1));
        return b;
    }

    void select(boolean backup) {
        backupSelected = backup;
        buildPage.setVisibility(backup ? View.GONE : View.VISIBLE);
        backupPage.setVisibility(backup ? View.VISIBLE : View.GONE);
        buildTab.setTextColor(backup ? MUTED : ACCENT);
        backupTab.setTextColor(backup ? ACCENT : MUTED);
        buildTab.setTypeface(null, backup ? Typeface.NORMAL : Typeface.BOLD);
        backupTab.setTypeface(null, backup ? Typeface.BOLD : Typeface.NORMAL);
        buildIndicator.setVisibility(backup ? View.INVISIBLE : View.VISIBLE);
        backupIndicator.setVisibility(backup ? View.VISIBLE : View.INVISIBLE);
    }

    void busy(boolean busy) {
        for (Button b : controls) {
            b.setEnabled(!busy);
            b.setAlpha(busy ? 0.55f : 1.0f);
        }
        buildTab.setEnabled(!busy);
        backupTab.setEnabled(!busy);
    }

    void ready(boolean ready) {
        install.setVisibility(ready ? View.VISIBLE : View.GONE);
        save.setVisibility(ready ? View.VISIBLE : View.GONE);
    }

    void message(String value) {
        status.setText(value);
        backupStatus.setText(value);
    }

    void progress(String text, int percent) {
        progress.setVisibility(View.VISIBLE);
        progress.setProgress(Math.max(0, Math.min(100, percent)));
        status.setText(text);
    }
}
