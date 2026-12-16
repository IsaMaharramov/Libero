#pragma once

#include <filesystem>
#include <string>

// Operating system services. Everything Windows-specific lives behind this header,
// so a port to another OS only needs a new implementation file.
namespace libero::platform
{

std::filesystem::path executableDir();

// Sends mouse-wheel notches to the window under the pointer. Positive scrolls up.
void scrollWheel(int notches);

// Turns the wheel by `delta`, of which a notch is 120, as a wheel that spins
// freely does. Apps that scroll smoothly move by that share of a notch.
void turnWheel(int delta);

enum class Key
{
    PageUp,
    PageDown,
};

// Presses and releases the key in the window that has the keyboard focus.
void pressKey(Key key);

void showError(const std::string& message);

// Returns false if another copy of the app already runs in this session.
bool firstInstance();

// The functions below act on the app's preview window, found by its title.

// Brings the window to the front, if there is one.
void activateWindow(const std::string& title);

// Gives the window the executable's icon in place of the generic one.
void setWindowIcon(const std::string& title);

// Pixels per logical pixel on the window's screen: 1 at 100% scaling, 1.5 at 150%.
// 1 if there is no window.
double displayScale(const std::string& title);

} // namespace libero::platform
