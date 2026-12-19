#pragma once

#include <array>
#include <format>
#include <optional>
#include <string>
#include <string_view>

namespace libero
{

enum class Language
{
    English,
    Azerbaijani,
    Turkish,
    Russian,
    French,
};

struct LanguageInfo
{
    Language language;
    std::string_view code; // as settings.yml names it
    std::string_view name; // in the language itself
};

inline constexpr std::array<LanguageInfo, 5> kLanguages{{
    {Language::English, "en", "English"},
    {Language::Azerbaijani, "az", "Azərbaycanca"},
    {Language::Turkish, "tr", "Türkçe"},
    {Language::Russian, "ru", "Русский"},
    {Language::French, "fr", "Français"},
}};

// The language a system's code starts with, such as "fr" in "fr-CA" or
// "fr_FR.UTF-8", or nothing if it has none of them.
std::optional<Language> languageOf(std::string_view code);

// The language the `language` setting asks for: one of the codes, or with "auto"
// the system's, which falls back to English.
Language chosenLanguage(std::string_view setting, std::string_view systemCode);

// The language that tr translates to, English until set.
void setLanguage(Language language);

// `english` in the language set. Text without a translation stays in English.
std::string tr(std::string_view english);

// tr for a format string, such as "Waiting for camera {}", filled with `args`.
template <typename... Args> std::string trFormat(std::string_view english, const Args&... args)
{
    return std::vformat(tr(english), std::make_format_args(args...));
}

// A number as the language writes it: every language here but English writes
// "0,65" for 0.65.
std::string localNumber(std::string number);

} // namespace libero
