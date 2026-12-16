#include "app/preview_text.hpp"

#include <string>
#include <string_view>

namespace libero
{
namespace
{

// Webcams set their exposure to keep the image near mid-grey, about 120. An image
// far darker than that means the room is too dark for the camera.
constexpr double kDarkImage = 50;

std::string commandName(Command command, bool paused)
{
    switch (command)
    {
    case Command::ScrollDown:
        return "scroll down";
    case Command::ScrollUp:
        return "scroll up";
    case Command::TogglePause:
        return paused ? "resume" : "pause";
    case Command::None:
        break;
    }
    return {};
}

std::string doneText(Command command, bool paused)
{
    switch (command)
    {
    case Command::ScrollDown:
        return "Scrolled down";
    case Command::ScrollUp:
        return "Scrolled up";
    case Command::TogglePause:
        return paused ? "Paused" : "Resumed";
    case Command::None:
        break;
    }
    return {};
}

std::string statusText(const PreviewState& state)
{
    if (!state.eyes.calibrated())
        return "Calibrating: keep your eyes open";

    const WinkCounter& winks = state.winks;
    if (winks.count() == 0)
    {
        if (std::string done = doneText(state.lastCommand, winks.paused()); !done.empty())
            return done;
        return winks.paused() ? "Paused" : "Ready";
    }

    std::string text = std::to_string(winks.count()) + (winks.count() == 1 ? " wink" : " winks");
    if (const std::string name = commandName(winks.pending(), winks.paused()); !name.empty())
        text += ": " + name;
    return text;
}

std::string helpText(const WinkCounter& winks)
{
    const WinkRules& rules = winks.rules();
    if (winks.paused())
        return "Wink " + std::to_string(rules.togglePause) + " times to resume";
    return "Winks: " + std::to_string(rules.scrollDown) + " down, " + std::to_string(rules.scrollUp) +
           " up, " + std::to_string(rules.togglePause) + " pause";
}

PreviewText trackingText(const PreviewState& state, double brightness)
{
    if (state.landmarks)
        return {statusText(state), helpText(state.winks)};
    if (brightness < kDarkImage)
        return {"Too dark to see your face", "Turn on a light in front of you"};
    return {"No face in view", "Sit facing the camera"};
}

// The help is what matters least once the user knows the winks, so a notice
// takes its place.
PreviewText withNotice(PreviewText text, std::string_view notice)
{
    if (!notice.empty())
        text.help = notice;
    return text;
}

} // namespace

PreviewText describe(const PreviewState& state, double brightness)
{
    return withNotice(trackingText(state, brightness), state.notice);
}

PreviewText describeCameraWait(int camera, std::string_view notice)
{
    return withNotice(
        {"Waiting for camera " + std::to_string(camera), "Close other apps that use the camera"}, notice);
}

} // namespace libero
