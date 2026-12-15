#include "core/settings.hpp"

#include <opencv2/core.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <stdexcept>
#include <string>

namespace libero
{
namespace
{

constexpr std::chrono::milliseconds kShortestWinkTiming{300};

void read(const cv::FileNode& node, int& value)
{
    if (node.isInt())
        value = static_cast<int>(node);
}

void read(const cv::FileNode& node, double& value)
{
    if (node.isInt() || node.isReal())
        value = static_cast<double>(node);
}

void read(const cv::FileNode& node, bool& value)
{
    if (node.isInt())
        value = static_cast<int>(node) != 0;
    else if (node.isString())
        value = static_cast<std::string>(node) == "true";
}

void read(const cv::FileNode& node, std::chrono::milliseconds& value)
{
    if (node.isInt())
        value = std::chrono::milliseconds(static_cast<int>(node));
}

void check(bool condition, const std::string& message)
{
    if (!condition)
        throw std::invalid_argument("settings.yml: " + message);
}

// Every command needs its own count, and a single wink is just a blink.
bool validCounts(const WinkRules& winks)
{
    std::array counts{winks.scrollDown, winks.scrollUp, winks.togglePause};
    std::ranges::sort(counts);
    return counts.front() >= 2 && counts.back() <= 9 && std::ranges::adjacent_find(counts) == counts.end();
}

void validate(const Settings& settings)
{
    const WinkRules& winks = settings.winks;
    const EyeThresholds& eyes = settings.eyes;

    check(validCounts(winks), "wink counts must be different numbers from 2 to 9");
    check(winks.gap >= kShortestWinkTiming, "wink_gap_ms must be at least 300");
    check(winks.longest >= kShortestWinkTiming, "longest_wink_ms must be at least 300");
    check(0.0 < eyes.closeRatio && eyes.closeRatio < eyes.openRatio && eyes.openRatio < 1.0,
          "expected 0 < eye_close_ratio < eye_open_ratio < 1");
    check(settings.scrollNotches >= 1 && settings.scrollNotches <= 50, "scroll_notches must be 1 to 50");
    check(settings.previewWidth >= 160 && settings.previewWidth <= 1920, "preview_width must be 160 to 1920");
}

cv::FileStorage openStorage(const std::filesystem::path& file)
{
    try
    {
        return cv::FileStorage(file.string(), cv::FileStorage::READ);
    }
    catch (const cv::Exception& error)
    {
        throw std::runtime_error("Cannot read " + file.string() + ": " + error.err);
    }
}

} // namespace

Settings loadSettings(const std::filesystem::path& file)
{
    Settings settings;
    if (std::filesystem::exists(file))
    {
        const cv::FileStorage storage = openStorage(file);
        read(storage["camera"], settings.camera);
        read(storage["scroll_notches"], settings.scrollNotches);
        read(storage["preview_width"], settings.previewWidth);
        read(storage["always_on_top"], settings.alwaysOnTop);
        read(storage["scroll_down_winks"], settings.winks.scrollDown);
        read(storage["scroll_up_winks"], settings.winks.scrollUp);
        read(storage["pause_winks"], settings.winks.togglePause);
        read(storage["wink_gap_ms"], settings.winks.gap);
        read(storage["longest_wink_ms"], settings.winks.longest);
        read(storage["eye_close_ratio"], settings.eyes.closeRatio);
        read(storage["eye_open_ratio"], settings.eyes.openRatio);
    }
    validate(settings);
    return settings;
}

} // namespace libero
