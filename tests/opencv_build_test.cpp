#include <gtest/gtest.h>
#include <opencv2/highgui.hpp>
#include <opencv2/videoio/registry.hpp>

// OpenCV builds without a window toolkit or a camera backend when it finds none,
// and the app would fail only once started. These catch such a build.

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

} // namespace
