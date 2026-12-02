#include "stdafx.h"

#include "SkillReferences.h"

#include "Data/GameData/BuffData/BuffsJson.h"
#include "Data/GameData/ItemData/ItemDescriptionPlaceholders.h"
#include "Data/GameData/ItemData/ItemTooltipLines.h"

namespace Data::Skills
{
namespace
{
std::string NoSkill(int skill)
{
    return std::to_string(skill) + " is no skill of Data/Skills/Skills.json";
}
} // namespace

void ValidateItemSkills(std::span<const Items::ItemDefinition> items, const SkillExists& isSkill,
                        std::vector<Items::ItemDataIssue>& issues)
{
    for (const Items::ItemDefinition& item : items)
    {
        if (!item.Exists())
        {
            continue;
        }
        const auto addError = [&](const std::string& field, const std::string& message)
        { issues.push_back({Items::ItemDataIssueSeverity::Error, "", item.group, item.number, field, message}); };
        if (item.skill != 0 && !isSkill(item.skill))
        {
            addError("skill", NoSkill(item.skill) + ": the item gives none");
        }
        for (const Items::TooltipLineOf& line : Items::TooltipLinesOf(item))
        {
            for (const auto& [placeholder, value] : line.line->values)
            {
                const std::optional<Items::GameDataValue> data = Items::ReadGameDataValue(value);
                if (data && data->kind != Items::GameDataValueKind::MonsterName && !isSkill(data->number))
                {
                    addError(line.field + ".values." + placeholder,
                             NoSkill(data->number) + ": the line shows it as written");
                }
            }
        }
    }
}

void ValidateBuffCancelSkills(std::span<const Buffs::BuffDefinition> buffs, const SkillExists& isSkill,
                              const std::string& source, std::vector<Items::ItemDataIssue>& issues)
{
    for (size_t position = 0; position < buffs.size(); ++position)
    {
        const int skill = buffs[position].cancelSkill;
        if (skill != 0 && !isSkill(skill))
        {
            issues.push_back({Items::ItemDataIssueSeverity::Error, source, Items::ItemDataIssue::NoItem,
                              Items::ItemDataIssue::NoItem, Buffs::BuffField(position, "cancelSkill"),
                              NoSkill(skill) + ": a right-click cancels nothing"});
        }
    }
}
} // namespace Data::Skills
