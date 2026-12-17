#include "app/face_tracker.hpp"

#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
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
// The mesh looks at a square of 256 pixels that holds the face with a margin,
// turned so that the eyes are level, as MediaPipe crops it.
constexpr int kMeshInput = 256;
constexpr double kMeshMargin = 1.5;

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

// A square as tall as YuNet's box, which runs from the forehead to the chin,
// around the same centre: unlike the box's width, its side keeps the size of the
// face when the head turns. `face` is a row of YuNet's output.
cv::Rect squareAround(const float* face)
{
    const float side = face[3];
    return {cvRound(face[0] + (face[2] - side) / 2), cvRound(face[1]), cvRound(side), cvRound(side)};
}

// Where each pixel of the mesh's input lies in the frame.
cv::Matx23d meshToFrame(const cv::Rect& box, double tilt)
{
    const double scale = box.width * kMeshMargin / kMeshInput;
    const double cos = std::cos(tilt) * scale;
    const double sin = std::sin(tilt) * scale;
    const double half = kMeshInput / 2.0;
    const double centreX = box.x + box.width / 2.0;
    const double centreY = box.y + box.height / 2.0;
    return {cos, -sin, centreX - (cos - sin) * half, sin, cos, centreY - (sin + cos) * half};
}

} // namespace

FaceTracker::FaceTracker(const std::filesystem::path& modelDir)
{
    const auto yunet = requireFile(modelDir / "face_detection_yunet_2023mar.onnx");
    detector_ = cv::FaceDetectorYN::create(yunet.string(), "", {320, 240}, kMinScore);
    mesh_ = cv::dnn::readNetFromTFLite(requireFile(modelDir / "face_landmarks_detector.tflite").string());
}

std::optional<Landmarks> FaceTracker::track(const cv::Mat& frame, Clock::time_point now)
{
    const auto face = findFace(frame, now);
    if (!face)
        return std::nullopt;
    return fitMesh(frame, *face);
}

std::optional<FaceTracker::Face> FaceTracker::findFace(const cv::Mat& frame, Clock::time_point now)
{
    const double scale = std::min(1.0, kDetectionWidth / frame.cols);
    cv::Mat small;
    cv::resize(frame, small, {}, scale, scale, cv::INTER_AREA);

    const int minSide = cvRound(small.rows * kMinFaceHeight);
    std::optional<Face> face;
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

    search_.found(face->box, now);
    return Face{scaled(face->box, 1.0 / scale), face->tilt};
}

// The largest face in `window` of `image` with sides from `minSide` to `maxSide`
// pixels. A `maxSide` of 0 sets no upper limit.
std::optional<FaceTracker::Face> FaceTracker::detect(const cv::Mat& image, const cv::Rect& window,
                                                     int minSide, int maxSide)
{
    const cv::Mat input = windowOf(image, window);
    cv::Mat faces;
    detector_->setInputSize(input.size());
    detector_->detect(input, faces);

    std::optional<Face> largest;
    for (int row = 0; row < faces.rows; ++row)
    {
        // The box, the eye on the left of the image, the other eye, the nose tip,
        // the mouth corners and the score.
        const float* found = faces.ptr<float>(row);
        const cv::Rect box = squareAround(found) + window.tl();
        const bool fits = box.width >= minSide && (maxSide == 0 || box.width <= maxSide);
        if (fits && (!largest || box.area() > largest->box.area()))
            largest = Face{box, std::atan2(found[7] - found[5], found[6] - found[4])};
    }
    return largest;
}

Landmarks FaceTracker::fitMesh(const cv::Mat& frame, const Face& face)
{
    const cv::Matx23d toFrame = meshToFrame(face.box, face.tilt);
    cv::Mat input;
    cv::warpAffine(frame, input, toFrame, {kMeshInput, kMeshInput}, cv::INTER_LINEAR | cv::WARP_INVERSE_MAP);
    mesh_.setInput(cv::dnn::blobFromImage(input, 1.0 / 255, {}, {}, true));
    std::vector<cv::Mat> outputs;
    mesh_.forward(outputs, mesh_.getUnconnectedOutLayersNames());

    // The other outputs rate whether a face is in view, which YuNet has decided.
    const auto points = std::ranges::find_if(
        outputs, [](const cv::Mat& output) { return output.total() == 3 * kLandmarkCount; });
    CV_Assert(points != outputs.end());
    // x, y and depth of each point in the input; the depth is not needed.
    Landmarks inInput(kLandmarkCount);
    const float* xyz = points->ptr<float>();
    for (cv::Point2f& point : inInput)
    {
        point = {xyz[0], xyz[1]};
        xyz += 3;
    }
    Landmarks inFrame;
    cv::transform(inInput, inFrame, toFrame);
    return inFrame;
}

} // namespace libero
