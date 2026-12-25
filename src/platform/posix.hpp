#pragma once

#include "core/key_press.hpp"

#include <filesystem>
#include <string>

// What platform_linux.cpp and platform_macos.cpp need besides platform.hpp.
namespace libero::platform
{

// The user's home folder. Throws std::runtime_error if HOME is not set.
std::filesystem::path homeDir();

// Writes `text` to `file`, making its folder first. Throws std::runtime_error if
// it cannot.
void writeFile(const std::filesystem::path& file, const std::string& text);

// The system's code of the key to press, without the keys held down with it. Each
// system has its own, in key_codes_linux.cpp and key_codes_macos.cpp.
int keyCode(const KeyPress& press);

} // namespace libero::platform
