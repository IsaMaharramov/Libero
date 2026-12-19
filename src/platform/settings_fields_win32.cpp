#include "core/key_press.hpp"
#include "core/language.hpp"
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
#include <string_view>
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
// A key's winks come before the key, so a message about key_1_winks finds that
// field rather than key_1.
constexpr std::array kFields{
    Field{IDC_SCROLL_DOWN_WINKS, "scroll_down_winks"},
    Field{IDC_SCROLL_UP_WINKS, "scroll_up_winks"},
    Field{IDC_PAUSE_WINKS, "pause_winks"},
    Field{IDC_AUTO_SCROLL_WINKS, "auto_scroll_winks"},
    Field{IDC_WINK_GAP, "wink_gap_ms"},
    Field{IDC_LONGEST_WINK, "longest_wink_ms"},
    Field{IDC_COUNT_BLINKS, "count_blinks"},
    Field{IDC_SHORTEST_BLINK, "shortest_blink_ms"},
    Field{IDC_KEY_1_WINKS, "key_1_winks"},
    Field{IDC_KEY_1, "key_1"},
    Field{IDC_KEY_2_WINKS, "key_2_winks"},
    Field{IDC_KEY_2, "key_2"},
    Field{IDC_KEY_3_WINKS, "key_3_winks"},
    Field{IDC_KEY_3, "key_3"},
    Field{IDC_CAMERA, "camera"},
    Field{IDC_PREVIEW_WIDTH, "preview_width"},
    Field{IDC_COMPACT_PREVIEW, "compact_preview"},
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

// The fields of keys are lists of the common keys, filled as they are shown.
void show(HWND dialog, const Field& field, const std::string& value)
{
    for (const std::string_view key : kCommonKeys)
        SendDlgItemMessageA(dialog, field.control, CB_ADDSTRING, 0,
                            reinterpret_cast<LPARAM>(std::string(key).c_str()));
    SetDlgItemTextA(dialog, field.control, value.c_str());
}

// The field's text without the spaces around it.
std::string text(HWND dialog, const Field& field)
{
    std::array<char, 64> buffer{};
    const int length = GetDlgItemTextA(dialog, field.control, buffer.data(), static_cast<int>(buffer.size()));
    std::string_view text(buffer.data(), static_cast<std::size_t>(length));
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())))
        text.remove_prefix(1);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())))
        text.remove_suffix(1);
    return std::string(text);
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
    std::string number = text(dialog, field);
    // Many people write decimals with a comma.
    std::ranges::replace(number, ',', '.');

    const char* end = number.data() + number.size();
    const auto [last, error] = std::from_chars(number.data(), end, value);
    if (error != std::errc() || last != end)
        throw std::invalid_argument(std::string(field.key) + " must be a number");
}

void read(HWND dialog, const Field& field, std::string& value)
{
    value = text(dialog, field);
}

// The language list names each language in itself, after the system's.
void showLanguage(HWND dialog, std::string_view code)
{
    const auto add = [dialog](const std::string& name) {
        SendDlgItemMessageA(dialog, IDC_LANGUAGE, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name.c_str()));
    };
    add(tr("Automatic"));
    for (const LanguageInfo& language : kLanguages)
        add(std::string(language.name));
    const auto chosen = std::ranges::find(kLanguages, code, &LanguageInfo::code);
    const auto row = chosen == kLanguages.end() ? 0 : chosen - kLanguages.begin() + 1;
    SendDlgItemMessageA(dialog, IDC_LANGUAGE, CB_SETCURSEL, static_cast<WPARAM>(row), 0);
}

std::string readLanguage(HWND dialog)
{
    const auto row = SendDlgItemMessageA(dialog, IDC_LANGUAGE, CB_GETCURSEL, 0, 0);
    const bool named = row >= 1 && static_cast<std::size_t>(row) <= kLanguages.size();
    return named ? std::string(kLanguages[static_cast<std::size_t>(row - 1)].code) : "auto";
}

} // namespace

void translateTexts(HWND dialog)
{
    const auto translate = [](HWND window, LPARAM) -> BOOL {
        std::array<char, 256> text{};
        if (GetWindowTextA(window, text.data(), static_cast<int>(text.size())) > 0)
            SetWindowTextA(window, tr(text.data()).c_str());
        return TRUE;
    };
    translate(dialog, 0);
    EnumChildWindows(dialog, translate, 0);
}

void showFields(HWND dialog, Settings settings)
{
    forEachField(settings, [dialog](const Field& field, const auto& value) { show(dialog, field, value); });
    showLanguage(dialog, settings.language);
}

Settings readFields(HWND dialog, Settings settings)
{
    forEachField(settings, [dialog](const Field& field, auto& value) { read(dialog, field, value); });
    settings.language = readLanguage(dialog);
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
