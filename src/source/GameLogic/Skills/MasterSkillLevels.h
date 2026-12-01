#pragma once

#include "Core/Globals/_struct.h"

#include <vector>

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
