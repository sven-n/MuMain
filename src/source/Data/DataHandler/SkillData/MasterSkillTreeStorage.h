#pragma once

#include "Data/GameData/ItemData/ItemDataIssue.h"
#include "Data/GameData/SkillData/MasterSkillTooltip.h"
#include "Data/GameData/SkillData/MasterTreeNode.h"

#include <filesystem>
#include <string>
#include <vector>

// Reads Data/Skills/MasterSkillTree.json and Data/Skills/MasterSkillTooltips.json.
namespace Data::Skills
{
// "Data/Skills/MasterSkillTree.json" and "Data/Skills/MasterSkillTooltips.json", from the game folder.
std::filesystem::path GetMasterSkillTreeFile();
std::filesystem::path GetMasterSkillTooltipsFile();

struct MasterSkillTreeLoadResult
{
    std::vector<MasterTreeNode> nodes;
    std::vector<MasterSkillTooltip> tooltips;
    std::vector<Items::ItemDataIssue> issues;
};

// Reads both files.
MasterSkillTreeLoadResult LoadMasterSkillTreeFiles();

// At start: both files into `result`, their problems logged. False, with `errorMessage` describing them, on fatal
// ones.
bool LoadMasterSkillTree(MasterSkillTreeLoadResult& result, std::string& errorMessage);
} // namespace Data::Skills
