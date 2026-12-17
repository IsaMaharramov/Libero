#include "platform/platform.hpp"
#include "platform/win32_preview.hpp"

#include <windows.h>

#include <array>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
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

std::filesystem::path settingsFile()
{
    return resourceDir() / "settings.yml";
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

void pressKey(Key key)
{
    const WORD code = key == Key::PageUp ? VK_PRIOR : VK_NEXT;
    INPUT press{};
    press.type = INPUT_KEYBOARD;
    press.ki.wVk = code;
    // Some apps read the scan code rather than the key code. The Page keys next to
    // the arrows are extended keys, unlike their twins on the number pad.
    press.ki.wScan = static_cast<WORD>(MapVirtualKeyW(code, MAPVK_VK_TO_VSC));
    press.ki.dwFlags = KEYEVENTF_EXTENDEDKEY;
    INPUT release = press;
    release.ki.dwFlags |= KEYEVENTF_KEYUP;

    std::array inputs{press, release};
    SendInput(static_cast<UINT>(inputs.size()), inputs.data(), static_cast<int>(sizeof(INPUT)));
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
