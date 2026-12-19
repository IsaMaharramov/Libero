#include "core/language.hpp"

#include "core/translations/translations.hpp"

#include <algorithm>
#include <cctype>
#include <span>

namespace libero
{
namespace
{

Language current = Language::English;

std::span<const Translation> translations(Language language)
{
    switch (language)
    {
    case Language::Azerbaijani:
        return azerbaijani();
    case Language::Turkish:
        return turkish();
    case Language::Russian:
        return russian();
    case Language::French:
        return french();
    case Language::English:
        break;
    }
    return {};
}

} // namespace

std::optional<Language> languageOf(std::string_view code)
{
    if (code.size() < 2 || (code.size() > 2 && std::isalpha(static_cast<unsigned char>(code[2]))))
        return std::nullopt;
    const auto lower = [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); };
    const std::string prefix{lower(code[0]), lower(code[1])};
    const auto known = std::ranges::find(kLanguages, std::string_view(prefix), &LanguageInfo::code);
    return known == kLanguages.end() ? std::nullopt : std::optional(known->language);
}

Language chosenLanguage(std::string_view setting, std::string_view systemCode)
{
    if (const auto known = std::ranges::find(kLanguages, setting, &LanguageInfo::code);
        known != kLanguages.end())
        return known->language;
    return languageOf(systemCode).value_or(Language::English);
}

void setLanguage(Language language)
{
    current = language;
}

std::string tr(std::string_view english)
{
    const auto table = translations(current);
    const auto found = std::ranges::find(table, english, &Translation::english);
    return std::string(found == table.end() ? english : found->text);
}

std::string localNumber(std::string number)
{
    if (current != Language::English)
        std::ranges::replace(number, '.', ',');
    return number;
}

} // namespace libero
