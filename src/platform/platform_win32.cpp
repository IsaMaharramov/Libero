#include "platform/platform.hpp"
#include "platform/win32_preview.hpp"

#include <windows.h>
// The shell's headers need windows.h first.
#include <shlobj.h>

#include <array>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace libero::platform
{
namespace
{

// The icon resource in version.rc.
constexpr int kIconId = 1;

// The programs Windows starts when the user signs in, which Task Manager lists
// under Startup apps.
constexpr const wchar_t* kRunKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr const wchar_t* kRunValue = L"LiberoScroller";

WORD virtualKey(const KeyPress& press)
{
    using Key = KeyPress::Key;
    switch (press.key)
    {
    case Key::Character:
        // Letters and digits are their own key codes, letters in upper case.
        return static_cast<WORD>(std::toupper(static_cast<unsigned char>(press.character)));
    case Key::Function:
        return static_cast<WORD>(VK_F1 + press.function - 1);
    case Key::Space:
        return VK_SPACE;
    case Key::Enter:
        return VK_RETURN;
    case Key::Tab:
        return VK_TAB;
    case Key::Escape:
        return VK_ESCAPE;
    case Key::Backspace:
        return VK_BACK;
    case Key::Delete:
        return VK_DELETE;
    case Key::Insert:
        return VK_INSERT;
    case Key::Home:
        return VK_HOME;
    case Key::End:
        return VK_END;
    case Key::PageUp:
        return VK_PRIOR;
    case Key::PageDown:
        return VK_NEXT;
    case Key::Left:
        return VK_LEFT;
    case Key::Right:
        return VK_RIGHT;
    case Key::Up:
        return VK_UP;
    case Key::Down:
        return VK_DOWN;
    }
    return 0;
}

// The keys between the letters and the number pad, and the Windows key, are
// extended keys, unlike their twins on the number pad.
bool extended(WORD key)
{
    return (key >= VK_PRIOR && key <= VK_DOWN) || key == VK_INSERT || key == VK_DELETE || key == VK_LWIN;
}

INPUT keyInput(WORD key, bool release)
{
    INPUT input{};
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = key;
    // Some apps read the scan code rather than the key code.
    input.ki.wScan = static_cast<WORD>(MapVirtualKeyW(key, MAPVK_VK_TO_VSC));
    input.ki.dwFlags = (extended(key) ? KEYEVENTF_EXTENDEDKEY : 0) | (release ? KEYEVENTF_KEYUP : 0);
    return input;
}

std::filesystem::path executablePath()
{
    std::wstring path(MAX_PATH, L'\0');
    for (;;)
    {
        const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (length < path.size())
        {
            path.resize(length);
            return path;
        }
        path.resize(path.size() * 2);
    }
}

// Opening the file to write, which changes nothing in it, tells whether the user
// may save it. A missing file counts as writable, so its error names this path.
bool canWrite(const std::filesystem::path& file)
{
    const HANDLE handle = CreateFileW(file.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                      nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
        return GetLastError() != ERROR_ACCESS_DENIED;
    CloseHandle(handle);
    return true;
}

std::filesystem::path roamingAppData()
{
    PWSTR path = nullptr;
    const HRESULT result = SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &path);
    const std::filesystem::path folder = SUCCEEDED(result) ? path : L"";
    CoTaskMemFree(path);
    if (folder.empty())
        throw std::runtime_error("Windows did not say where the AppData folder is");
    return folder;
}

} // namespace

// OpenCV registers its top-level windows under this class. Matching it as well as
// the title keeps an Explorer folder of the same name from being picked.
HWND findPreview(const std::string& title)
{
    return FindWindowA("Main HighGUI class", title.c_str());
}

// Everything ships next to the executable.
std::filesystem::path resourceDir()
{
    return executablePath().parent_path();
}

// The zip keeps the settings next to the app. Installed in Program Files, where
// only administrators may write, they go in the user's AppData instead, copied
// from the default on the first start.
std::filesystem::path settingsFile()
{
    const auto shipped = resourceDir() / "settings.yml";
    if (canWrite(shipped))
        return shipped;
    const auto file = roamingAppData() / "LiberoScroller" / "settings.yml";
    if (!std::filesystem::exists(file))
    {
        std::filesystem::create_directories(file.parent_path());
        std::filesystem::copy_file(shipped, file);
    }
    return file;
}

// SendInput needs no setup.
void prepareInput() {}

void scrollWheel(int notches)
{
    INPUT notch{};
    notch.type = INPUT_MOUSE;
    notch.mi.dwFlags = MOUSEEVENTF_WHEEL;
    notch.mi.mouseData = static_cast<DWORD>(notches > 0 ? WHEEL_DELTA : -WHEEL_DELTA);

    std::vector<INPUT> inputs(static_cast<std::size_t>(std::abs(notches)), notch);
    SendInput(static_cast<UINT>(inputs.size()), inputs.data(), static_cast<int>(sizeof(INPUT)));
}

void turnWheel(int delta)
{
    INPUT turn{};
    turn.type = INPUT_MOUSE;
    turn.mi.dwFlags = MOUSEEVENTF_WHEEL;
    turn.mi.mouseData = static_cast<DWORD>(delta);
    SendInput(1, &turn, static_cast<int>(sizeof(INPUT)));
}

void pressKey(const KeyPress& press)
{
    std::vector<WORD> keys;
    for (const auto& [held, key] : {std::pair{press.ctrl, VK_CONTROL}, std::pair{press.alt, VK_MENU},
                                    std::pair{press.shift, VK_SHIFT}, std::pair{press.super, VK_LWIN}})
    {
        if (held)
            keys.push_back(static_cast<WORD>(key));
    }
    keys.push_back(virtualKey(press));

    std::vector<INPUT> inputs;
    for (const WORD key : keys)
        inputs.push_back(keyInput(key, false));
    for (auto key = keys.rbegin(); key != keys.rend(); ++key)
        inputs.push_back(keyInput(*key, true));
    SendInput(static_cast<UINT>(inputs.size()), inputs.data(), static_cast<int>(sizeof(INPUT)));
}

std::string systemLanguage()
{
    std::array<wchar_t, LOCALE_NAME_MAX_LENGTH> name{};
    const LCID display = MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT);
    if (LCIDToLocaleName(display, name.data(), static_cast<int>(name.size()), 0) == 0)
        return {};
    // Locale names, such as "fr-FR", are plain ASCII.
    std::string code;
    for (const wchar_t letter : std::wstring_view(name.data()))
        code += static_cast<char>(letter);
    return code;
}

void showError(const std::string& message)
{
    std::cerr << message << '\n';
    MessageBoxA(nullptr, message.c_str(), "LiberoScroller", MB_OK | MB_ICONERROR);
}

bool firstInstance()
{
    // The mutex stays open for the life of the process; Windows frees it on exit.
    CreateMutexW(nullptr, FALSE, L"Local\\LiberoScroller");
    return GetLastError() != ERROR_ALREADY_EXISTS;
}

// The path is written at every start, so it follows the app to a new folder.
void setStartAtLogin(bool start)
{
    LSTATUS status = ERROR_SUCCESS;
    if (start)
    {
        // Quoted, as the path may hold spaces.
        const std::wstring command = L"\"" + executablePath().wstring() + L"\"";
        status = RegSetKeyValueW(HKEY_CURRENT_USER, kRunKey, kRunValue, REG_SZ, command.c_str(),
                                 static_cast<DWORD>((command.size() + 1) * sizeof(wchar_t)));
    }
    else
    {
        status = RegDeleteKeyValueW(HKEY_CURRENT_USER, kRunKey, kRunValue);
        if (status == ERROR_FILE_NOT_FOUND) // it was not set to start
            status = ERROR_SUCCESS;
    }
    if (status != ERROR_SUCCESS)
        throw std::runtime_error("Cannot change the apps that start at sign-in: " +
                                 std::system_category().message(static_cast<int>(status)));
}

// The DPI awareness that the windows need comes with the manifest.
void prepareWindows() {}

void activateWindow(const std::string& title)
{
    if (const HWND window = findPreview(title))
    {
        ShowWindow(window, SW_RESTORE);
        SetForegroundWindow(window);
    }
}

void keepOnTop(const std::string& title, bool onTop)
{
    if (const HWND window = findPreview(title))
        SetWindowPos(window, onTop ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
}

void setWindowIcon(const std::string& title)
{
    const HWND window = findPreview(title);
    if (!window)
        return;

    for (const auto [kind, metric] : {std::pair{ICON_BIG, SM_CXICON}, std::pair{ICON_SMALL, SM_CXSMICON}})
    {
        const int size = GetSystemMetrics(metric);
        const auto icon = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(kIconId),
                                                        IMAGE_ICON, size, size, LR_SHARED));
        if (icon)
            SendMessageW(window, WM_SETICON, static_cast<WPARAM>(kind), reinterpret_cast<LPARAM>(icon));
    }
}

double displayScale(const std::string& title)
{
    const HWND window = findPreview(title);
    // Zero when the window has just closed.
    const UINT dpi = window ? GetDpiForWindow(window) : 0;
    return dpi > 0 ? static_cast<double>(dpi) / USER_DEFAULT_SCREEN_DPI : 1.0;
}

} // namespace libero::platform
