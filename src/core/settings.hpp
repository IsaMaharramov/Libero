#pragma once

#include "core/eye_state.hpp"
#include "core/wink_counter.hpp"

#include <chrono>
#include <filesystem>
#include <string>

namespace libero
{

struct Settings
{
    // Fits the eye ratios and wink times to how the user winks, at the next start
    // or as soon as it is set. The setup turns it off when it is done.
    bool runSetup = true;
    int camera = 0;
    int scrollNotches = 3;
    // Page Up and Page Down in place of the mouse wheel, to move a screen at a time.
    bool scrollByPage = false;
    // Scrolling on its own moves a notch, or a page, each time this has passed.
    std::chrono::milliseconds autoScrollInterval{8000};
    // The wheel turns a little at a time, so text glides rather than jumps.
    bool smoothAutoScroll = true;
    int previewWidth = 400;
    bool alwaysOnTop = true;
    // The OS starts the app when the user signs in, so nobody has to start it for them.
    bool startAtLogin = false;
    // A bar for each eye in the preview, to help tune the eye ratios.
    bool showEyeOpenness = false;
    // A strip with the status and help in place of the camera image.
    bool compactPreview = false;
    // A code from kLanguages, or "auto" for the system's language.
    std::string language = "auto";
    WinkRules winks;
    EyeThresholds eyes;

    bool operator==(const Settings&) const = default;
};

// Reads an OpenCV YAML file (first line "%YAML:1.0"). A missing file or key keeps
// its default. An unknown key, a value of the wrong type or one that breaks the
// wink rules or ranges throws.
Settings loadSettings(const std::filesystem::path& file);
// The same for the text of a settings file, which may be empty.
Settings parseSettings(const std::string& text);

// Writes the settings into the file, changing only their values: comments and
// the order of the keys stay. Keys the file lacks go at its end. Throws
// std::runtime_error if the file cannot be written.
void saveSettings(const std::filesystem::path& file, const Settings& settings);
// A settings file with every key, as parseSettings() reads it.
std::string settingsText(const Settings& settings);

// Throws std::invalid_argument, naming the key, if a setting is out of range or
// two commands have the same wink count.
void checkSettings(const Settings& settings);

} // namespace libero
