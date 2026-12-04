#pragma once

#include "Data/GameData/BuffData/BuffDefinition.h"
#include "Data/GameData/ItemData/ItemDataIssue.h"
#include "Data/GameData/ItemData/ItemDefinition.h"

#include <functional>
#include <span>
#include <string>
#include <vector>

// The skill numbers the item and buff data name, checked against the skill table: a number without a skill there is an
// error, as the entry names nothing the game has.
namespace Data::Skills
{
using SkillExists = std::function<bool(int skill)>;

// An item's skill and the skills its tooltip lines name ("skillName:", "skillMana:").
void ValidateItemSkills(std::span<const Items::ItemDefinition> items, const SkillExists& isSkill,
                        std::vector<Items::ItemDataIssue>& issues);

// A buff's cancelSkill.
void ValidateBuffCancelSkills(std::span<const Buffs::BuffDefinition> buffs, const SkillExists& isSkill,
                              const std::string& source, std::vector<Items::ItemDataIssue>& issues);
} // namespace Data::Skills
