#include "platform/autostart.hpp"

#include <format>

namespace libero::platform
{
namespace
{

// The path as the Exec key of a desktop entry takes it: in double quotes, with ",
// `, $ and \ escaped there and every \ escaped again for the file, and % doubled.
std::string execArgument(const std::string& path)
{
    std::string argument = "\"";
    for (const char c : path)
    {
        if (c == '"' || c == '`' || c == '$')
            argument += "\\\\";
        else if (c == '\\')
            argument += "\\\\\\";
        else if (c == '%')
            argument += '%';
        argument += c;
    }
    return argument + '"';
}

std::string xmlEscaped(const std::string& text)
{
    std::string escaped;
    for (const char c : text)
    {
        if (c == '&')
            escaped += "&amp;";
        else if (c == '<')
            escaped += "&lt;";
        else if (c == '>')
            escaped += "&gt;";
        else
            escaped += c;
    }
    return escaped;
}

} // namespace

std::string desktopEntry(const std::filesystem::path& executable)
{
    return std::format("[Desktop Entry]\nType=Application\nName=LiberoScroller\nExec={}\n",
                       execArgument(executable.string()));
}

std::string launchAgent(std::string_view bundleId, const std::filesystem::path& bundle)
{
    return std::format(R"(<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>Label</key>
    <string>{0}</string>
    <key>AssociatedBundleIdentifiers</key>
    <string>{0}</string>
    <key>ProgramArguments</key>
    <array>
        <string>/usr/bin/open</string>
        <string>{1}</string>
    </array>
    <key>RunAtLoad</key>
    <true/>
</dict>
</plist>
)",
                       bundleId, xmlEscaped(bundle.string()));
}

} // namespace libero::platform
