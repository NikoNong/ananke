/* ANANKE 设置页与界面布局安全桩：严禁删除原版未判空 XML 节点（btn_showAd/img_ad_switch），彻底禁用 F001 手动 UI 缩放。 */
#include <stdint.h>

typedef struct {
    const char *node_id;
    uint8_t keep_in_xml;
    uint8_t visible;
} AnankeProtectedXmlNode;

static const AnankeProtectedXmlNode k_protected_nodes[] = {
    { "btn_showAd", 1u, 0u },
    { "img_ad_switch", 1u, 0u },
    { "btn_policy_open2917", 1u, 0u },
};

int ananke_settings_is_manual_ui_scale_enabled(void) {
    /* F001 永久移除：强制采用五比例自动布局适配，禁止手动 UI 缩放 */
    return 0;
}

uint32_t ananke_protected_xml_node_count(void) {
    return (uint32_t)(sizeof(k_protected_nodes) / sizeof(k_protected_nodes[0]));
}

const char *ananke_protected_xml_node_id(uint32_t index) {
    if (index >= ananke_protected_xml_node_count()) return "";
    return k_protected_nodes[index].node_id;
}
