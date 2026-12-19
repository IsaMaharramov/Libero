#include "core/settings.hpp"

#include <gtest/gtest.h>
#include <opencv2/core/version.hpp>

#include <exception>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace libero
{
namespace
{

using namespace std::chrono_literals;

class SettingsTest : public ::testing::Test
{
  protected:
    void TearDown() override { std::filesystem::remove(path_); }

    std::filesystem::path write(const std::string& content)
    {
        std::ofstream(path_) << content;
        return path_;
    }

    // The message loadSettings rejects `content` with, or nothing if it accepts it.
    std::string errorFor(const std::string& content)
    {
        try
        {
            loadSettings(write(content));
        }
        catch (const std::exception& error)
        {
            return error.what();
        }
        return {};
    }

    const std::filesystem::path path_ =
        std::filesystem::temp_directory_path() /
        (std::string("libero_") + ::testing::UnitTest::GetInstance()->current_test_info()->name() + ".yml");
};

TEST_F(SettingsTest, MissingFileKeepsDefaults)
{
    EXPECT_EQ(loadSettings(path_), Settings{});
}

TEST_F(SettingsTest, ReadsValues)
{
    const Settings settings = loadSettings(
        write("%YAML:1.0\ncamera: 2\nalways_on_top: false\nscroll_notches: 5\nscroll_by_page: true\n"
              "count_blinks: false\nshortest_blink_ms: 150\nscroll_down_winks: 3\nscroll_up_winks: "
              "2\nwink_gap_ms: 900\n"
              "eye_close_ratio: 0.5\nshow_eye_openness: true\nauto_scroll_winks: 6\n"
              "auto_scroll_interval_ms: 3000\nsmooth_auto_scroll: false\nstart_at_login: true\n"));

    EXPECT_EQ(settings.camera, 2);
    EXPECT_FALSE(settings.alwaysOnTop);
    EXPECT_EQ(settings.scrollNotches, 5);
    EXPECT_TRUE(settings.scrollByPage);
    EXPECT_FALSE(settings.winks.countBlinks);
    EXPECT_EQ(settings.winks.shortestBlink, 150ms);
    EXPECT_EQ(settings.winks.scrollDown, 3);
    EXPECT_EQ(settings.winks.scrollUp, 2);
    EXPECT_EQ(settings.winks.gap, 900ms);
    EXPECT_DOUBLE_EQ(settings.eyes.closeRatio, 0.5);
    EXPECT_TRUE(settings.showEyeOpenness);
    EXPECT_EQ(settings.winks.autoScroll, 6);
    EXPECT_EQ(settings.autoScrollInterval, 3s);
    EXPECT_FALSE(settings.smoothAutoScroll);
    EXPECT_TRUE(settings.startAtLogin);
}

// OpenCV 5 hands true and false over as 1 and 0.
TEST_F(SettingsTest, ReadsBooleansAsNumbers)
{
    const Settings settings = loadSettings(write("%YAML:1.0\nalways_on_top: 0\nscroll_by_page: 1\n"));

    EXPECT_FALSE(settings.alwaysOnTop);
    EXPECT_TRUE(settings.scrollByPage);
}

TEST_F(SettingsTest, NamesAnUnknownKey)
{
    EXPECT_EQ(errorFor("%YAML:1.0\nscroll_notch: 5\n"), "settings.yml: unknown setting \"scroll_notch\"");
}

TEST_F(SettingsTest, NamesAValueOfTheWrongType)
{
    EXPECT_EQ(errorFor("%YAML:1.0\nscroll_notches: 2.5\n"),
              "settings.yml: scroll_notches must be a whole number");
    EXPECT_EQ(errorFor("%YAML:1.0\neye_close_ratio: low\n"),
              "settings.yml: eye_close_ratio must be a number");
    EXPECT_EQ(errorFor("%YAML:1.0\nalways_on_top: yes\n"),
              "settings.yml: always_on_top must be true or false");
    EXPECT_EQ(errorFor("%YAML:1.0\nalways_on_top: 2\n"), "settings.yml: always_on_top must be true or false");
}

TEST_F(SettingsTest, RejectsASingleWinkCommand)
{
    EXPECT_EQ(errorFor("%YAML:1.0\nscroll_down_winks: 1\n"),
              "settings.yml: scroll_down_winks must be 2 to 9");
}

TEST_F(SettingsTest, NamesTwoCommandsWithOneCount)
{
    EXPECT_EQ(errorFor("%YAML:1.0\nscroll_up_winks: 2\n"),
              "settings.yml: scroll_down_winks and scroll_up_winks are both 2");
    // A count chosen before auto-scroll came along.
    EXPECT_EQ(errorFor("%YAML:1.0\npause_winks: 5\n"),
              "settings.yml: pause_winks and auto_scroll_winks are both 5");
}

TEST_F(SettingsTest, ReadsKeyRules)
{
    const Settings settings = loadSettings(write("%YAML:1.0\nkey_1: alt+left\nkey_2_winks: 9\nkey_2: 5\n"));
    EXPECT_EQ(settings.winks.keyRules[0], (KeyRule{6, "alt+left"}));
    // A digit reads as a number.
    EXPECT_EQ(settings.winks.keyRules[1], (KeyRule{9, "5"}));
}

TEST_F(SettingsTest, RejectsKeysItCannotPress)
{
    EXPECT_EQ(errorFor("%YAML:1.0\nkey_1: ctrl+\n"),
              "settings.yml: key_1 must name keys, such as space, f5 or alt+left");
}

// A key rule that is off leaves its count to the others.
TEST_F(SettingsTest, KeyRulesTakeACountOnlyWhenOn)
{
    EXPECT_EQ(errorFor("%YAML:1.0\nkey_1_winks: 2\n"), "");
    EXPECT_EQ(errorFor("%YAML:1.0\nkey_1_winks: 2\nkey_1: space\n"),
              "settings.yml: scroll_down_winks and key_1_winks are both 2");
    EXPECT_EQ(errorFor("%YAML:1.0\nkey_1_winks: 1\n"), "settings.yml: key_1_winks must be 2 to 9");
}

TEST_F(SettingsTest, ReadsTheLanguage)
{
    EXPECT_EQ(loadSettings(write("%YAML:1.0\nlanguage: ru\n")).language, "ru");
    EXPECT_EQ(errorFor("%YAML:1.0\nlanguage: de\n"),
              "settings.yml: language must be one of auto, en, az, tr, ru, fr");
}

TEST_F(SettingsTest, RejectsAnAutoScrollIntervalOutOfRange)
{
    EXPECT_EQ(errorFor("%YAML:1.0\nauto_scroll_interval_ms: 100\n"),
              "settings.yml: auto_scroll_interval_ms must be 500 to 300000");
}

TEST_F(SettingsTest, RejectsATooShortGap)
{
    EXPECT_THROW(loadSettings(write("%YAML:1.0\nwink_gap_ms: 100\n")), std::invalid_argument);
}

TEST_F(SettingsTest, RejectsABlinkLimitThatDropsEveryBlink)
{
    EXPECT_EQ(errorFor("%YAML:1.0\nshortest_blink_ms: 1000\n"),
              "settings.yml: shortest_blink_ms must be 0 or more and less than longest_wink_ms");
}

// OpenCV 5 reads a file without the header as YAML, where OpenCV 4 cannot tell
// the format. Neither reads an empty file.
TEST_F(SettingsTest, ExplainsAMissingHeader)
{
    if constexpr (CV_VERSION_MAJOR < 5)
    {
        EXPECT_EQ(errorFor("camera: 1\n"), "settings.yml: the first line must be %YAML:1.0");
    }
    EXPECT_EQ(errorFor(""), "settings.yml: the first line must be %YAML:1.0");
}

// The problem itself is worded by OpenCV, so only the line is checked.
TEST_F(SettingsTest, NamesTheLineOfASyntaxError)
{
    const std::string error = errorFor("%YAML:1.0\ncamera: 1\n\tpreview_width: 300\n");
    EXPECT_EQ(error.substr(0, error.find(':') + 1), "settings.yml line 3:") << error;
}

TEST(ShippedSettingsTest, MatchCodeDefaults)
{
    EXPECT_EQ(loadSettings(LIBERO_SETTINGS_FILE), Settings{});
}

} // namespace
} // namespace libero
