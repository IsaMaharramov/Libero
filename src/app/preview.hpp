#pragma once

#include "core/eye_state.hpp"
#include "core/landmarks.hpp"
#include "core/settings_menu.hpp"
#include "core/wink_counter.hpp"
#include "core/wink_setup.hpp"

#include <opencv2/core.hpp>

#include <chrono>
#include <optional>
#include <string>
#include <string_view>

namespace libero
{

struct PreviewState
{
    const std::optional<Landmarks>& landmarks;
    const EyePair& eyes;
    const WinkCounter& winks;
    Command lastCommand; // the command that just ran, while it is still shown
    double fps;
    std::string_view notice; // shown in place of the help, such as a settings error
    bool showEyeOpenness = false;
    std::chrono::milliseconds autoScrollInterval{}; // the time scrolling on its own takes a step
    bool scrollByPage = false;                      // whether a step is a page rather than a notch
    const WinkSetup* setup = nullptr;               // the setup while it runs
};

// The preview's text: the status at the top and help at the bottom.
struct PreviewText
{
    std::string status;
    std::string help;
};

// Sizes are in logical pixels. The image gets `scale` pixels for each of them,
// such as 1.5 on a screen set to 150%, so it is drawn sharp at its usual size.

// Scales the camera frame to `width` and draws the tracking status on it.
cv::Mat renderPreview(const cv::Mat& frame, int width, double scale, const PreviewState& state);

// A blank preview with text, for when there is no camera frame.
cv::Mat renderMessage(cv::Size size, double scale, const PreviewText& text);

// The settings menu in place of the preview.
cv::Mat renderMenu(cv::Size size, double scale, const SettingsMenu& menu);

} // namespace libero
