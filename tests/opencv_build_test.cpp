#include "core/landmarks.hpp"

#include <gtest/gtest.h>
#include <opencv2/dnn.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/videoio/registry.hpp>

#include <algorithm>
#include <vector>

// OpenCV builds without a window toolkit, a camera backend or the TFLite reader
// when it lacks what they need, and the app would fail only once started. These
// catch such a build.

namespace
{

TEST(OpenCvBuild, CanShowWindows)
{
    EXPECT_FALSE(cv::currentUIFramework().empty());
}

TEST(OpenCvBuild, CanOpenCameras)
{
    EXPECT_FALSE(cv::videoio_registry::getCameraBackends().empty());
}

TEST(OpenCvBuild, RunsTheFaceMesh)
{
    cv::dnn::Net mesh = cv::dnn::readNetFromTFLite(LIBERO_MODEL_DIR "/face_landmarks_detector.tflite");
    mesh.setInput(cv::dnn::blobFromImage(cv::Mat(256, 256, CV_8UC3, cv::Scalar::all(128)), 1.0 / 255));
    std::vector<cv::Mat> outputs;
    mesh.forward(outputs, mesh.getUnconnectedOutLayersNames());

    // Among outputs that rate whether a face is in view: x, y and depth of each point.
    const auto points = [](const cv::Mat& output) { return output.total() == 3 * libero::kLandmarkCount; };
    EXPECT_EQ(std::ranges::count_if(outputs, points), 1);
}

} // namespace
