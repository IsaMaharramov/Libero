#include "core/eye_level.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <vector>

namespace libero
{
namespace
{

constexpr auto kWindow = std::chrono::seconds(10);
constexpr std::size_t kEnoughFrames = 30;

} // namespace

void EyeLevel::learn(double ear, Clock::time_point now)
{
    samples_.push_back({now, ear});
    while (now - samples_.front().at > kWindow)
        samples_.pop_front();

    std::vector<double> ears(samples_.size());
    std::ranges::transform(samples_, ears.begin(), &Sample::ear);
    const auto middle = ears.begin() + static_cast<std::ptrdiff_t>(ears.size() / 2);
    std::ranges::nth_element(ears, middle);
    value_ = *middle;
}

bool EyeLevel::ready() const
{
    return samples_.size() >= kEnoughFrames;
}

} // namespace libero
