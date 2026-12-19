#include "platform/autostart.hpp"
#include "platform/platform.hpp"
#include "platform/posix.hpp"

#include <opencv2/highgui.hpp>

#include <ApplicationServices/ApplicationServices.h>
#include <CoreFoundation/CoreFoundation.h>
#include <mach-o/dyld.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

namespace libero::platform
{
namespace
{

// As Info.plist.in names the app.
constexpr std::string_view kBundleId = "io.github.isamaharramov.liberoscroller";

// The letters and digits of an ANSI keyboard in the order of their key codes in
// Carbon's Events.h, kVK_ANSI_A to kVK_ANSI_Period. Codes 10 and 36 are other keys.
constexpr std::string_view kCharacterKeys = "asdfhgzxcv bqweryt123465=97-80]ou[ip lj'k;\\,/nm.";
// kVK_F1 to kVK_F12.
constexpr std::array<CGKeyCode, 12> kFunctionKeys{0x7A, 0x78, 0x63, 0x76, 0x60, 0x61,
                                                  0x62, 0x64, 0x65, 0x6D, 0x67, 0x6F};

// A notch scrolls one line. Smooth turns go in pixels, this many per notch,
// about a line in a browser.
constexpr double kPixelsPerNotch = 40.0;
constexpr double kUnitsPerNotch = 120.0;

// Turned by turnWheel but not sent yet, less than a pixel.
double partPixel = 0.0;

void post(CGEventRef event)
{
    if (!event)
        return;
    CGEventPost(kCGHIDEventTap, event);
    CFRelease(event);
}

CGKeyCode keyCode(const KeyPress& press)
{
    using Key = KeyPress::Key;
    switch (press.key)
    {
    case Key::Character:
        return static_cast<CGKeyCode>(kCharacterKeys.find(press.character));
    case Key::Function:
        return kFunctionKeys[static_cast<std::size_t>(press.function - 1)];
    case Key::Space:
        return 0x31;
    case Key::Enter:
        return 0x24;
    case Key::Tab:
        return 0x30;
    case Key::Escape:
        return 0x35;
    case Key::Backspace:
        return 0x33; // kVK_Delete, which deletes backwards
    case Key::Delete:
        return 0x75; // kVK_ForwardDelete
    case Key::Insert:
        return 0x72; // kVK_Help, where Mac keyboards had Insert
    case Key::Home:
        return 0x73;
    case Key::End:
        return 0x77;
    case Key::PageUp:
        return 0x74;
    case Key::PageDown:
        return 0x79;
    case Key::Left:
        return 0x7B;
    case Key::Right:
        return 0x7C;
    case Key::Up:
        return 0x7E;
    case Key::Down:
        return 0x7D;
    }
    return 0;
}

CGEventFlags heldKeys(const KeyPress& press)
{
    CGEventFlags flags = 0;
    if (press.ctrl)
        flags |= kCGEventFlagMaskControl;
    if (press.alt)
        flags |= kCGEventFlagMaskAlternate;
    if (press.shift)
        flags |= kCGEventFlagMaskShift;
    if (press.super)
        flags |= kCGEventFlagMaskCommand;
    return flags;
}

std::filesystem::path executableDir()
{
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::string path(size, '\0');
    _NSGetExecutablePath(path.data(), &size);
    return std::filesystem::canonical(path.c_str()).parent_path();
}

} // namespace

// The app is a bundle, with the executable in Contents/MacOS and what ships with
// it in Contents/Resources.
std::filesystem::path resourceDir()
{
    return executableDir().parent_path() / "Resources";
}

std::filesystem::path settingsFile()
{
    const auto file = homeDir() / "Library/Application Support/LiberoScroller/settings.yml";
    if (!std::filesystem::exists(file))
    {
        std::filesystem::create_directories(file.parent_path());
        std::filesystem::copy_file(resourceDir() / "settings.yml", file);
    }
    return file;
}

// An app opened from Finder has no terminal to print to, so the message shows in
// an alert.
// The first of the languages chosen in System Settings, such as "fr-FR". Apps
// started from Finder have no LANG to tell.
std::string systemLanguage()
{
    const CFArrayRef languages = CFLocaleCopyPreferredLanguages();
    if (!languages)
        return {};
    std::string code;
    std::array<char, 64> buffer{};
    if (CFArrayGetCount(languages) > 0 &&
        CFStringGetCString(static_cast<CFStringRef>(CFArrayGetValueAtIndex(languages, 0)), buffer.data(),
                           static_cast<CFIndex>(buffer.size()), kCFStringEncodingUTF8))
        code = buffer.data();
    CFRelease(languages);
    return code;
}

void showError(const std::string& message)
{
    const CFStringRef text =
        CFStringCreateWithCString(kCFAllocatorDefault, message.c_str(), kCFStringEncodingUTF8);
    CFUserNotificationDisplayAlert(0, kCFUserNotificationStopAlertLevel, nullptr, nullptr, nullptr,
                                   CFSTR("LiberoScroller"), text, nullptr, nullptr, nullptr, nullptr);
    if (text)
        CFRelease(text);
}

void setStartAtLogin(bool start)
{
    const auto file = homeDir() / "Library/LaunchAgents" / (std::string(kBundleId) + ".plist");
    if (!start)
    {
        std::filesystem::remove(file);
        return;
    }
    const std::filesystem::path bundle = executableDir().parent_path().parent_path();
    // An app opened where it was downloaded runs from a hidden copy, which is gone
    // after a restart.
    if (bundle.string().find("/AppTranslocation/") != std::string::npos)
        throw std::runtime_error("Move LiberoScroller to Applications so that it can start at login.");
    writeFile(file, launchAgent(kBundleId, bundle));
}

void prepareInput()
{
    // Asks the user, the first time, to let the app control the computer. Events
    // it posts before they agree reach no app.
    const void* keys[] = {kAXTrustedCheckOptionPrompt};
    const void* values[] = {kCFBooleanTrue};
    const CFDictionaryRef options =
        CFDictionaryCreate(kCFAllocatorDefault, keys, values, 1, &kCFCopyStringDictionaryKeyCallBacks,
                           &kCFTypeDictionaryValueCallBacks);
    const bool trusted = AXIsProcessTrustedWithOptions(options);
    CFRelease(options);
    if (!trusted)
        throw std::runtime_error("Allow LiberoScroller, or the terminal that starts it, in System Settings > "
                                 "Privacy & Security > Accessibility, then start it again.");
}

void scrollWheel(int notches)
{
    post(CGEventCreateScrollWheelEvent2(nullptr, kCGScrollEventUnitLine, 1, notches, 0, 0));
}

void turnWheel(int delta)
{
    partPixel += delta * kPixelsPerNotch / kUnitsPerNotch;
    const auto pixels = static_cast<std::int32_t>(partPixel);
    partPixel -= pixels;
    if (pixels != 0)
        post(CGEventCreateScrollWheelEvent2(nullptr, kCGScrollEventUnitPixel, 1, pixels, 0, 0));
}

// The held keys go with the key as flags of its events, as apps read them.
void pressKey(const KeyPress& press)
{
    const CGKeyCode code = keyCode(press);
    for (const bool pressed : {true, false})
    {
        const CGEventRef event = CGEventCreateKeyboardEvent(nullptr, code, pressed);
        if (event)
            CGEventSetFlags(event, heldKeys(press));
        post(event);
    }
}

// Cocoa needs nothing before the first window.
void prepareWindows() {}

// OpenCV's Cocoa windows can stay on top themselves.
void keepOnTop(const std::string& title, bool onTop)
{
    cv::setWindowProperty(title, cv::WND_PROP_TOPMOST, onTop ? 1.0 : 0.0);
}

} // namespace libero::platform
