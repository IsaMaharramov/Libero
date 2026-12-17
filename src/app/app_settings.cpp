// How the app takes new settings: from an edit of settings.yml, from the settings
// window or menu, and from the setup.

#include "app/app.hpp"
#include "platform/platform.hpp"
#include "platform/settings_dialog.hpp"

#include <exception>
#include <optional>

namespace libero
{

void App::reloadSettings(Clock::time_point now)
{
    const std::optional<Settings> next = settingsFile_.poll(now);
    if (!next || *next == settings_)
        return;
    if (next->camera != settings_.camera)
        camera_.switchTo(next->camera);
    if (next->alwaysOnTop != settings_.alwaysOnTop)
        platform::keepOnTop(kAppName, next->alwaysOnTop);
    controller_.configure(*next);
    if (next->runSetup && !controller_.setup())
        controller_.startSetup();
    // The next camera frame sets the height; until then the shape stays.
    previewSize_ = {next->previewWidth, next->previewWidth * previewSize_.height / previewSize_.width};
    const bool startAtLoginChanged = next->startAtLogin != settings_.startAtLogin;
    settings_ = *next;
    showNote("Settings updated", now);
    if (startAtLoginChanged)
        applyStartAtLogin(now);
}

void App::editSettings()
{
    if (!platform::showSettingsDialog(kAppName, settingsFile_.file(), settings_))
        menu_.emplace(settings_);
}

void App::useMenu(PreviewKey key, Clock::time_point now)
{
    const SettingsMenu::Action action = menu_->press(key);
    if (action == SettingsMenu::Action::None)
        return;
    if (action == SettingsMenu::Action::Save)
    {
        try
        {
            saveSettings(settingsFile_.file(), menu_->edited());
        }
        catch (const std::exception& error)
        {
            showNote(error.what(), now);
        }
    }
    menu_.reset();
    // Winks from before the menu opened were not meant to be continued.
    controller_.cancel();
}

// The settings stay fitted for this run even if they cannot be saved.
void App::finishSetup(const WinkSetup& setup, Clock::time_point now)
{
    Settings fitted = setup.fitted(settings_);
    fitted.runSetup = false;
    controller_.configure(fitted);
    settings_ = fitted;
    try
    {
        saveSettings(settingsFile_.file(), fitted);
        showNote(setup.winks() > 0 ? "Setup done, settings saved"
                                   : "Setup saw no winks. Press S to run it again",
                 now);
    }
    catch (const std::exception& error)
    {
        showNote(error.what(), now);
    }
}

// At every start, so the OS follows the app to wherever it was moved. A failure
// shows in the preview and leaves the app running.
void App::applyStartAtLogin(Clock::time_point now)
{
    try
    {
        platform::setStartAtLogin(settings_.startAtLogin);
    }
    catch (const std::exception& error)
    {
        showNote(error.what(), now);
    }
}

} // namespace libero
