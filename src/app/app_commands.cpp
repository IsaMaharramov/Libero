// How the app carries out what the winks ask for: scrolling and pressing keys.

#include "app/app.hpp"
#include "core/key_press.hpp"
#include "platform/platform.hpp"

namespace libero
{

void App::execute(Command command, Clock::time_point now)
{
    if (command == Command::None)
        return;
    lastCommand_ = command;
    lastCommandAt_ = now;
    if (command == Command::ScrollDown || command == Command::ScrollUp)
        scroll(command == Command::ScrollUp, now);
    else if (const auto rule = keyRuleOf(command))
    {
        if (const auto key = parseKeyPress(settings_.winks.keyRules[*rule].keys))
            press(*key, now);
    }
}

void App::scroll(bool up, Clock::time_point now)
{
    if (settings_.scrollByPage)
        press({.key = up ? KeyPress::Key::PageUp : KeyPress::Key::PageDown}, now);
    else
        platform::scrollWheel(up ? settings_.scrollNotches : -settings_.scrollNotches);
}

void App::scrollOnItsOwn(int units, Clock::time_point now)
{
    if (settings_.scrollByPage)
        press({.key = KeyPress::Key::PageDown}, now);
    else
        platform::turnWheel(-units);
}

void App::press(const KeyPress& key, Clock::time_point now)
{
    platform::passKeyboardOn(kAppName);
    platform::pressKey(key);
    keyPressedAt_ = now;
}

} // namespace libero
