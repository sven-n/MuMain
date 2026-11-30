#pragma once

namespace GameLogic::Items
{
// An item the trade partner offers, as the trade change warning reads it. Named fields, so the level and the
// excellent flags can't be swapped at the call.
struct TradeWarningItem
{
    int type = -1;
    int level = 0;
    int excellentFlags = 0;
};

// Whether the trade window remembers an item the partner offers, so that it can warn when the partner takes it out
// and puts in a worse copy (CTrade::BackUpYourInven, CTrade::AlertYourTradeInven). The list:
// - the pets (13,0) to (13,4), up to the Dark Horse, and the Horn of Fenrir (13,37);
// - the Jewels of Bless, Soul, Life, Guardian and Chaos, and every packed jewel or stone (12,30 to 12,31 and
//   12,136 to 12,143);
// - the wings (12,0) to (12,6) and (12,36) to (12,43), the capes (12,49) and (12,50), and the Cape of Lord (13,30);
// - weapons and armor from +5;
// - anything with excellent options.
// Not remembered: single Jewels of Creation and Harmony, Gemstones and refine stones, the small wings (12,130 to
// 12,135), the Dark Raven (13,5), the pets after the Cape of Lord other than the Fenrir, potions, boxes and tickets.
[[nodiscard]] bool IsTrackedForTradeChangeWarning(const TradeWarningItem& item);
} // namespace GameLogic::Items
