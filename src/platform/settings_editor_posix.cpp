#include "platform/settings_dialog.hpp"

#include <spawn.h>
#include <sys/wait.h>

extern char** environ;

namespace libero::platform
{
namespace
{

// The shell gets the file as $1, so no character in its path needs quoting.
#ifdef __APPLE__
// -t picks the default text editor, not the app registered for .yml files.
constexpr const char* kOpenFile = R"(open -t "$1")";
#else
// xdg-open may run a terminal editor itself, so it runs in the background and the
// preview does not wait for the editor to close.
constexpr const char* kOpenFile = R"(xdg-open "$1" >/dev/null 2>&1 &)";
#endif

} // namespace

void showSettingsDialog(const std::string&, const std::filesystem::path& file, const Settings&)
{
    const std::string path = file.string();
    const char* const args[] = {"sh", "-c", kOpenFile, "sh", path.c_str(), nullptr};
    pid_t shell = 0;
    // posix_spawn takes the arguments as char* for C's sake but does not change them.
    if (posix_spawnp(&shell, "sh", nullptr, nullptr, const_cast<char* const*>(args), environ) == 0)
        waitpid(shell, nullptr, 0);
}

} // namespace libero::platform
