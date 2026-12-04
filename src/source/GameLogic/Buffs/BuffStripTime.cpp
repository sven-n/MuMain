#include "stdafx.h"

#include "GameLogic/Buffs/BuffStripTime.h"

#include "Data/GameData/BuffData/BuffDefinition.h"

#include <algorithm>

namespace GameLogic::Buffs
{
namespace
{
constexpr std::uint64_t MillisecondsPerSecond = 1000;
constexpr std::uint64_t FullPercent = 100;

std::uint64_t DivideRoundingUp(std::uint64_t value, std::uint64_t divisor)
{
    return value / divisor + (value % divisor != 0 ? 1 : 0);
}
} // namespace

BuffStripTime ComputeBuffStripTime(std::optional<std::uint64_t> remainingMilliseconds,
                                   std::optional<std::uint64_t> fullMilliseconds, int countdownLimitSeconds)
{
    BuffStripTime time;
    if (!remainingMilliseconds.has_value() || !fullMilliseconds.has_value() || *fullMilliseconds == 0)
    {
        return time;
    }
    const std::uint64_t remaining = std::min(*remainingMilliseconds, *fullMilliseconds);
    if (remaining == 0)
    {
        // Run out: the buff waits for the server to end it, with nothing left to show.
        return time;
    }
    // remaining * 100 can't pass a uint64: the store keeps up to a uint32 of seconds in milliseconds.
    time.barPercent = static_cast<int>(DivideRoundingUp(remaining * FullPercent, *fullMilliseconds));

    if (countdownLimitSeconds > 0 &&
        remaining <= static_cast<std::uint64_t>(countdownLimitSeconds) * MillisecondsPerSecond)
    {
        time.countdownSeconds = static_cast<int>(DivideRoundingUp(remaining, MillisecondsPerSecond));
    }
    return time;
}

bool ShowsBuffTime(const Data::Buffs::BuffDefinition* definition)
{
    return definition == nullptr || definition->showTime;
}

BuffStripTime ComputeShownBuffTime(const Data::Buffs::BuffDefinition* definition,
                                   std::optional<std::uint64_t> remainingMilliseconds,
                                   std::optional<std::uint64_t> fullMilliseconds, int countdownLimitSeconds)
{
    if (!ShowsBuffTime(definition))
    {
        return {};
    }
    return ComputeBuffStripTime(remainingMilliseconds, fullMilliseconds, countdownLimitSeconds);
}

int FindBuffCountdownChoice(int seconds)
{
    if (seconds <= 0)
    {
        return 0;
    }
    int found = 1;
    for (int index = 1; index < static_cast<int>(BuffCountdownChoices.size()); ++index)
    {
        if (BuffCountdownChoices[index] <= seconds)
        {
            found = index;
        }
    }
    return found;
}
} // namespace GameLogic::Buffs
