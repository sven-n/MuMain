#include "TradeChangeWarning.h"

#include "Core/Platform/WinCompat.h" // the Win32 scalar types _enum.h and _define.h use
#include "Core/Globals/_enum.h"

namespace GameLogic::Items
{
namespace
{
// The packed jewels and stones (COMGEM::Check_Jewel_Com).
bool IsPackedJewel(int itemType)
{
    switch (itemType)
    {
    case ITEM_PACKED_JEWEL_OF_BLESS:
    case ITEM_PACKED_JEWEL_OF_SOUL:
    case ITEM_PACKED_JEWEL_OF_LIFE:
    case ITEM_PACKED_JEWEL_OF_CREATION:
    case ITEM_PACKED_JEWEL_OF_GUARDIAN:
    case ITEM_PACKED_GEMSTONE:
    case ITEM_PACKED_JEWEL_OF_HARMONY:
    case ITEM_PACKED_JEWEL_OF_CHAOS:
    case ITEM_PACKED_LOWER_REFINE_STONE:
    case ITEM_PACKED_HIGHER_REFINE_STONE:
        return true;
    default:
        return false;
    }
}

// The pets up to the Dark Horse, and the Horn of Fenrir: a lower durability is a real downgrade for them.
bool IsTrackedPet(int type)
{
    return (type >= ITEM_HELPER && type <= ITEM_DARK_HORSE_ITEM) || type == ITEM_HORN_OF_FENRIR;
}

bool IsTrackedJewel(int type)
{
    switch (type)
    {
    case ITEM_JEWEL_OF_BLESS:
    case ITEM_JEWEL_OF_SOUL:
    case ITEM_JEWEL_OF_LIFE:
    case ITEM_JEWEL_OF_GUARDIAN:
    case ITEM_JEWEL_OF_CHAOS:
        return true;
    default:
        return IsPackedJewel(type);
    }
}

bool IsTrackedWingOrCape(int type)
{
    return (type >= ITEM_WING && type <= ITEM_WINGS_OF_DARKNESS) ||
           (type >= ITEM_WING_OF_STORM && type <= ITEM_WING_OF_DIMENSION) ||
           (type >= ITEM_CAPE_OF_FIGHTER && type <= ITEM_CAPE_OF_OVERRULE) || type == ITEM_CAPE_OF_LORD;
}
} // namespace

bool IsTrackedForTradeChangeWarning(const TradeWarningItem& item)
{
    const bool upgradedGear = item.level > 4 && item.type < ITEM_WING;
    return IsTrackedPet(item.type) || IsTrackedJewel(item.type) || IsTrackedWingOrCape(item.type) || upgradedGear ||
           item.excellentFlags > 0;
}
} // namespace GameLogic::Items
