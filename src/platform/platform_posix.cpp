// What Linux and macOS share. Input, file paths, error messages and keeping the
// preview on top differ between them and live in platform_linux.cpp and
// platform_macos.cpp.

#include "platform/platform.hpp"
#include "platform/posix.hpp"
#include "platform/settings_dialog.hpp"

#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace libero::platform
{

std::filesystem::path homeDir()
{
    const char* home = std::getenv("HOME");
    if (!home || *home == '\0')
        throw std::runtime_error("HOME is not set, so the app cannot find your home folder.");
    return home;
}

void writeFile(const std::filesystem::path& file, const std::string& text)
{
    std::filesystem::create_directories(file.parent_path());
    std::ofstream out(file);
    out << text;
    // Closing writes what is still buffered, which can fail, for example on a full disk.
    out.close();
    if (!out)
        throw std::runtime_error("Cannot write " + file.string());
}

bool firstInstance()
{
    const char* runtimeDir = std::getenv("XDG_RUNTIME_DIR");
    const std::filesystem::path dir =
        runtimeDir && *runtimeDir ? runtimeDir : std::filesystem::temp_directory_path();
    const auto lockFile = dir / ("liberoscroller-" + std::to_string(getuid()) + ".lock");

    // The lock holds while the file stays open, which it does until the process
    // ends, however it ends. Without a lock file there is no telling, so the app runs.
    const int file = open(lockFile.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    return file < 0 || flock(file, LOCK_EX | LOCK_NB) == 0;
}

// Not every desktop lets an app raise another app's window, so the second copy
// only says why it quits.
void activateWindow(const std::string&)
{
    std::cerr << "LiberoScroller is already running.\n";
}

// GTK and Cocoa report the letter itself, which readKey knows.
int latinLetter(int code)
{
    return code;
}

// Not every desktop lets an app give the keyboard to another window, so the preview
// asks the user to click it.
void passKeyboardOn(const std::string&) {}

// The window keeps the toolkit's icon.
void setWindowIcon(const std::string&) {}

// GTK and Cocoa show an image pixel as a logical pixel, so drawing more pixels
// would make the preview larger, not sharper.
double displayScale(const std::string&)
{
    return 1.0;
}

bool showSettingsDialog(const std::string&, const std::filesystem::path&, const Settings&)
{
    return false;
}

} // namespace libero::platform
