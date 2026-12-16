#pragma once

#include "core/clock.hpp"

#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>

namespace libero
{

// The webcam. When it stops sending frames, for example while the computer sleeps
// or another app holds it, it is reopened once a second until it is back, so the
// user never needs a mouse to restart the app.
class Camera
{
  public:
    explicit Camera(int index);

    // Returns false while the camera is unavailable.
    bool read(cv::Mat& frame);

    // Closes this webcam. The one at `index` opens at the next read.
    void switchTo(int index);

    int index() const { return index_; }

  private:
    int index_;
    cv::VideoCapture capture_;
    Clock::time_point nextOpen_{};
};

} // namespace libero
