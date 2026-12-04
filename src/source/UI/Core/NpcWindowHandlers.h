#pragma once

// A place for a layer to open a window of its own when an NPC's window is opened, without editing ReceiveTalk.
namespace UI::NpcWindowHandlers
{
// Asked with the window number the server sent, after the other windows were closed. Returns true when it took the
// window: the game then opens none of its own, and the layer closes the NPC (the close NPC request) when it is done.
using Handler = bool (*)(int window);

// Handlers are asked in the order they were added; the first one which returns true wins. A handler must not add or
// remove handlers while it is called. Returns the number to remove it with.
int Add(Handler handler);
void Remove(int id);

bool Handle(int window);
} // namespace UI::NpcWindowHandlers
