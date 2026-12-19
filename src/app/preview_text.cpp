#include "app/preview_text.hpp"

#include "core/language.hpp"

#include <chrono>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace libero
{
namespace
{

// Tenths below ten seconds, where they make a difference, such as "6.4 s".
std::string seconds(std::chrono::milliseconds time)
{
    const double count = std::chrono::duration<double>(time).count();
    const std::string number = count < 10 ? std::format("{:.1f}", count) : std::format("{:.0f}", count);
    return trFormat("{} s", localNumber(number));
}

// The pace of scrolling on its own, such as "8.0 s per notch".
std::string paceText(const PreviewState& state)
{
    return trFormat(state.scrollByPage ? "{} per page" : "{} per notch", seconds(state.autoScrollInterval));
}

// The keys a key command presses, such as "alt+left".
std::string keysOf(Command command, const WinkCounter& winks)
{
    const auto rule = keyRuleOf(command);
    return rule ? winks.rules().keyRules[*rule].keys : std::string();
}

std::string commandName(Command command, const WinkCounter& winks)
{
    switch (command)
    {
    case Command::ScrollDown:
        return tr("scroll down");
    case Command::ScrollUp:
        return tr("scroll up");
    case Command::TogglePause:
        return tr(winks.paused() ? "resume" : "pause");
    case Command::ToggleAutoScroll:
        return tr(winks.autoScrolling() ? "stop" : "auto-scroll");
    case Command::Faster:
        return tr("faster");
    case Command::Slower:
        return tr("slower");
    case Command::PressKey1:
    case Command::PressKey2:
    case Command::PressKey3:
        return trFormat("press {}", keysOf(command, winks));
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
        return tr("Scrolled down");
    case Command::ScrollUp:
        return tr("Scrolled up");
    case Command::TogglePause:
        return tr(state.winks.paused() ? "Paused" : "Resumed");
    case Command::ToggleAutoScroll:
        // Once started, the usual status names the pace.
        return state.winks.autoScrolling() ? "" : tr("Stopped scrolling");
    case Command::Faster:
        return trFormat("Faster: {}", paceText(state));
    case Command::Slower:
        return trFormat("Slower: {}", paceText(state));
    case Command::PressKey1:
    case Command::PressKey2:
    case Command::PressKey3:
        return trFormat("Pressed {}", keysOf(state.lastCommand, state.winks));
    case Command::None:
        break;
    }
    return {};
}

std::string statusText(const PreviewState& state)
{
    if (!state.eyes.calibrated())
        return tr("Calibrating: keep your eyes open");

    const WinkCounter& winks = state.winks;
    if (winks.count() == 0)
    {
        if (std::string done = doneText(state); !done.empty())
            return done;
        if (winks.paused())
            return tr("Paused");
        return winks.autoScrolling() ? trFormat("Scrolling: {}", paceText(state)) : tr("Ready");
    }

    std::string text = trFormat(winks.count() == 1 ? "{} wink" : "{} winks", winks.count());
    if (const std::string name = commandName(winks.pending(), winks); !name.empty())
        text = trFormat("{}: {}", text, name);
    return text;
}

// "2 down, 3 up" from each wink count and what it does, the keys last.
std::string winkList(std::vector<std::pair<int, std::string>> commands, const WinkRules& rules)
{
    for (const KeyRule& key : rules.keyRules)
    {
        if (!key.keys.empty())
            commands.emplace_back(key.winks, key.keys);
    }
    std::string text;
    for (const auto& [count, name] : commands)
        text += (text.empty() ? "" : ", ") + std::to_string(count) + ' ' + name;
    return text;
}

std::string helpText(const WinkCounter& winks)
{
    const WinkRules& rules = winks.rules();
    if (winks.paused())
        return trFormat("Wink {} times to resume", rules.togglePause);
    if (winks.autoScrolling())
        return winkList({{rules.scrollDown, tr("faster")},
                         {rules.scrollUp, tr("slower")},
                         {rules.togglePause, tr("pause")},
                         {rules.autoScroll, tr("stop")}},
                        rules);
    return winkList({{rules.scrollDown, tr("down")},
                     {rules.scrollUp, tr("up")},
                     {rules.togglePause, tr("pause")},
                     {rules.autoScroll, tr("auto-scroll")}},
                    rules);
}

PreviewText setupText(const PreviewState& state)
{
    const int winks = WinkSetup::kWinks;
    if (!state.eyes.calibrated())
        return {tr("Setup: keep your eyes open"),
                trFormat("Then wink {} times as you would to scroll", winks)};
    if (state.setup->step() == WinkSetup::Step::LookDown)
        return {tr("Setup: look at the bottom"), tr("Read the last line on your screen")};
    const int seen = state.setup->winks();
    return {seen == 0 ? trFormat("Setup: wink {} times", winks)
                      : trFormat("Setup: {} of {} winks", seen, winks),
            tr("Wink as you would to scroll")};
}

// Bad light makes the tracking unreliable, which matters more than the help.
std::string lightAdvice(LightProblem problem)
{
    switch (problem)
    {
    case LightProblem::Dark:
        return tr("Turn on a light in front of you");
    case LightProblem::Backlight:
        return tr("Bright light behind you: close the blinds");
    case LightProblem::None:
        break;
    }
    return {};
}

PreviewText trackingText(const PreviewState& state, const Lighting& lighting)
{
    if (state.landmarks && state.setup)
        return setupText(state);
    const LightProblem problem = lightProblem(lighting);
    if (state.landmarks)
        return {statusText(state),
                problem == LightProblem::None ? helpText(state.winks) : lightAdvice(problem)};
    if (problem == LightProblem::Dark)
        return {tr("Too dark to see your face"), lightAdvice(problem)};
    if (problem == LightProblem::Backlight)
        return {tr("No face in view"), lightAdvice(problem)};
    return {tr("No face in view"), tr("Sit facing the camera")};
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

PreviewText describe(const PreviewState& state, const Lighting& lighting)
{
    return withNotice(trackingText(state, lighting), state.notice);
}

PreviewText describeLoading(std::string_view notice)
{
    return withNotice({tr("Starting"), tr("Loading the face models")}, notice);
}

PreviewText describeCameraWait(int camera, std::string_view notice)
{
    return withNotice({trFormat("Waiting for camera {}", camera), tr("Close other apps that use the camera")},
                      notice);
}

} // namespace libero
