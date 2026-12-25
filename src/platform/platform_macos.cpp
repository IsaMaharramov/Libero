#include "platform/autostart.hpp"
#include "platform/platform.hpp"
#include "platform/posix.hpp"

#include <opencv2/highgui.hpp>

#include <ApplicationServices/ApplicationServices.h>
#include <CoreFoundation/CoreFoundation.h>
#include <mach-o/dyld.h>

#include <array>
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
    const auto code = static_cast<CGKeyCode>(keyCode(press));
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
