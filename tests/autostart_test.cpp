#include "platform/autostart.hpp"

#include <gtest/gtest.h>

namespace libero::platform
{
namespace
{

TEST(AutostartTest, DesktopEntryRunsTheExecutable)
{
    EXPECT_EQ(desktopEntry("/home/ana/LiberoScroller/liberoscroller"),
              "[Desktop Entry]\nType=Application\nName=LiberoScroller\n"
              "Exec=\"/home/ana/LiberoScroller/liberoscroller\"\n");
}

// The Exec key undoes its own escapes, and before that the file undoes one more
// level of backslashes.
TEST(AutostartTest, DesktopEntryEscapesThePath)
{
    const std::string entry = desktopEntry(R"(/a b/$x/`y`/"z"/1%/c\d)");
    EXPECT_NE(entry.find(R"(Exec="/a b/\\$x/\\`y\\`/\\"z\\"/1%%/c\\\\d")"), std::string::npos) << entry;
}

TEST(AutostartTest, LaunchAgentOpensTheBundleAtLogin)
{
    const std::string agent = launchAgent("io.example.app", "/Applications/LiberoScroller.app");
    EXPECT_NE(agent.find("<string>io.example.app</string>"), std::string::npos) << agent;
    EXPECT_NE(agent.find("<string>/usr/bin/open</string>"), std::string::npos) << agent;
    EXPECT_NE(agent.find("<string>/Applications/LiberoScroller.app</string>"), std::string::npos) << agent;
    EXPECT_NE(agent.find("<key>RunAtLoad</key>\n    <true/>"), std::string::npos) << agent;
}

TEST(AutostartTest, LaunchAgentEscapesThePath)
{
    const std::string agent = launchAgent("io.example.app", "/Users/ana/R&D <1>/A.app");
    EXPECT_NE(agent.find("<string>/Users/ana/R&amp;D &lt;1&gt;/A.app</string>"), std::string::npos) << agent;
}

} // namespace
} // namespace libero::platform
