#include "Render/Renderer/UiModelAtlasLayout.h"

#include <algorithm>
#include <cmath>

namespace Render::UiModelAtlas
{

PixelRect ModelBounds(float left, float top, float width, float height)
{
    const float margin = std::max(width, height) * 0.5f;
    const float x0 = std::floor(left - margin);
    const float y0 = std::floor(top - margin);
    const float x1 = std::ceil(left + width + margin);
    const float y1 = std::ceil(top + height + margin);
    return {static_cast<std::int32_t>(x0), static_cast<std::int32_t>(y0),
            static_cast<std::uint32_t>(std::max(x1 - x0, 0.0f)), static_cast<std::uint32_t>(std::max(y1 - y0, 0.0f))};
}

glm::mat4 CellFromWindow(std::uint32_t windowWidth, std::uint32_t windowHeight, const PixelRect& bounds,
                         const PixelRect& cell, std::uint32_t atlasSize)
{
    // Window NDC to window pixels, shifted by the cell's offset, to atlas NDC (y up in NDC, down in pixels).
    const float size = static_cast<float>(atlasSize);
    const float width = static_cast<float>(windowWidth);
    const float height = static_cast<float>(windowHeight);
    const float dx = static_cast<float>(cell.x - bounds.x);
    const float dy = static_cast<float>(cell.y - bounds.y);
    glm::mat4 transform(1.0f);
    transform[0][0] = width / size;
    transform[1][1] = height / size;
    transform[3][0] = (width + 2.0f * dx) / size - 1.0f;
    transform[3][1] = 1.0f - (height + 2.0f * dy) / size;
    return transform;
}

void Layout::Reset(std::uint32_t size)
{
    *this = Layout{};
    m_size = size;
}

std::optional<PixelRect> Layout::Place(std::uint32_t width, std::uint32_t height)
{
    const std::uint32_t paddedWidth = width + Gutter;
    const std::uint32_t paddedHeight = height + Gutter;
    if (width == 0u || height == 0u || paddedWidth > m_size || paddedHeight > m_size)
    {
        m_overflowed = m_overflowed || (width != 0u && height != 0u);
        return std::nullopt;
    }
    if (m_shelfRight + paddedWidth > m_size)
    {
        m_shelfTop += m_shelfHeight;
        m_shelfHeight = 0u;
        m_shelfRight = 0u;
    }
    if (m_shelfTop + paddedHeight > m_size)
    {
        m_overflowed = true;
        return std::nullopt;
    }
    const PixelRect cell{static_cast<std::int32_t>(m_shelfRight), static_cast<std::int32_t>(m_shelfTop), width, height};
    m_shelfRight += paddedWidth;
    m_shelfHeight = std::max(m_shelfHeight, paddedHeight);
    return cell;
}

std::uint32_t Layout::NextSize() const
{
    const std::uint32_t size = std::max(m_size, MinSize);
    return m_overflowed ? std::min(size * 2u, MaxSize) : size;
}

} // namespace Render::UiModelAtlas
