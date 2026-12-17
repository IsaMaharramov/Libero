#pragma once

#include "core/clock.hpp"
#include "core/face_search.hpp"
#include "core/landmarks.hpp"

#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/objdetect/face.hpp>

#include <filesystem>
#include <optional>

namespace libero
{

// Finds a face in each frame with the YuNet detector and places MediaPipe's face
// mesh on it. The largest face in view is picked first and then followed from
// frame to frame.
class FaceTracker
{
  public:
    explicit FaceTracker(const std::filesystem::path& modelDir);

    std::optional<Landmarks> track(const cv::Mat& frame, Clock::time_point now);

  private:
    // A face YuNet found: a square around it, and how far the head leans to one
    // side, as the angle of the line from eye to eye in radians.
    struct Face
    {
        cv::Rect box;
        double tilt = 0;
    };

    std::optional<Face> findFace(const cv::Mat& frame, Clock::time_point now);
    std::optional<Face> detect(const cv::Mat& image, const cv::Rect& window, int minSide, int maxSide);
    Landmarks fitMesh(const cv::Mat& frame, const Face& face);

    cv::Ptr<cv::FaceDetectorYN> detector_;
    cv::dnn::Net mesh_;
    FaceSearch search_;
};

} // namespace libero
