#include "stdafx.h"

#include "doctest.h"

#include "CharacterMachineScope.h"
#include "HeroScope.h"
#include "SkillTableScope.h"

#include "Core/Globals/_struct.h"
#include "Data/DataHandler/SkillData/MasterSkillStorage.h"
#include "Data/GameData/SkillData/SkillReferences.h"
#include "Data/GameData/SkillData/SkillDatabase.h"
#include "GameLogic/Skills/MasterSkillLevels.h"
#include "GameLogic/Skills/SkillManager.h"

TEST_CASE("Skill database: Find gives every row of the table and nothing past its end")
{
    constexpr int Rows = 701;
    SkillTableScope table(Rows);
    table[700].Damage = 77;

    CHECK(g_SkillDatabase.Count() == Rows);
    REQUIRE(g_SkillDatabase.Find(700) != nullptr);
    CHECK(g_SkillDatabase.Find(700)->Damage == 77);
    CHECK(g_SkillDatabase.Find(0) != nullptr);
    CHECK(g_SkillDatabase.Find(Rows) == nullptr);
    CHECK(g_SkillDatabase.Find(-1) == nullptr);
    CHECK(g_SkillDatabase.Find(5000) == nullptr);
}

TEST_CASE("Skill database: a number past the end reads as an empty row")
{
    SkillTableScope table(10);
    table[9].Damage = 5;

    CHECK(g_SkillDatabase.Get(9).Damage == 5);
    const SKILL_ATTRIBUTE& outside = g_SkillDatabase.Get(10);
    CHECK(outside.Name[0] == L'\0');
    CHECK(outside.Damage == 0);
    CHECK(outside.SkillUseType == 0);
    CHECK(g_SkillDatabase.Get(-3).Delay == 0);
}

TEST_CASE("Master skill levels: a skill above 650 keeps its level, a skill past the table has none")
{
    SkillTableScope table(701);
    HeroScope hero;

    g_MasterSkillLevels.Set(700, CSkillTreeInfo(7, 1.5f, 2.5f));
    g_MasterSkillLevels.Set(701, CSkillTreeInfo(3, 1.f, 1.f));

    CHECK(g_MasterSkillLevels.Get(700).GetSkillLevel() == 7);
    CHECK(g_MasterSkillLevels.Get(700).GetSkillValue() == 1.5f);
    CHECK(g_MasterSkillLevels.Get(700).GetSkillNextValue() == 2.5f);
    CHECK(g_MasterSkillLevels.Get(701).GetSkillLevel() == 0);
    CHECK(g_MasterSkillLevels.Get(300).GetSkillLevel() == 0);

    g_MasterSkillLevels.Clear();
    CHECK(g_MasterSkillLevels.Get(700).GetSkillLevel() == 0);
}

TEST_CASE("Master skill levels: a skill unlocks the next rank by its level, not its value")
{
    SkillTableScope table(703);
    HeroScope hero;

    g_MasterSkillLevels.Set(700, CSkillTreeInfo(MASTER_SKILL_LEVEL_REQ_FOR_NEXT_RANK, 1.81f, 1.9f));
    g_MasterSkillLevels.Set(701, CSkillTreeInfo(MASTER_SKILL_LEVEL_REQ_FOR_NEXT_RANK - 1, 25.f, 27.f));

    CHECK(g_MasterSkillLevels.UnlocksNextRank(700));
    CHECK_FALSE(g_MasterSkillLevels.UnlocksNextRank(701));
    CHECK_FALSE(g_MasterSkillLevels.UnlocksNextRank(702));
}

TEST_CASE("Skill requirements: a skill past the table is never usable")
{
    SkillTableScope table(10);
    CharacterMachineScope machine;
    gSkillManager.InvalidateSkillAttributeRequirementsCache();

    CHECK_FALSE(gSkillManager.AreSkillAttributeRequirementsMet(static_cast<ActionSkillType>(5000)));
    CHECK_FALSE(gSkillManager.AreSkillAttributeRequirementsMet(static_cast<ActionSkillType>(10)));
    CHECK(gSkillManager.AreSkillAttributeRequirementsMet(static_cast<ActionSkillType>(9)));
    gSkillManager.InvalidateSkillAttributeRequirementsCache();
}

TEST_CASE("Master skills: an entry for a skill the skill table does not have is an error")
{
    std::vector<Data::Skills::MasterSkillDefinition> masters(2);
    masters[0].skill = 300;
    masters[0].brand = 22;
    masters[1].skill = 700;
    std::vector<Data::Items::ItemDataIssue> issues;
    Data::Skills::ValidateMasterSkillNumbers(
        masters, [](int skill) { return skill == 300; }, "MasterSkills.json", issues);

    REQUIRE(issues.size() == 2);
    CHECK(issues[0].severity == Data::Items::ItemDataIssueSeverity::Error);
    CHECK(issues[0].field == "masterSkills[0].brand");
    CHECK(issues[1].field == "masterSkills[1].skill");
}

TEST_CASE("Skill references: an item's skill and skill values and a buff's cancelSkill name skills of the table")
{
    const auto isSkill = [](int skill) { return skill == 22; };
    Data::Items::ItemDefinition item;
    item.group = 12;
    item.number = 7;
    item.names.Set("en", "Orb");
    item.skill = 23;
    Data::Items::ItemDescriptionLine line;
    line.text.Set("en", "Mana: {mana}, {name}");
    line.values = {{"mana", "skillMana:22"}, {"name", "skillName:24"}};
    item.description.push_back(line);
    std::vector<Data::Items::ItemDataIssue> issues;
    Data::Skills::ValidateItemSkills(std::vector<Data::Items::ItemDefinition>{item}, isSkill, issues);
    REQUIRE(issues.size() == 2);
    CHECK(issues[0].field == "skill");
    CHECK(issues[1].field == "description[0].values.name");

    Data::Buffs::BuffDefinition buff;
    buff.cancelSkill = 77;
    issues.clear();
    Data::Skills::ValidateBuffCancelSkills(std::vector<Data::Buffs::BuffDefinition>{buff}, isSkill, "Buffs.json",
                                           issues);
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().field == "buffs[0].cancelSkill");
    CHECK(issues.front().severity == Data::Items::ItemDataIssueSeverity::Error);
}
