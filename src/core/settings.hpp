#pragma once

#include "core/eye_state.hpp"
#include "core/hold_gesture.hpp"

#include <filesystem>

namespace libero
{

struct Settings
{
    int camera = 0;
    int scrollNotches = 3;
    bool sound = true;
    int previewWidth = 400;
    bool alwaysOnTop = true;
    HoldTimings hold;
    EyeThresholds eyes;

    bool operator==(const Settings&) const = default;
};

// Reads an OpenCV YAML file (first line "%YAML:1.0"). A missing file or key keeps
// its default; a value that breaks the gesture timing or ranges throws.
Settings loadSettings(const std::filesystem::path& file);

} // namespace libero
