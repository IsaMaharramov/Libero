#pragma once

#include <windows.h>

#include <string>

namespace libero::platform
{

// The preview window OpenCV made with this title, or null.
HWND findPreview(const std::string& title);

} // namespace libero::platform
