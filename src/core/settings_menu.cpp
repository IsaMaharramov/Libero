#include "core/settings_menu.hpp"

#include "core/setting_keys.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <format>
#include <stdexcept>
#include <string_view>
#include <variant>

namespace libero
{
namespace
{

// A setting the menu lists, and how far Left or Right changes it at a time.
struct Item
{
    std::string_view key;
    std::string_view label;
    double step = 0;
    double lowest = 0;
    double highest = 0;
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
    Item{"camera", "Camera", 1, 0, 9},
    Item{"preview_width", "Preview width", 40, 160, 1920},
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
    return value ? "on" : "off";
}

std::string shown(double value)
{
    return std::format("{:.2f}", value);
}

std::string shown(std::chrono::milliseconds value)
{
    return std::format("{} ms", value.count());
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
        rows.push_back({std::string(item.label), std::visit([](auto* v) { return shown(*v); }, value)});
    }
    rows.push_back({"Run setup", ""});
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
