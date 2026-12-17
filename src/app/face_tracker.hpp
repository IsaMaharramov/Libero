#pragma once

#include "core/clock.hpp"
#include "core/face_search.hpp"
#include "core/landmarks.hpp"

#include <opencv2/core.hpp>
#include <opencv2/face/facemark.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/objdetect/face.hpp>

#include <filesystem>
#include <optional>

namespace libero
{

// Finds a face in each frame with the YuNet detector and fits 68 landmarks to it.
// The largest face in view is picked first and then followed from frame to frame.
// A poorly lit face has its contrast evened out first, which keeps dim or uneven
// light from making the eyes look more closed than they are.
class FaceTracker
{
  public:
    explicit FaceTracker(const std::filesystem::path& modelDir);

    std::optional<Landmarks> track(const cv::Mat& frame, Clock::time_point now);

  private:
    std::optional<cv::Rect> findFace(const cv::Mat& frame, Clock::time_point now);
    std::optional<cv::Rect> detect(const cv::Mat& image, const cv::Rect& window, int minSide, int maxSide);

    cv::Ptr<cv::FaceDetectorYN> detector_;
    cv::Ptr<cv::face::Facemark> facemark_;
    cv::Ptr<cv::CLAHE> equalizer_;
    FaceSearch search_;
};

} // namespace libero
