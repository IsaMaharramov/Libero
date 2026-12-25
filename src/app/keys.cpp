#include "app/keys.hpp"

namespace libero
{
namespace
{

// The arrow keys as Win32 virtual keys, GDK key values and the characters Cocoa
// gives them.
constexpr int kWin32Left = 0x25;
constexpr int kWin32Up = 0x26;
constexpr int kWin32Right = 0x27;
constexpr int kWin32Down = 0x28;
constexpr int kGtkLeft = 0xff51;
constexpr int kGtkUp = 0xff52;
constexpr int kGtkRight = 0xff53;
constexpr int kGtkDown = 0xff54;
constexpr int kCocoaUp = 0xf700;
constexpr int kCocoaDown = 0xf701;
constexpr int kCocoaLeft = 0xf702;
constexpr int kCocoaRight = 0xf703;

// The letters a Russian layout has on the S and R keys, as GDK key values and as the
// characters Cocoa gives them. On Windows, platform::latinLetter knows the key itself.
constexpr int kGtkSmallYeru = 0x6d9;
constexpr int kGtkYeru = 0x6f9;
constexpr int kGtkSmallKa = 0x6cb;
constexpr int kGtkKa = 0x6eb;
constexpr int kCocoaSmallYeru = 0x44b;
constexpr int kCocoaYeru = 0x42b;
constexpr int kCocoaSmallKa = 0x43a;
constexpr int kCocoaKa = 0x41a;

constexpr int kEscape = 27;
constexpr int kReturn = 13;
constexpr int kLineFeed = 10;

PreviewKey win32Key(int key)
{
    switch (key)
    {
    case kWin32Left:
        return PreviewKey::Left;
    case kWin32Up:
        return PreviewKey::Up;
    case kWin32Right:
        return PreviewKey::Right;
    case kWin32Down:
        return PreviewKey::Down;
    default:
        return PreviewKey::None;
    }
}

} // namespace

PreviewKey readKey(int code)
{
    if (code < 0)
        return PreviewKey::None;
    const int key = code & 0xffff;
    if (key == 0)
        return win32Key(code >> 16);

    switch (key)
    {
    case kEscape:
        return PreviewKey::Escape;
    case kReturn:
    case kLineFeed:
        return PreviewKey::Enter;
    case 's':
    case 'S':
    case kGtkSmallYeru:
    case kGtkYeru:
    case kCocoaSmallYeru:
    case kCocoaYeru:
        return PreviewKey::Settings;
    case 'r':
    case 'R':
    case kGtkSmallKa:
    case kGtkKa:
    case kCocoaSmallKa:
    case kCocoaKa:
        return PreviewKey::Record;
    case kGtkLeft:
    case kCocoaLeft:
        return PreviewKey::Left;
    case kGtkUp:
    case kCocoaUp:
        return PreviewKey::Up;
    case kGtkRight:
    case kCocoaRight:
        return PreviewKey::Right;
    case kGtkDown:
    case kCocoaDown:
        return PreviewKey::Down;
    default:
        return PreviewKey::None;
    }
}

} // namespace libero
