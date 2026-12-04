#include "stdafx.h"

#include "Engine/Object/ItemTooltipLayers.h"

#include <utility>

namespace Engine::Items
{
namespace
{
using Entry = std::pair<int, TooltipLinesLayer>;

// Filled by static initialisers of other files, so it is made on first use.
std::vector<Entry>& Layers()
{
    static std::vector<Entry> layers;
    return layers;
}
} // namespace

int AddTooltipLinesLayer(TooltipLinesLayer layer)
{
    static int lastId = 0;
    Layers().emplace_back(++lastId, layer);
    return lastId;
}

void RemoveTooltipLinesLayer(int id)
{
    std::erase_if(Layers(), [id](const Entry& entry) { return entry.first == id; });
}

std::vector<ItemTooltipLine> LayerTooltipLines(const ITEM& item)
{
    std::vector<ItemTooltipLine> lines;
    for (const auto& [id, layer] : Layers())
    {
        layer(item, lines);
    }
    return lines;
}
} // namespace Engine::Items
