#pragma once

#include "Data/GameData/Common/LocalizedString.h"
#include "Data/GameData/SkillData/MasterTreeNode.h"

#include <array>
#include <cstddef>

namespace Data::Skills
{
constexpr int MasterSkillTooltipsFormatVersion = 1;

// The texts of a master skill's tooltip, printf formats the tooltip fills in.
enum class MasterTooltipText : std::size_t
{
    LevelLine,        // rank, level, max level
    Effect,           // the skill's value
    PointsLine,       // the points one level costs
    BrandRequirement, // no values; this and the ones below
    RankRequirement,
    FirstSkillRequirement,
    SecondSkillRequirement,
    Count,
};

// One entry of Data/Skills/MasterSkillTooltips.json: a master skill's tooltip texts for the classes it names.
struct MasterSkillTooltip
{
    int skill = 0;
    MASTER_SKILL_TREE_CLASS classes = MASTER_SKILL_TREE_CLASS_NONE;
    std::array<LocalizedString, static_cast<std::size_t>(MasterTooltipText::Count)> texts;

    const LocalizedString& Text(MasterTooltipText which) const
    {
        return texts[static_cast<std::size_t>(which)];
    }

    bool operator==(const MasterSkillTooltip& other) const = default;
};
} // namespace Data::Skills
