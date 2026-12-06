package cn.lucian.ananke.patch;

import java.util.Arrays;
import java.util.Collections;
import java.util.List;

/**
 * ANANKE 查将与筛选可见入口注册表（修复旧 2.9.37 仅有源码缺失入口缺陷，对应 F002）。
 * 覆盖三处玩家高频界面：任命面板、将领列表、酒馆招募。
 */
public final class AnankeGeneralSearchRegistry {
    public enum EntryScene {
        APPOINTMENT("panel_general_appoint", "btn_ananke_search_appoint", "任命界面查将"),
        GENERAL_ROSTER("panel_general_list", "btn_ananke_search_roster", "将领列表查将"),
        TAVERN("panel_tavern", "btn_ananke_search_tavern", "酒馆查将与筛选");

        public final String containerId;
        public final String buttonId;
        public final String labelZh;

        EntryScene(String containerId, String buttonId, String labelZh) {
            this.containerId = containerId;
            this.buttonId = buttonId;
            this.labelZh = labelZh;
        }
    }

    public static List<EntryScene> requiredEntryScenes() {
        return Collections.unmodifiableList(Arrays.asList(EntryScene.values()));
    }

    public static List<String> supportedFilters() {
        return Arrays.asList("nameOrSlug", "troopSpecialty", "faction", "statusAvailableOnly", "favoritesOnly");
    }

    private AnankeGeneralSearchRegistry() {}
}
