#pragma once

#include <filesystem>

// What platform_linux.cpp and platform_macos.cpp take from platform_posix.cpp
// besides platform.hpp.
namespace libero::platform
{

// The user's home folder. Throws std::runtime_error if HOME is not set.
std::filesystem::path homeDir();

} // namespace libero::platform
