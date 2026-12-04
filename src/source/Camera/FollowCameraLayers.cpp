#include "stdafx.h"

#include "Camera/FollowCameraLayers.h"

#include <utility>
#include <vector>

namespace Camera
{
namespace
{
using Entry = std::pair<int, FollowCameraLayer>;

// Filled by static initialisers of other files, so it is made on first use.
std::vector<Entry>& Layers()
{
    static std::vector<Entry> layers;
    return layers;
}
} // namespace

int AddFollowCameraLayer(FollowCameraLayer layer)
{
    static int lastId = 0;
    Layers().emplace_back(++lastId, layer);
    return lastId;
}

void RemoveFollowCameraLayer(int id)
{
    std::erase_if(Layers(), [id](const Entry& entry) { return entry.first == id; });
}

bool ApplyFollowCameraLayers(FollowCameraView& view)
{
    for (const auto& [id, layer] : Layers())
    {
        if (layer != nullptr && layer(view))
            return true;
    }
    return false;
}
} // namespace Camera
