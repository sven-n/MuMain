#pragma once

#include <glm/mat4x4.hpp>

#include <cstdint>
#include <optional>

// Where the models drawn for the UI land in the frame's atlas: one cell per model, packed in rows
// (shelves), cleared each frame.
namespace Render::UiModelAtlas
{

inline constexpr std::uint32_t MinSize = 512u;
inline constexpr std::uint32_t MaxSize = 2048u;
// Transparent pixels left between cells, so sampling one never reads its neighbour.
inline constexpr std::uint32_t Gutter = 1u;

// A rectangle in pixels, from the top-left corner.
struct PixelRect
{
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::uint32_t width = 0u;
    std::uint32_t height = 0u;

    friend bool operator==(const PixelRect&, const PixelRect&) = default;
};

// The window pixels a model drawn into the UI rectangle (in window pixels) may cover: the rectangle
// grown by half its larger side all round, for parts that reach past it (long weapons, glows).
[[nodiscard]] PixelRect ModelBounds(float left, float top, float width, float height);

// The clip-space transform that moves what is drawn across a window of `windowWidth` x `windowHeight`
// pixels so that `bounds` (window pixels) lands on `cell` of an atlas of `atlasSize` a side, drawn
// with a viewport over the whole atlas. Applied after a draw's own matrix.
[[nodiscard]] glm::mat4 CellFromWindow(std::uint32_t windowWidth, std::uint32_t windowHeight, const PixelRect& bounds,
                                       const PixelRect& cell, std::uint32_t atlasSize);

class Layout
{
public:
    // A new frame's atlas of `size` a side, empty.
    void Reset(std::uint32_t size);
    // A cell of `width` x `height`, or none when the atlas is full or the cell larger than it; the
    // next frame's size then grows (NextSize).
    [[nodiscard]] std::optional<PixelRect> Place(std::uint32_t width, std::uint32_t height);
    [[nodiscard]] std::uint32_t Size() const
    {
        return m_size;
    }
    // The size the next frame's atlas needs: twice this one after a cell did not fit, up to MaxSize.
    // shortcut: never shrinks while in use (a few MB at most); it restarts at MinSize once released.
    [[nodiscard]] std::uint32_t NextSize() const;

private:
    std::uint32_t m_size = 0u;
    std::uint32_t m_shelfTop = 0u;
    std::uint32_t m_shelfHeight = 0u;
    std::uint32_t m_shelfRight = 0u;
    bool m_overflowed = false;
};

} // namespace Render::UiModelAtlas
