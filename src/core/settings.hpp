#pragma once

#include "core/eye_state.hpp"
#include "core/wink_counter.hpp"

#include <chrono>
#include <filesystem>

namespace libero
{

struct Settings
{
    int camera = 0;
    int scrollNotches = 3;
    // Page Up and Page Down in place of the mouse wheel, to move a screen at a time.
    bool scrollByPage = false;
    // Scrolling on its own moves a notch, or a page, each time this has passed.
    std::chrono::milliseconds autoScrollInterval{8000};
    int previewWidth = 400;
    bool alwaysOnTop = true;
    // A bar for each eye in the preview, to help tune the eye ratios.
    bool showEyeOpenness = false;
    // A blink closes both eyes, a wink only one. Blinks count by default, so people
    // who cannot wink can blink instead.
    bool countBlinks = true;
    WinkRules winks;
    EyeThresholds eyes;

    bool operator==(const Settings&) const = default;
};

// Reads an OpenCV YAML file (first line "%YAML:1.0"). A missing file or key keeps
// its default. An unknown key, a value of the wrong type or one that breaks the
// wink rules or ranges throws.
Settings loadSettings(const std::filesystem::path& file);

} // namespace libero
