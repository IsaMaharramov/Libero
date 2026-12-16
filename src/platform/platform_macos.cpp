#include "platform/platform.hpp"

#include <ApplicationServices/ApplicationServices.h>
#include <CoreFoundation/CoreFoundation.h>
#include <mach-o/dyld.h>

#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <string>

namespace libero::platform
{
namespace
{

// kVK_PageUp and kVK_PageDown in Carbon's Events.h.
constexpr CGKeyCode kPageUpKey = 0x74;
constexpr CGKeyCode kPageDownKey = 0x79;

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
    const char* home = std::getenv("HOME");
    if (!home)
        throw std::runtime_error("HOME is not set, so there is no place for the settings.");
    const auto file = std::filesystem::path(home) / "Library/Application Support/LiberoScroller/settings.yml";
    if (!std::filesystem::exists(file))
    {
        std::filesystem::create_directories(file.parent_path());
        std::filesystem::copy_file(resourceDir() / "settings.yml", file);
    }
    return file;
}

// An app opened from Finder has no terminal to print to, so the message shows in
// an alert.
void showError(const std::string& message)
{
    const CFStringRef text =
        CFStringCreateWithCString(kCFAllocatorDefault, message.c_str(), kCFStringEncodingUTF8);
    CFUserNotificationDisplayAlert(0, kCFUserNotificationStopAlertLevel, nullptr, nullptr, nullptr,
                                   CFSTR("LiberoScroller"), text, nullptr, nullptr, nullptr, nullptr);
    if (text)
        CFRelease(text);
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

void pressKey(Key key)
{
    const CGKeyCode code = key == Key::PageUp ? kPageUpKey : kPageDownKey;
    for (const bool pressed : {true, false})
        post(CGEventCreateKeyboardEvent(nullptr, code, pressed));
}

} // namespace libero::platform
