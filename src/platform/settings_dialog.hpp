#pragma once

#include "core/settings.hpp"

#include <filesystem>
#include <string>

namespace libero::platform
{

// Shows `settings` in a window over the preview titled `owner` until the user
// closes it. Save writes them to `file`, from where the settings watcher applies
// them; Run setup saves them with run_setup on.
void showSettingsDialog(const std::string& owner, const std::filesystem::path& file,
                        const Settings& settings);

} // namespace libero::platform
