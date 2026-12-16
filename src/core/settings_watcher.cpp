#include "core/settings_watcher.hpp"

#include <chrono>
#include <exception>
#include <system_error>
#include <utility>

namespace libero
{
namespace
{

using FileTime = std::filesystem::file_time_type;

// Long enough for an editor to finish saving, short enough to feel immediate.
constexpr auto kCheckInterval = std::chrono::milliseconds(500);

// The lowest time while the file is missing, for example while an editor saves it
// under another name and then renames it.
FileTime writeTime(const std::filesystem::path& file)
{
    std::error_code error;
    const FileTime time = std::filesystem::last_write_time(file, error);
    return error ? FileTime::min() : time;
}

} // namespace

SettingsWatcher::SettingsWatcher(std::filesystem::path file)
    : file_(std::move(file)), readVersion_(writeTime(file_)), seenVersion_(readVersion_)
{
}

std::optional<Settings> SettingsWatcher::poll(Clock::time_point now)
{
    if (now < nextCheck_)
        return std::nullopt;
    nextCheck_ = now + kCheckInterval;

    const FileTime version = writeTime(file_);
    const bool settled = version == seenVersion_;
    seenVersion_ = version;
    if (!settled || version == readVersion_ || version == FileTime::min())
        return std::nullopt;

    try
    {
        Settings settings = loadSettings(file_);
        readVersion_ = version;
        error_.clear();
        return settings;
    }
    catch (const std::exception& error)
    {
        // The version stays unread, so the next check tries again: an editor may
        // still have held the file.
        error_ = error.what();
        return std::nullopt;
    }
}

} // namespace libero
