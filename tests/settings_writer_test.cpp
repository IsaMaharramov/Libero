#include "core/settings.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace libero
{
namespace
{

using namespace std::chrono_literals;

class SettingsWriterTest : public ::testing::Test
{
  protected:
    void TearDown() override { std::filesystem::remove(path_); }

    void write(const std::string& text) { std::ofstream(path_, std::ios::binary) << text; }

    std::string text() const
    {
        std::ifstream in(path_, std::ios::binary);
        return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    }

    const std::filesystem::path path_ =
        std::filesystem::temp_directory_path() /
        (std::string("libero_save_") + ::testing::UnitTest::GetInstance()->current_test_info()->name() +
         ".yml");
};

TEST_F(SettingsWriterTest, ChangesOnlyTheValues)
{
    write("%YAML:1.0\n# Webcam\ncamera: 0\n\nscroll_notches:  3   # lines\n");
    Settings settings;
    settings.camera = 2;
    settings.scrollNotches = 5;
    saveSettings(path_, settings);

    EXPECT_TRUE(text().starts_with("%YAML:1.0\n# Webcam\ncamera: 2\n\nscroll_notches:  5   # lines\n"))
        << text();
    EXPECT_EQ(loadSettings(path_), settings);
}

TEST_F(SettingsWriterTest, AddsMissingKeysAtTheEnd)
{
    write("%YAML:1.0\ncamera: 1");
    saveSettings(path_, Settings{});

    EXPECT_TRUE(text().starts_with("%YAML:1.0\ncamera: 0\nrun_setup: true\nscroll_down_winks: 2\n"))
        << text();
    EXPECT_EQ(loadSettings(path_), Settings{});
}

TEST_F(SettingsWriterTest, CreatesAMissingFile)
{
    Settings settings;
    settings.eyes.closeRatio = 0.625;
    settings.winks.gap = 1200ms;
    saveSettings(path_, settings);

    EXPECT_NE(text().find("eye_close_ratio: 0.625\n"), std::string::npos) << text();
    EXPECT_EQ(loadSettings(path_), settings);
}

TEST_F(SettingsWriterTest, KeepsWindowsLineEnds)
{
    write("%YAML:1.0\r\ncamera: 0\r\n");
    Settings settings;
    settings.camera = 1;
    saveSettings(path_, settings);

    const std::string saved = text();
    EXPECT_TRUE(saved.starts_with("%YAML:1.0\r\ncamera: 1\r\nrun_setup: true\r\n")) << saved;
    EXPECT_EQ(std::ranges::count(saved, '\n'), std::ranges::count(saved, '\r'));
}

TEST_F(SettingsWriterTest, WritesKeys)
{
    Settings settings;
    settings.winks.keyRules[0].keys = "ctrl+shift+tab";
    saveSettings(path_, settings);

    EXPECT_NE(text().find("\nkey_1: ctrl+shift+tab\n"), std::string::npos) << text();
    EXPECT_NE(text().find("\nkey_2: \"\"\n"), std::string::npos) << text();
    EXPECT_EQ(loadSettings(path_), settings);
}

TEST_F(SettingsWriterTest, SavingTheShippedSettingsChangesNothing)
{
    std::filesystem::copy_file(LIBERO_SETTINGS_FILE, path_);
    const std::string shipped = text();
    saveSettings(path_, Settings{});
    EXPECT_EQ(text(), shipped);
}

} // namespace
} // namespace libero
