#include "stdafx.h"

#include "doctest.h"

#include "ClientDataScope.h"
#include "SkillTableScope.h"

#include "Data/DataHandler/SkillData/MasterSkillStorage.h"
#include "Data/DataHandler/SkillData/SkillStorage.h"
#include "Data/GameData/ItemData/ItemDataIssue.h"
#include "Data/GameData/SkillData/MasterSkillDatabase.h"
#include "Data/GameData/SkillData/SkillDatabase.h"
#include "GameLogic/Buffs/SkillBuffValues.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

// The buff each shipped skill casts as the game resolves it (GameLogic::Buffs::FindSkillBuff), against
// tests/data/baseline/SkillBuffs.txt. MU_SKILL_BUFFS_WRITE=1 writes the baseline from what resolves now.
namespace
{
const std::filesystem::path ClientDirectory = std::filesystem::path(MU_TEST_DATA_DIR).parent_path();
const std::filesystem::path Baseline = MU_SKILL_BUFFS_BASELINE;

constexpr const char* BaselineHeader =
    "# The buff each skill of the shipped skill data casts, as the game resolves it from Data/Skills: the skill\n"
    "# number, then the buff number. Skills that cast none are left out.\n";

// Skill number -> buff number of every skill that casts one.
std::map<int, int> ResolvedBuffs()
{
    std::map<int, int> buffs;
    for (int skill = 0; skill < g_SkillDatabase.Count(); ++skill)
    {
        if (const int buff = GameLogic::Buffs::FindSkillBuff(skill); buff != 0)
        {
            buffs[skill] = buff;
        }
    }
    return buffs;
}

std::map<int, int> ReadBaseline()
{
    std::map<int, int> buffs;
    std::ifstream in(Baseline, std::ios::binary);
    std::string line;
    while (std::getline(in, line))
    {
        if (line.empty() || line[0] == '#')
        {
            continue;
        }
        const size_t tab = line.find('\t');
        if (tab != std::string::npos)
        {
            buffs[std::stoi(line.substr(0, tab))] = std::stoi(line.substr(tab + 1));
        }
    }
    return buffs;
}

void WriteBaseline(const std::map<int, int>& buffs)
{
    std::ofstream out(Baseline, std::ios::binary);
    out << BaselineHeader;
    for (const auto& [skill, buff] : buffs)
    {
        out << skill << '\t' << buff << '\n';
    }
}
} // namespace

TEST_CASE("Skill buffs: every shipped skill casts the buff of the baseline")
{
    ClientDataScope client(ClientDirectory);
    SkillTableScope table(0);
    const Data::Skills::SkillsLoadResult skills = Data::Skills::LoadSkillsFile(Data::Skills::GetSkillsFile());
    REQUIRE_FALSE(Data::Items::HasFatal(skills.issues));
    g_SkillDatabase.Build(skills.skills, "en");
    const std::vector<Data::Skills::MasterSkillDefinition> previousMasters = g_MasterSkillDatabase.GetAll();
    const Data::Skills::MasterSkillsLoadResult masters =
        Data::Skills::LoadMasterSkillsFile(Data::Skills::GetMasterSkillsFile());
    REQUIRE_FALSE(Data::Items::HasFatal(masters.issues));
    g_MasterSkillDatabase.Build(masters.skills);

    const std::map<int, int> resolved = ResolvedBuffs();
    if (std::getenv("MU_SKILL_BUFFS_WRITE") != nullptr)
    {
        WriteBaseline(resolved);
    }
    const std::map<int, int> baseline = ReadBaseline();
    g_MasterSkillDatabase.Build(previousMasters);

    REQUIRE_FALSE(baseline.empty());
    for (const auto& [skill, buff] : baseline)
    {
        const auto found = resolved.find(skill);
        CHECK_MESSAGE((found != resolved.end() && found->second == buff), "skill ", skill, " casts ",
                      found != resolved.end() ? found->second : 0, ", the baseline has ", buff);
    }
    for (const auto& [skill, buff] : resolved)
    {
        CHECK_MESSAGE(baseline.count(skill) == 1, "skill ", skill, " casts ", buff, ", the baseline has none");
    }
}
