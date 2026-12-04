#include "stdafx.h"

#include "MasterSkillTreeStorage.h"

#include "Core/Utilities/Log/MuLogger.h"
#include "Data/DataHandler/DataIssueReport.h"
#include "Data/DataHandler/TextFile.h"
#include "Data/GameData/SkillData/MasterSkillTreeJson.h"

#include <optional>

namespace Data::Skills
{
namespace
{
constexpr const char* MasterSkillTreeFile = "Data/Skills/MasterSkillTree.json";
constexpr const char* MasterSkillTooltipsFile = "Data/Skills/MasterSkillTooltips.json";
constexpr std::string_view MasterSkillTreeLabel = "MasterSkillTree";
constexpr std::string_view MasterSkillTreeName = "master skill tree";

// The file's text, or nothing with a fatal problem added.
std::optional<std::string> ReadFile(const std::filesystem::path& file, std::vector<Items::ItemDataIssue>& issues)
{
    std::optional<std::string> text = ReadTextFile(file);
    if (!text)
    {
        issues.push_back({Items::ItemDataIssueSeverity::Fatal, file.generic_string(), Items::ItemDataIssue::NoItem,
                          Items::ItemDataIssue::NoItem, "", "could not be read"});
    }
    return text;
}
} // namespace

std::filesystem::path GetMasterSkillTreeFile()
{
    return MasterSkillTreeFile;
}

std::filesystem::path GetMasterSkillTooltipsFile()
{
    return MasterSkillTooltipsFile;
}

MasterSkillTreeLoadResult LoadMasterSkillTreeFiles()
{
    MasterSkillTreeLoadResult result;
    if (const auto text = ReadFile(GetMasterSkillTreeFile(), result.issues))
    {
        ReadMasterSkillTreeJson(*text, GetMasterSkillTreeFile().generic_string(), result.nodes, result.issues);
    }
    if (const auto text = ReadFile(GetMasterSkillTooltipsFile(), result.issues))
    {
        ReadMasterSkillTooltipsJson(*text, GetMasterSkillTooltipsFile().generic_string(), result.tooltips,
                                    result.issues);
    }
    CheckValuelessEffects(result.nodes, result.tooltips, GetMasterSkillTooltipsFile().generic_string(), result.issues);
    return result;
}

bool LoadMasterSkillTree(MasterSkillTreeLoadResult& result, std::string& errorMessage)
{
    result = LoadMasterSkillTreeFiles();
    LogDataIssues(MasterSkillTreeLabel, result.issues);
    if (Items::HasFatal(result.issues))
    {
        errorMessage = DescribeFatalIssues(MasterSkillTreeName, GetMasterSkillTreeFile().parent_path(), result.issues);
        return false;
    }
    MU_LOG_INFO(mu::log::Get("data"), "Loaded {} master skill tree nodes and {} tooltips", result.nodes.size(),
                result.tooltips.size());
    return true;
}
} // namespace Data::Skills
