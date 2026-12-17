#pragma once

#include <filesystem>
#include <string>
#include <string_view>

// The files with which Linux and macOS start the app when the user signs in.
// They are plain text, so the tests check them on every OS.
namespace libero::platform
{

// An XDG autostart entry, for ~/.config/autostart, that runs the executable.
std::string desktopEntry(const std::filesystem::path& executable);

// A launchd agent, for ~/Library/LaunchAgents, that opens the app bundle at
// login. Login Items in System Settings lists it under the app with that id.
std::string launchAgent(std::string_view bundleId, const std::filesystem::path& bundle);

} // namespace libero::platform
