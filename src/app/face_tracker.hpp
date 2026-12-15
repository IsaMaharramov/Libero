#pragma once

#include "core/landmarks.hpp"

#include <opencv2/core.hpp>
#include <opencv2/face/facemark.hpp>
#include <opencv2/objdetect.hpp>

#include <filesystem>
#include <optional>

namespace libero
{

// Finds the largest face in a frame and fits 68 landmarks to it.
class FaceTracker
{
  public:
    explicit FaceTracker(const std::filesystem::path& modelDir);

    std::optional<Landmarks> track(const cv::Mat& frame);

  private:
    std::optional<cv::Rect> largestFace(const cv::Mat& gray);

    cv::CascadeClassifier detector_;
    cv::Ptr<cv::face::Facemark> facemark_;
};

} // namespace libero
