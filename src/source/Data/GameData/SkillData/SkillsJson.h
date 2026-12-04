#pragma once

#include "Data/GameData/ItemData/ItemDataIssue.h"
#include "Data/GameData/SkillData/SkillDefinition.h"

#include <span>
#include <string>
#include <string_view>
#include <vector>

// Data/Skills/Skills.json:
//
//   { "formatVersion": 1,
//     "skills": [
//       { "number": 1, "displayName": {"en": "Poison", "es": "Veneno", "pt": "Veneno"},
//         "requirements": {"level": 30}, "energyPerLevel": 100, "damage": 12, "mana": 42, "distance": 6,
//         "classRequirements": {"darkWizard": 1, "magicGladiator": 1}, "type": "debuff", "masteryType": "poison" } ] }
//
// A field is left out when it is 0, a named field ("type", "useType", "masteryType") when it is the default (an
// attack, a normal skill, no element) and "icon" when the HUD's rule picks the icon.
namespace Data::Skills
{
constexpr int SkillsFormatVersion = 1;

// Reads the entries into `skills`. An entry with a fatal problem is left out and its problem added to `issues`, with
// the field "skills[i].key"; unknown fields are warnings. `entries`, if given, gets each read skill's index in the
// file.
void ReadSkillsJson(std::string_view text, const std::string& source, std::vector<SkillDefinition>& skills,
                    std::vector<Items::ItemDataIssue>& issues, std::vector<size_t>* entries = nullptr);

// The file's text, the entries in their order.
std::string WriteSkillsJson(std::span<const SkillDefinition> skills);

// What the reader cannot see in one entry: a number or a name used twice, and a type, use type or element the file
// has no name for (as the Skill Editor can set it), all fatal. The problems name skills[i] by
// `entries` (the file's indices from ReadSkillsJson), or by their position in `skills` without them.
void ValidateSkills(std::span<const SkillDefinition> skills, std::span<const size_t> entries, const std::string& source,
                    std::vector<Items::ItemDataIssue>& issues);

// "skills[2].displayName", as the problems name a field of an entry.
std::string SkillField(size_t entry, std::string_view key);
} // namespace Data::Skills
