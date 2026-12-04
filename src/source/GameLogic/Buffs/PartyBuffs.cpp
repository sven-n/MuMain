#include "stdafx.h"

#include "GameLogic/Buffs/PartyBuffs.h"

#include "Data/GameData/BuffData/BuffDatabase.h"

#include <algorithm>
#include <limits>
#include <span>

namespace GameLogic::Buffs
{
namespace
{
// The two families' buff numbers, looked up by name once per loaded buff table, not every frame (coding rules,
// section 12): the helpers run for every character each frame.
struct PartyFamilies
{
    unsigned generation = std::numeric_limits<unsigned>::max();
    std::span<const int> increaseHealth;
    std::span<const int> increaseBlock;
};

const PartyFamilies& Families()
{
    static PartyFamilies families;
    if (families.generation != g_BuffDatabase.GetGeneration())
    {
        families.generation = g_BuffDatabase.GetGeneration();
        families.increaseHealth = g_BuffDatabase.FindFamily("increaseHealth");
        families.increaseBlock = g_BuffDatabase.FindFamily("increaseBlock");
    }
    return families;
}

bool IsIn(std::span<const int> family, int buffNumber)
{
    return std::find(family.begin(), family.end(), buffNumber) != family.end();
}

bool HasAny(const OBJECT* object, std::span<const int> family)
{
    return std::any_of(family.begin(), family.end(),
                       [object](int number) { return object->m_BuffMap.isBuff(static_cast<eBuffState>(number)); });
}
} // namespace

bool IsIncreaseHealth(int buffNumber)
{
    return IsIn(Families().increaseHealth, buffNumber);
}

bool IsIncreaseBlock(int buffNumber)
{
    return IsIn(Families().increaseBlock, buffNumber);
}

bool HasIncreaseHealth(const OBJECT* object)
{
    return HasAny(object, Families().increaseHealth);
}

bool HasIncreaseBlock(const OBJECT* object)
{
    return HasAny(object, Families().increaseBlock);
}
} // namespace GameLogic::Buffs
