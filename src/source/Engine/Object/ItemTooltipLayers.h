#pragma once

#include "Engine/Object/ZzzInventory.h"

#include <vector>

// A place to say more in an item's information tooltip than the item data knows, for servers which tell the client
// more about an item, without editing the tooltip itself.
namespace Engine::Items
{
// Adds its lines for `item` to `lines`: a text of "\n" is a blank line. Called whenever the tooltip is built, which is
// every frame it shows, so it must be cheap.
using TooltipLinesLayer = void (*)(const ITEM& item, std::vector<ItemTooltipLine>& lines);

// The lines of all layers come after the expiry lines and before the set and socket lines, in the order the layers
// were added; no more than MaxItemLayerRows of them. A layer must not add or remove layers while it is called.
// Returns the number to remove it with.
int AddTooltipLinesLayer(TooltipLinesLayer layer);
void RemoveTooltipLinesLayer(int id);

std::vector<ItemTooltipLine> LayerTooltipLines(const ITEM& item);
} // namespace Engine::Items
