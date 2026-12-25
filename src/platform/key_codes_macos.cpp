#include "platform/posix.hpp"

#include <Carbon/Carbon.h>

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>

namespace libero::platform
{
namespace
{

// The letters and digits of an ANSI keyboard in the order of their key codes, from
// kVK_ANSI_A to kVK_ANSI_Period. Codes 10 and 36 are other keys.
constexpr std::string_view kAnsiKeys = "asdfhgzxcv bqweryt123465=97-80]ou[ip lj'k;\\,/nm.";
constexpr std::array<int, 12> kFunctionKeys{kVK_F1, kVK_F2, kVK_F3, kVK_F4,  kVK_F5,  kVK_F6,
                                            kVK_F7, kVK_F8, kVK_F9, kVK_F10, kVK_F11, kVK_F12};

// Whether the key with this code types the character without Shift.
bool types(const UCKeyboardLayout* layout, std::size_t code, char character)
{
    UInt32 deadKeys = 0;
    std::array<UniChar, 4> text{};
    UniCharCount length = 0;
    const OSStatus status =
        UCKeyTranslate(layout, static_cast<UInt16>(code), kUCKeyActionDown, 0, LMGetKbdType(),
                       kUCKeyTranslateNoDeadKeysMask, &deadKeys, text.size(), &length, text.data());
    return status == noErr && length == 1 && text[0] == static_cast<UniChar>(character);
}

// The key that types the character in the layout in use, or in the last one with Latin
// letters, by which macOS reads shortcuts too. A French layout has A where a US one
// has Q.
std::optional<int> typingKey(char character)
{
    const TISInputSourceRef source = TISCopyCurrentASCIICapableKeyboardLayoutInputSource();
    if (!source)
        return std::nullopt;

    std::optional<int> found;
    if (const auto data =
            static_cast<CFDataRef>(TISGetInputSourceProperty(source, kTISPropertyUnicodeKeyLayoutData)))
    {
        const auto* layout = reinterpret_cast<const UCKeyboardLayout*>(CFDataGetBytePtr(data));
        for (std::size_t code = 0; code < kAnsiKeys.size() && !found; ++code)
        {
            if (types(layout, code, character))
                found = static_cast<int>(code);
        }
    }
    CFRelease(source);
    return found;
}

} // namespace

int keyCode(const KeyPress& press)
{
    using Key = KeyPress::Key;
    switch (press.key)
    {
    case Key::Character:
        return typingKey(press.character).value_or(static_cast<int>(kAnsiKeys.find(press.character)));
    case Key::Function:
        return kFunctionKeys[static_cast<std::size_t>(press.function - 1)];
    case Key::Space:
        return kVK_Space;
    case Key::Enter:
        return kVK_Return;
    case Key::Tab:
        return kVK_Tab;
    case Key::Escape:
        return kVK_Escape;
    case Key::Backspace:
        return kVK_Delete; // deletes backwards
    case Key::Delete:
        return kVK_ForwardDelete;
    case Key::Insert:
        return kVK_Help; // where Mac keyboards had Insert
    case Key::Home:
        return kVK_Home;
    case Key::End:
        return kVK_End;
    case Key::PageUp:
        return kVK_PageUp;
    case Key::PageDown:
        return kVK_PageDown;
    case Key::Left:
        return kVK_LeftArrow;
    case Key::Right:
        return kVK_RightArrow;
    case Key::Up:
        return kVK_UpArrow;
    case Key::Down:
        return kVK_DownArrow;
    }
    return 0;
}

} // namespace libero::platform
