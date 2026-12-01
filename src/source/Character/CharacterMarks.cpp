#include "stdafx.h"

#include "Character/CharacterMarks.h"

#include <utility>
#include <vector>

namespace Engine::Characters
{
namespace
{
using Entry = std::pair<int, MarkLayer>;

// Filled by static initialisers of other files, so it is made on first use.
std::vector<Entry>& Layers()
{
    static std::vector<Entry> layers;
    return layers;
}
} // namespace

int AddMarkLayer(const MarkLayer& layer)
{
    static int lastId = 0;
    Layers().emplace_back(++lastId, layer);
    return lastId;
}

void RemoveMarkLayer(int id)
{
    std::erase_if(Layers(), [id](const Entry& entry) { return entry.first == id; });
}

void UpdateMarks(CHARACTER& character)
{
    for (const auto& [id, layer] : Layers())
    {
        if (layer.update != nullptr)
            layer.update(character);
    }
}

void RenderMarks(const CHARACTER& character)
{
    for (const auto& [id, layer] : Layers())
    {
        if (layer.render != nullptr)
            layer.render(character);
    }
}
} // namespace Engine::Characters
