#include "doctest.h"

#include "stdafx.h"

#include "Character/CharacterMarks.h"
#include "Engine/Object/w_CharacterInfo.h"

#include <memory>
#include <vector>

using namespace Engine::Characters;

namespace
{
std::vector<int> g_calls;

void UpdateFirst(CHARACTER&)
{
    g_calls.push_back(1);
}

void RenderFirst(const CHARACTER&)
{
    g_calls.push_back(2);
}

void UpdateSecond(CHARACTER&)
{
    g_calls.push_back(3);
}
} // namespace

TEST_CASE("Character mark layers are called in the order they were added, until removed [render]")
{
    const auto character = std::make_unique<CHARACTER>();
    g_calls.clear();

    const int first = AddMarkLayer({.update = &UpdateFirst, .render = &RenderFirst});
    const int second = AddMarkLayer({.update = &UpdateSecond});

    UpdateMarks(*character);
    RenderMarks(*character);
    CHECK(g_calls == std::vector<int>{1, 3, 2});

    RemoveMarkLayer(first);
    g_calls.clear();
    UpdateMarks(*character);
    RenderMarks(*character);
    CHECK(g_calls == std::vector<int>{3});

    RemoveMarkLayer(second);
    g_calls.clear();
    UpdateMarks(*character);
    RenderMarks(*character);
    CHECK(g_calls.empty());
}
