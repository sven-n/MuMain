#pragma once

#include "Data/GameData/ItemData/ItemDataIssue.h"
#include "Data/GameData/SkillData/SkillDefinition.h"

#include <filesystem>
#include <span>
#include <string>
#include <vector>

// Reads and writes Data/Skills/Skills.json and keeps the skill table (g_SkillDatabase) in step
// with it.
namespace Data::Skills
{
// "Data/Skills/Skills.json", from the game folder.
std::filesystem::path GetSkillsFile();

struct SkillsLoadResult
{
    std::vector<SkillDefinition> skills;
    std::vector<Items::ItemDataIssue> issues;
};

// Reads the file as the game does: the entries and every problem of the file and its checks (ValidateSkills,
// ValidateSkillsForGame).
SkillsLoadResult LoadSkillsFile(const std::filesystem::path& file);

// A text in a language that is not one of `uiLocales` (I18N::GetAvailableLocales), as a warning: it never shows.
// `entries` as for ValidateSkills.
void ValidateSkillsForGame(std::span<const SkillDefinition> skills, std::span<const size_t> entries,
                           std::span<const char* const> uiLocales, const std::string& source,
                           std::vector<Items::ItemDataIssue>& issues);

// At start: the file into the table in the display language, its problems logged; the table follows later language
// changes. False, with the table left as it was and `errorMessage` describing them, on fatal ones.
bool LoadSkills(std::string& errorMessage);

// The skill editor's Save: the table as it is now into the file. False, with `errorMessage`, when it can't be written.
bool SaveSkills(std::string& errorMessage);
} // namespace Data::Skills
