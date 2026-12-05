#include "stdafx.h"

#include "GameLogic/Combat/PlayerTargetRules.h"

#include <utility>
#include <vector>

namespace GameLogic::Combat
{
namespace
{
using Entry = std::pair<int, PlayerTargetRule>;

// Filled by static initialisers of other files, so it is made on first use.
std::vector<Entry>& Rules()
{
    static std::vector<Entry> rules;
    return rules;
}
} // namespace

int AddPlayerTargetRule(PlayerTargetRule rule)
{
    static int lastId = 0;
    Rules().emplace_back(++lastId, rule);
    return lastId;
}

void RemovePlayerTargetRule(int id)
{
    std::erase_if(Rules(), [id](const Entry& entry) { return entry.first == id; });
}

bool IsPlayerTargetByRule(const CHARACTER& target)
{
    for (const auto& [id, rule] : Rules())
    {
        if (rule != nullptr && rule(target))
            return true;
    }
    return false;
}
} // namespace GameLogic::Combat
