#pragma once

typedef struct tagITEM ITEM;

namespace UI::Inventory
{
// Whether dropping `jewel` (a jewel, refining stone or lucky item potion) on `item` uses it on the item, with the
// original client's checks. Both the drop preview and the release decide by it, so a green cell is a drop that acts.
bool JewelAppliesTo(const ITEM* jewel, const ITEM* item);

// A Jewel of Bless on a worn Horn of Fenrir, which asks to repair it.
bool IsFenrirHornRepair(const ITEM* jewel, const ITEM* item);

// What the drop preview shows on one cell under the held item.
struct DropCell
{
    bool boxOffGrid;   // part of the held item's box hangs off the grid
    bool gridRefuses;  // the window refuses the item (the mix and lucky item windows tint it red)
    bool occupied;     // another item lies on the cell
    bool dropActsOnIt; // releasing here uses the held item on, or stacks it onto, the item on this cell
};

// The cell's drop class: "drop-invalid", "drop-valid", "drop-blocked" or "drop-free".
const char* DropPreviewClass(const DropCell& cell);
} // namespace UI::Inventory
