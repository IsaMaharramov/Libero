#pragma once

#include <array>
#include <optional>
#include <string_view>

namespace libero
{

// A key as settings.yml names it, such as "space", "f5" or "k", with the keys
// held down while it is pressed, such as "alt+left" or "ctrl+shift+tab".
struct KeyPress
{
    enum class Key
    {
        // A letter or a digit, which `character` holds.
        Character,
        // F1 to F12, as `function` numbers them.
        Function,
        Space,
        Enter,
        Tab,
        Escape,
        Backspace,
        Delete,
        Insert,
        Home,
        End,
        PageUp,
        PageDown,
        Left,
        Right,
        Up,
        Down,
    };

    Key key = Key::Character;
    char character = 0; // a to z or 0 to 9
    int function = 0;   // 1 to 12
    bool ctrl = false;
    bool alt = false;
    bool shift = false;
    // The Windows key, or Command on a Mac.
    bool super = false;

    bool operator==(const KeyPress&) const = default;
};

// Keys that are handy to press by winking, which the settings offer to choose
// from. Any other can be typed in.
inline constexpr std::array<std::string_view, 20> kCommonKeys{
    "space",    "enter",          "escape", "tab", "up",  "down",     "left",      "right",    "pageup",
    "pagedown", "home",           "end",    "f5",  "f11", "alt+left", "alt+right", "cmd+left", "cmd+right",
    "ctrl+tab", "ctrl+shift+tab",
};

// Reads keys joined with +, the held ones first. Case and spaces do not matter.
// Nothing if a part names no key, or if held keys come without one to press.
std::optional<KeyPress> parseKeyPress(std::string_view text);

} // namespace libero
