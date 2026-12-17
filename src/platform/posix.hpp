#pragma once

#include <filesystem>
#include <string>

// What platform_linux.cpp and platform_macos.cpp take from platform_posix.cpp
// besides platform.hpp.
namespace libero::platform
{

// The user's home folder. Throws std::runtime_error if HOME is not set.
std::filesystem::path homeDir();

// Writes `text` to `file`, making its folder first. Throws std::runtime_error if
// it cannot.
void writeFile(const std::filesystem::path& file, const std::string& text);

} // namespace libero::platform
