#include "core/settings.hpp"

#include "core/auto_scroll.hpp"
#include "core/key_press.hpp"
#include "core/language.hpp"
#include "core/setting_keys.hpp"

#include <opencv2/core.hpp>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace libero
{
namespace
{

constexpr std::chrono::milliseconds kShortestWinkTiming{300};

void check(bool condition, const std::string& message)
{
    if (!condition)
        throw std::invalid_argument(message);
}

void read(const cv::FileNode& node, int& value)
{
    check(node.isInt(), node.name() + " must be a whole number");
    value = static_cast<int>(node);
}

void read(const cv::FileNode& node, double& value)
{
    check(node.isInt() || node.isReal(), node.name() + " must be a number");
    value = static_cast<double>(node);
}

// OpenCV's YAML reader has no booleans: OpenCV 4 reads true and false as text, and
// OpenCV 5 as the numbers 1 and 0.
std::string boolText(const cv::FileNode& node)
{
    if (node.isString())
        return node.string();
    if (node.isInt() && static_cast<int>(node) == 1)
        return "true";
    if (node.isInt() && static_cast<int>(node) == 0)
        return "false";
    return {};
}

void read(const cv::FileNode& node, bool& value)
{
    const std::string text = boolText(node);
    check(text == "true" || text == "false", node.name() + " must be true or false");
    value = text == "true";
}

void read(const cv::FileNode& node, std::chrono::milliseconds& value)
{
    int milliseconds = 0;
    read(node, milliseconds);
    value = std::chrono::milliseconds(milliseconds);
}

// A digit key, such as key_1: 5, reads as a number.
void read(const cv::FileNode& node, std::string& value)
{
    check(node.isString() || node.isInt(), node.name() + " must be text");
    value = node.isInt() ? std::to_string(static_cast<int>(node)) : node.string();
}

// A misspelt key would otherwise be skipped without a word, leaving the user to
// wonder why the setting has no effect.
void readKeys(const cv::FileNode& root, Settings& settings)
{
    const auto keys = settingKeys(settings);
    for (const cv::FileNode node : root)
    {
        const std::string name = node.name();
        const auto key = std::ranges::find(keys, std::string_view(name), &SettingKey::name);
        check(key != keys.end(), "unknown setting \"" + name + "\"");
        std::visit([&node](auto* value) { read(node, *value); }, key->value);
    }
}

// Every command needs its own count, and a single wink is just a blink. The keys
// are named, as a count chosen before a new command came along can clash with it.
// A key rule that is off takes no count.
void checkCounts(const WinkRules& winks)
{
    std::vector<std::pair<std::string, int>> counts{
        {"scroll_down_winks", winks.scrollDown},
        {"scroll_up_winks", winks.scrollUp},
        {"pause_winks", winks.togglePause},
        {"auto_scroll_winks", winks.autoScroll},
    };
    for (std::size_t rule = 0; rule < kKeyRules; ++rule)
    {
        const KeyRule& key = winks.keyRules[rule];
        const std::string name = std::format("key_{}", rule + 1);
        check(key.winks >= 2 && key.winks <= 9, name + "_winks must be 2 to 9");
        if (key.keys.empty())
            continue;
        check(parseKeyPress(key.keys).has_value(), name + " must name keys, such as space, f5 or alt+left");
        counts.emplace_back(name + "_winks", key.winks);
    }

    for (auto count = counts.begin(); count != counts.end(); ++count)
    {
        const auto& [name, value] = *count;
        check(value >= 2 && value <= 9, name + " must be 2 to 9");
        const auto same =
            std::find_if(counts.begin(), count, [&](const auto& other) { return other.second == value; });
        check(same == count, same->first + " and " + name + " are both " + std::to_string(value));
    }
}

// OpenCV reports a syntax error as "<file>(<line>): <problem>". Version 4.12 puts
// that text in the exception's function name, so both fields are searched.
std::string readError(const cv::Exception& error, const std::string& file)
{
    const std::string start = file + '(';
    for (const std::string& text : {error.err, error.func})
    {
        const auto end = text.find("): ", start.size());
        if (text.starts_with(start) && end != std::string::npos)
            return "settings.yml line " + text.substr(start.size(), end - start.size()) + ": " +
                   text.substr(end + 3);
    }
    // Without that line OpenCV 4 cannot tell the format, and an empty file fails an
    // assertion.
    return "settings.yml: the first line must be %YAML:1.0";
}

cv::FileStorage openStorage(const std::filesystem::path& file)
{
    const std::string name = file.string();
    cv::FileStorage storage;
    try
    {
        storage.open(name, cv::FileStorage::READ);
    }
    catch (const cv::Exception& error)
    {
        throw std::runtime_error(readError(error, name));
    }
    // OpenCV reads nothing, rather than failing, from a file it cannot open.
    if (!storage.isOpened())
        throw std::runtime_error("settings.yml: the file cannot be opened");
    return storage;
}

} // namespace

void checkSettings(const Settings& settings)
{
    const WinkRules& winks = settings.winks;
    const EyeThresholds& eyes = settings.eyes;

    check(settings.camera >= 0, "camera must be 0 or more");
    checkCounts(winks);
    check(winks.gap >= kShortestWinkTiming, "wink_gap_ms must be at least 300");
    check(winks.longest >= kShortestWinkTiming, "longest_wink_ms must be at least 300");
    check(winks.shortestBlink >= std::chrono::milliseconds::zero() && winks.shortestBlink < winks.longest,
          "shortest_blink_ms must be 0 or more and less than longest_wink_ms");
    check(0.0 < eyes.closeRatio && eyes.closeRatio < eyes.openRatio && eyes.openRatio < 1.0,
          "expected 0 < eye_close_ratio < eye_open_ratio < 1");
    check(settings.scrollNotches >= 1 && settings.scrollNotches <= 50, "scroll_notches must be 1 to 50");
    check(settings.autoScrollInterval >= kShortestAutoScrollInterval &&
              settings.autoScrollInterval <= kLongestAutoScrollInterval,
          "auto_scroll_interval_ms must be " + std::to_string(kShortestAutoScrollInterval.count()) + " to " +
              std::to_string(kLongestAutoScrollInterval.count()));
    check(settings.previewWidth >= 160 && settings.previewWidth <= 1920, "preview_width must be 160 to 1920");
    std::string languages = "auto";
    for (const LanguageInfo& language : kLanguages)
        languages += ", " + std::string(language.code);
    const auto known =
        std::ranges::find(kLanguages, std::string_view(settings.language), &LanguageInfo::code);
    check(settings.language == "auto" || known != kLanguages.end(), "language must be one of " + languages);
}

Settings loadSettings(const std::filesystem::path& file)
{
    Settings settings;
    try
    {
        if (std::filesystem::exists(file))
            readKeys(openStorage(file).root(), settings);
        checkSettings(settings);
    }
    catch (const std::invalid_argument& error)
    {
        throw std::invalid_argument("settings.yml: " + std::string(error.what()));
    }
    return settings;
}

Settings parseSettings(const std::string& text)
{
    Settings settings;
    if (!text.empty())
    {
        const int flags = cv::FileStorage::READ | cv::FileStorage::MEMORY | cv::FileStorage::FORMAT_YAML;
        readKeys(cv::FileStorage(text, flags).root(), settings);
    }
    checkSettings(settings);
    return settings;
}

} // namespace libero
