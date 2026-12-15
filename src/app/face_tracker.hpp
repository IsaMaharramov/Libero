#pragma once

#include "core/clock.hpp"
#include "core/face_search.hpp"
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
    std::optional<cv::Rect> detect(const cv::Mat& image, int minSide, int maxSide);

    cv::CascadeClassifier detector_;
    cv::Ptr<cv::face::Facemark> facemark_;
    FaceSearch search_;
};

} // namespace libero
