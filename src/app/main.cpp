#include "app/app.hpp"
#include "core/settings.hpp"
#include "platform/platform.hpp"

#include <exception>

int main()
{
    try
    {
        const auto appDir = libero::platform::executableDir();
        libero::App app(libero::loadSettings(appDir / "settings.yml"), appDir / "models");
        app.run();
        return 0;
    }
    catch (const std::exception& error)
    {
        libero::platform::showError(error.what());
        return 1;
    }
}
