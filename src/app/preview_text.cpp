#include "app/preview_text.hpp"

#include <chrono>
#include <format>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>

namespace libero
{
namespace
{

// Webcams set their exposure to keep the image near mid-grey, about 120. An image
// far darker than that means the room is too dark for the camera.
constexpr double kDarkImage = 50;

// Tenths below ten seconds, where they make a difference, such as "6.4 s".
std::string seconds(std::chrono::milliseconds time)
{
    const double count = std::chrono::duration<double>(time).count();
    return count < 10 ? std::format("{:.1f} s", count) : std::format("{:.0f} s", count);
}

// The pace of scrolling on its own, such as "8.0 s per notch".
std::string paceText(const PreviewState& state)
{
    return seconds(state.autoScrollInterval) + (state.scrollByPage ? " per page" : " per notch");
}

std::string commandName(Command command, const WinkCounter& winks)
{
    switch (command)
    {
    case Command::ScrollDown:
        return "scroll down";
    case Command::ScrollUp:
        return "scroll up";
    case Command::TogglePause:
        return winks.paused() ? "resume" : "pause";
    case Command::ToggleAutoScroll:
        return winks.autoScrolling() ? "stop" : "auto-scroll";
    case Command::Faster:
        return "faster";
    case Command::Slower:
        return "slower";
    case Command::None:
        break;
    }
    return {};
}

std::string doneText(const PreviewState& state)
{
    switch (state.lastCommand)
    {
    case Command::ScrollDown:
        return "Scrolled down";
    case Command::ScrollUp:
        return "Scrolled up";
    case Command::TogglePause:
        return state.winks.paused() ? "Paused" : "Resumed";
    case Command::ToggleAutoScroll:
        // Once started, the usual status names the pace.
        return state.winks.autoScrolling() ? "" : "Stopped scrolling";
    case Command::Faster:
        return "Faster: " + paceText(state);
    case Command::Slower:
        return "Slower: " + paceText(state);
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
        if (std::string done = doneText(state); !done.empty())
            return done;
        if (winks.paused())
            return "Paused";
        return winks.autoScrolling() ? "Scrolling: " + paceText(state) : "Ready";
    }

    std::string text = std::to_string(winks.count()) + (winks.count() == 1 ? " wink" : " winks");
    if (const std::string name = commandName(winks.pending(), winks); !name.empty())
        text += ": " + name;
    return text;
}

// "2 down, 3 up" from each wink count and what it does.
std::string winkList(std::initializer_list<std::pair<int, std::string_view>> commands)
{
    std::string text;
    for (const auto& [count, name] : commands)
        text += std::to_string(count) + ' ' + std::string(name) + ", ";
    text.resize(text.size() - 2);
    return text;
}

std::string helpText(const WinkCounter& winks)
{
    const WinkRules& rules = winks.rules();
    if (winks.paused())
        return "Wink " + std::to_string(rules.togglePause) + " times to resume";
    if (winks.autoScrolling())
        return winkList({{rules.scrollDown, "faster"},
                         {rules.scrollUp, "slower"},
                         {rules.togglePause, "pause"},
                         {rules.autoScroll, "stop"}});
    return winkList({{rules.scrollDown, "down"},
                     {rules.scrollUp, "up"},
                     {rules.togglePause, "pause"},
                     {rules.autoScroll, "auto-scroll"}});
}

PreviewText setupText(const PreviewState& state)
{
    const std::string winks = std::to_string(WinkSetup::kWinks);
    if (!state.eyes.calibrated())
        return {"Setup: keep your eyes open", "Then wink " + winks + " times as you would to scroll"};
    const int seen = state.setup->winks();
    return {seen == 0 ? "Setup: wink " + winks + " times" : std::format("Setup: {} of {} winks", seen, winks),
            "Wink as you would to scroll"};
}

PreviewText trackingText(const PreviewState& state, double brightness)
{
    if (state.landmarks && state.setup)
        return setupText(state);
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

PreviewText describeLoading(std::string_view notice)
{
    return withNotice({"Starting", "Loading the face models"}, notice);
}

PreviewText describeCameraWait(int camera, std::string_view notice)
{
    return withNotice(
        {"Waiting for camera " + std::to_string(camera), "Close other apps that use the camera"}, notice);
}

} // namespace libero
