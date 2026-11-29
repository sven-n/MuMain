#include "stdafx.h"

#include "doctest.h"

#include "UI/Core/NpcWindowHandlers.h"

namespace
{
int asked = 0;
}

TEST_CASE("no handler leaves the NPC window to the game")
{
    CHECK_FALSE(UI::NpcWindowHandlers::Handle(9));
}

TEST_CASE("the first handler which takes the window wins, and a removed one is not asked")
{
    asked = 0;
    const int first = UI::NpcWindowHandlers::Add([](int window) { return window == 9; });
    const int second = UI::NpcWindowHandlers::Add(
        [](int)
        {
            ++asked;
            return true;
        });

    CHECK(UI::NpcWindowHandlers::Handle(9));
    CHECK(asked == 0);
    CHECK(UI::NpcWindowHandlers::Handle(3));
    CHECK(asked == 1);

    UI::NpcWindowHandlers::Remove(second);
    CHECK_FALSE(UI::NpcWindowHandlers::Handle(3));
    UI::NpcWindowHandlers::Remove(first);
    CHECK_FALSE(UI::NpcWindowHandlers::Handle(9));
}
