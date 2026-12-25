#include "platform/posix.hpp"

#include <X11/XKBlib.h>
#include <gdk/gdkx.h>
#include <linux/input-event-codes.h>

#include <optional>
#include <string_view>
#include <utility>

// X11 has a macro of this name.
#undef KeyPress

namespace libero::platform
{
namespace
{

// The desktop's key codes are the kernel's plus this.
constexpr int kDesktopOffset = 8;

// The kernel numbers the keys along the rows of the keyboard, named after what a US
// layout has on them.
int usLayoutKey(char character)
{
    for (const auto& [row, first] :
         {std::pair{std::string_view("1234567890"), KEY_1}, std::pair{std::string_view("qwertyuiop"), KEY_Q},
          std::pair{std::string_view("asdfghjkl"), KEY_A}, std::pair{std::string_view("zxcvbnm"), KEY_Z}})
    {
        if (const auto at = row.find(character); at != std::string_view::npos)
            return first + static_cast<int>(at);
    }
    return KEY_RESERVED;
}

// Which of the layouts that the user switches between is in use. Only X11 tells an app
// in the background; elsewhere the first one stands in.
int layoutInUse(GdkDisplay* display)
{
    XkbStateRec state{};
    if (GDK_IS_X11_DISPLAY(display))
        XkbGetState(GDK_DISPLAY_XDISPLAY(display), XkbUseCoreKbd, &state);
    return state.group;
}

// The key that types the character without Shift, in the layout in use or else in
// another one of the user's. A French layout has A where a US one has Q, and a Russian
// layout has no Latin letters at all.
std::optional<int> typingKey(char character)
{
    GdkDisplay* display = gdk_display_get_default();
    if (!display)
        return std::nullopt;

    GdkKeymapKey* keys = nullptr;
    int count = 0;
    gdk_keymap_get_entries_for_keyval(gdk_keymap_get_for_display(display),
                                      gdk_unicode_to_keyval(static_cast<guint32>(character)), &keys, &count);
    const int inUse = layoutInUse(display);
    std::optional<int> found;
    for (int i = 0; i < count; ++i)
    {
        if (keys[i].level == 0 && (!found || keys[i].group == inUse))
            found = static_cast<int>(keys[i].keycode) - kDesktopOffset;
    }
    g_free(keys);
    return found;
}

} // namespace

int keyCode(const KeyPress& press)
{
    using Key = KeyPress::Key;
    switch (press.key)
    {
    case Key::Character:
        return typingKey(press.character).value_or(usLayoutKey(press.character));
    case Key::Function:
        return press.function <= 10 ? KEY_F1 + press.function - 1 : KEY_F11 + press.function - 11;
    case Key::Space:
        return KEY_SPACE;
    case Key::Enter:
        return KEY_ENTER;
    case Key::Tab:
        return KEY_TAB;
    case Key::Escape:
        return KEY_ESC;
    case Key::Backspace:
        return KEY_BACKSPACE;
    case Key::Delete:
        return KEY_DELETE;
    case Key::Insert:
        return KEY_INSERT;
    case Key::Home:
        return KEY_HOME;
    case Key::End:
        return KEY_END;
    case Key::PageUp:
        return KEY_PAGEUP;
    case Key::PageDown:
        return KEY_PAGEDOWN;
    case Key::Left:
        return KEY_LEFT;
    case Key::Right:
        return KEY_RIGHT;
    case Key::Up:
        return KEY_UP;
    case Key::Down:
        return KEY_DOWN;
    }
    return KEY_RESERVED;
}

} // namespace libero::platform
