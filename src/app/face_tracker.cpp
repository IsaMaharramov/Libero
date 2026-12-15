#include "app/face_tracker.hpp"

#include <opencv2/face/facemarkLBF.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

namespace libero
{
namespace
{

// Faces are searched on a small copy of the frame; landmarks use full resolution.
constexpr double kDetectionWidth = 320.0;
constexpr double kMinFaceHeight = 0.2; // share of the frame height

std::filesystem::path requireFile(const std::filesystem::path& path)
{
    if (!std::filesystem::exists(path))
        throw std::runtime_error("Missing model file: " + path.string());
    return path;
}

cv::Rect scaled(const cv::Rect& rect, double factor)
{
    return {cvRound(rect.x * factor), cvRound(rect.y * factor), cvRound(rect.width * factor),
            cvRound(rect.height * factor)};
}

} // namespace

FaceTracker::FaceTracker(const std::filesystem::path& modelDir)
{
    const auto cascade = requireFile(modelDir / "haarcascade_frontalface_default.xml");
    if (!detector_.load(cascade.string()))
        throw std::runtime_error("Cannot read face detector: " + cascade.string());

    cv::face::FacemarkLBF::Params params;
    params.verbose = false;
    facemark_ = cv::face::FacemarkLBF::create(params);
    facemark_->loadModel(requireFile(modelDir / "lbfmodel.yaml").string());
}

std::optional<Landmarks> FaceTracker::track(const cv::Mat& frame, Clock::time_point now)
{
    cv::Mat gray;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);

    const auto face = findFace(gray, now);
    if (!face)
        return std::nullopt;

    std::vector<Landmarks> fitted;
    if (!facemark_->fit(gray, std::vector<cv::Rect>{*face}, fitted) || fitted.empty())
        return std::nullopt;
    return std::move(fitted.front());
}

std::optional<cv::Rect> FaceTracker::findFace(const cv::Mat& gray, Clock::time_point now)
{
    const double scale = std::min(1.0, kDetectionWidth / gray.cols);
    cv::Mat small;
    cv::resize(gray, small, {}, scale, scale, cv::INTER_AREA);
    cv::equalizeHist(small, small);

    const int minSide = cvRound(small.rows * kMinFaceHeight);
    std::optional<cv::Rect> face;
    if (const auto area = search_.nearLastFace(small.size()))
    {
        face = detect(small(area->window), std::max(minSide, area->minSide), area->maxSide);
        if (face)
            *face += area->window.tl();
    }
    if (!face && search_.wholeImageDue(now))
    {
        search_.searchedWholeImage(now);
        face = detect(small, minSide, 0);
    }
    if (!face)
        return std::nullopt;

    search_.found(*face, now);
    return scaled(*face, 1.0 / scale);
}

// The largest face in `image` with sides from `minSide` to `maxSide` pixels. A
// `maxSide` of 0 sets no upper limit.
std::optional<cv::Rect> FaceTracker::detect(const cv::Mat& image, int minSide, int maxSide)
{
    std::vector<cv::Rect> faces;
    detector_.detectMultiScale(image, faces, 1.1, 5, 0, {minSide, minSide}, {maxSide, maxSide});
    if (faces.empty())
        return std::nullopt;
    return *std::ranges::max_element(faces, {}, &cv::Rect::area);
}

} // namespace libero
