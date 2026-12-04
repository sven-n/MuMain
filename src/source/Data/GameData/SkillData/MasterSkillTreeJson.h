#pragma once

#include "Data/GameData/ItemData/ItemDataIssue.h"
#include "Data/GameData/SkillData/MasterSkillTooltip.h"
#include "Data/GameData/SkillData/MasterTreeNode.h"

#include <span>
#include <string>
#include <string_view>
#include <vector>

// Data/Skills/MasterSkillTree.json and Data/Skills/MasterSkillTooltips.json: reading, writing and their checks.
namespace Data::Skills
{
// Appends the file's nodes to `nodes` and its problems to `issues`; a node with a fatal problem is left out, and so
// is a node at a place of a class's tree that an earlier one already takes.
void ReadMasterSkillTreeJson(std::string_view text, const std::string& source, std::vector<MasterTreeNode>& nodes,
                             std::vector<Items::ItemDataIssue>& issues);

std::string WriteMasterSkillTreeJson(std::span<const MasterTreeNode> nodes);

// Appends the file's tooltips to `tooltips` and its problems to `issues`, as ReadMasterSkillTreeJson. An English
// text the tooltip can't format safely (IsSafeTooltipText) is fatal; such a translation is left out with a warning.
void ReadMasterSkillTooltipsJson(std::string_view text, const std::string& source,
                                 std::vector<MasterSkillTooltip>& tooltips, std::vector<Items::ItemDataIssue>& issues);

std::string WriteMasterSkillTooltipsJson(std::span<const MasterSkillTooltip> tooltips);

// Whether the tooltip can format the text into its fixed size buffers: few enough characters and whole number or
// float conversions, each without a width and with a precision of one digit at most.
bool IsSafeTooltipText(MasterTooltipText which, std::string_view text);
} // namespace Data::Skills
