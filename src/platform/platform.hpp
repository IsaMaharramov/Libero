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

// Plays `count` short beeps without blocking the caller.
void beep(int count);

void showError(const std::string& message);

} // namespace libero::platform
