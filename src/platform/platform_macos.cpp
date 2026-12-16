#include "platform/platform.hpp"

#include <ApplicationServices/ApplicationServices.h>
#include <mach-o/dyld.h>

#include <cstdint>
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

} // namespace

std::filesystem::path executableDir()
{
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::string path(size, '\0');
    _NSGetExecutablePath(path.data(), &size);
    return std::filesystem::canonical(path.c_str()).parent_path();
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
