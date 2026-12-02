#pragma once

#include "Data/GameData/SkillData/MasterSkillDatabase.h"
#include "Data/GameData/SkillData/SkillStructs.h"
#include "UI/HUD/Skills/SkillIconAtlas.h"

namespace UI::Skills::Icon
{
static_assert(static_cast<int>(SkillIconAtlas::None) == static_cast<int>(Atlas::None) &&
                  static_cast<int>(SkillIconAtlas::Skill1) == static_cast<int>(Atlas::Skill1) &&
                  static_cast<int>(SkillIconAtlas::Skill2) == static_cast<int>(Atlas::Skill2) &&
                  static_cast<int>(SkillIconAtlas::Skill3) == static_cast<int>(Atlas::Skill3) &&
                  static_cast<int>(SkillIconAtlas::Command) == static_cast<int>(Atlas::Command) &&
                  static_cast<int>(SkillIconAtlas::Master) == static_cast<int>(Atlas::Master),
              "SkillIconAtlas and Atlas list the atlases in the same order");

// The icon of the skill table's row of `skillType`.
inline SkillIcon ResolveRowIcon(int skillType, const SKILL_ATTRIBUTE& row, bool usable = true)
{
    return ResolveSkillIcon({.skillType = skillType,
                             .skillUseType = row.SkillUseType,
                             .magicIcon = g_MasterSkillDatabase.Get(skillType).magicIcon,
                             .usable = usable,
                             .dataAtlas = static_cast<Atlas>(row.IconAtlas),
                             .dataColumn = row.IconColumn,
                             .dataRow = row.IconRow});
}
} // namespace UI::Skills::Icon
