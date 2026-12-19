#include "core/setting_keys.hpp"
#include "core/settings.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <fstream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <variant>

namespace libero
{
namespace
{

// What OpenCV needs at the top of a settings file.
constexpr std::string_view kHeader = "%YAML:1.0\n---\n";

std::string format(int value)
{
    return std::to_string(value);
}

std::string format(bool value)
{
    return value ? "true" : "false";
}

std::string format(std::chrono::milliseconds value)
{
    return std::to_string(value.count());
}

// Text the settings check let through has no character YAML would take for
// something else, but empty text needs its quotes.
std::string format(const std::string& value)
{
    return value.empty() ? "\"\"" : value;
}

// Two decimals, as the shipped file writes the ratios, unless that would round
// the value. The shortest text that reads back as the value shows whether it does.
std::string format(double value)
{
    const std::string shortest = std::format("{}", value);
    const auto point = shortest.find('.');
    const bool fits = shortest.find('e') == std::string::npos &&
                      (point == std::string::npos || shortest.size() - point - 1 <= 2);
    return fits ? std::format("{:.2f}", value) : shortest;
}

std::string valueText(const SettingKey& key)
{
    return std::visit([](const auto* setting) { return format(*setting); }, key.value);
}

// Where the value starts on a line that sets `key`, or nothing for other lines.
std::optional<std::size_t> valueStart(std::string_view line, std::string_view key)
{
    if (!line.starts_with(key))
        return std::nullopt;
    const std::size_t colon = line.find_first_not_of(' ', key.size());
    if (colon == std::string_view::npos || line[colon] != ':')
        return std::nullopt;
    return std::min(line.find_first_not_of(' ', colon + 1), line.size());
}

// Where the value ends: before the spaces ahead of a comment, or at the end of
// the line.
std::size_t valueEnd(std::string_view line, std::size_t start)
{
    std::size_t end = std::min(line.find(" #", start), line.size());
    while (end > start && (line[end - 1] == ' ' || line[end - 1] == '\r'))
        --end;
    return end;
}

// `text` with each key set to its value in `settings`. Everything around the
// values stays as it is, and keys the text lacks go at its end.
std::string withValues(std::string_view text, Settings settings)
{
    const auto keys = settingKeys(settings);
    std::array<bool, kSettingCount> found{};
    std::string result;
    while (!text.empty())
    {
        const std::size_t end = text.find('\n');
        std::string line(text.substr(0, end));
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);

        for (std::size_t i = 0; i < keys.size(); ++i)
        {
            if (const auto start = valueStart(line, keys[i].name))
            {
                line.replace(*start, valueEnd(line, *start) - *start, valueText(keys[i]));
                found[i] = true;
            }
        }
        result += line;
        if (end != std::string_view::npos)
            result += '\n';
    }

    // A file edited in Notepad may end its lines with "\r\n".
    const std::string_view newline = result.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    if (!result.empty() && !result.ends_with('\n'))
        result += newline;
    for (std::size_t i = 0; i < keys.size(); ++i)
    {
        if (!found[i])
            result += std::format("{}: {}{}", keys[i].name, valueText(keys[i]), newline);
    }
    return result;
}

std::string readText(const std::filesystem::path& file)
{
    if (!std::filesystem::exists(file))
        return std::string(kHeader);
    std::ifstream in(file, std::ios::binary);
    if (!in)
        throw std::runtime_error("Cannot read settings.yml to save it");
    std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    return text.empty() ? std::string(kHeader) : text;
}

// The text goes to a new file that then takes the old one's place, so the
// settings watcher never reads a half-written file.
void replaceText(const std::filesystem::path& file, const std::string& text)
{
    std::filesystem::path draft = file;
    draft += ".new";
    std::ofstream out(draft, std::ios::binary);
    out << text;
    out.close();

    std::error_code error;
    if (out)
        std::filesystem::rename(draft, file, error);
    if (!out || error)
    {
        std::error_code ignored;
        std::filesystem::remove(draft, ignored);
        throw std::runtime_error("Cannot save settings.yml" +
                                 (error ? ": " + error.message() : std::string()));
    }
}

} // namespace

void saveSettings(const std::filesystem::path& file, const Settings& settings)
{
    replaceText(file, withValues(readText(file), settings));
}

std::string settingsText(const Settings& settings)
{
    return withValues(kHeader, settings);
}

} // namespace libero
