#include "stdafx.h"

#include "doctest.h"

#include "ClientDataScope.h"

#include "Core/Utilities/StringUtils.h"
#include "Data/DataHandler/SkillData/SkillDataHandler.h"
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

// The skill rows of the shipped skill files as the game loads them, every field of every row, against
// tests/data/baseline/SkillRows.txt. MU_SKILL_ROWS_WRITE=1 writes the baseline from what loads now.
namespace
{
const std::filesystem::path ClientDirectory = std::filesystem::path(MU_TEST_DATA_DIR).parent_path();
const std::filesystem::path Baseline = MU_SKILL_ROWS_BASELINE;
const wchar_t* const Languages[] = {L"Eng", L"Por", L"Spn"};

constexpr const char* BaselineHeader =
    "# Every field of every skill row of Data/Local/<language>/Skill_<language>.bmd as the game loads it: the "
    "language,\n"
    "# the skill number, the name (UTF-8, control characters as \\xNN), then the fields in the columns below. Rows "
    "with\n"
    "# no name and every field zero are left out. The skill data must load as this whatever stores it.\n";

std::vector<SKILL_ATTRIBUTE> LoadSkillFile(const wchar_t* language)
{
    std::vector<SKILL_ATTRIBUTE> previous = g_SkillDatabase.Replace({});
    wchar_t path[MAX_PATH];
    mu_swprintf(path, L"Data\\Local\\%ls\\Skill_%ls.bmd", language, language);
    const bool loaded = g_SkillDataHandler.Load(path);
    std::vector<SKILL_ATTRIBUTE> rows = g_SkillDatabase.Replace(std::move(previous));
    REQUIRE(loaded);
    return rows;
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

#define MU_SKILL_ROW_COLUMN(name, type, arraySize, width, i18nName) "\t" #name
#define MU_SKILL_ROW_VALUE(name, type, arraySize, width, i18nName) out << '\t' << static_cast<long long>(row.name);

std::string Columns()
{
    std::string columns = "# language\tskill\tname" SKILL_FIELDS_SIMPLE(MU_SKILL_ROW_COLUMN);
    for (int i = 0; i < MAX_DUTY_CLASS; ++i)
    {
        columns += "\tRequireDutyClass[" + std::to_string(i) + "]";
    }
    for (int i = 0; i < MAX_CLASS; ++i)
    {
        columns += "\tRequireClass[" + std::to_string(i) + "]";
    }
    return columns + SKILL_FIELDS_AFTER_ARRAYS(MU_SKILL_ROW_COLUMN);
}

std::string Fields(const SKILL_ATTRIBUTE& row)
{
    std::ostringstream out;
    out << EscapedName(row);
    SKILL_FIELDS_SIMPLE(MU_SKILL_ROW_VALUE)
    for (const BYTE duty : row.RequireDutyClass)
    {
        out << '\t' << static_cast<int>(duty);
    }
    for (const BYTE skillClass : row.RequireClass)
    {
        out << '\t' << static_cast<int>(skillClass);
    }
    SKILL_FIELDS_AFTER_ARRAYS(MU_SKILL_ROW_VALUE)
    return out.str();
}

#undef MU_SKILL_ROW_COLUMN
#undef MU_SKILL_ROW_VALUE

std::string Key(const wchar_t* language, int skill)
{
    return StringUtils::WideToNarrow(language) + "\t" + std::to_string(skill);
}

// Key -> fields of every row that loads with a name or a value.
std::map<std::string, std::string> LoadedRows()
{
    const std::string emptyRow = Fields(SKILL_ATTRIBUTE{});
    std::map<std::string, std::string> rows;
    for (const wchar_t* language : Languages)
    {
        const std::vector<SKILL_ATTRIBUTE> skills = LoadSkillFile(language);
        CHECK(skills.size() == MAX_SKILLS);
        for (int skill = 0; skill < static_cast<int>(skills.size()); ++skill)
        {
            std::string fields = Fields(skills[skill]);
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
    for (const wchar_t* language : Languages)
    {
        for (int skill = 0; skill < MAX_SKILLS; ++skill)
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
}
