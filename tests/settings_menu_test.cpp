#include "core/settings_menu.hpp"

#include "core/setting_keys.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <string>

namespace libero
{
namespace
{

using namespace std::chrono_literals;
using Key = PreviewKey;
using Action = SettingsMenu::Action;

class SettingsMenuTest : public ::testing::Test
{
  protected:
    void press(Key key, int times = 1)
    {
        for (int i = 0; i < times; ++i)
            menu_.press(key);
    }

    // Moves to the row with this label.
    void select(const std::string& label)
    {
        const auto rows = menu_.rows();
        const auto row = std::ranges::find(rows, label, &SettingsMenu::Row::label);
        ASSERT_NE(row, rows.end()) << label;
        const auto index = static_cast<std::size_t>(row - rows.begin());
        while (menu_.selected() < index)
            menu_.press(Key::Down);
        while (menu_.selected() > index)
            menu_.press(Key::Up);
    }

    std::string value() const { return menu_.rows()[menu_.selected()].value; }

    // As settings.yml reads once the setup has run.
    SettingsMenu menu_{Settings{.runSetup = false}};
};

// run_setup is the Run setup row; every other key has a row of its own.
TEST_F(SettingsMenuTest, ListsEverySetting)
{
    EXPECT_EQ(menu_.rows().size(), kSettingCount);
    EXPECT_EQ(menu_.rows().back().label, "Run setup");
}

TEST_F(SettingsMenuTest, ShowsEachKindOfValue)
{
    EXPECT_EQ(value(), "2");
    select("Wink gap");
    EXPECT_EQ(value(), "700 ms");
    select("Count blinks");
    EXPECT_EQ(value(), "on");
    select("Eye close ratio");
    EXPECT_EQ(value(), "0.65");
}

TEST_F(SettingsMenuTest, ArrowsChangeTheSelectedSettingWithinItsRange)
{
    select("Eye close ratio");
    press(Key::Right, 3);
    EXPECT_DOUBLE_EQ(menu_.edited().eyes.closeRatio, 0.8);

    select("Scroll notches");
    press(Key::Left, 10);
    EXPECT_EQ(menu_.edited().scrollNotches, 1);

    select("Count blinks");
    press(Key::Right);
    EXPECT_FALSE(menu_.edited().winks.countBlinks);
}

TEST_F(SettingsMenuTest, KeysGoRoundTheCommonOnesAndOff)
{
    select("Key 1");
    EXPECT_EQ(value(), "off");
    press(Key::Right);
    EXPECT_EQ(menu_.edited().winks.keyRules[0].keys, "space");
    press(Key::Left, 2);
    EXPECT_EQ(menu_.edited().winks.keyRules[0].keys, "ctrl+shift+tab");
    EXPECT_EQ(value(), "ctrl+shift+tab");
}

TEST_F(SettingsMenuTest, LanguagesShowByTheirOwnNames)
{
    select("Language");
    EXPECT_EQ(value(), "Automatic");
    press(Key::Right, 4);
    EXPECT_EQ(menu_.edited().language, "ru");
    EXPECT_EQ(value(), "Русский");
    press(Key::Right, 2);
    EXPECT_EQ(menu_.edited().language, "auto");
}

TEST_F(SettingsMenuTest, AValueOutOfRangeOnlyMovesBack)
{
    menu_ = SettingsMenu{Settings{.runSetup = false, .previewWidth = 2400}};
    select("Preview width");
    press(Key::Right);
    EXPECT_EQ(menu_.edited().previewWidth, 2400);
    press(Key::Left);
    EXPECT_EQ(menu_.edited().previewWidth, 2360);
}

TEST_F(SettingsMenuTest, StopsAtTheFirstAndLastRow)
{
    press(Key::Up);
    EXPECT_EQ(menu_.selected(), 0);
    press(Key::Down, 100);
    EXPECT_EQ(menu_.selected(), kSettingCount - 1);
}

TEST_F(SettingsMenuTest, EnterSavesAndEscapeCancels)
{
    select("Scroll notches");
    press(Key::Right);
    EXPECT_EQ(menu_.press(Key::Enter), Action::Save);
    EXPECT_EQ(menu_.edited().scrollNotches, 4);
    EXPECT_FALSE(menu_.edited().runSetup);
    EXPECT_EQ(menu_.press(Key::Escape), Action::Cancel);
}

TEST_F(SettingsMenuTest, RunSetupSavesWithTheSetupOn)
{
    select("Run setup");
    EXPECT_EQ(menu_.press(Key::Enter), Action::Save);
    EXPECT_TRUE(menu_.edited().runSetup);
}

TEST_F(SettingsMenuTest, KeepsBrokenSettingsOpenAndSaysWhy)
{
    press(Key::Right);
    EXPECT_EQ(menu_.press(Key::Enter), Action::None);
    EXPECT_EQ(menu_.error(), "scroll_down_winks and scroll_up_winks are both 3");

    press(Key::Left);
    EXPECT_TRUE(menu_.error().empty());
    EXPECT_EQ(menu_.press(Key::Enter), Action::Save);
}

} // namespace
} // namespace libero
