#pragma once

#include "Data/GameData/Common/LocalizedString.h"
#include "Data/GameData/SkillData/SkillStructs.h"

#include <string>

// One skill of Data/Skills/Skills.json.
namespace Data::Skills
{
struct SkillDefinition
{
    int number = 0;
    // The name other data uses for the skill: letters and digits, unique; empty for none.
    std::string name;
    LocalizedString displayName;
    // The skill table's row without its name: the table takes the name from displayName in the display language.
    SKILL_ATTRIBUTE attribute{};
};
} // namespace Data::Skills
