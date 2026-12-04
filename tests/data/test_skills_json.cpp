#include "stdafx.h"

#include "doctest.h"

#include "ClientDataScope.h"
#include "SkillTableScope.h"

#include "Data/DataHandler/SkillData/MasterSkillStorage.h"
#include "Data/GameData/SkillData/MasterSkillsJson.h"
#include "Data/DataHandler/SkillData/SkillStorage.h"
#include "Data/DataHandler/TextFile.h"
#include "Data/GameData/SkillData/SkillDatabase.h"
#include "Data/GameData/SkillData/SkillsJson.h"
#include "Data/GameData/SkillData/SkillReferences.h"
#include "Data/DataHandler/BuffData/BuffStorage.h"
#include "Data/DataHandler/ItemData/ItemDataHandler.h"
#include "Data/GameData/ItemData/ItemDatabase.h"

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

namespace
{
using Data::Items::ItemDataIssue;
using Data::Items::ItemDataIssueSeverity;
using Data::Skills::SkillDefinition;

const std::filesystem::path ClientDirectory = std::filesystem::path(MU_TEST_DATA_DIR).parent_path();

struct ReadResult
{
    std::vector<SkillDefinition> skills;
    std::vector<ItemDataIssue> issues;
};

ReadResult Read(const std::string& entries)
{
    ReadResult result;
    const std::string text = R"({"formatVersion": 1, "skills": [)" + entries + "]}";
    std::vector<size_t> fileEntries;
    Data::Skills::ReadSkillsJson(text, "Skills.json", result.skills, result.issues, &fileEntries);
    Data::Skills::ValidateSkills(result.skills, fileEntries, "Skills.json", result.issues);
    return result;
}

// The field of the first fatal problem, or "" for none.
std::string FatalField(const ReadResult& result)
{
    const auto fatal = std::find_if(result.issues.begin(), result.issues.end(), [](const ItemDataIssue& issue)
                                    { return issue.severity == ItemDataIssueSeverity::Fatal; });
    return fatal != result.issues.end() ? fatal->field : "";
}
} // namespace

TEST_CASE("Skills.json: the shipped file loads without problems and saves as it is")
{
    ClientDataScope client(ClientDirectory);
    const Data::Skills::SkillsLoadResult loaded = Data::Skills::LoadSkillsFile(Data::Skills::GetSkillsFile());
    // Only the warning that one Spanish name is longer than the table keeps.
    for (const ItemDataIssue& issue : loaded.issues)
    {
        CHECK_MESSAGE(issue.severity == ItemDataIssueSeverity::Warning, issue.ToString());
    }
    REQUIRE(loaded.skills.size() == 399);
    CHECK(std::is_sorted(loaded.skills.begin(), loaded.skills.end(),
                         [](const SkillDefinition& a, const SkillDefinition& b) { return a.number < b.number; }));

    const std::optional<std::string> text = Data::ReadTextFile(Data::Skills::GetSkillsFile());
    REQUIRE(text.has_value());
    CHECK(Data::Skills::WriteSkillsJson(loaded.skills) == *text);
}

TEST_CASE("Skills.json: the table has a row up to the highest number and the editor's rows save as they load")
{
    ClientDataScope client(ClientDirectory);
    SkillTableScope table(0);
    const Data::Skills::SkillsLoadResult loaded = Data::Skills::LoadSkillsFile(Data::Skills::GetSkillsFile());
    g_SkillDatabase.Build(loaded.skills, "pt");

    CHECK(g_SkillDatabase.Count() == loaded.skills.back().number + 1);
    CHECK(std::wstring(g_SkillDatabase.Get(1).Name) == L"Veneno");
    g_SkillDatabase.SetDisplayLocale("en");
    CHECK(std::wstring(g_SkillDatabase.Get(1).Name) == L"Poison");

    const std::optional<std::string> text = Data::ReadTextFile(Data::Skills::GetSkillsFile());
    REQUIRE(text.has_value());
    CHECK(Data::Skills::WriteSkillsJson(g_SkillDatabase.GetDefinitions()) == *text);
    // A Spanish name is longer than the row holds; the row keeps it cut, the file whole.
    g_SkillDatabase.SetDisplayLocale("es");
    CHECK(Data::Skills::WriteSkillsJson(g_SkillDatabase.GetDefinitions()) == *text);
    g_SkillDatabase.SetDisplayLocale("en");

    // A name the editor changes goes to the display language's text only.
    std::wcscpy(table[1].Name, L"Gift");
    const std::vector<SkillDefinition> changed = g_SkillDatabase.GetDefinitions();
    CHECK(changed.front().displayName.GetNeutral() == "Gift");
    CHECK(changed.front().displayName.GetOwn("pt") == "Veneno");
}

TEST_CASE("Skills.json: every shipped master skill and the skill it builds on are skills of the table")
{
    ClientDataScope client(ClientDirectory);
    SkillTableScope table(0);
    g_SkillDatabase.Build(Data::Skills::LoadSkillsFile(Data::Skills::GetSkillsFile()).skills, "en");
    const Data::Skills::MasterSkillsLoadResult masters =
        Data::Skills::LoadMasterSkillsFile(Data::Skills::GetMasterSkillsFile());
    REQUIRE_FALSE(masters.skills.empty());
    std::vector<ItemDataIssue> issues;
    Data::Skills::ValidateMasterSkillNumbers(
        masters.skills, [](int skill) { return g_SkillDatabase.Has(skill); }, "MasterSkills.json", issues);
    // Nova Cast Strengthener (395) builds on 58, Nova's charge, which the skill data has no entry for; the tree needs
    // it learned before 395, as the original client did.
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().message.rfind("58 is no skill", 0) == 0);
    const auto nova = std::find_if(masters.skills.begin(), masters.skills.end(),
                                   [](const Data::Skills::MasterSkillDefinition& skill) { return skill.skill == 395; });
    REQUIRE(nova != masters.skills.end());
    CHECK(issues.front().field ==
          Data::Skills::MasterSkillField(static_cast<size_t>(nova - masters.skills.begin()), "brand"));
}

TEST_CASE("Skills.json: a number used twice or an unknown class stops the game, a long name is cut")
{
    const std::string poison = R"({"number": 1, "displayName": {"en": "Poison"}})";
    CHECK(FatalField(Read(poison + "," + poison)) == "skills[1].number");
    // The name is optional, and unique among the skills.
    const ReadResult named = Read(R"({"number": 1, "name": "poison", "displayName": "Poison"})");
    REQUIRE(named.skills.size() == 1);
    CHECK(named.skills.front().name == "poison");
    CHECK(Data::Skills::WriteSkillsJson(named.skills).find(R"("name": "poison")") != std::string::npos);
    CHECK(FatalField(Read(R"({"number": 1, "name": "poison", "displayName": "A"},
                            {"number": 2, "name": "poison", "displayName": "B"})")) == "skills[1].name");
    CHECK(FatalField(Read(R"({"number": 1, "name": "no name", "displayName": "A"})")) == "skills[0].name");
    CHECK(FatalField(Read(R"({"number": 1, "displayName": "Poison", "classRequirements": {"wizard": 1}})")) ==
          "skills[0].classRequirements.wizard");
    // A long name is cut, as the buff names are.
    const ReadResult longName =
        Read(R"({"number": 1, "displayName": {"en": "Poison", "pt": ")" + std::string(50, 'a') + R"("}})");
    CHECK(FatalField(longName).empty());
    REQUIRE(longName.issues.size() == 1);
    CHECK(longName.issues.front().field == "skills[0].displayName.pt");
    CHECK(Read(R"({"number": 1, "displayName": {"en": ")" + std::string(49, 'a') + R"("}})").issues.empty());
    CHECK(FatalField(Read(R"({"number": 1, "displayName": {"pt": "Veneno"}})")) == "skills[0].displayName");
    CHECK(FatalField(Read(R"({"number": 1, "displayName": "Poison", "requirements": {"level": 70000}})")) ==
          "skills[0].requirements.level");
    // The energy is a requirement of a skill without a level and a factor of one with a level, never both.
    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "requirements": {"level": 10, "energy": 5}})")) ==
          "skills[0].requirements.energy");
    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "energyPerLevel": 5})")) == "skills[0].energyPerLevel");
    const ReadResult factor = Read(
        R"({"number": 1, "displayName": "A", "requirements": {"level": 10, "leadership": 3}, "energyPerLevel": 5})");
    REQUIRE(factor.skills.size() == 1);
    CHECK(factor.skills.front().attribute.Energy == 5);
    CHECK(factor.skills.front().attribute.Charisma == 3);
    CHECK(FatalField(Read(R"({"number": 65536, "displayName": "Poison"})")) == "skills[0].number");
}

TEST_CASE("Skills.json: an icon names an atlas and a cell in it")
{
    const ReadResult read =
        Read(R"({"number": 700, "displayName": "Test", "icon": {"atlas": "master", "column": 24, "row": 17}})");
    REQUIRE(read.skills.size() == 1);
    const SKILL_ATTRIBUTE& skill = read.skills.front().attribute;
    CHECK(skill.IconAtlas == SkillIconAtlas::Master);
    CHECK(skill.IconColumn == 24);
    CHECK(skill.IconRow == 17);
    CHECK(Data::Skills::WriteSkillsJson(read.skills).find(R"("icon": {)") != std::string::npos);

    CHECK(
        FatalField(Read(R"({"number": 1, "displayName": "A", "icon": {"atlas": "skill1", "column": 12, "row": 0}})")) ==
        "skills[0].icon.column");
    CHECK(FatalField(Read(R"({"number": 1, "displayName": "A", "icon": {"atlas": "items", "column": 0, "row": 0}})")) ==
          "skills[0].icon.atlas");
}

TEST_CASE("MasterSkills.json: the shipped file loads without problems and saves as it is")
{
    ClientDataScope client(ClientDirectory);
    const Data::Skills::MasterSkillsLoadResult loaded =
        Data::Skills::LoadMasterSkillsFile(Data::Skills::GetMasterSkillsFile());
    for (const ItemDataIssue& issue : loaded.issues)
    {
        CHECK_MESSAGE(false, issue.ToString());
    }
    const std::optional<std::string> text = Data::ReadTextFile(Data::Skills::GetMasterSkillsFile());
    REQUIRE(text.has_value());
    CHECK(Data::Skills::WriteMasterSkillsJson(loaded.skills) == *text);
}

TEST_CASE("Skills.json: every skill the shipped items and buffs name is a skill of the table")
{
    ClientDataScope client(ClientDirectory);
    SkillTableScope table(0);
    g_SkillDatabase.Build(Data::Skills::LoadSkillsFile(Data::Skills::GetSkillsFile()).skills, "en");
    std::string error;
    REQUIRE(g_ItemDataHandler.Load(error));
    const Data::Buffs::BuffsLoadResult buffs = Data::Buffs::LoadBuffsFile(Data::Buffs::GetBuffsFile());
    const Data::Skills::SkillExists isSkill = [](int skill) { return g_SkillDatabase.Has(skill); };
    std::vector<ItemDataIssue> issues;
    Data::Skills::ValidateItemSkills(g_ItemDatabase.GetAllSlots(), isSkill, issues);
    Data::Skills::ValidateBuffCancelSkills(buffs.buffs, isSkill, "Buffs.json", issues);
    for (const ItemDataIssue& issue : issues)
    {
        CHECK_MESSAGE(false, issue.ToString());
    }
}

TEST_CASE("Skills.json: a type, use type or element without a name in the file is refused")
{
    ReadResult read = Read(R"({"number": 1, "displayName": "Poison", "masteryType": "poison"})");
    REQUIRE(read.skills.size() == 1);
    read.skills.front().attribute.MasteryType = 7;
    std::vector<ItemDataIssue> issues;
    Data::Skills::ValidateSkills(read.skills, {}, "Skills.json", issues);
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().field == "skills[0].masteryType");
    CHECK(issues.front().severity == ItemDataIssueSeverity::Fatal);
}
