#pragma once

#include "core/settings.hpp"

#include <array>
#include <chrono>
#include <cstddef>
#include <string_view>
#include <variant>

namespace libero
{

// A key of settings.yml and the setting it holds.
struct SettingKey
{
    std::string_view name;
    std::variant<int*, double*, bool*, std::chrono::milliseconds*> value;
};

inline constexpr std::size_t kSettingCount = 19;

// Every key settings.yml may hold, in the order the shipped file lists them.
std::array<SettingKey, kSettingCount> settingKeys(Settings& settings);

} // namespace libero
