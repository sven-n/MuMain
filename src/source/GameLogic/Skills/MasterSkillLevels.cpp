#include "stdafx.h"

#include "MasterSkillLevels.h"

#include "Core/Utilities/Log/MuLogger.h"
#include "Data/GameData/SkillData/SkillDatabase.h"

const CSkillTreeInfo MasterSkillLevels::NoLevel{};

MasterSkillLevels& MasterSkillLevels::GetInstance()
{
    static MasterSkillLevels instance;
    return instance;
}

void MasterSkillLevels::Set(int skill, const CSkillTreeInfo& info)
{
    if (g_SkillDatabase.Find(skill) == nullptr)
    {
        MU_LOG_WARN(mu::log::Get("data"), "Master skill level for skill {} dropped: the skill table has no such skill",
                    skill);
        return;
    }
    if (m_levels.size() < static_cast<size_t>(g_SkillDatabase.Count()))
    {
        m_levels.resize(static_cast<size_t>(g_SkillDatabase.Count()));
    }
    m_levels[skill] = info;
}
