#include "core/language.hpp"

#include "core/settings_menu.hpp"
#include "core/translations/translations.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace libero
{
namespace
{

class LanguageTest : public ::testing::Test
{
  protected:
    void TearDown() override { setLanguage(Language::English); }
};

TEST_F(LanguageTest, ReadsTheLanguageOfASystemCode)
{
    EXPECT_EQ(languageOf("fr-FR"), Language::French);
    EXPECT_EQ(languageOf("az_AZ.UTF-8"), Language::Azerbaijani);
    EXPECT_EQ(languageOf("TR"), Language::Turkish);
    EXPECT_EQ(languageOf("ru:en"), Language::Russian);
    for (const char* code : {"", "C", "C.UTF-8", "de-DE", "fra", "english"})
        EXPECT_EQ(languageOf(code), std::nullopt) << code;
}

TEST_F(LanguageTest, TheSettingWinsOverTheSystem)
{
    EXPECT_EQ(chosenLanguage("ru", "fr-FR"), Language::Russian);
    EXPECT_EQ(chosenLanguage("auto", "fr-FR"), Language::French);
    EXPECT_EQ(chosenLanguage("auto", "de-DE"), Language::English);
    EXPECT_EQ(chosenLanguage("auto", ""), Language::English);
}

TEST_F(LanguageTest, TranslatesAndFillsIn)
{
    EXPECT_EQ(tr("Ready"), "Ready");
    setLanguage(Language::French);
    EXPECT_EQ(tr("Ready"), "Prêt");
    EXPECT_EQ(trFormat("Waiting for camera {}", 2), "En attente de la caméra 2");
    EXPECT_EQ(tr("Text with no translation"), "Text with no translation");
}

TEST_F(LanguageTest, WritesNumbersAsTheLanguageDoes)
{
    EXPECT_EQ(localNumber("0.65"), "0.65");
    setLanguage(Language::Russian);
    EXPECT_EQ(localNumber("0.65"), "0,65");
}

// The literal texts of the tr and trFormat calls in `code`: the first argument's.
void addTranslatedTexts(const std::string& code, std::set<std::string>& texts)
{
    for (std::size_t call = code.find("tr"); call != std::string::npos; call = code.find("tr", call + 2))
    {
        const bool name = call == 0 || !(std::isalnum(static_cast<unsigned char>(code[call - 1])) ||
                                         code[call - 1] == '_' || code[call - 1] == ':');
        std::size_t at = code.compare(call, 9, "trFormat(") == 0 ? call + 9 : call + 3;
        if (!name || code[at - 1] != '(')
            continue;
        for (int depth = 1; at < code.size() && depth > 0 && !(depth == 1 && code[at] == ','); ++at)
        {
            if (code[at] == '"')
            {
                const std::size_t end = code.find('"', at + 1);
                texts.insert(code.substr(at + 1, end - at - 1));
                at = end;
            }
            depth += code[at] == '(' ? 1 : code[at] == ')' ? -1 : 0;
        }
    }
}

// The texts in quotes of the settings window's template, but for its font.
void addWindowTexts(const std::string& resource, std::set<std::string>& texts)
{
    std::istringstream lines(resource);
    for (std::string line; std::getline(lines, line);)
    {
        const auto start = line.find_first_not_of(' ');
        if (start == std::string::npos || line.compare(start, 2, "//") == 0 || line.starts_with("FONT") ||
            line.starts_with("#include"))
            continue;
        const auto open = line.find('"');
        const auto close = line.find('"', open + 1);
        if (open != std::string::npos && close > open + 1)
            texts.insert(line.substr(open + 1, close - open - 1));
    }
}

std::string read(const std::filesystem::path& file)
{
    std::ifstream in(file, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

// Every text the app shows: those its code translates, the settings rows, and
// the settings window's labels.
std::set<std::string> shownTexts()
{
    std::set<std::string> texts;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(LIBERO_SOURCE_DIR))
    {
        if (entry.path().extension() == ".cpp")
            addTranslatedTexts(read(entry.path()), texts);
    }
    for (const SettingsMenu::Row& row : SettingsMenu(Settings{}).rows())
        texts.insert(row.label);
    addWindowTexts(read(std::filesystem::path(LIBERO_SOURCE_DIR) / "platform" / "settings_dialog.rc"), texts);
    return texts;
}

TEST_F(LanguageTest, EachLanguageTranslatesEveryTextShownAndNoOther)
{
    const std::set<std::string> shown = shownTexts();
    ASSERT_GT(shown.size(), 80u);
    for (const auto& [name, table] :
         {std::pair{"Azerbaijani", azerbaijani()}, std::pair{"Turkish", turkish()},
          std::pair{"Russian", russian()}, std::pair{"French", french()}})
    {
        std::set<std::string> translated;
        for (const Translation& text : table)
        {
            EXPECT_TRUE(translated.insert(std::string(text.english)).second)
                << name << ": twice " << text.english;
            const auto holes = [](std::string_view text) { return std::ranges::count(text, '{'); };
            EXPECT_EQ(holes(text.text), holes(text.english)) << name << ": " << text.english;
        }
        std::vector<std::string> missing;
        std::ranges::set_difference(shown, translated, std::back_inserter(missing));
        EXPECT_TRUE(missing.empty()) << name << " lacks " << ::testing::PrintToString(missing);
        std::vector<std::string> unused;
        std::ranges::set_difference(translated, shown, std::back_inserter(unused));
        EXPECT_TRUE(unused.empty()) << name << " has unused " << ::testing::PrintToString(unused);
    }
}

} // namespace
} // namespace libero
