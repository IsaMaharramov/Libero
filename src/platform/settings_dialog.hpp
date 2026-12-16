#pragma once

#include "core/settings.hpp"

#include <filesystem>
#include <string>

namespace libero::platform
{

// Lets the user change the settings in `file`, from where the settings watcher
// applies them. On Windows a window over the preview titled `owner` shows
// `settings` until the user closes it, and Save writes them; Run setup saves them
// with run_setup on. Elsewhere the file opens in a text editor.
void showSettingsDialog(const std::string& owner, const std::filesystem::path& file,
                        const Settings& settings);

} // namespace libero::platform
