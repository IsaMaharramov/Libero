#include "platform/autostart.hpp"
#include "platform/platform.hpp"
#include "platform/posix.hpp"

#include <fcntl.h>
#include <gtk/gtk.h>
#include <linux/uinput.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace libero::platform
{
namespace
{

// A notch in REL_WHEEL_HI_RES units, the same as Windows' wheel delta.
constexpr int kUnitsPerNotch = 120;

// A virtual mouse and keyboard. The kernel hands its events to the desktop like
// those of a real device, so they reach apps under Wayland as well as X11.
class VirtualInput
{
  public:
    VirtualInput();
    ~VirtualInput();
    VirtualInput(const VirtualInput&) = delete;
    VirtualInput& operator=(const VirtualInput&) = delete;

    void send(int type, int code, int value) const;
    void sync() const { send(EV_SYN, SYN_REPORT, 0); }

  private:
    int file_;
};

VirtualInput::VirtualInput() : file_(open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC))
{
    if (file_ < 0)
        throw std::runtime_error("Cannot open /dev/uinput to scroll (" + std::string(std::strerror(errno)) +
                                 "). The README explains how to allow it.");

    ioctl(file_, UI_SET_EVBIT, EV_REL);
    ioctl(file_, UI_SET_EVBIT, EV_KEY);
    // Desktops take a device for a mouse only if it can also move and click.
    for (const int axis : {REL_X, REL_Y, REL_WHEEL, REL_WHEEL_HI_RES})
        ioctl(file_, UI_SET_RELBIT, axis);
    ioctl(file_, UI_SET_KEYBIT, BTN_LEFT);
    // The keys a key rule can name lie from Esc to Delete, but for Super.
    for (int key = KEY_ESC; key <= KEY_DELETE; ++key)
        ioctl(file_, UI_SET_KEYBIT, key);
    ioctl(file_, UI_SET_KEYBIT, KEY_LEFTMETA);

    uinput_setup setup{};
    setup.id.bustype = BUS_VIRTUAL;
    std::strncpy(setup.name, "LiberoScroller", UINPUT_MAX_NAME_SIZE - 1);
    if (ioctl(file_, UI_DEV_SETUP, &setup) < 0 || ioctl(file_, UI_DEV_CREATE) < 0)
    {
        const std::string reason = std::strerror(errno);
        close(file_);
        throw std::runtime_error("Cannot create a virtual mouse to scroll (" + reason + ").");
    }
}

VirtualInput::~VirtualInput()
{
    ioctl(file_, UI_DEV_DESTROY);
    close(file_);
}

void VirtualInput::send(int type, int code, int value) const
{
    input_event event{};
    event.type = static_cast<__u16>(type);
    event.code = static_cast<__u16>(code);
    event.value = value;
    // A lost event costs a little scrolling and nothing else, so a failure passes.
    const ssize_t written = write(file_, &event, sizeof event);
    static_cast<void>(written);
}

std::unique_ptr<VirtualInput> input;
// Turned by turnWheel since the last whole notch, in REL_WHEEL_HI_RES units.
int partNotch = 0;

// Apps that read only whole notches get REL_WHEEL, the others REL_WHEEL_HI_RES.
void turn(int units, int notches)
{
    if (!input)
        return;
    input->send(EV_REL, REL_WHEEL_HI_RES, units);
    if (notches != 0)
        input->send(EV_REL, REL_WHEEL, notches);
    input->sync();
}

// The kernel numbers the letter and digit keys along the rows of the keyboard.
int characterKey(char character)
{
    for (const auto& [row, first] :
         {std::pair{std::string_view("1234567890"), KEY_1}, std::pair{std::string_view("qwertyuiop"), KEY_Q},
          std::pair{std::string_view("asdfghjkl"), KEY_A}, std::pair{std::string_view("zxcvbnm"), KEY_Z}})
    {
        if (const auto at = row.find(character); at != std::string_view::npos)
            return first + static_cast<int>(at);
    }
    return KEY_RESERVED;
}

int keyCode(const KeyPress& press)
{
    using Key = KeyPress::Key;
    switch (press.key)
    {
    case Key::Character:
        return characterKey(press.character);
    case Key::Function:
        return press.function <= 10 ? KEY_F1 + press.function - 1 : KEY_F11 + press.function - 11;
    case Key::Space:
        return KEY_SPACE;
    case Key::Enter:
        return KEY_ENTER;
    case Key::Tab:
        return KEY_TAB;
    case Key::Escape:
        return KEY_ESC;
    case Key::Backspace:
        return KEY_BACKSPACE;
    case Key::Delete:
        return KEY_DELETE;
    case Key::Insert:
        return KEY_INSERT;
    case Key::Home:
        return KEY_HOME;
    case Key::End:
        return KEY_END;
    case Key::PageUp:
        return KEY_PAGEUP;
    case Key::PageDown:
        return KEY_PAGEDOWN;
    case Key::Left:
        return KEY_LEFT;
    case Key::Right:
        return KEY_RIGHT;
    case Key::Up:
        return KEY_UP;
    case Key::Down:
        return KEY_DOWN;
    }
    return KEY_RESERVED;
}

std::filesystem::path executablePath()
{
    return std::filesystem::read_symlink("/proc/self/exe");
}

// The desktop starts the entries in this folder when the user signs in, as the
// XDG autostart specification has it.
std::filesystem::path autostartFile()
{
    const char* config = std::getenv("XDG_CONFIG_HOME");
    const std::filesystem::path dir =
        config && *config ? std::filesystem::path(config) : homeDir() / ".config";
    return dir / "autostart" / "liberoscroller.desktop";
}

} // namespace

// Everything ships next to the executable.
std::filesystem::path resourceDir()
{
    return executablePath().parent_path();
}

std::filesystem::path settingsFile()
{
    return resourceDir() / "settings.yml";
}

// The README starts the app from a terminal, where the message shows.
// The variables that set the language of messages, in the order the C library
// reads them. LANGUAGE lists languages by preference, such as "fr:en".
std::string systemLanguage()
{
    for (const char* name : {"LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG"})
    {
        if (const char* value = std::getenv(name); value && *value)
            return value;
    }
    return {};
}

void showError(const std::string& message)
{
    std::cerr << message << '\n';
}

void setStartAtLogin(bool start)
{
    const std::filesystem::path file = autostartFile();
    if (start)
        writeFile(file, desktopEntry(executablePath()));
    else
        std::filesystem::remove(file);
}

void prepareInput()
{
    if (!input)
        input = std::make_unique<VirtualInput>();
}

void scrollWheel(int notches)
{
    turn(notches * kUnitsPerNotch, notches);
}

void turnWheel(int delta)
{
    partNotch += delta;
    const int notches = partNotch / kUnitsPerNotch;
    partNotch -= notches * kUnitsPerNotch;
    turn(delta, notches);
}

void pressKey(const KeyPress& press)
{
    if (!input)
        return;
    std::vector<int> keys;
    for (const auto& [held, key] :
         {std::pair{press.ctrl, KEY_LEFTCTRL}, std::pair{press.alt, KEY_LEFTALT},
          std::pair{press.shift, KEY_LEFTSHIFT}, std::pair{press.super, KEY_LEFTMETA}})
    {
        if (held)
            keys.push_back(key);
    }
    keys.push_back(keyCode(press));

    for (const int key : keys)
    {
        input->send(EV_KEY, key, 1);
        input->sync();
    }
    for (auto key = keys.rbegin(); key != keys.rend(); ++key)
    {
        input->send(EV_KEY, *key, 0);
        input->sync();
    }
}

// Wayland leaves it to the desktop whether a window stays on top, and GTK has no
// way to ask. Through XWayland, which most Wayland desktops run, it can, so X11
// comes first, unless the user chose otherwise.
void prepareWindows()
{
    setenv("GDK_BACKEND", "x11,wayland", 0);
}

// OpenCV's GTK windows cannot stay on top themselves, so GTK is asked directly.
void keepOnTop(const std::string& title, bool onTop)
{
    GList* windows = gtk_window_list_toplevels();
    for (GList* item = windows; item != nullptr; item = item->next)
    {
        GtkWindow* window = GTK_WINDOW(item->data);
        if (const gchar* name = gtk_window_get_title(window); name && title == name)
            gtk_window_set_keep_above(window, onTop);
    }
    g_list_free(windows);
}

} // namespace libero::platform
