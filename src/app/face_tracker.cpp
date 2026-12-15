#include "app/face_tracker.hpp"

#include <opencv2/face/facemarkLBF.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <chrono>
#include <cstdlib>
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

// A face moves and changes size little from one frame to the next, so it is first
// looked for around its last position at about its last size. That skips most of
// the detector's work. Only when it is not found there is the whole frame searched.
constexpr double kSearchMargin = 0.5; // share of the face size, on each side
constexpr double kSizeChange = 1.3;   // largest growth or shrinkage looked for

// The search area follows the face only once it has moved or resized by this
// share of its size. A face that keeps still is then searched the same way in
// every frame and found at the same spot, so its landmarks do not jitter.
constexpr double kFollowAfter = 0.2;

// Searching the whole frame costs several times more than following a face, so
// while nobody is in view it is done only a few times a second.
constexpr auto kAwayAfter = std::chrono::seconds(1);
constexpr auto kAwaySearchInterval = std::chrono::milliseconds(200);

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

// `rect` grown by `margin` pixels on each side, clipped to an image of size `bounds`.
cv::Rect grown(const cv::Rect& rect, int margin, cv::Size bounds)
{
    const cv::Rect larger(rect.x - margin, rect.y - margin, rect.width + 2 * margin,
                          rect.height + 2 * margin);
    return larger & cv::Rect({}, bounds);
}

bool movedAway(const cv::Rect& face, const cv::Rect& anchor)
{
    const double limit = anchor.width * kFollowAfter;
    return std::abs(face.x - anchor.x) > limit || std::abs(face.y - anchor.y) > limit ||
           std::abs(face.width - anchor.width) > limit;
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
    std::optional<cv::Rect> face = anchor_ ? detectNear(small, *anchor_, minSide) : std::nullopt;
    if (!face && fullSearchDue(now))
    {
        lastFullSearch_ = now;
        face = detect(small, minSide, 0);
    }
    if (!face)
        return std::nullopt;

    lastSeen_ = now;
    if (!anchor_ || movedAway(*face, *anchor_))
        anchor_ = face;
    return scaled(*face, 1.0 / scale);
}

std::optional<cv::Rect> FaceTracker::detectNear(const cv::Mat& image, const cv::Rect& anchor, int minSide)
{
    const cv::Rect window = grown(anchor, cvRound(anchor.width * kSearchMargin), image.size());
    if (window.empty())
        return std::nullopt;

    const int smallest = std::max(minSide, cvRound(anchor.width / kSizeChange));
    auto face = detect(image(window), smallest, cvRound(anchor.width * kSizeChange));
    if (face)
        *face += window.tl();
    return face;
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

bool FaceTracker::fullSearchDue(Clock::time_point now) const
{
    const bool away = now - lastSeen_ > kAwayAfter;
    return !away || now - lastFullSearch_ >= kAwaySearchInterval;
}

} // namespace libero
