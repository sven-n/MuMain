#pragma once

#include "Data/GameData/SkillData/SkillDatabase.h"

#include <span>
#include <utility>
#include <vector>

// A skill table of the test's own (g_SkillDatabase) with `count` empty rows; the previous table is back when the scope
// goes.
class SkillTableScope
{
public:
    // As many rows as the original skill files had.
    static constexpr int DefaultRows = 650;

    explicit SkillTableScope(int count = DefaultRows)
        : m_previous(g_SkillDatabase.Replace(std::vector<SKILL_ATTRIBUTE>(static_cast<size_t>(count))))
    {
    }

    ~SkillTableScope()
    {
        g_SkillDatabase.Replace(std::move(m_previous));
    }

    SkillTableScope(const SkillTableScope&) = delete;
    SkillTableScope& operator=(const SkillTableScope&) = delete;

    SKILL_ATTRIBUTE& operator[](int skill)
    {
        return g_SkillDatabase.GetRows()[static_cast<size_t>(skill)];
    }

private:
    std::vector<SKILL_ATTRIBUTE> m_previous;
};
