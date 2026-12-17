#include "app/face_tracker.hpp"

#include "core/lighting.hpp"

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
// YuNet rates each face it finds from 0 to 1. Faces at a desk, even turned or
// dimly lit, score above this, and other things far below it.
constexpr float kMinScore = 0.7f;
// YuNet places a face that touches the edge of its input badly, so its input
// reaches past the edge of the frame, filled with black. Around the whole frame
// that border is this share of the frame height.
constexpr double kBorder = 0.125;
// Evens out the contrast in tiles of an eighth of the frame, without letting it
// grow so far that the camera's noise shows.
constexpr double kClipLimit = 2.0;
constexpr int kTiles = 8;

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

// The part of `image` that `window` covers, black where it reaches past the edge.
cv::Mat windowOf(const cv::Mat& image, const cv::Rect& window)
{
    const cv::Rect inside = window & cv::Rect({}, image.size());
    cv::Mat result;
    cv::copyMakeBorder(image(inside), result, inside.y - window.y, window.br().y - inside.br().y,
                       inside.x - window.x, window.br().x - inside.br().x, cv::BORDER_CONSTANT);
    return result;
}

// The landmark model was trained on square boxes as tall as YuNet's, which run
// from the forehead to the chin, around the same centre. `face` is a row of
// YuNet's output: x, y, width and height, then landmarks and the score.
cv::Rect landmarkBox(const float* face)
{
    const float side = face[3];
    return {cvRound(face[0] + (face[2] - side) / 2), cvRound(face[1]), cvRound(side), cvRound(side)};
}

} // namespace

FaceTracker::FaceTracker(const std::filesystem::path& modelDir)
{
    const auto yunet = requireFile(modelDir / "face_detection_yunet_2023mar.onnx");
    detector_ = cv::FaceDetectorYN::create(yunet.string(), "", {320, 240}, kMinScore);

    cv::face::FacemarkLBF::Params params;
    params.verbose = false;
    facemark_ = cv::face::FacemarkLBF::create(params);
    facemark_->loadModel(requireFile(modelDir / "lbfmodel.yaml").string());
    equalizer_ = cv::createCLAHE(kClipLimit, {kTiles, kTiles});
}

std::optional<Landmarks> FaceTracker::track(const cv::Mat& frame, Clock::time_point now)
{
    const auto face = findFace(frame, now);
    if (!face)
        return std::nullopt;

    cv::Mat gray;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    // In good light that would move the landmarks a little, so it waits for bad light.
    if (const cv::Rect inside = *face & cv::Rect({}, gray.size()); !inside.empty() && poorlyLit(gray(inside)))
        equalizer_->apply(gray, gray);
    std::vector<Landmarks> fitted;
    if (!facemark_->fit(gray, std::vector<cv::Rect>{*face}, fitted) || fitted.empty())
        return std::nullopt;
    return std::move(fitted.front());
}

std::optional<cv::Rect> FaceTracker::findFace(const cv::Mat& frame, Clock::time_point now)
{
    const double scale = std::min(1.0, kDetectionWidth / frame.cols);
    cv::Mat small;
    cv::resize(frame, small, {}, scale, scale, cv::INTER_AREA);

    const int minSide = cvRound(small.rows * kMinFaceHeight);
    std::optional<cv::Rect> face;
    if (const auto area = search_.nearLastFace(small.size()))
        face = detect(small, area->window, std::max(minSide, area->minSide), area->maxSide);
    if (!face && search_.wholeImageDue(now))
    {
        search_.searchedWholeImage(now);
        const int border = cvRound(small.rows * kBorder);
        const cv::Rect bordered(-border, -border, small.cols + 2 * border, small.rows + 2 * border);
        face = detect(small, bordered, minSide, 0);
    }
    if (!face)
        return std::nullopt;

    search_.found(*face, now);
    return scaled(*face, 1.0 / scale);
}

// The largest face in `window` of `image` with sides from `minSide` to `maxSide`
// pixels. A `maxSide` of 0 sets no upper limit.
std::optional<cv::Rect> FaceTracker::detect(const cv::Mat& image, const cv::Rect& window, int minSide,
                                            int maxSide)
{
    const cv::Mat input = windowOf(image, window);
    cv::Mat faces;
    detector_->setInputSize(input.size());
    detector_->detect(input, faces);

    std::optional<cv::Rect> largest;
    for (int row = 0; row < faces.rows; ++row)
    {
        const cv::Rect face = landmarkBox(faces.ptr<float>(row)) + window.tl();
        const bool fits = face.width >= minSide && (maxSide == 0 || face.width <= maxSide);
        if (fits && (!largest || face.area() > largest->area()))
            largest = face;
    }
    return largest;
}

} // namespace libero
