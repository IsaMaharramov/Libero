#include "app/camera.hpp"

#include <chrono>

namespace libero
{
namespace
{

constexpr auto kRetryInterval = std::chrono::seconds(1);

} // namespace

Camera::Camera(int index) : index_(index) {}

bool Camera::read(cv::Mat& frame)
{
    if (!capture_.isOpened())
    {
        const auto now = Clock::now();
        if (now < nextOpen_)
            return false;
        nextOpen_ = now + kRetryInterval;
        if (!capture_.open(index_))
            return false;
    }

    if (capture_.read(frame) && !frame.empty())
        return true;
    capture_.release();
    return false;
}

void Camera::switchTo(int index)
{
    capture_.release();
    index_ = index;
    nextOpen_ = {};
}

} // namespace libero
