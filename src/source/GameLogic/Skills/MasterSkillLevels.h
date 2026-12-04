#pragma once

#include "Core/Globals/_struct.h"

#include <vector>

// The level a master skill needs before the skills of the next rank that require it can be learned.
constexpr auto MASTER_SKILL_LEVEL_REQ_FOR_NEXT_RANK = 10;

// The hero's master skill levels and values by skill number, as the server sends them. Holds a level for every skill
// of the skill table; a skill past its end has none.
class MasterSkillLevels
{
public:
    static MasterSkillLevels& GetInstance();

    // The level of that skill; level 0 for a skill without one.
    const CSkillTreeInfo& Get(int skill) const
    {
        return skill >= 0 && skill < static_cast<int>(m_levels.size()) ? m_levels[skill] : NoLevel;
    }

    // Whether that skill is at the level the skills of the next rank that require it need.
    bool UnlocksNextRank(int skill) const
    {
        return Get(skill).GetSkillLevel() >= MASTER_SKILL_LEVEL_REQ_FOR_NEXT_RANK;
    }

    // Logged and ignored for a skill the skill table does not have.
    void Set(int skill, const CSkillTreeInfo& info);

    void Clear()
    {
        m_levels.clear();
    }

private:
    static const CSkillTreeInfo NoLevel;

    std::vector<CSkillTreeInfo> m_levels;
};

#define g_MasterSkillLevels MasterSkillLevels::GetInstance()
