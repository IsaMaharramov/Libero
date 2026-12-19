#include "core/key_press.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <string>
#include <utility>

namespace libero
{
namespace
{

using Key = KeyPress::Key;

constexpr std::array<std::pair<std::string_view, Key>, 17> kNamedKeys{{
    {"space", Key::Space},
    {"enter", Key::Enter},
    {"tab", Key::Tab},
    {"esc", Key::Escape},
    {"escape", Key::Escape},
    {"backspace", Key::Backspace},
    {"delete", Key::Delete},
    {"insert", Key::Insert},
    {"home", Key::Home},
    {"end", Key::End},
    {"pageup", Key::PageUp},
    {"pagedown", Key::PageDown},
    {"left", Key::Left},
    {"right", Key::Right},
    {"up", Key::Up},
    {"down", Key::Down},
    // Mac keyboards name Enter after the typewriter key.
    {"return", Key::Enter},
}};

// The part in lower case, without spaces, so "Page Up" reads as "pageup".
std::string tidied(std::string_view part)
{
    std::string text;
    for (const char c : part)
    {
        if (c != ' ')
            text += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text;
}

// Sets the held key `name` names in `press`. False for any other name.
bool hold(const std::string& name, KeyPress& press)
{
    if (name == "ctrl" || name == "control")
        press.ctrl = true;
    else if (name == "alt" || name == "option")
        press.alt = true;
    else if (name == "shift")
        press.shift = true;
    else if (name == "super" || name == "win" || name == "cmd" || name == "command")
        press.super = true;
    else
        return false;
    return true;
}

// Sets the key `name` names in `press`. False if it names none.
bool choose(const std::string& name, KeyPress& press)
{
    if (name.size() == 1 && std::isalnum(static_cast<unsigned char>(name[0])))
    {
        press.key = Key::Character;
        press.character = name[0];
        return true;
    }
    if (const auto named = std::ranges::find(kNamedKeys, name, &std::pair<std::string_view, Key>::first);
        named != kNamedKeys.end())
    {
        press.key = named->second;
        return true;
    }
    int number = 0;
    const char* end = name.data() + name.size();
    if (name.size() > 1 && name[0] == 'f' && std::from_chars(name.data() + 1, end, number).ptr == end &&
        number >= 1 && number <= 12)
    {
        press.key = Key::Function;
        press.function = number;
        return true;
    }
    return false;
}

} // namespace

std::optional<KeyPress> parseKeyPress(std::string_view text)
{
    KeyPress press;
    for (;;)
    {
        const std::size_t plus = text.find('+');
        const std::string part = tidied(text.substr(0, plus));
        if (plus == std::string_view::npos)
            return choose(part, press) ? std::optional(press) : std::nullopt;
        if (!hold(part, press))
            return std::nullopt;
        text.remove_prefix(plus + 1);
    }
}

} // namespace libero
