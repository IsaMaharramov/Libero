#pragma once

#include "core/clock.hpp"
#include "core/landmarks.hpp"

#include <opencv2/core.hpp>
#include <opencv2/face/facemark.hpp>
#include <opencv2/objdetect.hpp>

#include <filesystem>
#include <optional>

namespace libero
{

// Finds a face in each frame and fits 68 landmarks to it. The largest face in
// view is picked first and then followed from frame to frame.
class FaceTracker
{
  public:
    explicit FaceTracker(const std::filesystem::path& modelDir);

    std::optional<Landmarks> track(const cv::Mat& frame, Clock::time_point now);

  private:
    std::optional<cv::Rect> findFace(const cv::Mat& gray, Clock::time_point now);
    std::optional<cv::Rect> detectNear(const cv::Mat& image, const cv::Rect& anchor, int minSide);
    std::optional<cv::Rect> detect(const cv::Mat& image, int minSide, int maxSide);
    bool fullSearchDue(Clock::time_point now) const;

    cv::CascadeClassifier detector_;
    cv::Ptr<cv::face::Facemark> facemark_;
    // The face the search area was last built around, in pixels of the downscaled
    // detection image.
    std::optional<cv::Rect> anchor_;
    Clock::time_point lastSeen_{};
    Clock::time_point lastFullSearch_{};
};

} // namespace libero
