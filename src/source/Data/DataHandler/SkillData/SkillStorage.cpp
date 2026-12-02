#include "stdafx.h"

#include "SkillStorage.h"

#include "Core/Utilities/Log/MuLogger.h"
#include "Data/DataHandler/DataIssueReport.h"
#include "Data/DataHandler/TextFile.h"
#include "Data/DataHandler/BuffData/BuffStorage.h"
#include "Data/GameData/BuffData/BuffDatabase.h"
#include "Data/GameData/ItemData/ItemDatabase.h"
#include "Data/GameData/SkillData/SkillDatabase.h"
#include "Data/GameData/SkillData/SkillReferences.h"
#include "Data/GameData/SkillData/SkillsJson.h"
#include "I18N/All.h"

#include <algorithm>
#include <chrono>

namespace Data::Skills
{
namespace
{
constexpr const char* SkillsFile = "Data/Skills/Skills.json";
constexpr std::string_view SkillsLabel = "Skills";
constexpr std::string_view SkillsName = "skills";

void OnLocaleChanged(void* /*context*/) noexcept
{
    g_SkillDatabase.SetDisplayLocale(I18N::GetCurrentLocale());
}

void FollowLocaleChanges()
{
    static bool registered = false;
    if (registered)
    {
        return;
    }
    I18N::RegisterLocaleObserver(&OnLocaleChanged, nullptr);
    registered = true;
}
} // namespace

std::filesystem::path GetSkillsFile()
{
    return SkillsFile;
}

SkillsLoadResult LoadSkillsFile(const std::filesystem::path& file)
{
    SkillsLoadResult result;
    const std::string source = file.generic_string();
    const std::optional<std::string> text = ReadTextFile(file);
    if (!text)
    {
        result.issues.push_back({Items::ItemDataIssueSeverity::Fatal, source, Items::ItemDataIssue::NoItem,
                                 Items::ItemDataIssue::NoItem, "", "could not be read"});
        return result;
    }
    std::vector<size_t> entries;
    ReadSkillsJson(*text, source, result.skills, result.issues, &entries);
    ValidateSkills(result.skills, entries, source, result.issues);
    ValidateSkillsForGame(result.skills, entries, I18N::GetAvailableLocales(), source, result.issues);
    return result;
}

void ValidateSkillsForGame(std::span<const SkillDefinition> skills, std::span<const size_t> entries,
                           std::span<const char* const> uiLocales, const std::string& source,
                           std::vector<Items::ItemDataIssue>& issues)
{
    for (size_t position = 0; position < skills.size(); ++position)
    {
        const size_t entry = position < entries.size() ? entries[position] : position;
        for (const auto& [locale, name] : skills[position].displayName.GetTranslations())
        {
            if (std::none_of(uiLocales.begin(), uiLocales.end(),
                             [&](const char* uiLocale) { return locale == uiLocale; }))
            {
                issues.push_back({Items::ItemDataIssueSeverity::Warning, source, Items::ItemDataIssue::NoItem,
                                  Items::ItemDataIssue::NoItem, SkillField(entry, "displayName"),
                                  "the " + locale + " text is never shown: the game has no texts in that language"});
            }
        }
    }
}

bool LoadSkills(std::string& errorMessage)
{
    const auto loadStart = std::chrono::steady_clock::now();
    const SkillsLoadResult result = LoadSkillsFile(GetSkillsFile());
    LogDataIssues(SkillsLabel, result.issues);
    if (Items::HasFatal(result.issues))
    {
        errorMessage = DescribeFatalIssues(SkillsName, GetSkillsFile(), result.issues);
        return false;
    }
    g_SkillDatabase.Build(result.skills, I18N::GetCurrentLocale());
    FollowLocaleChanges();
    // The items and the buffs load before the skills.
    std::vector<Items::ItemDataIssue> references;
    const SkillExists isSkill = [](int skill) { return g_SkillDatabase.Has(skill); };
    ValidateItemSkills(g_ItemDatabase.GetAllSlots(), isSkill, references);
    ValidateBuffCancelSkills(g_BuffDatabase.GetAll(), isSkill, Buffs::GetBuffsFile().generic_string(), references);
    LogDataIssues(SkillsLabel, references);
    const std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - loadStart;
    MU_LOG_INFO(mu::log::Get("data"), "Loaded {} skills from {} in {:.1f} ms", result.skills.size(),
                GetSkillsFile().generic_string(), elapsed.count());
    return true;
}

bool SaveSkills(std::string& errorMessage)
{
    const std::vector<SkillDefinition> skills = g_SkillDatabase.GetDefinitions();
    std::vector<Items::ItemDataIssue> issues;
    ValidateSkills(skills, {}, GetSkillsFile().generic_string(), issues);
    if (Items::HasFatal(issues))
    {
        errorMessage = DescribeFatalIssues(SkillsName, GetSkillsFile(), issues);
        return false;
    }
    return WriteTextFile(GetSkillsFile(), WriteSkillsJson(skills), errorMessage);
}
} // namespace Data::Skills
