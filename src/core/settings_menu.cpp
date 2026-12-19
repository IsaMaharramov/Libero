#include "core/settings_menu.hpp"

#include "core/key_press.hpp"
#include "core/language.hpp"
#include "core/setting_keys.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <format>
#include <span>
#include <stdexcept>
#include <string_view>
#include <variant>

namespace libero
{
namespace
{

// The menu cannot type, so Left and Right go round these: no keys, which is off,
// and the common keys, or the languages.
constexpr auto kKeyChoices = [] {
    std::array<std::string_view, kCommonKeys.size() + 1> choices{""};
    std::ranges::copy(kCommonKeys, choices.begin() + 1);
    return choices;
}();
constexpr auto kLanguageChoices = [] {
    std::array<std::string_view, kLanguages.size() + 1> choices{"auto"};
    std::ranges::transform(kLanguages, choices.begin() + 1, &LanguageInfo::code);
    return choices;
}();

// A setting the menu lists, and how far Left or Right changes it at a time, or
// for text the values they go round.
struct Item
{
    std::string_view key;
    std::string_view label;
    double step = 0;
    double lowest = 0;
    double highest = 0;
    std::span<const std::string_view> choices{};
};

// In the order of the settings window on Windows. run_setup is the last row,
// which runs the setup rather than showing a value.
constexpr std::array kItems{
    Item{"scroll_down_winks", "Scroll down winks", 1, 2, 9},
    Item{"scroll_up_winks", "Scroll up winks", 1, 2, 9},
    Item{"pause_winks", "Pause winks", 1, 2, 9},
    Item{"auto_scroll_winks", "Auto-scroll winks", 1, 2, 9},
    Item{"wink_gap_ms", "Wink gap", 50, 300, 3000},
    Item{"longest_wink_ms", "Longest wink", 100, 300, 5000},
    Item{"count_blinks", "Count blinks"},
    Item{"shortest_blink_ms", "Shortest blink", 50, 0, 1000},
    Item{"key_1_winks", "Key 1 winks", 1, 2, 9},
    Item{"key_1", "Key 1", 0, 0, 0, kKeyChoices},
    Item{"key_2_winks", "Key 2 winks", 1, 2, 9},
    Item{"key_2", "Key 2", 0, 0, 0, kKeyChoices},
    Item{"key_3_winks", "Key 3 winks", 1, 2, 9},
    Item{"key_3", "Key 3", 0, 0, 0, kKeyChoices},
    Item{"language", "Language", 0, 0, 0, kLanguageChoices},
    Item{"camera", "Camera", 1, 0, 9},
    Item{"preview_width", "Preview width", 40, 160, 1920},
    Item{"compact_preview", "Compact preview"},
    Item{"always_on_top", "Always on top"},
    Item{"start_at_login", "Start at sign-in"},
    Item{"scroll_notches", "Scroll notches", 1, 1, 50},
    Item{"scroll_by_page", "Scroll by page"},
    Item{"auto_scroll_interval_ms", "Auto-scroll interval", 500, 500, 300000},
    Item{"smooth_auto_scroll", "Smooth auto-scroll"},
    Item{"eye_close_ratio", "Eye close ratio", 0.05, 0.05, 0.95},
    Item{"eye_open_ratio", "Eye open ratio", 0.05, 0.05, 0.95},
    Item{"show_eye_openness", "Show eye openness"},
};
constexpr std::size_t kRunSetup = kItems.size();

std::string shown(int value)
{
    return std::to_string(value);
}

std::string shown(bool value)
{
    return tr(value ? "on" : "off");
}

std::string shown(double value)
{
    return localNumber(std::format("{:.2f}", value));
}

std::string shown(std::chrono::milliseconds value)
{
    return trFormat("{} ms", value.count());
}

// Text is keys or a language, and no language code names a key.
std::string shown(const std::string& value)
{
    if (value.empty())
        return tr("off");
    if (value == "auto")
        return tr("Automatic");
    const auto language = std::ranges::find(kLanguages, value, &LanguageInfo::code);
    return language == kLanguages.end() ? value : std::string(language->name);
}

// Keeps `value` within the item's range. One typed into the file outside it stays
// where it is until the arrows move it back.
template <typename T> T moved(T value, T by, const Item& item)
{
    return std::clamp(value + by, std::min(value, static_cast<T>(item.lowest)),
                      std::max(value, static_cast<T>(item.highest)));
}

void step(int& value, const Item& item, int steps)
{
    value = moved(value, steps * static_cast<int>(item.step), item);
}

void step(bool& value, const Item&, int)
{
    value = !value;
}

// Rounded to hundredths, so that adding 0.05 a few times gives 0.8, not 0.80000001.
void step(double& value, const Item& item, int steps)
{
    value = std::round(moved(value, steps * item.step, item) * 100) / 100;
}

void step(std::chrono::milliseconds& value, const Item& item, int steps)
{
    int count = static_cast<int>(value.count());
    step(count, item, steps);
    value = std::chrono::milliseconds(count);
}

// Goes round the choices. Keys typed into the file that are none of them start
// from the first.
void step(std::string& value, const Item& item, int steps)
{
    const auto at = std::ranges::find(item.choices, value);
    const int count = static_cast<int>(item.choices.size());
    const int from = at == item.choices.end() ? 0 : static_cast<int>(at - item.choices.begin());
    value = item.choices[static_cast<std::size_t>(((from + steps) % count + count) % count)];
}

auto valueOf(const std::array<SettingKey, kSettingCount>& keys, std::string_view name)
{
    return std::ranges::find(keys, name, &SettingKey::name)->value;
}

} // namespace

SettingsMenu::SettingsMenu(const Settings& settings) : edited_(settings) {}

SettingsMenu::Action SettingsMenu::press(PreviewKey key)
{
    switch (key)
    {
    case PreviewKey::Up:
        selected_ = selected_ > 0 ? selected_ - 1 : 0;
        break;
    case PreviewKey::Down:
        selected_ = std::min(selected_ + 1, kRunSetup);
        break;
    case PreviewKey::Left:
        change(-1);
        break;
    case PreviewKey::Right:
        change(1);
        break;
    case PreviewKey::Escape:
        return Action::Cancel;
    case PreviewKey::Enter:
        return save();
    case PreviewKey::None:
    case PreviewKey::Settings:
    case PreviewKey::Record:
        break;
    }
    return Action::None;
}

std::vector<SettingsMenu::Row> SettingsMenu::rows() const
{
    Settings settings = edited_;
    const auto keys = settingKeys(settings);
    std::vector<Row> rows;
    for (const Item& item : kItems)
    {
        const auto value = valueOf(keys, item.key);
        rows.push_back({tr(item.label), std::visit([](auto* v) { return shown(*v); }, value)});
    }
    rows.push_back({tr("Run setup"), ""});
    return rows;
}

SettingsMenu::Action SettingsMenu::save()
{
    Settings saved = edited_;
    saved.runSetup = saved.runSetup || selected_ == kRunSetup;
    try
    {
        checkSettings(saved);
    }
    catch (const std::invalid_argument& error)
    {
        error_ = error.what();
        return Action::None;
    }
    edited_ = saved;
    return Action::Save;
}

void SettingsMenu::change(int steps)
{
    if (selected_ == kRunSetup)
        return;
    const Item& item = kItems[selected_];
    const auto keys = settingKeys(edited_);
    std::visit([&](auto* value) { step(*value, item, steps); }, valueOf(keys, item.key));
    error_.clear();
}

} // namespace libero
