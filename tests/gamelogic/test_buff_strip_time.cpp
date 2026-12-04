#include "App/stdafx.h"
#include <doctest.h>

#include "Data/GameConfig/GameConfig.h"
#include "Data/GameConfig/GameConfigConstants.h"
#include "Data/GameData/BuffData/BuffDefinition.h"
#include "GameLogic/Buffs/BuffStripTime.h"

using GameLogic::Buffs::BuffCountdownChoices;
using GameLogic::Buffs::BuffStripTime;
using GameLogic::Buffs::ComputeBuffStripTime;
using GameLogic::Buffs::FindBuffCountdownChoice;

TEST_CASE("A buff without a known time has no bar and no countdown (buffs design B5) [buffs]")
{
    CHECK(ComputeBuffStripTime(std::nullopt, std::nullopt, 10) == BuffStripTime{});
    CHECK(ComputeBuffStripTime(5000, std::nullopt, 10) == BuffStripTime{});
    // A full time of 0 is none either (the server sends no time for the buff).
    CHECK(ComputeBuffStripTime(0, 0, 10) == BuffStripTime{});
}

TEST_CASE("The bar empties with the time left, rounding up so it shows until the end (B4) [buffs]")
{
    CHECK(ComputeBuffStripTime(60000, 60000, 10).barPercent == 100);
    CHECK(ComputeBuffStripTime(30000, 60000, 10).barPercent == 50);
    CHECK(ComputeBuffStripTime(59999, 60000, 10).barPercent == 100);
    CHECK(ComputeBuffStripTime(1, 60000, 10).barPercent == 1);
    // Run out: no empty bar while the buff waits for the server to end it.
    CHECK(ComputeBuffStripTime(0, 60000, 10) == BuffStripTime{});
    // A time left past the full one (a clock step) is a full bar.
    CHECK(ComputeBuffStripTime(70000, 60000, 10).barPercent == 100);
    // A uint32 of seconds, OpenMU's longest time, doesn't overflow.
    constexpr std::uint64_t longest = 4294967295ull * 1000;
    CHECK(ComputeBuffStripTime(longest / 2, longest, 10).barPercent == 50);
}

TEST_CASE("The last seconds count down in whole seconds under the player's limit (B6, B14) [buffs]")
{
    CHECK_FALSE(ComputeBuffStripTime(10001, 60000, 10).countdownSeconds.has_value());
    CHECK(ComputeBuffStripTime(10000, 60000, 10).countdownSeconds == 10);
    CHECK(ComputeBuffStripTime(8200, 60000, 10).countdownSeconds == 9);
    CHECK(ComputeBuffStripTime(8000, 60000, 10).countdownSeconds == 8);
    CHECK(ComputeBuffStripTime(1, 60000, 10).countdownSeconds == 1);
    CHECK_FALSE(ComputeBuffStripTime(0, 60000, 10).countdownSeconds.has_value());
    // 0 turns it off.
    CHECK_FALSE(ComputeBuffStripTime(3000, 60000, 0).countdownSeconds.has_value());
    CHECK(ComputeBuffStripTime(30000, 60000, 30).countdownSeconds == 30);
    // A buff shorter than the limit counts down from its start.
    CHECK(ComputeBuffStripTime(5000, 5000, 10).countdownSeconds == 5);
}

TEST_CASE("The buff countdown limit stays between 0 and 30 s, 10 by default (B14) [buffs][config]")
{
    auto& config = GameConfig::GetInstance();
    const int previous = config.GetBuffCountdownSeconds();
    CHECK(CfgDefaults::CfgDefaultBuffCountdownSeconds == 10);

    config.SetBuffCountdownSeconds(-5);
    CHECK(config.GetBuffCountdownSeconds() == 0);
    config.SetBuffCountdownSeconds(90);
    CHECK(config.GetBuffCountdownSeconds() == 30);
    config.SetBuffCountdownSeconds(15);
    CHECK(config.GetBuffCountdownSeconds() == 15);

    config.SetBuffCountdownSeconds(previous);
}

TEST_CASE("The Buff countdown option shows the limit's choice, never Off while it counts down (B14) [buffs]")
{
    for (int index = 0; index < static_cast<int>(BuffCountdownChoices.size()); ++index)
    {
        CAPTURE(index);
        CHECK(FindBuffCountdownChoice(BuffCountdownChoices[index]) == index);
    }
    // Hand-edited values between two choices; 1 to 4 s show as the lowest limit.
    CHECK(BuffCountdownChoices[FindBuffCountdownChoice(1)] == 5);
    CHECK(BuffCountdownChoices[FindBuffCountdownChoice(4)] == 5);
    CHECK(BuffCountdownChoices[FindBuffCountdownChoice(12)] == 10);
    CHECK(BuffCountdownChoices[FindBuffCountdownChoice(29)] == 25);
    CHECK(FindBuffCountdownChoice(-1) == 0);
}

TEST_CASE("A buff whose showTime is false has no bar, countdown or time line, even with a sent time [buffs]")
{
    using GameLogic::Buffs::ComputeShownBuffTime;

    Data::Buffs::BuffDefinition definition;
    CHECK(GameLogic::Buffs::ShowsBuffTime(&definition));
    const BuffStripTime shown = ComputeShownBuffTime(&definition, 8000, 8000, 10);
    CHECK(shown.barPercent == 100);
    CHECK(shown.countdownSeconds == 8);

    definition.showTime = false;
    CHECK_FALSE(GameLogic::Buffs::ShowsBuffTime(&definition));
    CHECK(ComputeShownBuffTime(&definition, 8000, 8000, 10) == BuffStripTime{});

    // A buff Buffs.json has no entry for shows its time.
    CHECK(GameLogic::Buffs::ShowsBuffTime(nullptr));
    CHECK(ComputeShownBuffTime(nullptr, 8000, 8000, 10) == shown);
}
