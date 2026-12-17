#pragma once

#include "core/preview_key.hpp"
#include "core/settings.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace libero
{

// The settings as a list that the arrow keys walk through and change, for the
// preview to show where the OS has no settings window.
class SettingsMenu
{
  public:
    enum class Action
    {
        None,
        // Save edited() and close.
        Save,
        // Close without saving.
        Cancel,
    };

    struct Row
    {
        std::string label;
        std::string value;
    };

    explicit SettingsMenu(const Settings& settings);

    // Up and Down choose a setting and Left and Right change it. Enter saves,
    // unless the settings break a rule: then error() says which, and the menu
    // stays open. Enter on Run setup saves with the setup turned on.
    Action press(PreviewKey key);

    const Settings& edited() const { return edited_; }
    std::vector<Row> rows() const;
    std::size_t selected() const { return selected_; }
    const std::string& error() const { return error_; }

  private:
    Action save();
    void change(int steps);

    Settings edited_;
    std::size_t selected_ = 0;
    std::string error_;
};

} // namespace libero
