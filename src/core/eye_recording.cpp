#include "core/eye_recording.hpp"

#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>

namespace libero
{
namespace
{

// The settings come first, each line of their file after this prefix.
constexpr std::string_view kSettingsPrefix = "# settings.yml: ";
constexpr std::string_view kColumns = "time_ms,left,right";

std::optional<long long> wholeNumber(std::string_view text)
{
    long long value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size() || text.empty())
        return std::nullopt;
    return value;
}

// strtod rather than from_chars, which Apple's library reads doubles with only
// from macOS 26. The app never changes the C locale, so the point is a point.
std::optional<double> ratio(std::string_view text)
{
    const std::string copy(text);
    char* end = nullptr;
    const double value = std::strtod(copy.c_str(), &end);
    if (copy.empty() || end != copy.c_str() + copy.size())
        return std::nullopt;
    return value;
}

// A frame line, or nothing if it is not one.
std::optional<std::pair<Clock::duration, EyeRatios>> frame(std::string_view line)
{
    const std::size_t first = line.find(',');
    const std::size_t second = line.find(',', first + 1);
    if (second == std::string_view::npos)
        return std::nullopt;
    const auto time = wholeNumber(line.substr(0, first));
    if (!time)
        return std::nullopt;
    const std::chrono::milliseconds since(*time);
    if (second == first + 1 && second + 1 == line.size())
        return std::pair{since, EyeRatios{}};

    const auto left = ratio(line.substr(first + 1, second - first - 1));
    const auto right = ratio(line.substr(second + 1));
    if (!left || !right)
        return std::nullopt;
    return std::pair{since, EyeRatios{PerEye<double>{*left, *right}}};
}

} // namespace

EyeRecording readRecording(const std::filesystem::path& file)
{
    std::ifstream in(file);
    if (!in)
        throw std::runtime_error("Cannot read " + file.string());

    EyeRecording recording;
    std::string settings;
    std::string line;
    for (int number = 1; std::getline(in, line); ++number)
    {
        if (line.ends_with('\r'))
            line.pop_back();
        if (line.starts_with(kSettingsPrefix))
            settings += line.substr(kSettingsPrefix.size()) + '\n';
        else if (const auto read = frame(line))
            recording.frames.push_back(*read);
        else if (!line.empty() && !line.starts_with('#') && line != kColumns)
            throw std::runtime_error(std::format("{}, line {}: not a frame", file.string(), number));
    }
    recording.settings = parseSettings(settings);
    return recording;
}

EyeRecorder::EyeRecorder(const std::filesystem::path& file, const Settings& settings)
    : file_(file), out_(file)
{
    throwIfFailed();
    out_ << "# The eyes LiberoScroller saw, recorded with R in the preview. Each line\n"
         << "# below the settings is a camera frame: the milliseconds since the start and\n"
         << "# the eye aspect ratio of the eye on the left of the image and the one on the\n"
         << "# right, both empty without a face.\n";
    const std::string lines = settingsText(settings);
    std::string_view text = lines;
    while (!text.empty())
    {
        const std::size_t end = text.find('\n');
        out_ << kSettingsPrefix << text.substr(0, end) << '\n';
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    }
    out_ << kColumns << '\n';
}

void EyeRecorder::add(const EyeRatios& ratios, Clock::time_point now)
{
    if (!start_)
        start_ = now;
    const auto since = std::chrono::duration_cast<std::chrono::milliseconds>(now - *start_).count();
    if (ratios)
        out_ << std::format("{},{:.4f},{:.4f}\n", since, (*ratios)[0], (*ratios)[1]);
    else
        out_ << since << ",,\n";
}

// A stream that failed to write stays failed, and closing it writes the rest.
void EyeRecorder::finish()
{
    out_.close();
    throwIfFailed();
}

void EyeRecorder::throwIfFailed() const
{
    if (!out_)
        throw std::runtime_error("Cannot write " + file_.string());
}

} // namespace libero
