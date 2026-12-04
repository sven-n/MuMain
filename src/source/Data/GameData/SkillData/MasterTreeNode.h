#pragma once

#include <array>

// A class's master skill tree, by the bit its nodes and tooltips name it with.
enum MASTER_SKILL_TREE_CLASS : WORD
{
    MASTER_SKILL_TREE_CLASS_NONE = 0,
    MASTER_SKILL_TREE_CLASS_BLADEMASTER = 1,
    MASTER_SKILL_TREE_CLASS_GRANDMASTER = 2,
    MASTER_SKILL_TREE_CLASS_HIGHELF = 4,
    MASTER_SKILL_TREE_CLASS_DIMENSIONMASTER = 8,
    MASTER_SKILL_TREE_CLASS_DUELMASTER = 16,
    MASTER_SKILL_TREE_CLASS_LORDEMPEROR = 32,
    MASTER_SKILL_TREE_CLASS_TEMPLEKNIGHT = 64,
};

DEFINE_ENUM_FLAG_OPERATORS(MASTER_SKILL_TREE_CLASS);

namespace Data::Skills
{
constexpr int MasterSkillTreeFormatVersion = 1;
// The columns of a tree, left to right.
constexpr int MasterTreeColumnCount = 3;
constexpr int MasterTreeRequiredSkillCount = 2;

// One node of Data/Skills/MasterSkillTree.json: where a master skill sits in a class's tree and what learning it
// takes. The rank comes from Data/Skills/MasterSkills.json.
struct MasterTreeNode
{
    MASTER_SKILL_TREE_CLASS classes = MASTER_SKILL_TREE_CLASS_NONE;
    // Unique within a class's tree; the server names the node by it.
    int index = 0;
    int column = 0;
    int skill = 0;
    // The master level points one level costs.
    int requiredPoints = 0;
    int maxLevel = 0;
    // The arrow the tree draws from the node.
    int arrow = 0;
    // The skills that need level 10 first; 0 for none.
    std::array<int, MasterTreeRequiredSkillCount> requiredSkills{};
    // The value the tooltip shows before the skill is learned; -1 for a tooltip without a value.
    float defaultValue = 0.0f;

    bool operator==(const MasterTreeNode& other) const = default;
};
} // namespace Data::Skills
