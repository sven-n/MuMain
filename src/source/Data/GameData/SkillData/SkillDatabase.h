#pragma once

#include "Data/GameData/SkillData/SkillNumber.h"
#include "Data/GameData/SkillData/SkillStructs.h"

#include <span>
#include <vector>

namespace Data::Skills
{
// The skill table in memory: one row per skill number, as many rows as the skill data has. Lookups index the table by
// skill number, so they cost the same as reading an array.
class SkillDatabase
{
public:
    static SkillDatabase& GetInstance();

    // The row of that skill number, or nullptr past the end of the table.
    const SKILL_ATTRIBUTE* Find(int skill) const
    {
        return skill >= 0 && skill < Count() ? &m_rows[skill] : nullptr;
    }

    // Like Find, but a number past the end reads as an empty row (no name, every field zero).
    const SKILL_ATTRIBUTE& Get(int skill) const
    {
        const SKILL_ATTRIBUTE* row = Find(skill);
        return row != nullptr ? *row : EmptyRow;
    }

    int Count() const
    {
        return static_cast<int>(m_rows.size());
    }

    // For the loader and the skill editor, which change rows in place.
    std::span<SKILL_ATTRIBUTE> GetRows()
    {
        return m_rows;
    }

    // Replaces the table with rows numbered from 0 and returns the previous one.
    std::vector<SKILL_ATTRIBUTE> Replace(std::vector<SKILL_ATTRIBUTE> rows);

private:
    static const SKILL_ATTRIBUTE EmptyRow;

    std::vector<SKILL_ATTRIBUTE> m_rows;
};
} // namespace Data::Skills

#define g_SkillDatabase Data::Skills::SkillDatabase::GetInstance()
