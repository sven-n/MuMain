#include "stdafx.h"

#include "UI/Core/NpcWindowHandlers.h"

#include <utility>
#include <vector>

namespace UI::NpcWindowHandlers
{
namespace
{
using Entry = std::pair<int, Handler>;

// Filled by static initialisers of other files, so it is made on first use.
std::vector<Entry>& Handlers()
{
    static std::vector<Entry> handlers;
    return handlers;
}
} // namespace

int Add(Handler handler)
{
    static int lastId = 0;
    Handlers().emplace_back(++lastId, handler);
    return lastId;
}

void Remove(int id)
{
    std::erase_if(Handlers(), [id](const Entry& entry) { return entry.first == id; });
}

bool Handle(int window)
{
    for (const auto& [id, handler] : Handlers())
    {
        if (handler != nullptr && handler(window))
            return true;
    }
    return false;
}
} // namespace UI::NpcWindowHandlers
