// The part of platform.hpp that acts on the preview window.

#include "platform/platform.hpp"
#include "platform/win32_preview.hpp"

#include <windows.h>
// The window manager's header needs windows.h first.
#include <dwmapi.h>

#include <string>
#include <utility>

namespace libero::platform
{
namespace
{

// The icon resource in version.rc.
constexpr int kIconId = 1;

// Whether the window can be the one the user works in. The taskbar, on-screen
// keyboards and floating players stay on top or take no focus, and an app that
// Windows has suspended keeps a window that is cloaked rather than hidden.
bool mayBeInUse(HWND window)
{
    constexpr LONG_PTR kAside = WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    DWORD cloaked = 0;
    DwmGetWindowAttribute(window, DWMWA_CLOAKED, &cloaked, sizeof(cloaked));
    return IsWindowVisible(window) && !IsIconic(window) && cloaked == 0 &&
           (GetWindowLongPtrW(window, GWL_EXSTYLE) & kAside) == 0;
}

} // namespace

// OpenCV registers its top-level windows under this class. Matching it as well as
// the title keeps an Explorer folder of the same name from being picked.
HWND findPreview(const std::string& title)
{
    return FindWindowA("Main HighGUI class", title.c_str());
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

// EnumWindows goes from the front to the back.
void passKeyboardOn(const std::string& title)
{
    const HWND preview = findPreview(title);
    if (!preview || GetForegroundWindow() != preview)
        return;
    const auto giveToFirst = [](HWND window, LPARAM self) -> BOOL {
        if (window == reinterpret_cast<HWND>(self) || !mayBeInUse(window))
            return TRUE; // goes on with the next window
        SetForegroundWindow(window);
        return FALSE;
    };
    EnumWindows(giveToFirst, reinterpret_cast<LPARAM>(preview));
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
