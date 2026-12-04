#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace Data::Buffs
{
struct BuffDefinition;
}

// What a buff icon on the strip shows of its time (buffs design B4 to B6): the bar under it and, in the last seconds,
// the whole seconds left on it.
namespace GameLogic::Buffs
{
struct BuffStripTime
{
    // How full the bar is, in whole percent (100 at the start, 1 in its last part); none for a buff without a known
    // time (B5) and for one whose time has run out, so no empty bar stays until the server ends it.
    std::optional<int> barPercent;
    // The whole seconds left (8, 7, 6 ...) under the countdown limit; none above it or when the limit is 0 (B6).
    std::optional<int> countdownSeconds;

    bool operator==(const BuffStripTime&) const = default;
};

// From the time store's full and remaining milliseconds (BuffTimeControl), none of either for a buff without a time,
// and the countdown limit the player picks (B14, [UI] BuffCountdownSeconds; 0 turns the countdown off).
// The percent and the seconds round up, so a bar or a countdown shows until the time has run out.
BuffStripTime ComputeBuffStripTime(std::optional<std::uint64_t> remainingMilliseconds,
                                   std::optional<std::uint64_t> fullMilliseconds, int countdownLimitSeconds);

// Whether the player sees the time of a buff, on the strip and in its tooltip: its entry's `showTime` (Buffs.json); a
// buff without an entry shows it.
bool ShowsBuffTime(const Data::Buffs::BuffDefinition* definition);

// ComputeBuffStripTime, but none for a buff whose entry hides its time, as for one without a time.
BuffStripTime ComputeShownBuffTime(const Data::Buffs::BuffDefinition* definition,
                                   std::optional<std::uint64_t> remainingMilliseconds,
                                   std::optional<std::uint64_t> fullMilliseconds, int countdownLimitSeconds);

// The Buff countdown option's choices in seconds ([UI] BuffCountdownSeconds, 0 to 30, B14); 0 is "Off".
inline constexpr std::array<int, 7> BuffCountdownChoices = {0, 5, 10, 15, 20, 25, 30};

// The choice shown for a limit: the highest one not above it, and never "Off" while the countdown runs (a hand-edited
// 3 s shows as 5 s).
int FindBuffCountdownChoice(int seconds);
} // namespace GameLogic::Buffs
