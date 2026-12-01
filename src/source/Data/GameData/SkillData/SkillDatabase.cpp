#include "stdafx.h"

#include "SkillDatabase.h"

#include <utility>

namespace Data::Skills
{
const SKILL_ATTRIBUTE SkillDatabase::EmptyRow{};

SkillDatabase& SkillDatabase::GetInstance()
{
    static SkillDatabase instance;
    return instance;
}

std::vector<SKILL_ATTRIBUTE> SkillDatabase::Replace(std::vector<SKILL_ATTRIBUTE> rows)
{
    std::swap(m_rows, rows);
    return rows;
}
} // namespace Data::Skills
