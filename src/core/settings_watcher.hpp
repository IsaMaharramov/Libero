#pragma once

#include "core/clock.hpp"
#include "core/settings.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace libero
{

// Watches settings.yml so that edits apply while the app runs: someone who
// scrolls hands-free may have no easy way to restart it.
class SettingsWatcher
{
  public:
    // The file as it is now counts as read already.
    explicit SettingsWatcher(std::filesystem::path file);

    // The settings from an edit of the file, read once the file has stayed the
    // same for a moment so that a half-saved one is not read. Nothing while there
    // is no new edit or the edit has an error.
    std::optional<Settings> poll(Clock::time_point now);

    // Why the latest edit cannot be used, or empty.
    const std::string& error() const { return error_; }
    const std::filesystem::path& file() const { return file_; }

  private:
    std::filesystem::path file_;
    std::filesystem::file_time_type readVersion_; // write time of the settings in use
    std::filesystem::file_time_type seenVersion_; // write time at the last check
    Clock::time_point nextCheck_{};
    std::string error_;
};

} // namespace libero
