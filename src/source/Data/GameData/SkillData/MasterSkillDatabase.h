#pragma once

#include "Core/Globals/_enum.h"
#include "Data/GameData/SkillData/MasterSkillDefinition.h"

#include <array>
#include <span>
#include <vector>

// The master skills of Data/Skills/MasterSkills.json in memory (buffs design B18), looked up by skill number.
namespace Data::Skills
{
class MasterSkillDatabase
{
public:
    static MasterSkillDatabase& GetInstance();

    // Replaces all entries and resolves the attributes they raise.
    void Build(std::span<const MasterSkillDefinition> skills);

    // The entry of that skill, or nullptr.
    const MasterSkillDefinition* Find(int skill) const;
    // Like Find, but a skill without an entry reads as an empty one (no rank, brand or icon).
    const MasterSkillDefinition& Get(int skill) const
    {
        const MasterSkillDefinition* found = Find(skill);
        return found != nullptr ? *found : Empty;
    }

    const std::vector<MasterSkillDefinition>& GetAll() const
    {
        return m_skills;
    }

    // Whether a master skill raises the buff attribute at that index (BuffAttributes), resolved when the table builds.
    bool RaisesAttribute(int attribute) const
    {
        return attribute >= 0 && attribute < static_cast<int>(m_raised.size()) && m_raised[attribute];
    }

private:
    static constexpr int NoEntry = -1;

    MasterSkillDatabase();

    static const MasterSkillDefinition Empty;

    std::vector<MasterSkillDefinition> m_skills;
    // The index in m_skills by skill number, or NoEntry; up to the highest skill number of the entries.
    std::vector<int> m_indices;
    // By BuffAttributes index: whether a master skill raises it.
    std::array<bool, Buffs::BuffAttributes.size()> m_raised{};
};
} // namespace Data::Skills

#define g_MasterSkillDatabase Data::Skills::MasterSkillDatabase::GetInstance()
