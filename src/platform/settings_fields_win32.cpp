#include "core/setting_keys.hpp"
#include "platform/settings_dialog_ids.h"
#include "platform/settings_fields.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <format>
#include <stdexcept>
#include <string>
#include <system_error>
#include <variant>

namespace libero::platform
{
namespace
{

struct Field
{
    int control;
    std::string_view key;
};

// The control that shows each setting. run_setup has the Run setup button instead.
constexpr std::array kFields{
    Field{IDC_SCROLL_DOWN_WINKS, "scroll_down_winks"},
    Field{IDC_SCROLL_UP_WINKS, "scroll_up_winks"},
    Field{IDC_PAUSE_WINKS, "pause_winks"},
    Field{IDC_AUTO_SCROLL_WINKS, "auto_scroll_winks"},
    Field{IDC_WINK_GAP, "wink_gap_ms"},
    Field{IDC_LONGEST_WINK, "longest_wink_ms"},
    Field{IDC_COUNT_BLINKS, "count_blinks"},
    Field{IDC_SHORTEST_BLINK, "shortest_blink_ms"},
    Field{IDC_CAMERA, "camera"},
    Field{IDC_PREVIEW_WIDTH, "preview_width"},
    Field{IDC_ALWAYS_ON_TOP, "always_on_top"},
    Field{IDC_START_AT_LOGIN, "start_at_login"},
    Field{IDC_SCROLL_NOTCHES, "scroll_notches"},
    Field{IDC_SCROLL_BY_PAGE, "scroll_by_page"},
    Field{IDC_AUTO_SCROLL_INTERVAL, "auto_scroll_interval_ms"},
    Field{IDC_SMOOTH_AUTO_SCROLL, "smooth_auto_scroll"},
    Field{IDC_EYE_CLOSE_RATIO, "eye_close_ratio"},
    Field{IDC_EYE_OPEN_RATIO, "eye_open_ratio"},
    Field{IDC_SHOW_EYE_OPENNESS, "show_eye_openness"},
};

// Calls `visit(field, setting)` for each field and the setting it shows.
template <typename Visit> void forEachField(Settings& settings, Visit visit)
{
    const auto keys = settingKeys(settings);
    for (const Field& field : kFields)
    {
        const auto key = std::ranges::find(keys, field.key, &SettingKey::name);
        std::visit([&](auto* setting) { visit(field, *setting); }, key->value);
    }
}

void show(HWND dialog, const Field& field, int value)
{
    SetDlgItemInt(dialog, field.control, static_cast<UINT>(value), TRUE);
}

void show(HWND dialog, const Field& field, std::chrono::milliseconds value)
{
    show(dialog, field, static_cast<int>(value.count()));
}

void show(HWND dialog, const Field& field, bool value)
{
    CheckDlgButton(dialog, field.control, value ? BST_CHECKED : BST_UNCHECKED);
}

void show(HWND dialog, const Field& field, double value)
{
    SetDlgItemTextA(dialog, field.control, std::format("{}", value).c_str());
}

void read(HWND dialog, const Field& field, int& value)
{
    BOOL ok = FALSE;
    const UINT number = GetDlgItemInt(dialog, field.control, &ok, TRUE);
    if (!ok)
        throw std::invalid_argument(std::string(field.key) + " must be a whole number");
    value = static_cast<int>(number);
}

void read(HWND dialog, const Field& field, std::chrono::milliseconds& value)
{
    int count = 0;
    read(dialog, field, count);
    value = std::chrono::milliseconds(count);
}

void read(HWND dialog, const Field& field, bool& value)
{
    value = IsDlgButtonChecked(dialog, field.control) == BST_CHECKED;
}

void read(HWND dialog, const Field& field, double& value)
{
    std::array<char, 32> buffer{};
    const int length = GetDlgItemTextA(dialog, field.control, buffer.data(), static_cast<int>(buffer.size()));
    std::string text(buffer.data(), static_cast<std::size_t>(length));
    // Many people write decimals with a comma.
    std::ranges::replace(text, ',', '.');
    std::erase_if(text, [](unsigned char c) { return std::isspace(c) != 0; });

    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc() || end != text.data() + text.size())
        throw std::invalid_argument(std::string(field.key) + " must be a number");
}

} // namespace

void showFields(HWND dialog, Settings settings)
{
    forEachField(settings, [dialog](const Field& field, const auto& value) { show(dialog, field, value); });
}

Settings readFields(HWND dialog, Settings settings)
{
    forEachField(settings, [dialog](const Field& field, auto& value) { read(dialog, field, value); });
    return settings;
}

int fieldNamedIn(std::string_view message)
{
    int control = 0;
    std::size_t first = std::string_view::npos;
    for (const Field& field : kFields)
    {
        if (const std::size_t at = message.find(field.key); at < first)
        {
            first = at;
            control = field.control;
        }
    }
    return control;
}

} // namespace libero::platform
