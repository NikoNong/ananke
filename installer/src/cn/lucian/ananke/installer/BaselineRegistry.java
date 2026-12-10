package cn.lucian.ananke.installer;

import java.util.Arrays;
import java.util.Collections;
import java.util.List;

/**
 * ANANKE 安装器内置基底指纹注册表与版本校验契约（主基底 Purgatory 12.9，兼容历史参照 12.5 / 12.4）。
 */
public final class BaselineRegistry {
    public static final String INSTALLER_VERSION_DISPLAY = "1.0.0-ag10";
    public static final String TARGET_GAME_PACKAGE = "cn.lucian.ananke.game";
    public static final String TARGET_GAME_DISPLAY_NAME = "ANANKE";
    public static final String TARGET_GAME_VERSION = "1.0.0-ag10";
    public static final int TARGET_GAME_VERSION_CODE = 10010;
    public static final String STOCK_PURGATORY_PACKAGE = "com.easytech.androidttzldomesday.ew6w3";
    public static final String SAVE_BRIDGE_AUTHORITY = TARGET_GAME_PACKAGE + ".savebridge";
    public static final String SAVE_BRIDGE_ACTIVITY = TARGET_GAME_PACKAGE + ".AnankeSaveBridgeActivity";
    public static final long REQUIRED_FREE_BYTES = 12_348_030_976L; // 11.5 GiB

    public static final class BaselineSpec {
        public final String key;
        public final String label;
        public final long expectedBytes;
        public final String expectedSha256;
        public final boolean isPrimary;

        public BaselineSpec(String key, String label, long expectedBytes, String expectedSha256, boolean isPrimary) {
            this.key = key;
            this.label = label;
            this.expectedBytes = expectedBytes;
            this.expectedSha256 = expectedSha256;
            this.isPrimary = isPrimary;
        }
    }

    public static final BaselineSpec PURGATORY_12_9 = new BaselineSpec(
        "purgatory-12.9",
        "Purgatory 12.9 (ttzl12.9.apk)",
        2662805461L,
        "77310eaf1ad0aa94ada14bbf73760936c783b7577569b03ab73304e68b1dc7c6",
        true
    );

    public static final BaselineSpec PURGATORY_12_5 = new BaselineSpec(
        "purgatory-12.5",
        "Purgatory 12.5 (Historical Reference)",
        2994926102L,
        "6332a3c5a1ace0f17f4db477297b54a5c6e9cc219264aaf3638d76b53fd91cb8",
        false
    );

    public static final BaselineSpec PURGATORY_12_4 = new BaselineSpec(
        "purgatory-12.4",
        "Purgatory 12.4 (Historical Snapshot)",
        2721091488L,
        "67beb3fc0783d908da71051b16fa2df8821e60ba28c3e9079add8cd9f9e7c947",
        false
    );

    public static List<BaselineSpec> supportedBaselines() {
        return Collections.unmodifiableList(Arrays.asList(PURGATORY_12_9, PURGATORY_12_5, PURGATORY_12_4));
    }

    public static BaselineSpec matchBySizeAndSha(long bytes, String sha256Lower) {
        if (sha256Lower == null) return null;
        for (BaselineSpec spec : supportedBaselines()) {
            if (spec.expectedBytes == bytes && spec.expectedSha256.equalsIgnoreCase(sha256Lower)) {
                return spec;
            }
        }
        return null;
    }

    private BaselineRegistry() {}
}
