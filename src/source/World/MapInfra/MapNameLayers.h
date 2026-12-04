#pragma once

// A place for servers with maps of their own (a map number the game does not know) to give them a name, without
// editing CMapManager::FindMapName. The game's own names come first: a layer is asked only for a map without one.
namespace World::MapInfra
{
// Returns the map's name in the interface's language, or null when this layer does not know the map. The text must
// stay valid after the call (a literal, or a string the layer keeps).
using MapNameLayer = const wchar_t* (*)(int mapId);

// Layers are asked in the order they were added; the first name wins. Returns the number to remove it with.
int AddMapNameLayer(MapNameLayer layer);
void RemoveMapNameLayer(int id);

// The first layer's name for this map, or null.
const wchar_t* FindLayerMapName(int mapId);
} // namespace World::MapInfra
