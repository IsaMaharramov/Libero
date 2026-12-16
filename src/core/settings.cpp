#include "core/settings.hpp"

#include "core/auto_scroll.hpp"

#include <opencv2/core.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace libero
{
namespace
{

constexpr std::chrono::milliseconds kShortestWinkTiming{300};

void check(bool condition, const std::string& message)
{
    if (!condition)
        throw std::invalid_argument("settings.yml: " + message);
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

// OpenCV's YAML reader has no booleans, so true and false arrive as strings.
void read(const cv::FileNode& node, bool& value)
{
    const std::string text = node.isString() ? node.string() : std::string();
    check(text == "true" || text == "false", node.name() + " must be true or false");
    value = text == "true";
}

void read(const cv::FileNode& node, std::chrono::milliseconds& value)
{
    int milliseconds = 0;
    read(node, milliseconds);
    value = std::chrono::milliseconds(milliseconds);
}

struct Key
{
    std::string_view name;
    std::variant<int*, double*, bool*, std::chrono::milliseconds*> value;
};

// Every key settings.yml may hold, and the setting it fills in.
std::array<Key, 16> keysOf(Settings& settings)
{
    return {{
        {"camera", &settings.camera},
        {"scroll_down_winks", &settings.winks.scrollDown},
        {"scroll_up_winks", &settings.winks.scrollUp},
        {"pause_winks", &settings.winks.togglePause},
        {"auto_scroll_winks", &settings.winks.autoScroll},
        {"count_blinks", &settings.countBlinks},
        {"wink_gap_ms", &settings.winks.gap},
        {"longest_wink_ms", &settings.winks.longest},
        {"scroll_notches", &settings.scrollNotches},
        {"scroll_by_page", &settings.scrollByPage},
        {"auto_scroll_interval_ms", &settings.autoScrollInterval},
        {"preview_width", &settings.previewWidth},
        {"always_on_top", &settings.alwaysOnTop},
        {"eye_close_ratio", &settings.eyes.closeRatio},
        {"eye_open_ratio", &settings.eyes.openRatio},
        {"show_eye_openness", &settings.showEyeOpenness},
    }};
}

// A misspelt key would otherwise be skipped without a word, leaving the user to
// wonder why the setting has no effect.
void readKeys(const cv::FileNode& root, Settings& settings)
{
    const auto keys = keysOf(settings);
    for (const cv::FileNode node : root)
    {
        const std::string name = node.name();
        const auto key = std::ranges::find(keys, std::string_view(name), &Key::name);
        check(key != keys.end(), "unknown setting \"" + name + "\"");
        std::visit([&node](auto* value) { read(node, *value); }, key->value);
    }
}

// Every command needs its own count, and a single wink is just a blink. The keys
// are named, as a count chosen before a new command came along can clash with it.
void checkCounts(const WinkRules& winks)
{
    const std::array<std::pair<std::string_view, int>, 4> counts{{
        {"scroll_down_winks", winks.scrollDown},
        {"scroll_up_winks", winks.scrollUp},
        {"pause_winks", winks.togglePause},
        {"auto_scroll_winks", winks.autoScroll},
    }};
    for (auto count = counts.begin(); count != counts.end(); ++count)
    {
        const auto& [name, value] = *count;
        check(value >= 2 && value <= 9, std::string(name) + " must be 2 to 9");
        const auto same =
            std::find_if(counts.begin(), count, [&](const auto& other) { return other.second == value; });
        check(same == count,
              std::string(same->first) + " and " + std::string(name) + " are both " + std::to_string(value));
    }
}

void validate(const Settings& settings)
{
    const WinkRules& winks = settings.winks;
    const EyeThresholds& eyes = settings.eyes;

    check(settings.camera >= 0, "camera must be 0 or more");
    checkCounts(winks);
    check(winks.gap >= kShortestWinkTiming, "wink_gap_ms must be at least 300");
    check(winks.longest >= kShortestWinkTiming, "longest_wink_ms must be at least 300");
    check(0.0 < eyes.closeRatio && eyes.closeRatio < eyes.openRatio && eyes.openRatio < 1.0,
          "expected 0 < eye_close_ratio < eye_open_ratio < 1");
    check(settings.scrollNotches >= 1 && settings.scrollNotches <= 50, "scroll_notches must be 1 to 50");
    check(settings.autoScrollInterval >= kShortestAutoScrollInterval &&
              settings.autoScrollInterval <= kLongestAutoScrollInterval,
          "auto_scroll_interval_ms must be " + std::to_string(kShortestAutoScrollInterval.count()) + " to " +
              std::to_string(kLongestAutoScrollInterval.count()));
    check(settings.previewWidth >= 160 && settings.previewWidth <= 1920, "preview_width must be 160 to 1920");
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
    // Without that line OpenCV cannot tell the format, and an empty file fails an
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

Settings loadSettings(const std::filesystem::path& file)
{
    Settings settings;
    if (std::filesystem::exists(file))
        readKeys(openStorage(file).root(), settings);
    validate(settings);
    return settings;
}

} // namespace libero
