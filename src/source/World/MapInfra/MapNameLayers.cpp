#include "stdafx.h"

#include "World/MapInfra/MapNameLayers.h"

#include <utility>
#include <vector>

namespace World::MapInfra
{
namespace
{
using Entry = std::pair<int, MapNameLayer>;

// Filled by static initialisers of other files, so it is made on first use.
std::vector<Entry>& Layers()
{
    static std::vector<Entry> layers;
    return layers;
}
} // namespace

int AddMapNameLayer(MapNameLayer layer)
{
    static int lastId = 0;
    Layers().emplace_back(++lastId, layer);
    return lastId;
}

void RemoveMapNameLayer(int id)
{
    std::erase_if(Layers(), [id](const Entry& entry) { return entry.first == id; });
}

const wchar_t* FindLayerMapName(int mapId)
{
    for (const auto& [id, layer] : Layers())
    {
        if (layer == nullptr)
            continue;
        if (const wchar_t* name = layer(mapId))
            return name;
    }
    return nullptr;
}
} // namespace World::MapInfra
