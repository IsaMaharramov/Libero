#include "platform/platform.hpp"

#include <windows.h>

#include <cstdlib>
#include <iostream>
#include <thread>
#include <vector>

namespace libero::platform
{

std::filesystem::path executableDir()
{
    std::wstring path(MAX_PATH, L'\0');
    for (;;)
    {
        const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (length < path.size())
        {
            path.resize(length);
            return std::filesystem::path(path).parent_path();
        }
        path.resize(path.size() * 2);
    }
}

void scrollWheel(int notches)
{
    INPUT notch{};
    notch.type = INPUT_MOUSE;
    notch.mi.dwFlags = MOUSEEVENTF_WHEEL;
    notch.mi.mouseData = static_cast<DWORD>(notches > 0 ? WHEEL_DELTA : -WHEEL_DELTA);

    std::vector<INPUT> inputs(static_cast<std::size_t>(std::abs(notches)), notch);
    SendInput(static_cast<UINT>(inputs.size()), inputs.data(), static_cast<int>(sizeof(INPUT)));
}

void beep(int count)
{
    std::thread([count] {
        for (int i = 0; i < count; ++i)
        {
            Beep(880, 90);
            Sleep(70);
        }
    }).detach();
}

void showError(const std::string& message)
{
    std::cerr << message << '\n';
    MessageBoxA(nullptr, message.c_str(), "LiberoScroller", MB_OK | MB_ICONERROR);
}

} // namespace libero::platform
