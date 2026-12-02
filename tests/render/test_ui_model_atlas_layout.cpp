#include "Render/Renderer/UiModelAtlasLayout.h"

#include <doctest.h>
#include <glm/glm.hpp>

#include <vector>

using namespace Render::UiModelAtlas;

namespace
{
bool Overlap(const PixelRect& a, const PixelRect& b)
{
    // With the gutter: touching cells count as overlapping.
    const auto right = [](const PixelRect& r) { return r.x + static_cast<std::int32_t>(r.width + Gutter); };
    const auto bottom = [](const PixelRect& r) { return r.y + static_cast<std::int32_t>(r.height + Gutter); };
    return a.x < right(b) && b.x < right(a) && a.y < bottom(b) && b.y < bottom(a);
}
} // namespace

TEST_CASE("a model's bounds are its rectangle grown by half its larger side [render][ui_model_atlas]")
{
    CHECK(ModelBounds(100.0f, 50.0f, 40.0f, 20.0f) == PixelRect{80, 30, 80, 60});
    CHECK(ModelBounds(10.25f, 10.75f, 10.0f, 10.0f) == PixelRect{5, 5, 21, 21});
}

TEST_CASE("cells never overlap, keep a gutter and stay inside the atlas [render][ui_model_atlas]")
{
    Layout layout;
    layout.Reset(MinSize);
    std::vector<PixelRect> cells;
    for (int i = 0; i < 200; ++i)
    {
        const std::uint32_t width = 20u + static_cast<std::uint32_t>(i * 7 % 50);
        const std::uint32_t height = 20u + static_cast<std::uint32_t>(i * 13 % 40);
        if (const std::optional<PixelRect> cell = layout.Place(width, height))
        {
            CHECK(cell->width == width);
            CHECK(cell->height == height);
            CHECK(cell->x >= 0);
            CHECK(cell->y >= 0);
            CHECK(cell->x + static_cast<std::int32_t>(width) <= static_cast<std::int32_t>(MinSize));
            CHECK(cell->y + static_cast<std::int32_t>(height) <= static_cast<std::int32_t>(MinSize));
            cells.push_back(*cell);
        }
    }
    REQUIRE(cells.size() > 50u);
    for (std::size_t a = 0; a < cells.size(); ++a)
    {
        for (std::size_t b = a + 1; b < cells.size(); ++b)
        {
            CHECK_FALSE(Overlap(cells[a], cells[b]));
        }
    }
}

TEST_CASE("a full atlas refuses the cell and doubles next frame, up to the cap [render][ui_model_atlas]")
{
    Layout layout;
    layout.Reset(MinSize);
    CHECK(layout.NextSize() == MinSize);
    while (layout.Place(100u, 100u))
    {
    }
    CHECK(layout.NextSize() == MinSize * 2u);

    layout.Reset(MaxSize);
    CHECK_FALSE(layout.Place(MaxSize, 1u));
    CHECK(layout.NextSize() == MaxSize);
}

TEST_CASE("an empty cell is refused without growing the atlas [render][ui_model_atlas]")
{
    Layout layout;
    layout.Reset(MinSize);
    CHECK_FALSE(layout.Place(0u, 10u));
    CHECK(layout.NextSize() == MinSize);
}

TEST_CASE("the cell transform moves the model's window bounds onto its cell [render][ui_model_atlas]")
{
    constexpr std::uint32_t width = 1920u;
    constexpr std::uint32_t height = 1080u;
    constexpr std::uint32_t atlas = 1024u;
    const PixelRect bounds{1500, 700, 120, 90};
    const PixelRect cell{33, 400, 120, 90};
    const glm::mat4 transform = CellFromWindow(width, height, bounds, cell, atlas);

    // A window pixel as clip space (w = 2 to check it holds before the divide), through the transform, back to
    // atlas pixels.
    const auto atlasPixel = [&](float x, float y)
    {
        const glm::vec4 ndc(x / width * 2.0f - 1.0f, 1.0f - y / height * 2.0f, 0.5f, 1.0f);
        const glm::vec4 moved = transform * (ndc * 2.0f);
        return glm::vec2((moved.x / moved.w + 1.0f) * 0.5f * atlas, (1.0f - moved.y / moved.w) * 0.5f * atlas);
    };
    const glm::vec2 topLeft = atlasPixel(1500.0f, 700.0f);
    CHECK(topLeft.x == doctest::Approx(33.0f));
    CHECK(topLeft.y == doctest::Approx(400.0f));
    const glm::vec2 bottomRight = atlasPixel(1620.0f, 790.0f);
    CHECK(bottomRight.x == doctest::Approx(153.0f));
    CHECK(bottomRight.y == doctest::Approx(490.0f));
    CHECK((transform * glm::vec4(0.0f, 0.0f, 0.25f, 1.0f)).z == doctest::Approx(0.25f));
}
