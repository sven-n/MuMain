#include "stdafx.h"

#include "doctest.h"

#include "ClientDataScope.h"

#include "Core/Utilities/StringUtils.h"
#include "Data/GameData/ItemData/ItemDataIssue.h"
#include "Data/DataHandler/SkillData/SkillStorage.h"
#include "Data/DataHandler/SkillData/MasterSkillStorage.h"
#include "Data/GameData/SkillData/MasterSkillDatabase.h"
#include "Data/GameData/SkillData/SkillDatabase.h"
#include "Data/GameData/SkillData/SkillStructs.h"

#include <algorithm>
#include <cstdlib>
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

// The skill table as the game loads it from Data/Skills/Skills.json in English, Portuguese and Spanish, every field of
// every row, against tests/data/baseline/SkillRows.txt. MU_SKILL_ROWS_WRITE=1 writes the baseline from what loads now.
namespace
{
const std::filesystem::path ClientDirectory = std::filesystem::path(MU_TEST_DATA_DIR).parent_path();
const std::filesystem::path Baseline = MU_SKILL_ROWS_BASELINE;
// The baseline's name of a language (the old skill files') and its locale.
struct Language
{
    const char* name;
    const char* locale;
};
constexpr Language Languages[] = {{"Eng", "en"}, {"Por", "pt"}, {"Spn", "es"}};

constexpr const char* BaselineHeader =
    "# Every field the client reads of every skill row as the game loads it, in English (Eng), Portuguese (Por) and\n"
    "# Spanish (Spn): the language, the skill number, the name (UTF-8, control characters as \\xNN), then the fields "
    "in\n"
    "# the columns below. Rows with no name and every field zero are left out. Written from Skill_<language>.bmd; the\n"
    "# Portuguese and Spanish rows took the English fields and their names read as Windows-1252 when the skills moved\n"
    "# to Data/Skills/Skills.json.\n";

std::vector<SKILL_ATTRIBUTE> LoadSkills(const char* locale)
{
    const Data::Skills::SkillsLoadResult loaded = Data::Skills::LoadSkillsFile(Data::Skills::GetSkillsFile());
    REQUIRE_FALSE(Data::Items::HasFatal(loaded.issues));
    std::vector<SKILL_ATTRIBUTE> previous = g_SkillDatabase.Replace({});
    g_SkillDatabase.Build(loaded.skills, locale);
    return g_SkillDatabase.Replace(std::move(previous));
}

std::string EscapedName(const SKILL_ATTRIBUTE& row)
{
    std::wstring text;
    for (const wchar_t c : std::wstring(row.Name, wcsnlen(row.Name, MAX_SKILL_NAME)))
    {
        if (c < 0x20)
        {
            wchar_t escaped[8];
            std::swprintf(escaped, 8, L"\\x%02X", static_cast<unsigned>(c));
            text += escaped;
            continue;
        }
        text += c;
    }
    return StringUtils::WideToNarrow(text.c_str());
}

// A column of the baseline: its name and the value of a row.
struct Column
{
    std::string name;
    long long (*value)(int skill, const SKILL_ATTRIBUTE& row);
};

// The fields the client reads, in the order of the old skill records.
const std::vector<Column>& RowColumns()
{
    static const std::vector<Column> columns = []
    {
        std::vector<Column> list = {
            {"Level", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.Level; }},
            {"Damage", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.Damage; }},
            {"Mana", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.Mana; }},
            {"AbilityGuage", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.AbilityGuage; }},
            {"Distance", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.Distance; }},
            {"Delay", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.Delay; }},
            {"Energy", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.Energy; }},
            {"Charisma", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.Charisma; }},
            {"MasteryType", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.MasteryType; }},
            {"SkillUseType", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.SkillUseType; }},
            {"SkillBrand",
             [](int skill, const SKILL_ATTRIBUTE&) -> long long { return g_MasterSkillDatabase.Get(skill).brand; }},
            {"KillCount", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.KillCount; }},
            {"RequireClass[0]", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.RequireClass[0]; }},
            {"RequireClass[1]", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.RequireClass[1]; }},
            {"RequireClass[2]", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.RequireClass[2]; }},
            {"RequireClass[3]", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.RequireClass[3]; }},
            {"RequireClass[4]", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.RequireClass[4]; }},
            {"RequireClass[5]", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.RequireClass[5]; }},
            {"RequireClass[6]", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.RequireClass[6]; }},
            {"SkillRank",
             [](int skill, const SKILL_ATTRIBUTE&) -> long long { return g_MasterSkillDatabase.Get(skill).rank; }},
            {"Magic_Icon",
             [](int skill, const SKILL_ATTRIBUTE&) -> long long { return g_MasterSkillDatabase.Get(skill).magicIcon; }},
            {"TypeSkill", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.TypeSkill; }},
            {"Strength", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.Strength; }},
            {"Dexterity", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.Dexterity; }},
            {"Effect", [](int, const SKILL_ATTRIBUTE& row) -> long long { return row.Effect; }},
        };
        return list;
    }();
    return columns;
}

std::string Columns()
{
    std::string columns = "# language\tskill\tname";
    for (const Column& column : RowColumns())
    {
        columns += "\t" + column.name;
    }
    return columns;
}

std::string Fields(int skill, const SKILL_ATTRIBUTE& row)
{
    std::ostringstream out;
    out << EscapedName(row);
    for (const Column& column : RowColumns())
    {
        out << '\t' << column.value(skill, row);
    }
    return out.str();
}

std::string Key(const Language& language, int skill)
{
    return std::string(language.name) + "\t" + std::to_string(skill);
}

// Key -> fields of every row that loads with a name or a value.
std::map<std::string, std::string> LoadedRows()
{
    const std::string emptyRow = Fields(0, SKILL_ATTRIBUTE{});
    std::map<std::string, std::string> rows;
    for (const Language& language : Languages)
    {
        const std::vector<SKILL_ATTRIBUTE> skills = LoadSkills(language.locale);
        for (int skill = 0; skill < static_cast<int>(skills.size()); ++skill)
        {
            CHECK_MESSAGE(skills[skill].IconAtlas == SkillIconAtlas::None, "skill ", skill, " names an icon");
            std::string fields = Fields(skill, skills[skill]);
            if (fields != emptyRow)
            {
                rows.emplace(Key(language, skill), std::move(fields));
            }
        }
    }
    return rows;
}

std::map<std::string, std::string> ReadBaseline()
{
    std::map<std::string, std::string> rows;
    std::ifstream in(Baseline, std::ios::binary);
    std::string line;
    while (std::getline(in, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        const size_t languageEnd = line.find('\t');
        const size_t skillEnd = languageEnd == std::string::npos ? languageEnd : line.find('\t', languageEnd + 1);
        if (line.empty() || line[0] == '#' || skillEnd == std::string::npos)
        {
            continue;
        }
        rows[line.substr(0, skillEnd)] = line.substr(skillEnd + 1);
    }
    return rows;
}

void WriteBaseline(const std::map<std::string, std::string>& rows)
{
    std::ofstream out(Baseline, std::ios::binary);
    out << BaselineHeader << Columns() << '\n';
    // Sorted by language, then by skill number.
    for (const Language& language : Languages)
    {
        for (int skill = 0; skill <= Data::Skills::MaxSkillNumber; ++skill)
        {
            const auto row = rows.find(Key(language, skill));
            if (row != rows.end())
            {
                out << row->first << '\t' << row->second << '\n';
            }
        }
    }
}

std::vector<std::string> SplitTabs(const std::string& text)
{
    std::vector<std::string> parts;
    std::istringstream in(text);
    std::string part;
    while (std::getline(in, part, '\t'))
    {
        parts.push_back(part);
    }
    return parts;
}

// "Damage: 30 -> 31" for each column that differs.
std::string DescribeDifference(const std::string& expected, const std::string& actual)
{
    const std::vector<std::string> columns = SplitTabs(Columns());
    const std::vector<std::string> before = SplitTabs(expected);
    const std::vector<std::string> after = SplitTabs(actual);
    std::string text;
    for (size_t i = 0; i < std::max(before.size(), after.size()); ++i)
    {
        const std::string was = i < before.size() ? before[i] : "(none)";
        const std::string now = i < after.size() ? after[i] : "(none)";
        if (was != now)
        {
            // The columns line starts with "# language" and "skill".
            const std::string column = i + 2 < columns.size() ? columns[i + 2] : "column " + std::to_string(i);
            text += " " + column + ": " + was + " -> " + now + ";";
        }
    }
    return text;
}
} // namespace

TEST_CASE("Skill rows: the shipped skill files load as the baseline, every field of every row")
{
    ClientDataScope client(ClientDirectory);
    const std::vector<Data::Skills::MasterSkillDefinition> previousMasters = g_MasterSkillDatabase.GetAll();
    const Data::Skills::MasterSkillsLoadResult masters =
        Data::Skills::LoadMasterSkillsFile(Data::Skills::GetMasterSkillsFile());
    REQUIRE_FALSE(Data::Items::HasFatal(masters.issues));
    g_MasterSkillDatabase.Build(masters.skills);
    const std::map<std::string, std::string> loaded = LoadedRows();
    if (std::getenv("MU_SKILL_ROWS_WRITE") != nullptr)
    {
        WriteBaseline(loaded);
    }

    const std::map<std::string, std::string> baseline = ReadBaseline();
    REQUIRE_FALSE(baseline.empty());
    for (const auto& [key, fields] : loaded)
    {
        const auto expected = baseline.find(key);
        CHECK_MESSAGE(expected != baseline.end(), key, " loads but is not in the baseline: ", fields);
        if (expected != baseline.end() && expected->second != fields)
        {
            FAIL_CHECK(key, " differs:", DescribeDifference(expected->second, fields));
        }
    }
    for (const auto& [key, fields] : baseline)
    {
        CHECK_MESSAGE(loaded.count(key) == 1, key, " is in the baseline but loads empty: ", fields);
    }
    g_MasterSkillDatabase.Build(previousMasters);
}
