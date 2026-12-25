#pragma once

#include "core/key_press.hpp"

#include <filesystem>
#include <string>

// Operating system services. Everything specific to an OS lives behind this
// header, in platform_win32.cpp and window_win32.cpp, platform_linux.cpp or
// platform_macos.cpp, with what Linux and macOS share in platform_posix.cpp.
namespace libero::platform
{

// The folder of the files that ship with the app: the models and the default
// settings.
std::filesystem::path resourceDir();

// The settings file the user edits, which on Linux is the one in resourceDir().
// So is it on Windows, unless the app is installed where the user may not write,
// and then it is in AppData. An app bundle on macOS has to stay as it was signed,
// so there it is in Application Support. Both are copied from the default on the
// first start.
std::filesystem::path settingsFile();

// Gets the OS ready to take the app's scrolling. Throws, saying what the user can
// do, if it will not, for example because a permission is missing.
void prepareInput();

// Sends mouse-wheel notches to the window under the pointer. Positive scrolls up.
void scrollWheel(int notches);

// Turns the wheel by `delta`, of which a notch is 120, as a wheel that spins
// freely does. Apps that scroll smoothly move by that share of a notch.
void turnWheel(int delta);

// The code of the language the user reads the system in, such as "fr-FR", or
// empty if the system does not say.
std::string systemLanguage();

// Presses the key, with the keys it holds down, in the window that has the
// keyboard focus, and releases them.
void pressKey(const KeyPress& press);

// The code that cv::waitKeyEx gave, but with the Latin letter of the key where the
// system can tell and the keyboard layout types another alphabet, such as Cyrillic.
int latinLetter(int code);

void showError(const std::string& message);

// Returns false if another copy of the app already runs in this session.
bool firstInstance();

// Has the OS start this copy of the app whenever the user signs in, or stops
// that. Throws std::runtime_error, saying why, if it cannot.
void setStartAtLogin(bool start);

// Gets the OS ready to show the app's windows. Called before the first one opens.
void prepareWindows();

// The functions below act on the app's preview window, found by its title.

// Brings the window to the front, if there is one.
void activateWindow(const std::string& title);

// Gives the keyboard to the window behind this one, if this one has it. Does nothing
// where the system leaves that to the user.
void passKeyboardOn(const std::string& title);

// Keeps the window above other windows, or stops that.
void keepOnTop(const std::string& title, bool onTop);

// Gives the window the executable's icon in place of the generic one.
void setWindowIcon(const std::string& title);

// Pixels per logical pixel on the window's screen: 1 at 100% scaling, 1.5 at 150%.
// 1 if there is no window.
double displayScale(const std::string& title);

} // namespace libero::platform
