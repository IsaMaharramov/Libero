#include "core/setting_keys.hpp"

namespace libero
{

std::array<SettingKey, kSettingCount> settingKeys(Settings& settings)
{
    return {{
        {"run_setup", &settings.runSetup},
        {"camera", &settings.camera},
        {"scroll_down_winks", &settings.winks.scrollDown},
        {"scroll_up_winks", &settings.winks.scrollUp},
        {"pause_winks", &settings.winks.togglePause},
        {"auto_scroll_winks", &settings.winks.autoScroll},
        {"key_1_winks", &settings.winks.keyRules[0].winks},
        {"key_1", &settings.winks.keyRules[0].keys},
        {"key_2_winks", &settings.winks.keyRules[1].winks},
        {"key_2", &settings.winks.keyRules[1].keys},
        {"key_3_winks", &settings.winks.keyRules[2].winks},
        {"key_3", &settings.winks.keyRules[2].keys},
        {"count_blinks", &settings.winks.countBlinks},
        {"shortest_blink_ms", &settings.winks.shortestBlink},
        {"wink_gap_ms", &settings.winks.gap},
        {"longest_wink_ms", &settings.winks.longest},
        {"scroll_notches", &settings.scrollNotches},
        {"scroll_by_page", &settings.scrollByPage},
        {"auto_scroll_interval_ms", &settings.autoScrollInterval},
        {"smooth_auto_scroll", &settings.smoothAutoScroll},
        {"preview_width", &settings.previewWidth},
        {"compact_preview", &settings.compactPreview},
        {"always_on_top", &settings.alwaysOnTop},
        {"start_at_login", &settings.startAtLogin},
        {"eye_close_ratio", &settings.eyes.closeRatio},
        {"eye_open_ratio", &settings.eyes.openRatio},
        {"show_eye_openness", &settings.showEyeOpenness},
        {"language", &settings.language},
    }};
}

} // namespace libero
