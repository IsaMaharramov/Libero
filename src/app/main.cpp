#include "app/app.hpp"
#include "core/settings.hpp"
#include "platform/platform.hpp"

#include <opencv2/highgui.hpp>

#include <exception>

int main()
{
    try
    {
        // A second copy would fight the first one for the camera.
        if (!libero::platform::firstInstance())
        {
            libero::platform::activateWindow(libero::kAppName);
            return 0;
        }

        const auto appDir = libero::platform::executableDir();
        libero::App app(libero::loadSettings(appDir / "settings.yml"), appDir / "models");
        app.run();
        return 0;
    }
    catch (const std::exception& error)
    {
        // The models load while the preview is open, so a broken model file is
        // reported after the preview appeared. It should not stay behind the error.
        cv::destroyAllWindows();
        libero::platform::showError(error.what());
        return 1;
    }
}
